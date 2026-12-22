/* RECON: partial */ #line 1 "Game/Objects/Game/UAVVehicleManager.h"
 

#ifndef GAME_OBJECTS_GAME_UAVVEHICLEMANAGER_H
#define GAME_OBJECTS_GAME_UAVVEHICLEMANAGER_H

#include "../../../Math/Vec3.h"
#include "../../IEventListener.h"

namespace dice {
namespace hfe {
namespace world {

class UAVVehicle;

class UAVVehicleManager : public IEventListener
{
public:
    UAVVehicleManager();

     
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* userData);
    virtual ~UAVVehicleManager();

    void init();
    void reset();
    void removeAll();
    void removeUAVVehicle(int team);
    void update(float deltaTime);
    void createUAVVehicle(Vec3& position, int team);
    void initUAVVehicle(int team);

     
    UAVVehicle* getUAVVehicleForTeam(int team) const
    /* RECON: unverified */ {
        return static_cast<unsigned int>(team - 1) <= 1u ? m_uavVehicles[team - 1] : 0;
    }

private:
    friend class UAVVehicle;

      UAVVehicle* m_uavVehicles[2];
      bool m_uavActive[2];
};

#if defined(_M_IX86) || defined(__i386__)


#endif

extern UAVVehicleManager* uavVehicleManager;                   

}  
}  
}  

#endif  
