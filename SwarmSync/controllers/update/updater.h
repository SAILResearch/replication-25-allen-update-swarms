#ifndef UPDATER_H
#define UPDATER_H

#include <argos3/core/control_interface/ci_controller.h>
#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_sensor.h>
#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_actuator.h>
#include <argos3/core/utility/math/rng.h>

#include <list>
#include <iostream>
#include <algorithm>
#include <vector>
#include <cmath>

using namespace argos;

class Updater : public CCI_Controller
{
public:
    enum EState
    {
        STATE_NEW_UPDATE,
        STATE_FINDING_UPDATE, // Robot is idle
        STATE_UPDATING,
        STATE_NOT_CONVERGED,
        STATE_TERMINATE
    };

public:
    Updater();
    virtual ~Updater() {}

    virtual void Init(TConfigurationNode &t_node);
    virtual void ControlStep();
    virtual void Reset() {}
    virtual void Destroy() {}

private:
    CCI_RangeAndBearingSensor *m_pcRABS;
    CCI_RangeAndBearingActuator *m_pcRABA;
    CRandom::CRNG *m_pcRNG;
    int m_nVersion;        // Current version integer
    int m_nFootbotVersion; // Current software version for foot-bots
    int m_nEyebotVersion;  // Current software version for eye-bots
    int m_nUpdateCounter;
    int m_nTargetType;
    int m_nIndex;
    int m_nNumRobot;
    int m_nConvergeCounter;
    int page;
    int overhead;
    int GroupSize;
    int groups;
    int maxIndex;
    std::vector<int> UpdateList;
    EState m_eCurrentState;
    std::vector<int> members;
    void SOUL();
    void Gossip();
    void Swarm();
    void Updating();
    void StateNewUpdate();
    void StateUpdating();
    void StateNotConverged();
    bool Converged();
    void CallPythonCreatePatch();
    void CallPythonCombinePatch();
    void CallPythonApplyPatch();
    std::string testModel();
    void testSignal();
    void temp();
    void getRequests();
    void CallPythonApplyConfig();
    void InitUpdates();
    void AddIfNotExist(std::vector<int>& list, int ele);
};

#endif