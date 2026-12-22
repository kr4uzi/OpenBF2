/* RECON: partial 33:2723 */ #line 1 "Physics/PhysicsFloatingBundle.cpp"
 

#include "PhysicsFloatingBundle.h"

#include "../Core/Ids.h"
#include "BasicPhysicsSystem.h"                                   
#include "HeightmapCluster.h"                                     
#include "ICollisionMesh.h"                                       
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"                   
#include "../Game/Objects/RotationalBundleLeaves.h"               
#include "../Math/LocalBoundingBox.h"                             
#include "ResponseArithmetic.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* basicPhysicsSystem;                                 
extern IBase* heightmapCluster;                                   

 
 
PhysicsFloatingBundle::PhysicsFloatingBundle(const FloatingBundleTemplate* floatingTemplate, const IObject*)
    : PhysicsNode()
    , m_refCount(1)                                                                   
    , m_template(floatingTemplate)                                                    
    , m_floaterValue(0.0f)                                                            
    , m_float238(0.0f)
    , m_float23C(0.0f)
/* RECON: different 33:23449 33:31445 */ {
}

PhysicsFloatingBundle::~PhysicsFloatingBundle() /* RECON: unverified */ {}                                    

 
void PhysicsFloatingBundle::addRef()  { ++m_refCount; }
int  PhysicsFloatingBundle::getRef()  { return m_refCount; }
int  PhysicsFloatingBundle::release()
/* RECON: different 33:33144 */ {
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                                                  
    return left;
}

void* PhysicsFloatingBundle::queryInterface(unsigned int iid) const
/* RECON: different 33:57246 */ {
    if (iid == IID_IBase || iid == IID_IPhysicsNode)
        return const_cast<PhysicsFloatingBundle*>(this);
    return 0;
}


 
 
 
 
void PhysicsFloatingBundle::updatePhysics(float)                                      
/* RECON: different 33:38021 */ {
    if (m_floaterValue != 0.0f)                                                       
        getParent()->setIsAwake();                                                    

    if (m_float23C != 0.0f)                                                           
    {
        m_float238 = m_float23C + m_float238;
        getParent()->setIsAwake();
    }

    if (!getRootNode())                                                               
        return;
    setSleepiness(getRootNode()->getSleepiness());                                     
    if (getIsSleeping())                                                              
        return;

#if DEDICATED && !defined(_MSC_VER)
    const Vec3 here=getAbsolutePosition();  
#else
    const Vec3& here = getAbsolutePosition();                                         
#endif
    const float water = static_cast<IHeightmapCluster*>(heightmapCluster)
                            ->getWaterLevelInWorldCoords(here.x, here.z);             
    const float hull = m_template->m_hullHeight;                                      
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace response_arithmetic;
    const float fractionLive=(((((((((here.y))-((hull))))-((water))))+((m_float238))))/((hull)));
    const float fraction=((float)(fractionLive));
    float blend=-(((((hull))*(fractionLive)))-((m_floaterValue)));
    if (!(((1))>(blend))) blend=(1);
    if (!((blend)>((0)))) blend=(0);
    if (!(fraction<0)) return;
    const float depth=fraction < -1 ? -1.0f : fraction;
    const float maximum=((float)(((blend)*((m_template->m_floatMaxLift)))));
    const float lift=((float)((((((((1))-(blend)))*((m_template->m_floatMinLift))))+((maximum)))));
    const float weightedLift=((float)(((-(depth))*((lift)))));
    const float buoyancy=((float)((((((static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()))*((weightedLift))))/((-9.8199997f)))));
#else
    const float fraction = (here.y - hull - water + m_float238) / hull;

    float blend = -(hull * fraction - m_floaterValue);
    if (blend >= 1.0f) blend = 1.0f;
    if (!(blend >= 0.0f)) blend = 0.0f;

    if (fraction >= 0.0f)                                                             
        return;

    float depth = fraction;
    if (depth < -1.0f) depth = -1.0f;

    const float lift = (1.0f - blend) * m_template->m_floatMinLift                    
                     + blend * m_template->m_floatMaxLift;                            
    const float buoyancy = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()    
                         * (-depth * lift) / -9.8199997f;
#endif

    IObject* rootObject = getRootParent(m_object);
    if (!rootObject)
        return;

    const Vec3 at = getAbsolutePosition();                                            

    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(rootObject));                      
    if (!mesh || !mesh->hasLod(1))                                                    
        return;

    LocalBoundingBox* box = const_cast<LocalBoundingBox*>(
        static_cast<const LocalBoundingBox*>(mesh->getBoundingBox(1)));               
    if (box->m_derivedDataDirty)
        box->calcRadius();
    const float footprint = box->m_size.z * box->m_size.x;

    IPhysicsNode* rootNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(rootObject));                        

