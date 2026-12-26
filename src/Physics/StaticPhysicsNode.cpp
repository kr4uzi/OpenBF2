/* RECON: partial 33:3647 */ #line 1 "Physics/StaticPhysicsNode.cpp"
 
 
#include <iostream>
#include "StaticPhysicsNode.h"

#include <cfloat>                                    

#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"

namespace dice {
namespace hfe {
namespace world {

typedef object_detail::LayoutAccess L;

 
StaticPhysicsNode::StaticPhysicsNode()
{
    m_refCount = 1;                                   
    m_enabled = true;                                 
    m_object = 0;                                     
    m_handleCollisionSpeed = 1.0f;                    
    m_treeCollisionRadius = 0.0f;                     
}

 
StaticPhysicsNode::~StaticPhysicsNode() {}

void StaticPhysicsNode::addRef()  { ++m_refCount; }
int  StaticPhysicsNode::getRef()  { return m_refCount; }
int  StaticPhysicsNode::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
void* StaticPhysicsNode::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<StaticPhysicsNode*>(this);
    if (iid == IID_IPhysicsNode)  return const_cast<StaticPhysicsNode*>(this);
    return 0;
}

 
void StaticPhysicsNode::setEnabled(bool v)          { m_enabled = v; }
bool StaticPhysicsNode::getEnabled() const          { return m_enabled; }
void StaticPhysicsNode::setIsDamaged(bool)          {}
bool StaticPhysicsNode::getIsDamaged() const        { return false; }
void StaticPhysicsNode::setObject(IObject* o)       { m_object = o; }
IObject* StaticPhysicsNode::getObject() const       { return m_object; }
void StaticPhysicsNode::setParent(IPhysicsNode*)    {}

 
IPhysicsNode* StaticPhysicsNode::getParent() const
{
    IObject* p = L::parent(m_object);
    return p ? static_cast<IPhysicsNode*>(L::physicsNode(p)) : 0;
}

 
 
 
float StaticPhysicsNode::getBoundingRadius() const                { return m_object->getPhysicBoundingRadius(); }
const Mat4& StaticPhysicsNode::getAbsoluteTransformation() const  { return m_object->getAbsoluteTransformation(); }
void StaticPhysicsNode::setAbsoluteTransformation(const Mat4& m)  { m_object->setAbsoluteTransformation(m); }
const Mat4& StaticPhysicsNode::getRelativeTransformation() const  { return m_object->getRelativeTransformation(); }
const Vec3& StaticPhysicsNode::getAbsolutePosition() const        { return m_object->getAbsolutePosition(); }
void StaticPhysicsNode::setAbsolutePosition(const Vec3& v)        { m_object->setAbsolutePosition(v); }
 
 
 
const Mat4& StaticPhysicsNode::getPrevTransformation() const      { return m_object->getAbsoluteTransformation(); }
void StaticPhysicsNode::setPrevTransformation(const Mat4&)        {}
void StaticPhysicsNode::setOldPosition(const Vec3&)               {}
const Vec3& StaticPhysicsNode::getRelativePosition() const        { return m_object->getRelativePosition(); }

 
const Vec3& StaticPhysicsNode::getPositionalSpeed() const         { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getRotationalSpeed() const         { return Vec3::getZero(); }
void StaticPhysicsNode::setPositionalSpeed(const Vec3&)           {}
void StaticPhysicsNode::setRotationalSpeed(const Vec3&)           {}
void StaticPhysicsNode::addPositionalSpeed(const Vec3&)           {}
void StaticPhysicsNode::addRotationalSpeed(const Vec3&)           {}
void StaticPhysicsNode::setPositionalAcceleration(const Vec3&)    {}
void StaticPhysicsNode::setRotationalAcceleration(const Vec3&)    {}
void StaticPhysicsNode::setPositionalFriction(const Vec3&)        {}
void StaticPhysicsNode::setRotationalFriction(const Vec3&)        {}
void StaticPhysicsNode::addSpeedAtAbsolutePosition(const Vec3&, const Vec3&)        {}
void StaticPhysicsNode::addSpeedAtRelativePosition(const Vec3&, const Vec3&)        {}
void StaticPhysicsNode::addAccelerationAtAbsolutePosition(const Vec3&, const Vec3&) {}
void StaticPhysicsNode::addAccelerationAtRelativePosition(const Vec3&, const Vec3&) {}
void StaticPhysicsNode::addFrictionAtAbsolutePosition(const Vec3&, const Vec3&)     {}
void StaticPhysicsNode::addPositionalAccelerationToRootParent(const Vec3&)          {}
void StaticPhysicsNode::addRotationalAccelerationAtAbsolutePosition(const Vec3&, const Vec3&) {}
const Vec3& StaticPhysicsNode::getTangentSpeed(const Vec3&)        { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getTangentAcceleration(const Vec3&) { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getPositionalAcceleration() const   { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getRotationalAcceleration() const   { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getPositionalFriction() const       { return Vec3::getZero(); }
const Vec3& StaticPhysicsNode::getRotationalFriction() const       { return Vec3::getZero(); }
void StaticPhysicsNode::updatePhysics(float)                       {}
void StaticPhysicsNode::setDrag(float)                             {}
float StaticPhysicsNode::getDrag() const                           { return 0.0f; }
void StaticPhysicsNode::setDragOffset(const Vec3&)                 {}
const Vec3& StaticPhysicsNode::getDragOffset() const               { return Vec3::getZero(); }
void StaticPhysicsNode::setDragModifier(const Vec3&)               {}
const Vec3& StaticPhysicsNode::getDragModifier() const             { return Vec3::getZero(); }
void StaticPhysicsNode::setMass(float)                             {}
float StaticPhysicsNode::getMass() const                           { return FLT_MAX; }
void StaticPhysicsNode::setCenterOfMassOffset(const Vec3&)         {}
const Vec3& StaticPhysicsNode::getCenterOfMassOffset() const       { return Vec3::getZero(); }
void StaticPhysicsNode::setCenterOfCollisionOffset(const Vec3&)    {}
const Vec3& StaticPhysicsNode::getCenterOfCollisionOffset() const  { return Vec3::getZero(); }
void StaticPhysicsNode::setInertiaModifier(const Vec3&)            {}
const Vec3& StaticPhysicsNode::getInertiaModifier() const          { return Vec3::getIdentity(); }
void StaticPhysicsNode::setGravityModifier(float)                  {}
float StaticPhysicsNode::getGravityModifier() const                { return 1.0f; }
void StaticPhysicsNode::setHasSeparatePhysicsUpdate(bool)          {}
bool StaticPhysicsNode::getHasSeparatePhysicsUpdate() const        { return false; }
void StaticPhysicsNode::setUnderWater(float)                       {}
float StaticPhysicsNode::getUnderWater() const                     { return 0.0f; }
void StaticPhysicsNode::setUnderwaterYComponent(float)             {}
bool StaticPhysicsNode::getIsTreadingWater() const                 { return false; }
void StaticPhysicsNode::reset(bool)                                {}
bool StaticPhysicsNode::getIsSleeping() const                      { return true; }
void StaticPhysicsNode::setIsSleeping()                            {}
void StaticPhysicsNode::setSleepiness(int)                         {}
int  StaticPhysicsNode::getSleepiness() const                      { return -1; }
void StaticPhysicsNode::setIsSleepier()                            {}
void StaticPhysicsNode::setIsAwake()                               {}
bool StaticPhysicsNode::getIsMobile() const                        { return false; }
bool StaticPhysicsNode::getIsPoint() const                         { return false; }
void StaticPhysicsNode::initLatencyCompensation()                  {}
bool StaticPhysicsNode::hasLatencyCompensation()                   { return false; }
void StaticPhysicsNode::updateLatencyState()                       {}

 
const Mat4& StaticPhysicsNode::getLatencyCompensatedTransformation(float, int*)
{
    return getAbsoluteTransformation();
}

const Vec3& StaticPhysicsNode::getAbsolutePositionalSpeed()        { return Vec3::getZero(); }

 
 
IPhysicsNode* StaticPhysicsNode::getRootNode()
{
    return static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(m_object)));
}

void StaticPhysicsNode::setHandleCollisionSpeed(float v)           { m_handleCollisionSpeed = v; }
float StaticPhysicsNode::getHandleCollisionSpeed() const           { return m_handleCollisionSpeed; }
const Vec3& StaticPhysicsNode::getInverseInertia()                 { return Vec3::getZero(); }
void StaticPhysicsNode::addRelativeImpulse(const Vec3&, const Vec3&) {}
void StaticPhysicsNode::setFloaterMod(float)                       {}
float StaticPhysicsNode::getFloaterMod() const                     { return 0.0f; }
const Vec3& StaticPhysicsNode::getLinearIntegrationVelocity() const  { return Vec3::getZero(); }
void StaticPhysicsNode::setLinearIntegrationVelocity(const Vec3&)  {}
const Vec3& StaticPhysicsNode::getAngularIntegrationVelocity() const { return Vec3::getZero(); }
void StaticPhysicsNode::setAngularIntegrationVelocity(const Vec3&) {}
void StaticPhysicsNode::setTreeCollisionRadius(float v)            { m_treeCollisionRadius = v; }
float StaticPhysicsNode::getTreeCollisionRadius() const            { return m_treeCollisionRadius; }
void StaticPhysicsNode::postFrameUpdate()                          {}
void StaticPhysicsNode::setLocalLinearSpeed(const Vec3&)           {}
const Vec3& StaticPhysicsNode::getLocalLinearSpeed() const         { return Vec3::getZero(); }
void StaticPhysicsNode::setLocalAngularSpeed(const Vec3&)          {}
const Vec3& StaticPhysicsNode::getLocalAngularSpeed() const        { return Vec3::getZero(); }
void StaticPhysicsNode::setOtherCollisionLod(int)                  {}
int  StaticPhysicsNode::getOtherCollisionLod() const               { return 1; }
bool StaticPhysicsNode::getShouldGravityCompensateOnContact() const { return false; }
void StaticPhysicsNode::setHasContact(bool)                        {}
bool StaticPhysicsNode::getHasContact() const                      { return false; }
void StaticPhysicsNode::setIsInAir(bool)                           {}
bool StaticPhysicsNode::getIsInAir() const                         { return false; }
void StaticPhysicsNode::setSleepTimeout(int)                       {}
void StaticPhysicsNode::setIsPlatformPhysics(bool)                 {}
bool StaticPhysicsNode::getIsPlatformPhysics() const               { return false; }

}  
}  
}  
