/* RECON: partial */ #line 1 "Game/Objects/Game/CommanderToolsManager.h"
 
 

#ifndef GAME_OBJECTS_GAME_COMMANDERTOOLSMANAGER_H
#define GAME_OBJECTS_GAME_COMMANDERTOOLSMANAGER_H

#include "../../../Math/Vec3.h"
#include "../../IEventListener.h"

namespace dice {
namespace hfe {
namespace world {

 
 
struct CommanderToolNotification
{
    CommanderToolNotification() /* RECON: unverified */ {}
    CommanderToolNotification(Vec3 notificationPosition, int notificationId)
        : position(notificationPosition), id(notificationId) /* RECON: unverified */ {}

    Vec3 position;
    int id;
};

class CommanderToolState
{
public:
    CommanderToolState();
    ~CommanderToolState();                                      

    void reset();
    void resetToysStats();
    void update(float deltaTime);
    bool launchUAV(const Vec3& position);
    bool startScan();

    Vec3 CalculateRandomDropVehicleDeviation(int maximum, int minimum);
    bool CheckForCollisionWithStrategicObjects(const Vec3& position);
    int  dropVehicle(const Vec3& position, int team);
    bool IsVehiclePermittedtoLand(Vec3& position);              
    bool CheckVehicleDropGrid(const Vec3& position, float& height);
    void findValidLandingPositionForDropVehicle(Vec3& position);
    bool isXZIntersectionForVehicleVsDecalCloserThan(
        const Vec3& position, float distance, float& height);

    bool getUAVIsReady() const;
    bool getScanIsReady() const;
    bool getUAVActive(Vec3* position) const;
    bool getScanActive() const;

     
     
    float getArtilleryArmor() const /* RECON: unverified */ { return m_artilleryArmor; }
    float getUAVArmor() const /* RECON: unverified */ { return m_uavArmor; }
    float getSatelliteArmor() const /* RECON: unverified */ { return m_satelliteArmor; }
    int getArtilleryCount() const /* RECON: unverified */ { return m_artilleryCount; }
    int getUAVCount() const /* RECON: unverified */ { return m_uavCount; }
    int getSatelliteCount() const /* RECON: unverified */ { return m_satelliteCount; }
    int getDropVehicleCount() const /* RECON: unverified */ { return m_dropVehicleCount; }

private:
    friend class CommanderToolsManager;

     
      float m_uavActiveTime;
      float m_uavReloadTime;
      float m_scanActiveTime;
      float m_scanReloadTime;
      Vec3  m_uavPosition;
      float m_artilleryArmor;
      float m_uavArmor;
      float m_satelliteArmor;
      int   m_artilleryCount;
      int   m_uavCount;
      int   m_satelliteCount;
      int   m_dropVehicleCount;
};




class CommanderToolsManager : public IEventListener
{
public:
    CommanderToolsManager();

     
     
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* userData);
    virtual ~CommanderToolsManager();

    void update(float deltaTime);
    void reset();
    void handleUAVEvent(const Vec3& position, int team);
    void handleSatelliteEvent(int playerId);
    void handleDropVehicleEvent(const Vec3& position, int team);
    bool getUAVActive(int team, Vec3* position);
    bool getUAVArmor(int team);
    bool getSatelliteScanActive(int team);
    float getPercentOfDropVehicles(int team);
    void addDropVehicleToTeam(int team);
    void updateCommanderToys();

     
     
     
    CommanderToolState* getToolStateForTeam(int team)
    /* RECON: unverified */ {
        return static_cast<unsigned int>(team - 1) <= 1u ? &m_teamStates[team - 1] : 0;
    }
    const CommanderToolState* getToolStateForTeam(int team) const
    /* RECON: unverified */ {
        return static_cast<unsigned int>(team - 1) <= 1u ? &m_teamStates[team - 1] : 0;
    }

    static CommanderToolsManager* m_instance;

private:
      CommanderToolState m_teamStates[2];
     
     
    double m_lastDropVehicleTimes[3];                            
};

#if defined(_M_IX86)


#elif defined(__i386__)


#endif

            

}  
}  
}  

#endif  
