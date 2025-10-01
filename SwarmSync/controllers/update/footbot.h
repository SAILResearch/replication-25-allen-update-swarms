#ifndef FOOTBOT_H
#define FOOTBOT_H

#include <argos3/core/control_interface/ci_controller.h>

#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_sensor.h>

#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_actuator.h>

#include <argos3/plugins/robots/generic/control_interface/ci_positioning_sensor.h>

/* Definition of the differential steering actuator */
#include <argos3/plugins/robots/generic/control_interface/ci_differential_steering_actuator.h>
/* Definition of the foot-bot proximity sensor */
#include <argos3/plugins/robots/foot-bot/control_interface/ci_footbot_proximity_sensor.h>

#include <argos3/core/utility/math/rng.h>
using namespace argos;

class FootbotController : public CCI_Controller
{

public:
    // struct UpdateStatus
    // {
    //     bool HasUpdate;
    //     bool IsUpdated;
    //     int CurrentVersion;
    //     UpdateStatus();
    // };
    enum EState
    {
        STATE_IDLE,           // Robot is idle
        STATE_FINDING_GROUP,     // Robot needs update
        STATE_SENDING_UPDATE, // Robot is updating another robot
        STATE_RECIEVING_UPDATE,
        STATE_UPDATING        // Robot is being updated
    };

public:
    /* Class constructor. */
    FootbotController();

    /* Class destructor. */
    virtual ~FootbotController() {}

    virtual void Init(TConfigurationNode &t_node);

    virtual void ControlStep();
    virtual void Destroy() {}
    virtual void Reset() {}

private:
    /* Pointer to the differential steering actuator */
    CCI_DifferentialSteeringActuator *m_pcWheels;
    /* Pointer to the foot-bot proximity sensor */
    CCI_FootBotProximitySensor *m_pcProximity;

    /*
     * The following variables are used as parameters for the
     * algorithm. You can set their value in the <parameters> section
     * of the XML configuration file, under the
     * <controllers><footbot_diffusion_controller> section.
     */

    /* Maximum tolerance for the angle between
     * the robot heading direction and
     * the closest obstacle detected. */
    CDegrees m_cAlpha;
    /* Maximum tolerance for the proximity reading between
     * the robot and the closest obstacle.
     * The proximity reading is 0 when nothing is detected
     * and grows exponentially to 1 when the obstacle is
     * touching the robot.
     */
    Real m_fDelta;
    /* Wheel speed. */
    Real m_fWheelVelocity;
    /* Angle tolerance range to go straight.
     * It is set to [-alpha,alpha]. */
    CRange<CRadians> m_cGoStraightAngleRange;
    CCI_RangeAndBearingSensor *m_pcRABS;
    CCI_RangeAndBearingActuator *m_pcRABA;
    CCI_PositioningSensor *m_pcPositioning;
    int m_nVersion;           // Local version integer
    int m_nReceivedVersion;   // Synchronized version received
    int update_delay_counter; // Counter to simulate update delay
    int UPDATE_DELAY;         // Delay in time steps for the update to complete
    int page;
    int m_nIndex;
    bool m_nUpdate;
    int m_nOverhead;
    int m_nExtraOverhead;
    int robot_type;
    int robot_id;
    int m_nNumRobot;
    bool m_nConverged;
    float m_nCommunicationRange;
    bool m_nIsLeader;
    bool m_nHasGroup;
    int m_nGroupID;
    int mapSize;
    int m_nGroupSize;
    int dist;
    std::vector<int> members;
    CVector2 m_nTargetPosition;
    std::vector<int> UpdateList;
    EState m_eCurrentState;
    void SOUL();
    void Gossip();
    void Swarm();
    void StateReceivingUpdate();
    void StateIdle();
    void StateSendingUpdate();
    bool CheckUpdate();
    void GetOverhead();
    void testSignal();
    void Movement();
    bool HasAllFiles();
    void CheckConverged();
    void SendSignalRequest(int missing);
    void SendUpdates(int content);
    void SendSignalNotify();
    void ClearSignal();
    void Freeze();
    void Clustering(std::vector<CVector3>& positions, int k,std::vector<int> robotIDs, std::vector<int>& cluster_assignments);
    void SaveClustersToFile(const std::vector<CVector3>& positions, const std::vector<int>& cluster_assignments);
    void Grouping();
    void SwarmMovement();
    bool AddIfNotExist(std::vector<int>& list, int ele);
    void GenerateClusters(int n, int m,int self_m, double min_distance);
    bool TimeOut();
};

#endif