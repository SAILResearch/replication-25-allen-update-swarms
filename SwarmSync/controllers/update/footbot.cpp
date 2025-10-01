#include "footbot.h"
#include <argos3/core/utility/logging/argos_log.h>
#include <argos3/plugins/robots/generic/control_interface/ci_positioning_sensor.h>
#include <argos3/core/utility/math/vector2.h>
#include <argos3/core/utility/configuration/argos_configuration.h>

#include <list>
#include <iostream>
#include <algorithm>
#include <random>
#include <vector>
#include <cmath>

FootbotController::FootbotController() : m_eCurrentState(STATE_IDLE),
                                         m_pcPositioning(nullptr),
                                         robot_type(1),
                                         robot_id(-1),
                                         m_nNumRobot(10),
                                         mapSize(5),

                                         m_pcRABS(nullptr),
                                         m_pcRABA(nullptr),
                                         m_nVersion(1),
                                         m_nReceivedVersion(1),
                                         m_nIndex(0),
                                         m_nUpdate(false),
                                         m_nConverged(false),
                                         UpdateList({}),
                                         m_nOverhead(0),
                                         m_nExtraOverhead(0),
                                         update_delay_counter(20),
                                         page(64),
                                         m_nCommunicationRange(3),
                                         m_nIsLeader(false),
                                         m_nHasGroup(false),
                                         m_nGroupID(-1),
                                         m_nTargetPosition(0, 0),
                                         m_nGroupSize(-1),
                                         members({}),
                                         dist(255),

                                         // movements
                                         m_pcWheels(NULL),
                                         m_pcProximity(NULL),
                                         m_cAlpha(10.0f),
                                         m_fDelta(0.5f),
                                         m_fWheelVelocity(2.5f),
                                         m_cGoStraightAngleRange(-ToRadians(m_cAlpha),
                                                                 ToRadians(m_cAlpha))
{
}

void FootbotController::Init(TConfigurationNode &t_node)
{
    m_pcRABS = GetSensor<CCI_RangeAndBearingSensor>("range_and_bearing");
    m_pcRABA = GetActuator<CCI_RangeAndBearingActuator>("range_and_bearing");
    m_pcPositioning = GetSensor<CCI_PositioningSensor>("positioning");
    GetNodeAttributeOrDefault(t_node, "NumRobot", m_nNumRobot, m_nNumRobot);
    GetNodeAttributeOrDefault(t_node, "GroupSize", m_nGroupSize, m_nGroupSize);
    GetNodeAttributeOrDefault(t_node, "MapSize", mapSize, mapSize);
    const CCI_PositioningSensor::SReading &reading = m_pcPositioning->GetReading();
    const CVector3 &position = reading.Position;

    // Log the position
    LOG << "[Robot " << GetId() << "] Position: ["
        << position.GetX() << ", "
        << position.GetY() << ", "
        << position.GetZ() << "]" << std::endl;

    // get self id
    robot_id = std::stoi(GetId().substr(2));
    m_pcWheels = GetActuator<CCI_DifferentialSteeringActuator>("differential_steering");
    m_pcProximity = GetSensor<CCI_FootBotProximitySensor>("footbot_proximity");
    m_cGoStraightAngleRange.Set(-ToRadians(m_cAlpha), ToRadians(m_cAlpha));
    // get params
    GetNodeAttributeOrDefault(t_node, "Page", page, page);

    // Grouping();
}

void FootbotController::ControlStep()
{
    Swarm();
    // m_nTargetPosition.Set(0, 0);
}

