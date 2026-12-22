#line 1 "Game/Objects/Game/DropVehicle.h"
 

#ifndef GAME_OBJECTS_GAME_DROPVEHICLE_H
#define GAME_OBJECTS_GAME_DROPVEHICLE_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
namespace world {

class DropVehicleTemplate;

 
 
 
 
class DropVehicle : public SimpleObject
{
public:
    explicit DropVehicle(const DropVehicleTemplate* objectTemplate);
    virtual ~DropVehicle();

    virtual void destroy(bool force);
    virtual void handleUpdate(float deltaTime, unsigned int updateFlags);

    void setVehicle(IObject* vehicle);

private:
    friend class CommanderToolState;

      const DropVehicleTemplate* m_dropVehicleTemplate;
      IObject* m_vehicle;
      IObject* m_parachute;
      int m_onGroundCount;
      bool m_vehicleExpired;    
      char m_padVehicleExpired[3];
      int m_unusedVehicleCount;
      int m_team;
      bool m_unusedVehicleExpired;
      bool m_landed;
      char m_padLanded[2];
      Vec3 m_previousPosition;
      float m_stationaryTime;
};

}  
}  
}  

#endif  
