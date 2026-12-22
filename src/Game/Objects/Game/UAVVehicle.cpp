/* RECON: partial 33:1693 */ #line 1 "Game/Objects/Game/UAVVehicle.cpp"
 

#include "UAVVehicle.h"
#include "UAVVehicleManager.h"
#include "CommanderToolsManager.h"

#include "../../../Core/Ids.h"
#include "../TemplateLeaves.h"                     
#include "../IPlayer.h"                            
#include "../ObjectLayoutAccess.h"                 
#include "../ObjectTemplate.h"                     
#include "../../IGame.h"                           
#include "../../Main/Game.h"
#include "../../Common/GameEvent.h"                
#include "../../../Core/EventManager.h"
#include "../../../Scene/Object/ObjectManager.h"   
#include "../../../Scene/Object/PlayerManager.h"   
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../RemoteControlledObjectTemplate.h"
#include "../Projectiles/GenericProjectile.h"

#if !DEDICATED
#include "../../SingletonServer.h"
#endif

#include <string>

namespace dice {
namespace hfe {
namespace world {

 
 
UAVVehicle::UAVVehicle(const UAVVehicleTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_turnRate(0.0f)
    , m_team(0)
/* RECON: different 33:26220 33:46143 */ {
    m_template = objectTemplate;                   
}

 
UAVVehicle::~UAVVehicle() /* RECON: different 33:24025 33:29289 33:63800 */ {}

 
void UAVVehicle::destroy(bool force)
/* RECON: unverified 33:35090 */ {
    const std::list<IPlayer*>& players = playerManager->getPlayers(m_team);
    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        if ((*it)->getId() != 255)
        {
            PostRemoteEvent* event = new PostRemoteEvent(
                static_cast<EventCategory>(2), 82u, false, 0, 0u, 0.0f);
            game->sendGameEventIfPlaying((*it)->getId(), event);
        }
    }

#if !DEDICATED
     
    if (!isDedicated() && playerManager->getLocalHumanPlayer()
        && playerManager->getLocalHumanPlayer()->getTeam() == m_team)
    {
        eventManager->postEvent(ECHud, 82u, 0, 0.0f);
    }
#endif

    objectManager->removeAllMessagesTo(this);
    SimpleObject::destroy(force);
}

 
void UAVVehicle::enableCachedObject()
/* RECON: unverified 33:16762 */ {
    Bundle::enableCachedObject();
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 1.0f);
}

 
void UAVVehicle::disableCachedObject()
{
    destroyUAVVehicle();
    SimpleObject::disableCachedObject();
}

 
 
void UAVVehicle::handleMessage(TemplateMessage message, IPlayer*, bool)
{
    if (message == static_cast<TemplateMessage>(24))
        destroyUAVVehicle();
}

 
 
 
 
bool UAVVehicle::handleCollision(IObject* object, const Vec3& a, const Vec3& b, const Vec3& c,
                                 int d, int e, CollisionFaceInfo* f1, CollisionFaceInfo* f2)
/* RECON: different 33:45684 */ {
    typedef object_detail::LayoutAccess L;
    if (!object || static_cast<const ObjectTemplate*>(L::objectTemplate(object))->getClassID()
                       != CID_GenericProjectileTemplate)
        return Bundle::handleCollision(object, a, b, c, d, e, f1, f2);

    GenericProjectile* const projectile = static_cast<GenericProjectile*>(object);
    if (projectile->isCreatedByLocalPlayer())
        projectile->getPlayer()->setHitIndicator(true);
    return false;
}

 
void UAVVehicle::destroyUAVVehicle()
/* RECON: different 33:51918 */ {
    if (uavVehicleManager)
    {
        if (uavVehicleManager->getUAVVehicleForTeam(1) == this)
            uavVehicleManager->removeUAVVehicle(1);
        if (uavVehicleManager->getUAVVehicleForTeam(2) == this)
            uavVehicleManager->removeUAVVehicle(2);
    }
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);
#endif
}

 
 
void UAVVehicle::update(float)
/* RECON: different 33:16029 */ {
    Vec3 centre;
    centre.x = 0.0f;
    centre.y = 0.0f;
    centre.z = 0.0f;
    if (!commanderToolsManager
        || !commanderToolsManager->getUAVActive(m_team, &centre)
        || !commanderToolsManager->getUAVArmor(m_team))
    {
        destroyUAVVehicle();
        return;
    }

    const RemoteControlledObjectTemplate* const controlTemplate =
        static_cast<const RemoteControlledObjectTemplate*>(
            objectTemplateManager->getTemplate(std::string("UAVControlObject")));
    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(this));

    Vec3 rotationalSpeed;
    rotationalSpeed.x = 0.0f;
    rotationalSpeed.y = m_turnRate;
    rotationalSpeed.z = 0.0f;
    physicsNode->setRotationalSpeed(rotationalSpeed);

    const Mat4& transform = physicsNode->getAbsoluteTransformation();
    Vec3 positionalSpeed;
    positionalSpeed.x = transform.m[8] * controlTemplate->uavVehicleSpeed;
    positionalSpeed.y = transform.m[9] * controlTemplate->uavVehicleSpeed;
    positionalSpeed.z = transform.m[10] * controlTemplate->uavVehicleSpeed;
    physicsNode->setPositionalSpeed(positionalSpeed);
}

}  
}  
}  
/* RECON: missing 33:12247 dice::hfe::world::UAVVehicleTemplate::queryImplementation */
/* RECON: missing 33:33907 dice::hfe::world::UAVVehicleTemplate::getClassID */
/* RECON: missing 33:36183 dice::hfe::world::UAVVehicleTemplate::createObject */
/* RECON: missing 33:55681 dice::hfe::world::UAVVehicleTemplate::~UAVVehicleTemplate */
/* RECON: missing 33:63044 dice::hfe::world::UAVVehicleTemplate::~UAVVehicleTemplate */