void FootbotController::SOUL()
{
    switch (m_eCurrentState)
    {
    case STATE_IDLE:
    {
        if (m_nHasGroup == false)
        {
            Grouping();
        }
        Movement();
        ClearSignal();
        if (CheckUpdate())
        {
            Freeze();
            StateReceivingUpdate();
        }
        // LOG << "[Robot " << GetId() << "] page = "<<page << std::endl;

        break;
    }
    case STATE_RECIEVING_UPDATE:
    {
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {
            if (reading.Data[0] == robot_type)
            {
                if (reading.Data[1] == 0)
                {
                    if (reading.Data[2] == m_nReceivedVersion)
                    {
                        if (reading.Data[3] == 0 && reading.Data[6] == m_nGroupID)
                        {
                            AddIfNotExist(UpdateList, reading.Data[4]);
                            // if(reading.Data[4]==0){
                            //     LOG << "[Robot " << GetId() << "] got page 0" << std::endl;
                            // }
                        }
                    }
                }
            }
        }
        if (UpdateList.size() > 0)
        {
            if (HasAllFiles())
            {
                m_nVersion = m_nReceivedVersion;
                m_pcRABA->SetData(0, robot_type);
                m_pcRABA->SetData(1, 0);
                m_pcRABA->SetData(3, 0);
                m_pcRABA->SetData(2, m_nVersion);
                m_pcRABA->SetData(4, 0);
                m_pcRABA->SetData(6, m_nGroupID + 1);
                m_nExtraOverhead += 6;
                StateIdle();
            }
        }
    }
    }
}
void FootbotController::Gossip()
{
    switch (m_eCurrentState)
    {
    case STATE_IDLE:
    {
        Movement();
        // LOG << "[Robot " << GetId() << "] Is idle" << std::endl;
        if (CheckUpdate())
        {
            Freeze();
            StateReceivingUpdate();
        }
        break;
    }
    case STATE_RECIEVING_UPDATE:
    {
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {
            if (reading.Data[0] == robot_type)
            {
                if (reading.Data[1] == 0)
                {
                    if (reading.Data[2] == m_nReceivedVersion)
                    {
                        if (reading.Data[3] == 0)
                        {
                            AddIfNotExist(UpdateList, reading.Data[4]);
                        }
                    }
                }
            }
        }
        if (UpdateList.size() >= page)
        {
            m_nVersion = m_nReceivedVersion;
            LOG << "[Robot " << GetId() << "] Is now Rebroadcasting" << std::endl;
            ClearSignal();
            StateSendingUpdate();
            m_nOverhead += page;
            SendUpdates(UpdateList.at(m_nIndex));
            m_nIndex++;
        }
        else
        {
            // LOG << "[Robot " << GetId() << "] Did not complete update" << std::endl;
            SendSignalRequest(-1);
        }
        break;
    }
    case STATE_SENDING_UPDATE:
    {
        if (m_nIndex != 0 || UpdateList.size() == 1)
        {
            if (UpdateList.size() == 1)
            {
                m_nIndex = 0;
            }
            SendUpdates(UpdateList.at(m_nIndex));
            m_nIndex++;
            if (m_nIndex >= UpdateList.size())
            {
                m_nIndex = 0;
            }
        }
        else
        {
            CheckConverged();
        }
        if (m_nConverged)
        {
            LOG << "[Robot " << GetId() << "] Thinks swarm converged with overhead: " << m_nOverhead << std::endl;
            ClearSignal();
            StateIdle();
        }
        break;
    }
    }
}
void FootbotController::Swarm()
{
    SwarmMovement();
    switch (m_eCurrentState)
    {
    case STATE_IDLE:
    {
        if (m_nHasGroup)
        {
            if (m_nIsLeader)
            {

                const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
                for (const auto &reading : readings)
                {
                    if (reading.Data[5] == 3)
                    {
                        ClearSignal();
                    }
                    if (reading.Data[0] == robot_type)
                    {
                        int sender = reading.Data[1];
                        if (sender == 0 && reading.Data[2] > m_nVersion)
                        {
                            m_nReceivedVersion = reading.Data[2];
                            // rebroadcast update available
                            m_nConverged = false;
                            LOG << "[Robot " << GetId() << "] Got update" << std::endl;
                            StateReceivingUpdate();
                        }
                    }
                }
            }
            else
            {
                const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
                for (const auto &reading : readings)
                {
                    if (reading.Data[0] == robot_type)
                    {
                        int sender = reading.Data[1];
                        if (sender == 0 && reading.Data[2] > m_nVersion && reading.Data[6] == m_nGroupID)
                        {
                            m_nReceivedVersion = reading.Data[2];
                            // rebroadcast update available
                            m_nConverged = false;
                            // LOG << "[Robot " << GetId() << "] Got update" << std::endl;
                            StateReceivingUpdate();
                        }
                    }
                }
            }
        }
        else
        {
            m_eCurrentState = STATE_FINDING_GROUP;
        }
        break;
    }
    case STATE_FINDING_GROUP:
    {
        Grouping();
        int groups = m_nNumRobot / m_nGroupSize;
        if (m_nNumRobot % m_nGroupSize != 0)
        {
            groups++;
        }
        if (m_nIsLeader)
        {
            m_nTargetPosition.Set(0, 0);
        }
        else
        {
            GenerateClusters(mapSize, m_nGroupSize, m_nGroupID, mapSize / 10);
        }
        StateIdle();
        break;
    }
    case STATE_RECIEVING_UPDATE:
    {
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        for (const auto &reading : readings)
        {
            if (reading.Data[0] == robot_type && reading.Data[1] == 0 && reading.Data[2] == m_nReceivedVersion && reading.Data[3] == 0)
            {
                if (m_nIsLeader || reading.Data[6] == m_nGroupID)
                {
                    // LOG << "[Robot " << GetId() << "] Got page" << reading.Data[4] << std::endl;
                    AddIfNotExist(UpdateList, reading.Data[4]);
                    m_pcRABA->SetData(0, robot_type);
                    m_pcRABA->SetData(1, 1);
                    m_pcRABA->SetData(2, m_nReceivedVersion);
                    m_pcRABA->SetData(3, 2);
                    m_pcRABA->SetData(4, reading.Data[4]);
                    m_pcRABA->SetData(6, m_nGroupID);

                    if (!m_nIsLeader)
                    {
                        int IdInGroup = robot_id - m_nGroupID * m_nGroupSize;
                        m_pcRABA->SetData(7, IdInGroup);
                        m_nExtraOverhead += 7;
                    }
                    else
                    {
                        m_nExtraOverhead += 6;
                    }
                    // ACK
                }
            }
        }
        if (UpdateList.size() >= page)
        {
            if (m_nIsLeader)
            {
                m_nVersion = m_nReceivedVersion;
                LOG << "[Robot " << GetId() << "] Is now Rebroadcasting" << std::endl;
                ClearSignal();
                StateSendingUpdate();
                int groups = m_nNumRobot / m_nGroupSize;
                if (m_nNumRobot % m_nGroupSize != 0)
                {
                    groups++;
                }
                GenerateClusters(mapSize, groups, m_nGroupID, mapSize / 10);
            }
            else
            {
                m_nVersion = m_nReceivedVersion;
                StateIdle();
            }
        }
        break;
    }
    case STATE_SENDING_UPDATE:
    {
        const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
        bool GotNew = false;
        for (const auto &reading : readings)
        {
            if (reading.Data[0] == robot_type && reading.Data[1] == 1 && reading.Data[3] == 2 && reading.Data[6] == m_nGroupID)
            {
                if (reading.Data[4] == UpdateList[m_nIndex])
                {
                    if (std::find(members.begin(), members.end(), reading.Data[7]) == members.end())
                    {
                        GotNew = true;
                        update_delay_counter = 20;
                        AddIfNotExist(members, reading.Data[7]);
                    }
                }
            }
        }
        if (!GotNew)
        {
            bool timeout = TimeOut();
            if (timeout)
            {
                LOG << "[Robot " << GetId() << "] Timed out" << std::endl;
                m_nGroupSize--;
            }
        }
        if (members.size() >= m_nGroupSize - 1) // if got ACK from all except self
        {
            if (m_nIndex < UpdateList.size() - 1)
            {
                // LOG << "[Robot " << GetId() << "] Is sending new page" << std::endl;
                // LOG << "[Robot " << GetId() << "] Index: " <<  m_nIndex << std::endl;
                // LOG << "[Robot " << GetId() << "] UpdateList: " <<  UpdateList.size() - 1 << std::endl;
                members.clear();
                m_nIndex++;
            }
            else
            {
                LOG << "[Robot " << GetId() << "] Is done, overhead: " << m_nOverhead << std::endl;
                m_nTargetPosition.Set(0, 0);
                ClearSignal();
                m_pcRABA->SetData(5, 2);
                m_pcRABA->SetData(6, m_nGroupID);
                StateIdle();
                break;
            }
        }
        // not empty then update by order
        m_nOverhead++;
        m_pcRABA->SetData(0, robot_type);
        m_pcRABA->SetData(1, 0);
        m_pcRABA->SetData(2, m_nVersion);
        m_pcRABA->SetData(3, 0);
        m_pcRABA->SetData(4, UpdateList[m_nIndex]);
        m_pcRABA->SetData(6, m_nGroupID);

        break;
    }
    }
}

