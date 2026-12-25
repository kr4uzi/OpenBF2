#line 1 "Physics/PhysicsType.h"
 

#ifndef PHYSICS_PHYSICSTYPE_H
#define PHYSICS_PHYSICSTYPE_H

#include <iosfwd>

namespace dice {
namespace hfe {
namespace world {

 
 

#ifndef ENUMDEF_PhysicsType
#define ENUMDEF_PhysicsType
enum PhysicsType
{
    PhysicsType_None = 0,
    PhysicsType_Point = 1,
    PhysicsType_RotationalPoint = 2,
    PhysicsType_Mesh = 3,
    PhysicsType_Platform = 4
};
#endif


std::ostream& operator<<(std::ostream& stream, PhysicsType type);
std::istream& operator>>(std::istream& stream, PhysicsType& type);

}  
}  
}  

#endif  
