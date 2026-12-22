#line 1 "AI/AIInterface/BFKnowledge/AIAdapterTypes.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIADAPTERTYPES_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIADAPTERTYPES_H

 
 
#include "../../../Math/Vec3.h"           
#include "../../../Math/Mat4.h"
#include "../../../Math/Frustum.h"

namespace dice {
namespace hfe {

namespace world {
class IObject;
class IPlayer;
class IProjectileObject;
}  

 
 
 
 

#include "enumfwd/ChannelMessageType.h"


 

#ifndef ENUMFWD_KitType
#define ENUMFWD_KitType
enum KitType {};
#endif


namespace ai {

 
class IAIPlayer;               
class IAIObject;               

 
 
class AIObjectPredicate
{
public:
    virtual bool predicate(IAIObject* object) = 0;    
};

 
 
 
class DestroyableObject
{
public:
      bool initiallyWalkable;
      Vec3 min;
      Vec3 max;
      Mat4 transform;
};
class TargetData;              
class IWeapon;                 
class IKitTemplate;            
class IBFGraph;                

 

#ifndef ENUMFWD_AITextAlignmentX
#define ENUMFWD_AITextAlignmentX
enum AITextAlignmentX {};
#endif


#ifndef ENUMFWD_AITextAlignmentY
#define ENUMFWD_AITextAlignmentY
enum AITextAlignmentY {};
#endif


 

#ifndef ENUMFWD_AIRadioChannelType
#define ENUMFWD_AIRadioChannelType
enum AIRadioChannelType {};
#endif


 
 
template <class A, class B, class C> struct triple;

}  
}  
}  

#endif  