#if DEDICATED && !defined(_MSC_VER)
     
    const Vec3& applicationPoint=getAbsolutePosition();
    const float verticalSpeed=rootNode->getTangentSpeed(applicationPoint).y;
    const float area=((float)(((((getDragModLive(depth))*((10))))*((footprint)))));
    const float numerator=((float)((((rootNode->getDrag()))*((area)))));
    float drag=(((numerator))/((rootNode->getMass())));
    if ((((-2))>(drag))) drag=(-2);
    else if (((drag)>((2)))) drag=(2);
    const Vec3 force(0,((float)(((((drag)*((verticalSpeed))))+((buoyancy))))),0);
    rootNode->addAccelerationAtAbsolutePosition(applicationPoint,force);
#else
    const float verticalSpeed = rootNode->getTangentSpeed(at).y;                      
    const float area = getDragMod(depth) * 10.0f * footprint;                         
    float drag = rootNode->getDrag() * area / rootNode->getMass();                    

    static const float maxDragModInWater = 2.0f;                                      
    if (-maxDragModInWater > drag)     drag = -maxDragModInWater;
    else if (drag > maxDragModInWater) drag = maxDragModInWater;

    Vec3 force;
    force.x = 0.0f;
    force.y = drag * verticalSpeed + buoyancy;
    force.z = 0.0f;
    rootNode->addAccelerationAtAbsolutePosition(at, force);                           
