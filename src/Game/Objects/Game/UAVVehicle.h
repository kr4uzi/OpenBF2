#line 1 "Game/Objects/Game/UAVVehicle.h"
 
 

#ifndef GAME_OBJECTS_GAME_UAVVEHICLE_H      
#define GAME_OBJECTS_GAME_UAVVEHICLE_H

#include "../Base/Bundle.h"

namespace dice {
namespace hfe {
namespace world {

class UAVVehicleTemplate;
class UAVVehicleManager;

 
class UAVVehicle : public Bundle
{
public:
    explicit UAVVehicle(const UAVVehicleTemplate* objectTemplate);    
    virtual ~UAVVehicle();                            

    virtual void disableCachedObject();               
    virtual void enableCachedObject();                
    virtual void destroy(bool force);                 
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
                                                      

     
    void destroyUAVVehicle();

     
     
    void update(float dt);                            

private:
    friend class UAVVehicleManager;
      const UAVVehicleTemplate* m_template;
      float m_turnRate;                     
                                                      
      int   m_team;                         
};

}  
}  
}  

#endif  
