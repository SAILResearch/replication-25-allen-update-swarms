#include "updater.h"
#include <argos3/core/utility/logging/argos_log.h>
#include <argos3/core/simulator/simulator.h>
#include <argos3/core/simulator/space/space.h>
#include <argos3/core/utility/math/rng.h>
#include <unordered_set>
#include <iostream>

Updater::Updater() : m_eCurrentState(STATE_NEW_UPDATE),
                     m_pcRABS(nullptr),
                     m_pcRABA(nullptr),
                     m_nVersion(1), // unused
                     m_nFootbotVersion(1),
                     m_nEyebotVersion(1),
                     m_nUpdateCounter(0),
                     m_nTargetType(0),
                     m_pcRNG(nullptr),
                     UpdateList({}),
                     m_nIndex(0),
                     m_nNumRobot(0),
                     m_nConvergeCounter(20),
                     members({}),
                     page(0),
                     overhead(0),
                     GroupSize(-1),
                     groups(-1),
                     maxIndex(0)
{
}

void Updater::Init(TConfigurationNode &t_node)
{
    m_pcRABS = GetSensor<CCI_RangeAndBearingSensor>("range_and_bearing");
    m_pcRABA = GetActuator<CCI_RangeAndBearingActuator>("range_and_bearing");
    m_pcRNG = CRandom::CreateRNG("argos");
    GetNodeAttributeOrDefault(t_node, "NumRobot", m_nNumRobot, m_nNumRobot);
    GetNodeAttributeOrDefault(t_node, "GroupSize", GroupSize, GroupSize);
    GetNodeAttributeOrDefault(t_node, "Page", page, page);
}

void Updater::ControlStep()
{
    Swarm();
}
void Updater::SOUL()
{
    switch (m_eCurrentState)
    {
    case STATE_NEW_UPDATE:
    {
        // LOG << "[Updater] Page: " << page<< std::endl;
        InitUpdates();
        break;
    }
    case STATE_NOT_CONVERGED:
    {
        getRequests();
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        int lowest = 999;
        for (const auto &reading : readings)
        {
            if (reading.Data[6] < lowest && reading.Data[3] == 1)
            {
                lowest = reading.Data[6];
            }
        }
        if (lowest != 999)
        {
            if (m_nIndex < lowest)
            {
                if (maxIndex < m_nIndex)
                {
                    maxIndex = m_nIndex;
                    for (int i = 0; i < page; i++)
                    {
                        // initializing update packages
                        UpdateList.push_back(i);
                    }
                }
            }
            m_nIndex = lowest;
            // LOG << "[Updater] Now targetting" << m_nIndex<< std::endl;
        }
        if (UpdateList.empty())
        {
            if (Converged())
            {
                if (m_nTargetType == 1 && m_nFootbotVersion == 2)
                {
                    CallPythonCombinePatch();
                    CallPythonApplyPatch();
                    std::string result = testModel();
                    LOG << "[Updater] Python script output: " << result << std::endl;
                }
                else if (m_nTargetType == 1 && m_nFootbotVersion == 3)
                {
                    CallPythonApplyConfig();
                }
                else if (m_nTargetType == 2 && m_nFootbotVersion == 2)
                {
                    CallPythonApplyConfig();
                }
                StateNewUpdate();
                m_nTargetType = 0;
                break;
            }
        }
        else
        {
            StateUpdating();
        }
        break;
    }

    case STATE_UPDATING:
    {
        // not empty then update by order
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, 0);
        m_pcRABA->SetData(3, 0);
        if (m_nTargetType == 1)
        {
            overhead++;
            m_pcRABA->SetData(2, m_nFootbotVersion);
            m_pcRABA->SetData(4, UpdateList.front());
            LOG << "[Updater] sending page " << UpdateList.front() << "to: " << m_nIndex << std::endl;
            // LOG << "[Updater] pages left" << UpdateList.size() << std::endl;
        }
        else if (m_nTargetType == 2)
        {
            overhead++;
            m_pcRABA->SetData(2, m_nEyebotVersion);

            m_pcRABA->SetData(4, UpdateList.front());
        }
        m_pcRABA->SetData(6, m_nIndex);
        UpdateList.erase(UpdateList.begin());
        if (UpdateList.empty())
        {
            StateNotConverged();
        }
        break;
    }
    }
}