#endif
}

}  
}  
}  
/* RECON: missing 33:12292 dice::hfe::world::PhysicsNode::setPositionalFriction */
/* RECON: missing 33:12985 dice::hfe::world::StaticPhysicsNode::setTreeCollisionRadius */
/* RECON: missing 33:14680 dice::hfe::world::StaticPhysicsNode::getIsDamaged */
/* RECON: missing 33:14836 dice::hfe::world::PhysicsNode::getPositionalFriction */
/* RECON: missing 33:15631 dice::hfe::world::PointPhysicsNode::setPositionalAcceleration */
/* RECON: missing 33:16245 dice::hfe::world::StaticPhysicsNode::getHandleCollisionSpeed */
/* RECON: missing 33:16324 dice::hfe::world::PhysicsNode::getLocalAngularSpeed */
/* RECON: missing 33:17634 dice::hfe::world::PhysicsNode::setDragModifier */
/* RECON: missing 33:17891 dice::hfe::world::StaticPhysicsNode::setHandleCollisionSpeed */
/* RECON: missing 33:18353 dice::hfe::world::PhysicsNode::getIsPlatformPhysics */
/* RECON: missing 33:19078 dice::hfe::world::PointPhysicsNode::getIsMobile */
/* RECON: missing 33:19563 dice::hfe::world::PhysicsNode::getHasContact */
/* RECON: missing 33:19823 dice::hfe::world::PhysicsNode::setCenterOfCollisionOffset */
/* RECON: missing 33:20360 dice::hfe::world::PhysicsNode::getIsPoint */
/* RECON: missing 33:21398 dice::hfe::world::StaticPhysicsNode::getTreeCollisionRadius */
/* RECON: missing 33:21684 dice::hfe::world::PointPhysicsNode::getLinearIntegrationVelocity */
/* RECON: missing 33:22857 dice::hfe::world::PhysicsNode::getRootNode */
/* RECON: missing 33:24040 dice::hfe::world::PhysicsNode::setLocalAngularSpeed */
/* RECON: missing 33:24162 dice::hfe::world::PhysicsNode::setRotationalSpeed */
/* RECON: missing 33:25728 dice::hfe::world::PointPhysicsNode::setUnderWater */
/* RECON: missing 33:27781 dice::hfe::world::PointPhysicsNode::getPositionalAcceleration */
/* RECON: missing 33:29651 dice::hfe::world::PointPhysicsNode::setDrag */
/* RECON: missing 33:29835 dice::hfe::world::PhysicsNode::getDragOffset */
/* RECON: missing 33:30373 dice::hfe::world::PointPhysicsNode::getMass */
/* RECON: missing 33:31179 dice::hfe::world::PhysicsNode::setRotationalAcceleration */
/* RECON: missing 33:31496 dice::hfe::world::StaticPhysicsNode::getRelativeTransformation */
/* RECON: missing 33:31505 dice::hfe::world::PointPhysicsNode::setHasSeparatePhysicsUpdate */
/* RECON: missing 33:31559 dice::hfe::world::PhysicsNode::setPrevTransformation */
/* RECON: missing 33:32744 dice::hfe::world::PhysicsNode::setDragOffset */
/* RECON: missing 33:32865 dice::hfe::world::StaticPhysicsNode::getAbsolutePosition */
/* RECON: missing 33:33186 dice::hfe::world::StaticPhysicsNode::getRelativePosition */
/* RECON: missing 33:33542 dice::hfe::world::PhysicsNode::getCenterOfCollisionOffset */
/* RECON: missing 33:34554 dice::hfe::world::PhysicsNode::getDragModifier */
/* RECON: missing 33:34710 dice::hfe::world::StaticPhysicsNode::getObject */
/* RECON: missing 33:34714 dice::hfe::world::PointPhysicsNode::getHasSeparatePhysicsUpdate */
/* RECON: missing 33:35755 dice::hfe::world::PointPhysicsNode::setLocalLinearSpeed */
/* RECON: missing 33:36509 dice::hfe::world::PointPhysicsNode::getOtherCollisionLod */
/* RECON: missing 33:37037 dice::hfe::world::PhysicsNode::setHasContact */
/* RECON: missing 33:38707 dice::hfe::world::PhysicsNode::getCenterOfMassOffset */
/* RECON: missing 33:39139 dice::hfe::world::PointPhysicsNode::getDrag */
/* RECON: missing 33:41086 dice::hfe::world::PhysicsNode::setRotationalFriction */
/* RECON: missing 33:42269 dice::hfe::world::PhysicsNode::getParent */
/* RECON: missing 33:42779 dice::hfe::world::PointPhysicsNode::setLinearIntegrationVelocity */
/* RECON: missing 33:42930 dice::hfe::world::StaticPhysicsNode::setUnderwaterYComponent */
/* RECON: missing 33:43445 dice::hfe::world::PointPhysicsNode::setFloaterMod */
/* RECON: missing 33:45055 dice::hfe::world::StaticPhysicsNode::getEnabled */
/* RECON: missing 33:45086 dice::hfe::world::StaticPhysicsNode::getBoundingRadius */
/* RECON: missing 33:45849 dice::hfe::world::PointPhysicsNode::setSleepTimeout */
/* RECON: missing 33:46098 dice::hfe::world::PhysicsNode::hasLatencyCompensation */
/* RECON: missing 33:47100 dice::hfe::world::PhysicsNode::setIsInAir */
/* RECON: missing 33:48187 dice::hfe::world::PointPhysicsNode::setOtherCollisionLod */
/* RECON: missing 33:50582 dice::hfe::world::StaticPhysicsNode::getAbsoluteTransformation */
/* RECON: missing 33:50663 dice::hfe::world::PhysicsNode::getAngularIntegrationVelocity */
/* RECON: missing 33:52389 dice::hfe::world::StaticPhysicsNode::setEnabled */
/* RECON: missing 33:53406 dice::hfe::world::PhysicsNode::getInertiaModifier */
/* RECON: missing 33:56286 dice::hfe::world::PhysicsNode::addRotationalSpeed */
/* RECON: missing 33:56696 dice::hfe::world::PointPhysicsNode::getFloaterMod */
/* RECON: missing 33:56750 dice::hfe::world::StaticPhysicsNode::setParent */
/* RECON: missing 33:57394 dice::hfe::world::PointPhysicsNode::setMass */
/* RECON: missing 33:57729 dice::hfe::world::PointPhysicsNode::getGravityModifier */
/* RECON: missing 33:59919 dice::hfe::world::PhysicsNode::setInertiaModifier */
/* RECON: missing 33:60397 dice::hfe::world::StaticPhysicsNode::getIsTreadingWater */
/* RECON: missing 33:61206 dice::hfe::world::StaticPhysicsNode::setObject */
/* RECON: missing 33:61460 dice::hfe::world::PhysicsNode::getIsInAir */
/* RECON: missing 33:63787 dice::hfe::world::StaticPhysicsNode::setIsDamaged */
/* RECON: missing 33:64579 dice::hfe::world::PhysicsNode::getRotationalFriction */
/* RECON: missing 33:64794 dice::hfe::world::PhysicsNode::getRotationalAcceleration */
/* RECON: missing 33:65038 dice::hfe::world::PhysicsNode::setAngularIntegrationVelocity */
/* RECON: missing 33:65694 dice::hfe::world::PhysicsNode::setCenterOfMassOffset */
/* RECON: missing 33:66757 dice::hfe::world::PointPhysicsNode::getUnderWater */
/* RECON: missing 33:66802 dice::hfe::world::PhysicsNode::setGravityModifier */
/* RECON: missing 33:67666 dice::hfe::world::PhysicsNode::setIsPlatformPhysics */
/* RECON: missing 33:67751 dice::hfe::world::PointPhysicsNode::getLocalLinearSpeed */