void FootbotController::StateIdle()
{
    m_eCurrentState = STATE_IDLE;
    update_delay_counter = 0;
}
void FootbotController::StateReceivingUpdate()
{
    m_eCurrentState = STATE_RECIEVING_UPDATE;
}
void FootbotController::StateSendingUpdate()
{
    m_eCurrentState = STATE_SENDING_UPDATE;
}
bool FootbotController::CheckUpdate()
{
    // Check for received versions from other robots
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    for (const auto &reading : readings)
    {
        if (reading.Data[0] == robot_type)
        {
            int sender = reading.Data[1];
            if (sender == 2 && reading.Data[2] > m_nVersion)
            {
                m_nReceivedVersion = reading.Data[2];
                // rebroadcast update available
                page = reading.Data[3];
                SendSignalNotify();
                m_nConverged = false;
                return true;
            }
        }
    }
    return false;
}
void FootbotController::GetOverhead()
{
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    for (const auto &reading : readings)
    {
        if (reading.Data[0] == robot_type)
        {
            if (reading.Data[1] != robot_id)
            {
                m_nOverhead++;
            }
        }
    }
}
void FootbotController::testSignal()
{
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    for (const auto &reading : readings)
    {
        for (int i = 0; i < reading.Data.Size() - 1; i++)
        {
            LOG << "[Robot " << GetId() << "] got signal " << reading.Data[i] << std::endl;
        }
    }
}
void FootbotController::Movement()
{
    const CCI_FootBotProximitySensor::TReadings &tProxReads = m_pcProximity->GetReadings();
    /* Sum them together */
    CVector2 cAccumulator;
    for (size_t i = 0; i < tProxReads.size(); ++i)
    {
        cAccumulator += CVector2(tProxReads[i].Value, tProxReads[i].Angle);
    }
    cAccumulator /= tProxReads.size();
    /* If the angle of the vector is small enough and the closest obstacle
     * is far enough, continue going straight, otherwise curve a little
     */
    CRadians cAngle = cAccumulator.Angle();
    if (m_cGoStraightAngleRange.WithinMinBoundIncludedMaxBoundIncluded(cAngle) &&
        cAccumulator.Length() < m_fDelta)
    {
        /* Go straight */
        m_pcWheels->SetLinearVelocity(m_fWheelVelocity, m_fWheelVelocity);
    }
    else
    {
        /* Turn, depending on the sign of the angle */
        if (cAngle.GetValue() > 0.0f)
        {
            m_pcWheels->SetLinearVelocity(m_fWheelVelocity, 0.0f);
        }
        else
        {
            m_pcWheels->SetLinearVelocity(0.0f, m_fWheelVelocity);
        }
    }
}
bool FootbotController::HasAllFiles()
{
    if (UpdateList.size() < page)
    {

        int missing = 0;
        for (int i = 0; i < page; i++)
        {
            if (std::find(UpdateList.begin(), UpdateList.end(), i) == UpdateList.end())
            {
                missing = i;
                break;
            }
        }
        SendSignalRequest(missing);
        // LOG << "[Robot " << GetId() << "] Missing page: " << missing << std::endl;
        // LOG << "[Robot " << GetId() << "] has size of" << UpdateList.size() << std::endl;
        // LOG << "[Robot " << GetId() << "] List size=" << UpdateList.size() << std::endl;
        return false;
    }
    else
    {
        LOG << "[Robot " << GetId() << "] has all files " << std::endl;
        ClearSignal();
        return true;
    }
}
void FootbotController::CheckConverged()
{
    const CCI_RangeAndBearingSensor::TReadings &readings = m_pcRABS->GetReadings();
    bool no_update_needed = true;
    int lowest = 255;
    for (const auto &reading : readings)
    {
        if (reading.Data[0] == robot_type)
        {
            if (reading.Data[1] == 1)
            {
                if (reading.Data[2] == m_nVersion)
                {
                    if (reading.Data[3] == 1)
                    {
                        update_delay_counter = 20;
                        // not converged
                        SendUpdates(UpdateList.at(m_nIndex));
                        m_nIndex++;
                        m_nOverhead += page;
                        m_pcRABA->SetData(5, 1);
                        no_update_needed = false;
                        return;
                    }
                }
            }
        }
        if (reading.Data[5] > 0 && lowest > reading.Data[5])
        {
            lowest = reading.Data[5];
        }
    }
    if (lowest == 255)
    {
        m_pcRABA->SetData(5, 0);
    }
    else
    {
        m_pcRABA->SetData(5, lowest + 1);
        update_delay_counter = 20;
        no_update_needed = false;
    }
    if (no_update_needed)
    {
        update_delay_counter--;
        if (update_delay_counter <= 0)
        {
            m_nConverged = true;
            update_delay_counter = 20;
            // converged
            ClearSignal();
        }
    }
}
void FootbotController::SendSignalRequest(int missing)
{
    // LOG << "[Robot " << GetId() << "] needs page"<< missing << std::endl;

    m_pcRABA->SetData(0, robot_type);
    m_pcRABA->SetData(1, 1);
    m_pcRABA->SetData(2, m_nReceivedVersion);
    m_pcRABA->SetData(3, 1);
    m_pcRABA->SetData(4, missing);
    m_pcRABA->SetData(6, m_nGroupID);
    m_pcRABA->SetData(9, robot_id);
    return;
}
void FootbotController::SendUpdates(int content)
{
    m_pcRABA->SetData(0, robot_type);
    m_pcRABA->SetData(1, 0);
    m_pcRABA->SetData(2, m_nVersion);
    m_pcRABA->SetData(3, 0);
    m_pcRABA->SetData(4, content);
    return;
}
void FootbotController::SendSignalNotify()
{
    m_pcRABA->SetData(0, robot_type);
    m_pcRABA->SetData(1, 2);
    m_pcRABA->SetData(2, m_nReceivedVersion);
    m_pcRABA->SetData(3, page);
    return;
}
void FootbotController::ClearSignal()
{
    m_pcRABA->SetData(0, 0);
    m_pcRABA->SetData(1, 0);
    m_pcRABA->SetData(2, 0);
    m_pcRABA->SetData(3, 0);
    m_pcRABA->SetData(4, 0);
    m_pcRABA->SetData(5, 0);
    m_pcRABA->SetData(6, 0);
    m_pcRABA->SetData(7, 0);
    return;
}
void FootbotController::Freeze()
{
    m_pcWheels->SetLinearVelocity(0.0f, 0.0f);
}
struct Cluster
{
    CVector3 centroid;
    std::vector<int> members;
    int leaderID;
};
void FootbotController::Clustering(std::vector<CVector3> &positions, int k, std::vector<int> robotIDs, std::vector<int> &cluster_assignments)
{
    if (positions.size() < k)
        return; // Avoid accessing out of bounds

    std::vector<Cluster> clusters(k);

    // Step 1: Initialize centroids safely
    for (int i = 0; i < k; i++)
    {
        clusters[i].centroid = positions[i % positions.size()]; // Avoid out-of-bounds access
    }

    bool changed = true;
    while (changed)
    {
        changed = false;

        // Step 2: Assign each drone to the nearest centroid
        for (size_t i = 0; i < positions.size(); i++)
        {
            int best_cluster = -1;
            Real min_dist = std::numeric_limits<Real>::max();

            for (int j = 0; j < k; j++)
            {
                Real dist = (positions[i] - clusters[j].centroid).Length();
                if (dist < min_dist)
                {
                    min_dist = dist;
                    best_cluster = j;
                }
            }

            if (cluster_assignments[i] != best_cluster)
            {
                changed = true;
                cluster_assignments[i] = best_cluster;
            }
        }

        // Step 3: Recompute centroids
        for (int j = 0; j < k; j++)
        {
            CVector3 sum(0, 0, 0);
            int count = 0;

            for (size_t i = 0; i < positions.size(); i++)
            {
                if (cluster_assignments[i] == j)
                {
                    sum += positions[i];
                    count++;
                    clusters[j].members.push_back(robotIDs[i]);
                }
            }

            if (count > 0)
            {
                clusters[j].centroid = sum / count;
            }
        }
        for (int j = 0; j < k; j++)
        {
            if (!clusters[j].members.empty())
            {
                // LOG << "[Robot " << GetId() << "] reach checkpoint" << std::endl;
                // Leader Selection Method 1: Lowest Robot ID
                int leader_id = *std::min_element(clusters[j].members.begin(), clusters[j].members.end());
                clusters[j].leaderID = leader_id;
                LOG << "[Robot " << GetId() << "] Thinks" << leader_id << std::endl;
                if (robot_id == leader_id)
                {
                    LOG << "[Robot " << GetId() << "] Is leader for cluster" << std::endl;
                    m_nIsLeader = true;
                }
            }
        }
    }
}
void FootbotController::SaveClustersToFile(const std::vector<CVector3> &positions, const std::vector<int> &cluster_assignments)
{
    std::ofstream file("clusters.txt");
    for (size_t i = 0; i < positions.size(); i++)
    {
        file << positions[i].GetX() << " " << positions[i].GetY() << " " << cluster_assignments[i] << "\n";
    }
    file.close();
}
void FootbotController::Grouping()
{
    int groups = -1;
    if (m_nGroupSize == -1)
    {
        // LOG << "[Robot " << GetId() << "] NOOOOOO" << std::endl;
        groups = 9;
        m_nGroupSize = m_nNumRobot / groups;
    }
    m_nGroupID = robot_id / m_nGroupSize;
    if (groups > 0)
    {
        if (m_nGroupID > groups - 1)
        {
            m_nGroupID = groups - 1;
        }
        if (m_nGroupID == groups - 1)
        {
            m_nGroupSize = m_nNumRobot % groups + m_nGroupSize;
        }
    }
    else
    {
        if ((m_nGroupID + 1) * m_nGroupSize > m_nNumRobot)
        {
            m_nGroupSize = m_nNumRobot - m_nGroupID * m_nGroupSize;
        }
    }
    m_nHasGroup = true;
    // target pos for 9 groups
    int colGroup = m_nGroupID % 3 - 1;
    int rowIndex = m_nGroupID / 3 - 1;
    int colIndex = m_nGroupID % 3 - 1;
    Real gridSpacing = 0.5f;
    Real posX = colGroup * mapSize / 3;
    Real posY = rowIndex * mapSize / 3;
    m_nTargetPosition.Set(posX, posY);
    if (robot_id % m_nGroupSize == 0 && (robot_id / m_nGroupSize <= groups - 1 || groups == -1))
    {
        m_nIsLeader = true;
        LOG << "[Robot " << GetId() << "] Has group size of" << m_nGroupSize << std::endl;
    }
}
void FootbotController::SwarmMovement()
{
    const CCI_PositioningSensor::SReading &reading = m_pcPositioning->GetReading();
    const CVector3 &position = reading.Position;
    CVector2 cCurrentPos(position.GetX(), position.GetY());
    CVector2 cDirection = m_nTargetPosition - cCurrentPos;

    CRadians cX, cY, cZ;
    reading.Orientation.ToEulerAngles(cZ, cY, cX);
    CRadians cOrientation = cZ; // This is the robot's heading
    CRadians cTargetAngle(atan2(m_nTargetPosition.GetY() - position.GetY(), m_nTargetPosition.GetX() - position.GetX()));

    // Compute heading error
    CRadians cError = cTargetAngle - cOrientation;
    cError.SignedNormalize(); // Normalize to [-pi, pi]

    // Set wheel speeds based on error
    Real fBaseSpeed = 100.0f;
    Real fTurnSpeed = 3.0f;
    Real fLeftSpeed, fRightSpeed;

    if (Abs(cError.GetValue()) < 0.1)
    {
        // Small error, move forward
        fLeftSpeed = fRightSpeed = fBaseSpeed;
    }
    else
    {
        // Large error, turn
        fLeftSpeed = -fTurnSpeed * cError.GetValue();
        fRightSpeed = fTurnSpeed * cError.GetValue();
    }
    m_pcWheels->SetLinearVelocity(fLeftSpeed, fRightSpeed);
    if (cDirection.Length() < 1)
    {
        Freeze();
    }
}
bool FootbotController::AddIfNotExist(std::vector<int> &list, int ele)
{
    if (std::find(list.begin(), list.end(), ele) == list.end())
    {
        list.push_back(ele);
        return true;
    }
    return false;
}
void FootbotController::GenerateClusters(int n, int m, int self_m, double min_distance = 3.0)
{
    if (self_m < 0 || self_m >= m)
    {
        throw std::invalid_argument("self_m must be between 0 and m-1");
    }

    std::mt19937 gen(42); // Fixed seed for deterministic behavior
    std::uniform_real_distribution<double> dist(-n / 2.0, n / 2.0);

    double x[m], y[m]; // Arrays to store cluster coordinates
    int count = 0;

    while (count < m)
    {
        double new_x = dist(gen);
        double new_y = dist(gen);

        // Ensure minimum distance between clusters
        bool valid = true;
        for (int i = 0; i < count; i++)
        {
            double distance = std::sqrt(std::pow(new_x - x[i], 2) + std::pow(new_y - y[i], 2));
            if (distance < min_distance)
            {
                valid = false;
                break;
            }
        }
        double distance = std::sqrt(std::pow(new_x - 0, 2) + std::pow(new_y - 0, 2));
        if (distance < min_distance)
        {
            valid = false;
        }
        if (valid)
        {
            x[count] = new_x;
            y[count] = new_y;
            count++;
        }
    }
    m_nTargetPosition.Set(x[self_m], y[self_m]);
}
bool FootbotController::TimeOut()
{
    update_delay_counter--;
    if (update_delay_counter <= 0)
    {
        update_delay_counter = 20;
        return true;
    }
    return false;
}
REGISTER_CONTROLLER(FootbotController, "footbot_controller")