void Updater::Gossip()
{
    switch (m_eCurrentState)
    {
    case STATE_NEW_UPDATE:
    {
        InitUpdates();
        break;
    }
    case STATE_NOT_CONVERGED:
    {
        int target_type = -1;
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {

            target_type = reading.Data[0];
            if (target_type == m_nTargetType)
            {
                if (reading.Data[1] == 1)
                {
                    if ((reading.Data[2] == m_nFootbotVersion && target_type == 1) || (reading.Data[2] == m_nEyebotVersion && target_type == 2))
                    {
                        // LOG << "[Updater] reach checkpot" << m_nFootbotVersion << std::endl;
                        if (reading.Data[3] == 1)
                        {
                            LOG << "[Updater] Got request " << reading.Data[9] << std::endl;
                            for (int i = 0; i < page; i++)
                            {
                                // initializing update packages
                                UpdateList.push_back(i);
                            }
                            break;
                        }
                    }
                }
            }
        }
        if (UpdateList.empty())
        {
            if (Converged())
            {
                if (m_nTargetType == 1 && m_nFootbotVersion == 2)
                {
                    CallPythonCombinePatch();
                    CallPythonApplyPatch();
                    std::string result = testModel();
                    UInt32 tick = CSimulator::GetInstance().GetSpace().GetSimulationClock();
                    LOG << "[Updater] Tick Number: " << tick << std::endl;
                    LOG << "[Updater] Python script output: " << result << std::endl;
                    m_eCurrentState = STATE_TERMINATE;
                }
                else if (m_nTargetType == 1 && m_nFootbotVersion == 3)
                {
                    CallPythonApplyConfig();
                }
                else if (m_nTargetType == 2 && m_nFootbotVersion == 2)
                {
                    CallPythonApplyConfig();
                }
                // StateNewUpdate();
                m_nTargetType = 0;
                break;
            }
        }
        else
        {
            StateUpdating();
        }
        break;
    }

    case STATE_UPDATING:
    {
        // not empty then update by order
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, 0);
        m_pcRABA->SetData(3, 0);
        if (m_nTargetType == 1)
        {
            m_pcRABA->SetData(2, m_nFootbotVersion);
            m_pcRABA->SetData(4, UpdateList.front());
            if (UpdateList.front() == 0)
            {
                // LOG << "[Updater] sending page " << UpdateList.front() << std::endl;
            }
        }
        else if (m_nTargetType == 2)
        {
            m_pcRABA->SetData(2, m_nEyebotVersion);
            m_pcRABA->SetData(4, UpdateList.front());
        }
        UpdateList.erase(UpdateList.begin());
        if (UpdateList.empty())
        {
            StateNotConverged();
        }
        break;
    }
    case STATE_TERMINATE:
    {
        exit(0);
    }
    }
}
void Updater::Swarm()
{
    switch (m_eCurrentState)
    {
    case STATE_NEW_UPDATE:
    {
        groups = (m_nNumRobot / 2) / GroupSize;
        if ((m_nNumRobot / 2) % GroupSize != 0)
        {
            groups++;
        }
        InitUpdates();
        break;
    }
    case STATE_NOT_CONVERGED:
    {

        int count = 0;
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {
            if (reading.Data[5] == 2)
            {
                AddIfNotExist(members, reading.Data[6]);
            }
        }
        if (members.size() >= groups) // if got ACK from all
        {
            if (m_nTargetType == 1 && m_nFootbotVersion == 2)
            {
                UInt32 tick = CSimulator::GetInstance().GetSpace().GetSimulationClock();
                LOG << "[Updater] Tick Number: " << tick << std::endl;
                CallPythonCombinePatch();
                CallPythonApplyPatch();
                std::string result = testModel();
                LOG << "[Updater] Python script output: " << result << std::endl;
            }
            else if (m_nTargetType == 1 && m_nFootbotVersion == 3)
            {
                CallPythonApplyConfig();
            }
            else if (m_nTargetType == 2 && m_nFootbotVersion == 2)
            {
                CallPythonApplyConfig();
            }
            LOG << "[Updater] Converged with overhead: " << overhead << std::endl;
            members.clear();
            m_pcRABA->SetData(5, 3);
            // StateNewUpdate();
            m_eCurrentState = STATE_TERMINATE;
            m_nTargetType = 0;
            break;
        }
        break;
    }

    case STATE_UPDATING:
    {
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {
            if (reading.Data[0] == m_nTargetType && reading.Data[1] == 1 && reading.Data[3] == 2)
            {
                if (m_nTargetType == 1 && reading.Data[2] == m_nFootbotVersion)
                {
                    if (reading.Data[4] == UpdateList.front())
                    {
                        AddIfNotExist(members, reading.Data[6]);
                    }
                }
                else if (m_nTargetType == 2 && reading.Data[2] == m_nEyebotVersion)
                {
                    if (reading.Data[4] == UpdateList.front())
                    {
                        AddIfNotExist(members, reading.Data[6]);
                    }
                }
            }
            else if (UpdateList.size() == 1)
            {
                // if last page
                AddIfNotExist(members, reading.Data[6]);
            }
        }
        if (members.size() >= groups) // if got ACK from all
        {
            members.clear();
            UpdateList.erase(UpdateList.begin());
            if (UpdateList.empty())
            {
                StateNotConverged();
            }
        }
        // not empty then update by order
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, 0);
        m_pcRABA->SetData(3, 0);
        overhead++;
        if (m_nTargetType == 1)
        {
            LOG << "[Updater] sending page " << UpdateList.front() << std::endl;

            m_pcRABA->SetData(2, m_nFootbotVersion);
            m_pcRABA->SetData(4, UpdateList.front());
        }
        else if (m_nTargetType == 2)
        {
            m_pcRABA->SetData(2, m_nEyebotVersion);
            m_pcRABA->SetData(4, UpdateList.front());
        }
        m_pcRABA->SetData(6, -1);
        // LOG << "[Updater] sending page " << UpdateList.front() << std::endl;

        break;
    }
    case STATE_TERMINATE:
    {
        exit(0);
    }
    }
}
void Updater::Updating()
{
    m_nUpdateCounter++;
    m_pcRABA->SetData(0, 0);
    if (m_nUpdateCounter == 50)
    {
        m_nUpdateCounter = 0;
        StateNotConverged();
    }
}
bool Updater::Converged()
{
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    bool b = true;
    for (const auto &reading : readings)
    {
        if (reading.Data[0] != 0)
        {
            // LOG << "Data:  " << reading.Data[0]<<" " <<reading.Data[1]<<" " <<reading.Data[2]<<" "<< reading.Data[3]<<" "  << std::endl;
            m_nConvergeCounter = 20;
            b = false;
            return false;
        }
    }
    if (b)
    {
        m_nConvergeCounter--;
        if (m_nConvergeCounter <= 0)
        {
            m_nConvergeCounter = 20;
            LOG << "[Updater] OverHead: " << overhead << std::endl;
            return true;
        }
    }
    return false;
}

