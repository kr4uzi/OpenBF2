#line 1 "Physics/PhysicsFloatingBundle.cpp"
 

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
{
}

PhysicsFloatingBundle::~PhysicsFloatingBundle() {}                                    

 
void PhysicsFloatingBundle::addRef()  { ++m_refCount; }
int  PhysicsFloatingBundle::getRef()  { return m_refCount; }
int  PhysicsFloatingBundle::release()
{
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                                                  
    return left;
}

void* PhysicsFloatingBundle::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase || iid == IID_IPhysicsNode)
        return const_cast<PhysicsFloatingBundle*>(this);
    return 0;
}


 
 
 
 
void PhysicsFloatingBundle::updatePhysics(float)                                      
{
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
