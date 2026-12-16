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

enum ChannelMessageType {};

enum KitType {};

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

enum AITextAlignmentX {};
enum AITextAlignmentY {};

enum AIRadioChannelType {};

template <class A, class B, class C> struct triple;

}
}
}

#endif