void Updater::StateNewUpdate()
{
    // int overhead = GetOverhead();
    int overhead = 0;
    LOG << "Switched state to findng update. Overhead: " << overhead << std::endl;

    m_eCurrentState = STATE_NEW_UPDATE;
}
void Updater::StateUpdating()
{
    m_eCurrentState = STATE_UPDATING;
}
void Updater::StateNotConverged()
{
    m_eCurrentState = STATE_NOT_CONVERGED;
}

void Updater::CallPythonCreatePatch()
{
    int result = system("python3 Python/patch.py create_patch /root/ARGoS/wip-24-allen-update-swarms/Models/modelv1.pth /root/ARGoS/wip-24-allen-update-swarms/Models/modelv2.pth /root/ARGoS/wip-24-allen-update-swarms/Patch/patch.pth");
    if (result != 0)
    {
        LOG << "[Updater] Failed to create patch via Python script." << std::endl;
    }
}
void Updater::CallPythonCombinePatch()
{
    int result = system("python3 /root/ARGoS/wip-24-allen-update-swarms/Python/combine_files.py ");
}
void Updater::CallPythonApplyPatch()
{
    int result = system("python3 /root/ARGoS/wip-24-allen-update-swarms/Python/patch.py apply_patch /root/ARGoS/wip-24-allen-update-swarms/Models/modelv1.pth /root/ARGoS/wip-24-allen-update-swarms/Patch/patch.pth /root/ARGoS/wip-24-allen-update-swarms/Models/updated_model.pth");
    if (result != 0)
    {
        LOG << "[Updater] Failed to apply patch via Python script." << std::endl;
    }
    else
    {
        LOG << "[Updater] successful in apply patch via Python script." << std::endl;
    }
}
std::string Updater::testModel()
{
    std::string command = "python3 /root/ARGoS/wip-24-allen-update-swarms/Python/test.py";
    std::string result = "";
    char buffer[128];

    // Open a pipe to read the output of the Python script
    FILE *pipe = popen(command.c_str(), "r");
    if (!pipe)
    {
        std::cerr << "Failed to run Python script!" << std::endl;
        return "";
    }

    // Read the script output
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    {
        result += buffer;
    }

    // Close the pipe
    pclose(pipe);

    // Remove trailing newline, if present
    if (!result.empty() && result[result.length() - 1] == '\n')
    {
        result.erase(result.length() - 1);
    }

    return result;
}
void Updater::testSignal()
{
    for (int i = 0; i < 20; i++)
    {
        m_pcRABA->SetData(i, i);
    }
}
void Updater::getRequests()
{
    // if empty then populate
    int target_type = -1;
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    for (const auto &reading : readings)
    {

        target_type = reading.Data[0];
        if (target_type == m_nTargetType)
        {
            if (reading.Data[1] == 1)
            {
                if (reading.Data[3] == 1)
                {
                    if ((reading.Data[2] == m_nFootbotVersion && target_type == 1) || (reading.Data[2] == m_nEyebotVersion && target_type == 2))
                    {
                        int request = reading.Data[4];
                        m_nConvergeCounter = 20;
                        AddIfNotExist(UpdateList, request);
                    }
                }
            }
        }
    }
}
void Updater::CallPythonApplyConfig()
{
    if (m_nTargetType == 1)
    {
        int result = system("python3 /root/ARGoS/wip-24-allen-update-swarms/Python/update_config.py /root/ARGoS/wip-24-allen-update-swarms/robot_configs/footbot_config.yaml /root/ARGoS/wip-24-allen-update-swarms/Patch/patch_footbot.yaml");
        if (result != 0)
        {
            LOG << "[Updater] Failed to apply patch via Python script." << std::endl;
        }
        else
        {
            LOG << "[Updater] successful in apply config patch via Python script." << std::endl;
        }
    }
    else if (m_nTargetType == 2)
    {
        int result = system("python3 /root/ARGoS/wip-24-allen-update-swarms/Python/update_config.py /root/ARGoS/wip-24-allen-update-swarms/robot_configs/eyebot_config.yaml /root/ARGoS/wip-24-allen-update-swarms/Patch/patch_eyebot.yaml");
        if (result != 0)
        {
            LOG << "[Updater] Failed to apply patch via Python script." << std::endl;
        }
        else
        {
            LOG << "[Updater] successful in apply patch via Python script." << std::endl;
        }
    }
}
void Updater::InitUpdates()
{
    int CommunicatorIdf = 2;
    m_nIndex = 0;
    if (m_nUpdateCounter == 0)
    {
        for (int i = 0; i < page; i++)
        {
            // initializing update packages
            UpdateList.push_back(i);
        }
        // LOG << "[Updater] Page2: " << UpdateList.size()<< std::endl;

        m_nTargetType = 1;
        m_nFootbotVersion = 2;
        m_nUpdateCounter += 1;
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, CommunicatorIdf);
        m_pcRABA->SetData(2, m_nFootbotVersion);
        m_pcRABA->SetData(3, UpdateList.size());
        StateUpdating();
    }
    else if (m_nUpdateCounter == 1)
    {
        UpdateList.push_back(0);
        m_nTargetType = 1;
        m_nFootbotVersion = 3;
        m_nUpdateCounter += 1;
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, CommunicatorIdf);
        m_pcRABA->SetData(2, m_nFootbotVersion);
        m_pcRABA->SetData(3, UpdateList.size());
        StateUpdating();
    }
    else if (m_nUpdateCounter == 2)
    {
        UpdateList.push_back(0);
        m_nTargetType = 2;
        m_nEyebotVersion = 2;
        m_nUpdateCounter += 1;
        m_pcRABA->SetData(0, m_nTargetType);
        m_pcRABA->SetData(1, CommunicatorIdf);
        m_pcRABA->SetData(2, m_nEyebotVersion);
        m_pcRABA->SetData(3, UpdateList.size());
        StateUpdating();
    }
    // else
    // {
    //     LOG << "Updates over" << std::endl;
    // }
}
void Updater::AddIfNotExist(std::vector<int> &list, int ele)
{
    if (std::find(list.begin(), list.end(), ele) == list.end())
    {
        list.push_back(ele);
    }
    return;
}
REGISTER_CONTROLLER(Updater, "updater_controller")