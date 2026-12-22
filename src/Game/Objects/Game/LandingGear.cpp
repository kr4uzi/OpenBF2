/* RECON: partial 33:2710 */ #line 1 "Game/Objects/Game/LandingGear.cpp"
 
 
 

#include "LandingGear.h"

#include "../../../Core/Ids.h"
#include "../../../Core/System.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../LandingGearTemplate.h"
#include "../ObjectLayoutAccess.h"
#include "../../../Physics/MomentArithmetic.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                                     

 
 
 
unsigned int g_fullUpdateTickLimit = 5u;

namespace {

 
 
float vectorComponent(const Vec3& value, int axis)
/* RECON: unverified */ {
    if (axis == 0)
        return value.x;
    if (axis == 1)
        return value.y;
    return value.z;
}

float& vectorComponent(Vec3& value, int axis)
/* RECON: unverified */ {
    if (axis == 0)
        return value.x;
    if (axis == 1)
        return value.y;
    return value.z;
}

}  


LandingGear::LandingGear(const LandingGearTemplate* objectTemplate)
    : RotationalBundle(objectTemplate)
    , m_gearUpDelayRemaining(0.0f)
    , m_gearDownDelayRemaining(0.0f)
    , m_gearUp(false)
    , m_savedRotation(m_currentRotation)
    , m_lastFullUpdateTick(0u)
/* RECON: different 33:52949 33:67906 */ {
    m_rotatesContinuously = true;
    updateFlags(0u, 0x800u);
}

LandingGear::~LandingGear() /* RECON: different 33:51673 33:62230 */ {}

 
 
 
void LandingGear::handleUpdate(float deltaTime, unsigned int flags)
/* RECON: different 33:36621 */ {
    const unsigned int fullUpdateCutoff =
        static_cast<unsigned int>(WorldPref::getTickCount()) - g_fullUpdateTickLimit;
    const bool fullUpdate = m_lastFullUpdateTick < fullUpdateCutoff;
    m_lastFullUpdateTick = static_cast<unsigned int>(WorldPref::getTickCount());

#if DEDICATED && !defined(_MSC_VER)
    const LandingGearTemplate* objectTemplate=static_cast<const LandingGearTemplate*>(
        object_detail::LayoutAccess::objectTemplate(this));
#else
    const LandingGearTemplate* objectTemplate =
        static_cast<const LandingGearTemplate*>(getTemplate());
#endif
    const Vec3 position = getAbsolutePosition();

    IHeightmapCluster* const cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
#if DEDICATED && !defined(_MSC_VER)
    float clearance=((float)((((position.y))-(cluster->getHeightInWorldCoords(position.x,position.z)))));
#else
    float clearance = position.y - cluster->getHeightInWorldCoords(position.x, position.z);
#endif
#if DEDICATED && !defined(_MSC_VER)
    using namespace moment_arithmetic;
     
    const float waterClearance = (((position.y))-((cluster->getWaterLevelInWorldCoords(position.x, position.z))));
    if ((((clearance))>(waterClearance))) clearance=((float)(waterClearance));
    float speedSquared=(0);
#else
    const float waterClearance =
        position.y - cluster->getWaterLevelInWorldCoords(position.x, position.z);
    if (clearance > waterClearance)
        clearance = waterClearance;

    float speedSquared = 0.0f;
#endif
    IObject* const root = getRootParent(this);                           
    IPhysicsNode* const rootPhysics = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));

    if (rootPhysics)
    {
        if (rootPhysics->getIsSleeping())
        {
            IPlayerControlObject* playerControlObject = 0;
            for (IObject* object = root; object; object = object->getParent())
            {
                playerControlObject = static_cast<IPlayerControlObject*>(
                    object->queryInterface(IID_IPlayerControlObject));
                if (playerControlObject)
                    break;
            }
            if (playerControlObject && !playerControlObject->isOccupied())
                updateFlags(0u, 0x800u);
        }

        IPhysicsNode* const ownPhysics = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(this));
        if (ownPhysics)
        {
            ownPhysics->setSleepiness(rootPhysics->getSleepiness());
            if (ownPhysics->getIsSleeping())
                return;
        }

        const Vec3& speed = rootPhysics->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
         
        speedSquared=squaredXYZ(load(speed));
#else
        speedSquared = speed.x * speed.x + speed.y * speed.y + speed.z * speed.z;
#endif
    }

    if (clearance < objectTemplate->m_gearDownHeight
#if DEDICATED && !defined(_MSC_VER)
        && (((((objectTemplate->m_gearDownSpeed))*((objectTemplate->m_gearDownSpeed))))>(speedSquared))
#else
        && speedSquared < objectTemplate->m_gearDownSpeed * objectTemplate->m_gearDownSpeed
#endif
        && !LandingGearTemplate::m_forceGearUp)
    {
        if (m_gearUp)
        {
            m_gearUp = false;
            m_gearDownDelayRemaining = objectTemplate->m_gearDownDelay;
        }
    }

    if ((clearance > objectTemplate->m_gearUpHeight
#if DEDICATED && !defined(_MSC_VER)
         && ((speedSquared)>((((objectTemplate->m_gearUpSpeed))*((objectTemplate->m_gearUpSpeed))))))
#else
         && speedSquared > objectTemplate->m_gearUpSpeed * objectTemplate->m_gearUpSpeed)
#endif
        || LandingGearTemplate::m_forceGearUp)
    {
        if (!m_gearUp)
        {
            m_gearUp = true;
            m_gearUpDelayRemaining = objectTemplate->m_gearUpDelay;
        }
    }

    if (m_gearUp)
    {
         
         
        if (!(m_gearUpDelayRemaining <= 0.0f))
        {
            m_gearUpDelayRemaining -= deltaTime;
        }
        else
        {
            const float input = objectTemplate->m_invertGear ? -1.0f : 1.0f;
            m_rotationInput.x = input;
            m_rotationInput.y = input;
            m_rotationInput.z = input;
        }
    }
    else
    {
        if (!(m_gearDownDelayRemaining <= 0.0f))
        {
            m_gearDownDelayRemaining -= deltaTime;
        }
        else
        {
            const float input = objectTemplate->m_invertGear ? 1.0f : -1.0f;
            m_rotationInput.x = input;
            m_rotationInput.y = input;
            m_rotationInput.z = input;
        }
    }

    if (fullUpdate)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
#if DEDICATED && !defined(_MSC_VER)
             
            const float rateProduct=(((vectorComponent(objectTemplate->m_acceleration,axis)))*((vectorComponent(objectTemplate->m_maxSpeed,axis))));
            if (rateProduct!=(0))
#else
            const float rateProduct = vectorComponent(objectTemplate->m_acceleration, axis)
                                    * vectorComponent(objectTemplate->m_maxSpeed, axis);
            if (rateProduct != 0.0f)
#endif
            {
                bool useMaximum = m_gearUp;
                if (objectTemplate->m_invertGear)
                    useMaximum = !useMaximum;
#if DEDICATED && !defined(_MSC_VER)
                if (((rateProduct)<((0))))
#else
                if (rateProduct < 0.0f)
#endif
                    useMaximum = !useMaximum;

                vectorComponent(m_currentRotation, axis) = useMaximum
                    ? vectorComponent(objectTemplate->m_maxRotation, axis)
                    : vectorComponent(objectTemplate->m_minRotation, axis);
            }
        }
    }

    RotationalBundle::handleUpdate(deltaTime, flags);
}


void LandingGear::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
{
    if (static_cast<int>(message) == 4)
        updateFlags(0x800u, 0u);
    RotationalBundle::handleMessage(message, player, flag);
}

}  
}  
}  
