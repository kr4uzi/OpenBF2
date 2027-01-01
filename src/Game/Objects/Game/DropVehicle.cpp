/* RECON: partial 33:1260 */ #line 1 "Game/Objects/Game/DropVehicle.cpp"
 
#include <iostream>
#include "DropVehicle.h"
#include "ObjectMotionArithmetic.h"

#include "CommanderToolsManager.h"
#include "PlayerControlObject.h"
#include "../TemplateLeaves.h"
#include "../GameLogicComp/IArmorGLComp.h"
#include "../ObjectLayoutAccess.h"
#include "../../Common/GameEvent.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"

#if !DEDICATED
#include "../../SingletonServer.h"
#endif

#include <string>

namespace dice {
namespace hfe {
namespace world {

static inline void copyVec3(Vec3& target, const Vec3& source) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float x = source.x;
    const float y = source.y;
    const float z = source.z;
    target.x = x;
    target.y = y;
    target.z = z;
}

static inline void subtractVec3(Vec3& result, const Vec3& lhs, const Vec3& rhs) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float* const right = &rhs.x;
    const Vec3 b(right[0], right[1], right[2]);
    const float* const left = &lhs.x;
    const Vec3 a(left[0], left[1], left[2]);
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    result.z = a.z - b.z;
}

DropVehicle::DropVehicle(const DropVehicleTemplate* objectTemplate)
    : SimpleObject(objectTemplate),
      m_parachute(0),
      m_onGroundCount(0),
      m_vehicleExpired(false),
      m_unusedVehicleCount(0),
      m_team(1),
      m_unusedVehicleExpired(false),
      m_landed(false),
      m_previousPosition(0.0f, 0.0f, 0.0f)
/* RECON: different 33:14362 33:56925 */ {
    Object::updateFlags(0x800u, 0u);
    m_dropVehicleTemplate = objectTemplate;
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);
#endif
}

 
DropVehicle::~DropVehicle()
{
}

 
 
void DropVehicle::destroy(bool force)
{
    CommanderToolsManager* const manager = CommanderToolsManager::m_instance;
    if (manager)
        manager->addDropVehicleToTeam(m_team);
#if !DEDICATED
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);
#endif
    SimpleObject::destroy(force);
}

 
 
void DropVehicle::handleUpdate(float deltaTime, unsigned int)
{
    IObject* const originalVehicle = m_vehicle;
    if (!originalVehicle || !originalVehicle->getArmorComponent())
    {
        objectManager->destroyObject(this);
        m_vehicle = 0;
        return;
    }

    IArmorGLComp* const initialArmor =
        static_cast<IArmorGLComp*>(originalVehicle->getArmorComponent());
#if !DEDICATED
     
    if (initialArmor->isDestroyed()
        || static_cast<PlayerControlObject*>(originalVehicle)->vehicleIsUsed())
    {
        if (SingletonServer::m_iNametagManager)
            SingletonServer::m_iNametagManager->removeItem(2, this);
    }
#else
    if (!initialArmor->isDestroyed())
        static_cast<PlayerControlObject*>(originalVehicle)->vehicleIsUsed();
#endif

    setAbsolutePosition(m_vehicle->getAbsolutePosition());
    if (!gameLogic->isServer())
        return;

    if (!m_landed)
    {

        IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(m_vehicle));
        if (!physicsNode->getIsInAir())
            ++m_onGroundCount;
        else
            m_onGroundCount = 0;

        static int onGroundMaxCount = 1;
        m_landed = m_onGroundCount > onGroundMaxCount;

        IArmorGLComp* const currentArmor =
            static_cast<IArmorGLComp*>(m_vehicle->getArmorComponent());
        if (currentArmor)
            m_landed |= currentArmor->isDestroyed();

        const Vec3& currentPosition = getAbsolutePosition();
        Vec3 movement(0.0f, 0.0f, 0.0f);
        subtractVec3(movement, currentPosition, m_previousPosition);

        const float movementSquared =
            movement.x * movement.x + movement.y * movement.y + movement.z * movement.z;
        if (movementSquared < 0.01f)
            m_stationaryTime += deltaTime;
        else
            m_stationaryTime = 0.0f;

        if (m_stationaryTime > 0.5f)
            m_landed = true;

        copyVec3(m_previousPosition, getAbsolutePosition());

        if (m_landed)
        {

            objectManager->destroyObject(m_parachute);
            m_parachute = 0;

            int networkableId = -1;
            io::INetworkable* const networkable = m_vehicle->getNetworkable();
            if (networkable)
            {
                networkableId = networkable->m_networkableId;
                PostRemoteEvent* const event =
                    new PostRemoteEvent(ECGameLogic, 23u, false,
                                        &networkableId, 4u, 0.0f);
                game->sendGameEventToAll(event);
            }
        }
    }
    else if (m_vehicle->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
    {
        if (!static_cast<PlayerControlObject*>(originalVehicle)->vehicleIsUsed())
            ++m_unusedVehicleCount;
        else
            m_unusedVehicleCount = 0;

        m_unusedVehicleExpired =
            m_unusedVehicleCount > 30 * m_dropVehicleTemplate->m_destroyVehicleTime;
        if (m_unusedVehicleExpired)
            objectManager->destroyObject(m_vehicle);
    }
}

 
 
void DropVehicle::setVehicle(IObject* vehicle)
{
    m_vehicle = vehicle;
    IObjectTemplate* const parachuteTemplate =
        objectTemplateManager->getTemplate(std::string("supply_parachute"));
    m_parachute = parachuteTemplate->createObject();

    if (m_vehicle && m_parachute)
    {
        m_parachute->init();
        m_vehicle->addChild(m_parachute);
        Vec3 relativePosition( 0.0f, 2.5f, 0.0f );
        m_parachute->setRelativePosition(relativePosition);
    }
}

}  
}  
}  
