#line 1 "Physics/CollisionStats.h"
 
 
 
 

#ifndef PHYSICS_COLLISIONSTATS_H      
#define PHYSICS_COLLISIONSTATS_H

namespace dice {
namespace hfe {
namespace world {

struct CollisionStatsData                        
{
    int unknown00;                               
    int unknown04;                               
    int unknown08;                               
    int heightAndNormalQueries;                  
                                                 
    int unknown10;                               
    int unknown14;                               
    int unknown18;                               
    int unknown1C;                               
    int unknown20;                               
    int unknown24;                               
    int faceAndEdgeChecks;                       
                                                 
    int sphereChecks;                            
                                                 
                                                 
    int unknown30;                               
    int unknown34;                               
    int shiftedFaceChecks;                       

};

extern CollisionStatsData  collisionStatsData_internal;     
extern CollisionStatsData* collisionStatsData;              

}  
}  
}  

#endif  
