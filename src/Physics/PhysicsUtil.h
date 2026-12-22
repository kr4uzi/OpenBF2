/* RECON: partial */ #line 1 "Physics/PhysicsUtil.h"
 
 
 
 

#ifndef PHYSICS_PHYSICSUTIL_H      
#define PHYSICS_PHYSICSUTIL_H

#include "../Math/Vec3.h"

#include "../Core/WeakPtr.h"
#include "../Scene/Object/ObjectPredicator.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;

void wakeUpObjects(const Vec3& position, float radius, const IObject* exclude, bool onlyAbove);
void wakeUpAllObjects(const Vec3& position, float radius, const IObject* exclude);
void setSleepinessRecursive(IObject* object, int sleepiness);
void setSleepTimeoutRecursive(IObject* object, int timeout);

 
 
 
class WheelObjectPredicator : public ObjectPredicator
{
public:
    virtual bool         predicate(IObject* object);
    virtual unsigned int getFlags() const /* RECON: unverified */ { return 0; }
    virtual bool         performCulling(IObject*) /* RECON: unverified */ { return false; }
};

bool findDriveWheels(WeakPtr<IObject>* first, WeakPtr<IObject>* second, IObject* root);
int  getWheelMaterials(const WeakPtr<IObject>& wheel, int* outSurface);

}  

 
 
 
void disablePhysics(world::IObject* object, bool includePlayerControlObjects);
void reenablePhysics(world::IObject* object, bool includePlayerControlObjects);
void resetPhysics(world::IObject* object, bool includePlayerControlObjects);

 
 
void dumpObjectHierarchy(world::IObject* object);
void dumpFlags(world::IObject* object);
void printSpringStates(world::IObject* object);

 
 
 
 
bool isPhysicsDisabled(world::IObject* object);

 
 
 
void turnPhysicsOn(world::IObject* object, bool includePlayerControlObjects);
void turnPhysicsOff(world::IObject* object, bool includePlayerControlObjects);
void togglePhysicsOnOff(world::IObject* object, bool includePlayerControlObjects,
                        bool turnOn);

 
 
 
void performHandleUpdate(float deltaTime, world::IObject* object, unsigned int flags,
                         bool includeControlObjects);

 
 
 
void performYawStabilisation(world::IObject* object);

void performMobilePhysicsUpdate(float deltaTime, world::IObject* object,
                                bool includeControlObjects);

 
 
 
void performMobileCollisionUpdate(float deltaTime, world::IObject* object,
                                  bool includeControlObjects);

}  
}  

#endif  
