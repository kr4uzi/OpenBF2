/* RECON: partial 33:608 */ #line 1 "Game/Common/ServerConnection.cpp"
 
#include <iostream>
#include <string>
#include "ServerConnection.h"

#include "../../IO/Network/NetworkManager.h"      
#include "../../IO/Network/INetworkable.h"        
#include "../GameLogic/SquadManager/ISquadManager.h"    
#include "../IGameLogic.h"                        
#include "../Objects/ICameraObject.h"
#include "../Objects/IObject.h"
#include "../../Core/Ids.h"                     
#include "../Objects/IPlayer.h"
#include "GhostManager.h"                      
#include "GameEventManager.h"                  
#include "../GameEvents/CreatePlayerEvent.h"   
#include "../GameEvents/UnlockEvent.h"         
#include "../../Scene/Object/PlayerManager.h"  
#include "GameEvent.h"                         
#include "../GameEvents/BeginRoundEvent.h"     
#include "../GameEvents/VoipOnOffEvent.h"      
#include "../GameEvents/CommanderEvent.h"      
#include "../GameServer/ServerSettings.h"      
#include "../GameLogic/SpawnSystem/SpawnManager.h"  
#include "CreateObjectEvent.h"                 
#include "../GameEvents/StickyProjectileEvent.h"  
#include "../GameEvents/EnterVehicleEvent.h"    
#include "../GameEvents/HandlePickupEvent.h"    
#include "../Objects/ISoldier.h"                
#include "../Objects/Game/StickyProjectileManager.h"  
#include "../Objects/Game/CommanderToolsManager.h"  
#include "../Objects/Game/KitTemplate.h"        
#include "../Objects/Game/Zipline.h"            
#include "../Objects/Game/GrapplingHookRope.h"  
#include "../Objects/Game/GrapplingHookRopeContainer.h"  
#include "../GameEvents/GrapplingHookCreateEvent.h"           
#include "../GameEvents/GrapplingHookContainerCreateEvent.h"  
#include "../Objects/Projectiles/GenericProjectile.h"  
#include "../Objects/IObjectTemplate.h"        
#include "../../IO/Network/NetworkableInfo.h"  
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"  
#include "../Objects/ObjectLayoutAccess.h"     
#include "../Objects/RemoteControlledObjectTemplate.h"    
#include "../../Physics/IPhysicsNode.h"        
#include "../../IO/Network/INetworkableObject.h"    
#include "../../Core/Debug.h"                  
#include <cstdlib>                             
#include <cmath>                               
#include "../../Platform/X87Compat.h"

namespace dice {
namespace hfe {

namespace world {
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}

const std::string defaultSquadNames[] =
{
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

extern IBase* squadManager;
extern IBase* spawnManager;                       

namespace {

 
bool commanderToolsSatelliteScanActive(int team)
/* RECON: unverified */ {
    return world::CommanderToolsManager::m_instance->getSatelliteScanActive(team);
}

bool commanderToolsUAVActive(int team, Vec3* centreOut)
/* RECON: unverified */ {
    return world::CommanderToolsManager::m_instance->getUAVActive(team, centreOut);
}

 
int remoteControlledObjectTeam(world::IObject* object)
/* RECON: unverified */ {
    world::IObject* const root = world::getRootParent(object);
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        root->queryInterface(world::IID_IPlayerControlObject));
    if (pco)
        return pco->getTeam();                            
    return 0;
}

 
 
void cameraTransform(world::ICameraObject* camera, Mat4& out)
/* RECON: unverified */ {
    out = camera->getTransformation(0.0f);                
}

 
 
 
unsigned short networkableNetId(io::INetworkable* networkable)
/* RECON: unverified */ {
    return networkable->m_networkableId;
}

}  

 
 
void enableObject(world::IObject* object, bool  )
/* RECON: different 33:27974 */ {
    if (object->getFlags() & 0x20u)
        std::abort();
    void* const pco = object->queryInterface(world::IID_IPlayerControlObject);
    if (pco == 0 && object->getParent() == 0)
    {
        char scratch[0x150];
        void* sink = scratch;
        (void)sink;
    }
    if (!object->getParent() || pco)
    {
        object->updateFlags(0, 1);
        if (pco && !object->getParent())
            static_cast<world::IPlayerControlObject*>(pco)->onFirstGhost();    
    }
}

 
 
void disableObject(world::IObject* object, bool  )
{
    if (!object->getParent() || object->queryInterface(world::IID_IPlayerControlObject))
        object->updateFlags(1, 0);
}

static int stub_7(int*) /* RECON: stub */ { int a[40]; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
ServerConnection::ServerConnection(ConnectionDemoMode demoMode)
    : ClientConnection(demoMode)
{
    m_executeServer = true;
    m_loadUnload = 0;
    m_dword17C = 0;
    m_gameId = -1;
}

 
 
 
ServerConnection::~ServerConnection()
{
}

bool ServerConnection::getIsRecordingConnection() const
{
    return getDemoMode() == 1;
}

 
 
 
namespace {
void setGhostingRecursive(world::IObject* object, bool includePlayerControlObjects, bool active)
/* RECON: unverified */ {
    if (io::INetworkable* const networkable = object->getNetworkable())    
        networkable->setGhostActive(active);                               
    for (world::IObject* child = object->getChild(); child; child = child->getSibling())
    {
        if (!includePlayerControlObjects
            && child->queryInterface(world::IID_IPlayerControlObject))
            continue;
        setGhostingRecursive(child, includePlayerControlObjects, active);
    }
}
}

void enableGhosting(world::IObject* object, bool includePlayerControlObjects)
/* RECON: different 33:15933 */ {
    setGhostingRecursive(object, includePlayerControlObjects, true);
}

void disableGhosting(world::IObject* object, bool includePlayerControlObjects)
/* RECON: different 33:19186 */ {
    setGhostingRecursive(object, includePlayerControlObjects, false);
}

 
void ServerConnection::addStaticGhosts()
/* RECON: different 33:61422 */ {
    std::map<unsigned short, io::NetworkableDescriptor*>& statics =
        io::networkManager->getStaticDescriptors();
    std::map<unsigned short, io::NetworkableDescriptor*>::iterator it;
    for (it = statics.begin(); it != statics.end(); ++it)
    {
        char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
        m_ghostManager->ghostObject(it->second, -1.0f, false);            
    }
}

 
 
bool ServerConnection::updatePlayerControlObject(int frameCount)
{
    world::IPlayer* const player = getPlayer();
    if (!player || !player->getVehicle() || frameCount <= 0)
        return false;

    world::IObject* const vehicle = player->getVehicle();    
    io::NetworkableDescriptor* const descriptor =
        io::networkManager->getDescriptor(vehicle->getNetworkable()->m_networkableId);
    if (!descriptor)
    {
        Debug(DEBUGTYPE_6, "Game/Common/ServerConnection.cpp", 98)
            << "Control object not found";
         
    }

    io::INetworkableObject* const objEntry =
        descriptor->properties[0].networkables[0]->m_networkableObject;
    if (objEntry)
    {
        world::IObject* const root = world::getRootParent(objEntry->m_object);
        m_ghostManager->setCompressionVector(root->getAbsolutePosition());    
    }

    if (player->getOverheadCameraTopDownView())
    {
        world::IObject* const cam = static_cast<world::IObject*>(
            static_cast<ISquadManager*>(squadManager)->getCommanderCam(player->getTeam()));
        if (cam)
        {
            world::ICameraObject* const cameraObject = static_cast<world::ICameraObject*>(
                cam->queryInterface(world::IID_ICameraObject));
            const Mat4& camTransform = cameraObject->getTransformation(0.0f);    
             
            m_ghostManager->setCompressionVector(
                reinterpret_cast<const Vec3&>(camTransform.m[12]));
        }
    }

    return m_ghostManager->updatePlayerControlObject(player, frameCount);
}

 
 
void ServerConnection::getSpecialCommanderObjects(int team)
/* RECON: different 33:33321 */ {
     
     
    std::map<unsigned int, world::IObject*>& rcObjects =
        *static_cast<std::map<unsigned int, world::IObject*>*>(
            gameLogic->getRemoteControlledObjectMap());
    for (std::map<unsigned int, world::IObject*>::iterator it = rcObjects.begin();
         it != rcObjects.end(); ++it)
    {
        world::IObject* const object = it->second;
         
         
         
        const int state = static_cast<const world::RemoteControlledObjectTemplate*>(
            world::object_detail::LayoutAccess::objectTemplate(object))->rcType;    
        if (remoteControlledObjectTeam(object) != team)
            continue;
        if (state != 1 && state != 2 && state != 3)
            continue;

        io::INetworkable* const networkable = object->getNetworkable();    
        if (!networkable)
            continue;

        io::NetworkableDescriptor* const descriptor =
            io::networkManager->getDescriptor(networkableNetId(networkable));    
        m_ghostManager->ghostObject(descriptor, 0.03f, true);            
    }
}

 
 
void ServerConnection::getAllObjects()
/* RECON: different 33:57524 */ {
    typedef std::list<std::pair<io::INetworkableObject*, io::NetworkableDescriptor*> > Group;
    std::list<Group>::iterator group;
    std::list<Group>::iterator end;
    std::list<Group>& roots = io::networkManager->getScopableRootDescriptors();

    end = roots.end();
    for (group = roots.begin(); group != end; ++group)
    {
        Group& objects = *group;
        Group::iterator it;
        for (it = objects.begin(); it != objects.end(); ++it)
        {
            io::NetworkableDescriptor* const descriptor = it->second;
            m_ghostManager->ghostObject(descriptor, 1.0f, false);
        }
    }
}

 
 
void ServerConnection::updateGhostManager(float dt)
/* RECON: different 33:51395 */ {
    world::IPlayer* const player = getPlayer();
    m_ghostManager->resetGhostStates(false);                              

    if (getIsRecordingConnection())                                       
    {
        getAllObjects();
        return;
    }
    if (!player || !player->getCamera())
        return;

    Mat4 view;
    cameraTransform(player->getCamera(), view);                           

    if (player->getOverheadCameraTopDownView())                           
    {
        ISquadManager* const squads = static_cast<ISquadManager*>(squadManager);
        world::IObject* const cam = static_cast<world::IObject*>(
            squads->getCommanderCam(player->getTeam()));                  
        if (cam)
        {
            world::ICameraObject* const cameraObject = static_cast<world::ICameraObject*>(
                cam->queryInterface(world::IID_ICameraObject));
            cameraTransform(cameraObject, view);                          
        }
    }

    getRelevantObjects(view, dt);

     
    if (world::CommanderToolsManager::m_instance)
    {
        Vec3 centre;
        centre.x = centre.y = centre.z = 0.0f;

        if (player->getIsCommander() &&
            commanderToolsSatelliteScanActive(player->getTeam()))
        {
            getRelevantEnemyObjects(centre, -1.0f);                       
        }
        else if (commanderToolsUAVActive(player->getTeam(), &centre))
        {
            getRelevantEnemyObjects(centre, gameLogic->getUAVRadius());
        }

        if (player->getIsCommander())                                     
            getSpecialCommanderObjects(player->getTeam());
    }
}

 
 
 
void ServerConnection::updateGhostable(world::IObject* object, bool add)
{
    if (object->getNetworkable())                                         
    {
        const unsigned short netId = object->getNetworkable()->m_networkableId;
        if (netId)
        {
            if (add)
                m_ghostManager->addGhostable(netId);                     
            else
                m_ghostManager->removeGhostable(netId);                  
        }
    }

    for (world::IObject* child = object->getChild(); child; child = child->getSibling())
        updateGhostable(child, add);                                      
}

 
 
 
 
void ServerConnection::clientSendPlayerDatabase()
/* RECON: different 33:11240 */ {
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    std::list<world::IPlayer*>::const_iterator it;
    for (it = players.begin(); it != players.end(); it++)
    {
        char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
        world::IPlayer* const player = *it;
        if (player->getId() != m_connectionId)                           
        {
            CreatePlayerEvent* const event = new CreatePlayerEvent(player, true);
            m_gameEventManager->addEvent(event);
        }
    }

    world::IPlayer* const own = getPlayer();
    if (own)
    {
        UnlockEvent* const event = new UnlockEvent(
            static_cast<UnlockEvent::UnlockEventTypes>(1), own->getId(), own->getUnlocks());
        m_gameEventManager->addEvent(event);
    }
}

 
 
 
void ServerConnection::clientSendDatabase()
/* RECON: different 33:41886 */ {
     
     
    if (io::networkManager)                                         
    {
        std::map<unsigned short, io::NetworkableDescriptor*>& descMap =
            io::networkManager->getDescriptorMap();
        for (std::map<unsigned short, io::NetworkableDescriptor*>::iterator it = descMap.begin();
             it != descMap.end(); ++it)
        {
            if (!it->second->addedToNetwork)
                continue;

             
             
            io::INetworkable* const descNetworkable = it->second->properties[0].networkables[0];
            io::INetworkableObject* const networkableObject = descNetworkable->m_networkableObject;
            world::IObject* const object = networkableObject ? networkableObject->m_object : 0;
            if (!object)
                continue;

            io::INetworkable* const networkable = object->getNetworkable();
             
            if (networkable->m_networkableInfo->getForceNetworkableId() || (object->getFlags() & 0x20))
                continue;

            const world::IObjectTemplate* const templ = object->getTemplate();
            if (!templ)
                continue;
            if (networkable->m_networkableId <= 0x281)             
                continue;

            const unsigned int classId = templ->getClassID();
            if (classId == world::CID_KitTemplate)
            {
                 
                 
                m_gameEventManager->addEvent(new CreateKitEvent(
                    templ->getId(), networkable->m_networkableId,
                    world::kitCreationIndex(object), world::kitChosenUnlockLevel(object),
                    object->getAbsolutePosition()));
                continue;                                           
            }

             
             
            int defTeam = 0;
            for (world::IObject* p = object; p; p = p->getParent())
            {
                world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
                    p->queryInterface(world::IID_IPlayerControlObject));
                if (pco)
                {
                    defTeam = pco->getDefaultTeam();                               
                    break;
                }
            }

             
             
            if (classId == world::CID_GrapplingHookRopeTemplate)
            {
                 
                 
                world::GrapplingHookRope* const rope = static_cast<world::GrapplingHookRope*>(object);

                float ropeZ, ropeX, ropeY;
                getRotationZXY(object->getParent() ? object->getRelativeTransformation()
                                                   : object->getAbsoluteTransformation(),
                               ropeZ, ropeX, ropeY);





                m_gameEventManager->addEvent(new CreateObjectEvent(
                    templ->getId(), networkable->m_networkableId, defTeam,
                    object->getAbsolutePosition(), Vec3(-ropeY, -ropeX, -ropeZ)));

                 
                 
                 
                m_gameEventManager->addEvent(new GrapplingHookCreateEvent(
                    networkable->m_networkableId, rope->m_ownerPlayerId, rope->m_creationScalar,
                    rope->m_creationPosition, rope->m_creationDirection));
                continue;                                       
            }

            if (classId == world::CID_ZiplineTemplate)
            {
                 
                 
                 
                 
                const world::Zipline* const zipline = static_cast<const world::Zipline*>(object);
                m_gameEventManager->addEvent(new CreateObjectEvent(
                    templ->getId(), networkable->m_networkableId, defTeam,
                    object->getAbsolutePosition(), zipline->m_endPoint));
                continue;                                       
            }

            float rotZ, rotX, rotY;
            getRotationZXY(object->getParent() ? object->getRelativeTransformation()
                                               : object->getAbsoluteTransformation(),
                           rotZ, rotX, rotY);
            m_gameEventManager->addEvent(new CreateObjectEvent(
                templ->getId(), networkable->m_networkableId, defTeam,
                object->getAbsolutePosition(), Vec3(-rotY, -rotX, -rotZ)));









        }
    }

     
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* const player = *it;

         
         
        world::IObject* const defVeh = player->getDefaultVehicle();
        if (defVeh)
        {
            m_gameEventManager->addEvent(new EnterVehicleEvent(
                player->getId(), defVeh->getNetworkable()->m_networkableId, true));

            if (defVeh->getTemplate()->getClassID() == world::CID_SoldierTemplate)
            {
                if (defVeh->getFlags() & 0x20)                      
                    std::abort();
                world::ISoldier* const soldier = static_cast<world::ISoldier*>(
                    defVeh->queryInterface(world::IID_ISoldier));
                 
                 
                world::IObject* const kit = reinterpret_cast<world::IObject*>(soldier->getKit());
                if (kit)
                {
                    if (kit->getFlags() & 0x20)                     
                        std::abort();
                    m_gameEventManager->addEvent(new HandlePickupEvent(
                        static_cast<unsigned char>(player->getId()),
                        kit->getNetworkable()->m_networkableId,
                        defVeh->getNetworkable()->m_networkableId));
                }
            }
        }

         
         
         
        world::IObject* const veh = player->getVehicle();
        if (veh && veh != defVeh)
        {
            const unsigned int vehClass = veh->getTemplate()->getClassID();
            if (vehClass == world::CID_GrapplingHookRopeContainerTemplate)
            {
                 
                 
                const world::GrapplingHookRopeContainer* const container =
                    static_cast<const world::GrapplingHookRopeContainer*>(veh);
                m_gameEventManager->addEvent(new GrapplingHookContainerCreateEvent(
                    player->getId(), container->m_rope->m_networkableId,
                    container->m_segmentIndex, container->m_entryAngle));
            }
            else if (vehClass != world::CID_FreeCameraTemplate
                     && vehClass != world::CID_LadderContainerTemplate
                     && vehClass != world::CID_ZiplineContainerTemplate)
            {
                if (!player->getDefaultVehicle() || (veh->getFlags() & 0x20))    
                    std::abort();
                m_gameEventManager->addEvent(new EnterVehicleEvent(
                    player->getId(), veh->getNetworkable()->m_networkableId, false));
            }
             
        }

         
        m_gameEventManager->addEvent(new VoipOnOffEvent(player->getId(), player->getVoipEnabled()));

        if (player->getIsCommander())
            m_gameEventManager->addEvent(new CommanderEvent(
                static_cast<CommanderEvent::CommanderEventTypes>(3), player->getTeam(), player->getId()));
    }

     
     
     
    const std::set<world::GenericProjectile*>& stickyProjectiles =
        world::stickyProjectileManager->getAllStickyProjectiles();
    for (std::set<world::GenericProjectile*>::const_iterator it = stickyProjectiles.begin();
         it != stickyProjectiles.end(); ++it)
    {
        world::GenericProjectile* const projectile = *it;
        if (projectile->getParent())
        {
            const Mat4& transform = projectile->getStickTransformation();
            world::IObject* const target = projectile->getStickOnParent();
            m_gameEventManager->addEvent(new StickyProjectileEvent(projectile, target, transform));
        }
    }

     
     

     
    static_cast<SpawnManager*>(spawnManager)->createAllSpawnGroupsOnClient(m_connectionId);

     
    m_gameEventManager->addEvent(new BeginRoundEvent(
        gameLogic->getBeginRoundState(),
        gameLogic->getNextStateChangeAtTick(),
        serverSettings->getNoVehicles(),
        true));

     
    addStaticGhosts();

     
    m_gameEventManager->addEvent(new PostRemoteEvent(ECNetwork, 4, false, 0, 0, 0.0f));
}

 
 
 
float ServerConnection::calculateObjectPriority(io::NetworkableDescriptor* descriptor,
                                                float fovThreshold, world::IPlayer* player,
                                                Mat4& viewTransform, const Vec3&  ,
                                                float range, float rangeSq, bool rawOnly)
/* RECON: different 33:17202 */ {
    ++m_dword17C;                                         

    if (!descriptor)
        return 0.0f;

    io::INetworkable* const networkable = descriptor->properties[0].networkables[0];
    io::INetworkableObject* const objEntry = networkable->m_networkableObject;    

    const int ownerId = objEntry->m_ownerId; // [CHOSEN, not recovered] local captures owner before virtual call
    if (ownerId == player->getId())
        return 0.0f;

    world::IObject* const object = objEntry->m_object; // [CHOSEN, not recovered] save object across parent lookup
    world::IObject* const root = world::getRootParent(object);
    const Vec3& objectPosition = root->getAbsolutePosition(); // [CHOSEN, not recovered] bind returned position by reference
    const float* const view = viewTransform.m; // [CHOSEN, not recovered] keep matrix array alias

#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
#include "ServerObjectPriority.inl" // [CHOSEN, not recovered] keep dedicated implementation in existing include
#else // [CHOSEN, not recovered] retain existing platform split
     
    const float gx = view[12] - objectPosition.x; // [CHOSEN, not recovered] untested fallback retained from supplied source
    const float gy = view[13] - objectPosition.y; // [CHOSEN, not recovered] untested fallback retained from supplied source
    const float gz = view[14] - objectPosition.z; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (!(rangeSq >= gz * gz + gy * gy + gx * gx)) // [CHOSEN, not recovered] untested fallback retained from supplied source
        return 0.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source

     
    const float dx = objectPosition.x - view[12]; // [CHOSEN, not recovered] untested fallback retained from supplied source
    const float dy = objectPosition.y - view[13]; // [CHOSEN, not recovered] untested fallback retained from supplied source
    const float dz = objectPosition.z - view[14]; // [CHOSEN, not recovered] untested fallback retained from supplied source
    float distance = std::sqrt(dy * dy + dx * dx + dz * dz); // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (!(distance >= 1.1920929e-07f)) // [CHOSEN, not recovered] untested fallback retained from supplied source
        distance = 0.001f; // [CHOSEN, not recovered] untested fallback retained from supplied source

    const float inv = 1.0f / distance; // [CHOSEN, not recovered] untested fallback retained from supplied source
    const float falloff = 1.0f - distance / range; // [CHOSEN, not recovered] untested fallback retained from supplied source

    float cone = 0.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (dy * inv * view[9] + dx * inv * view[8] + dz * inv * view[10] >= fovThreshold) // [CHOSEN, not recovered] untested fallback retained from supplied source
        cone = 1.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (!(distance >= 10.0f)) // [CHOSEN, not recovered] untested fallback retained from supplied source
        cone = 1.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source

     
    float vx = 0.0f, vy = 0.0f, vz = 0.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>( // [CHOSEN, not recovered] untested fallback retained from supplied source
        world::object_detail::LayoutAccess::physicsNode(root)); // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (node) // [CHOSEN, not recovered] untested fallback retained from supplied source
    {
        const Vec3& velocity = node->getPositionalSpeed(); // [CHOSEN, not recovered] untested fallback retained from supplied source
        vx = velocity.x; vy = velocity.y; vz = velocity.z; // [CHOSEN, not recovered] untested fallback retained from supplied source
    }
    float speed = (vx * vx + vy * vy + vz * vz) / 1600.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (1.0f <= speed) // [CHOSEN, not recovered] untested fallback retained from supplied source
        speed = 1.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source

    const float priority = cone + falloff + speed; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (rawOnly) // [CHOSEN, not recovered] untested fallback retained from supplied source
        return priority; // [CHOSEN, not recovered] untested fallback retained from supplied source

    float bonus = 0.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    if (objEntry->m_object) // [CHOSEN, not recovered] untested fallback retained from supplied source
    {
        bonus = objEntry->m_object->queryInterface(world::IID_IProjectileObject) != 0 // [CHOSEN, not recovered] untested fallback retained from supplied source
                    ? 0.30000001f : 0.0f; // [CHOSEN, not recovered] untested fallback retained from supplied source
    }
    return (priority + bonus) * networkable->m_basePriority; // [CHOSEN, not recovered] untested fallback retained from supplied source
#endif // [CHOSEN, not recovered] retain existing platform split
}

 
 
 
bool ServerConnection::getRelevantEnemyObjects(const Vec3& centre, float radius)
{
    world::IPlayer* const player = getPlayer();
    if (!player)
        return false;

    int enemyTeam;
    if (player->getTeam() == 1)
    {
        enemyTeam = 2;
    }
    else if (player->getTeam() == 2)
    {
        enemyTeam = 1;
    }
    else
    {
        return false;
    }

    io::INetworkable* networkable;
    float radiusSq = -1.0f;
    if (radius > 0.0f)
        radiusSq = radius * radius;

    const std::list<world::IPlayer*>& enemies =
        world::playerManager->getPlayers(enemyTeam);      
    for (std::list<world::IPlayer*>::const_iterator it = enemies.begin();
         it != enemies.end(); it++)
    {
        world::IPlayer* const enemy = *it;
        if (enemy->getIsAlive() && enemy != player)
        {
            networkable = enemy->getVehicle()->getNetworkable();
            if (!networkable->m_ghostActive)
                continue;
            if (networkable->m_basePriority <= 0.0f)
                continue;

            if (radiusSq > 0.0f)
            {
                const Vec3& position =
                    enemy->getVehicle()->getAbsolutePosition();
                const Vec3 delta(position.x - centre.x, position.y - centre.y, position.z - centre.z);
                if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z > radiusSq)
                    continue;
            }
            m_ghostManager->ghostObject(
                io::networkManager->getDescriptor(networkable->m_networkableId),
                0.5f, true);
        }
    }
    return true;
}

 
 
 
bool ServerConnection::getRelevantObjects(Mat4& viewTransform, float range)
{
    world::IPlayer* const player = getPlayer();
    Vec3 rootVelocity;
    if (!player)
        return false;

    m_dword17C = 0;                                       

    if (player->getVehicle())
    {
        world::IObject* const vehicle = player->getVehicle();    
        world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(
            world::object_detail::LayoutAccess::physicsNode(world::getRootParent(vehicle)));
        if (node)
        {
            const Vec3& speed = node->getPositionalSpeed();
            rootVelocity.set(speed.x, speed.y, speed.z);
        }
    }

    const float fovThreshold = player->getFov() * 0.5f * 1.3333334f;
    const float rangeSq = range * range;

    typedef std::list<std::pair<io::INetworkableObject*, io::NetworkableDescriptor*> > Group;
    std::list<Group>::iterator group;
    std::list<Group>::iterator end;
    std::list<Group>& roots = io::networkManager->getScopableRootDescriptors();

    end = roots.end();
    for (group = roots.begin(); group != end; ++group)
    {
        Group& objects = *group;
        float priority = -1.0f;

        Group::const_iterator it;
        for (it = objects.begin(); it != objects.end(); ++it)
        {
            const int ownerId = it->first->m_ownerId;
            if (ownerId == player->getId())
            {
                priority = 9999.0f;                       
                break;
            }
        }

         
        for (it = objects.begin(); it != objects.end(); ++it)
        {
            io::INetworkableObject* const objEntry = it->first;
            const int ownerId = objEntry->m_ownerId;
            if (ownerId == player->getId())
                continue;                                 

            io::NetworkableDescriptor* const descriptor = it->second;
            if (priority < 0.0f)
            {
                 
                priority = calculateObjectPriority(descriptor, fovThreshold, player,
                                                   viewTransform, rootVelocity,
                                                   range, rangeSq, true);
            }
            if (priority <= 0.0f)
                break;                                    

            float bonus = 0.0f;
            world::IObject* const object = objEntry->m_object;
            if (object)
            {
                bonus = object->queryInterface(world::IID_IProjectileObject) != 0
                            ? 0.30000001f : 0.0f;
            }
            m_ghostManager->ghostObject(
                descriptor,
                (bonus + priority)
                    * descriptor->properties[0].networkables[0]->m_basePriority,    
                false);
        }
    }

     
    const std::list<world::IPlayer*>& teammates =
        world::playerManager->getPlayers(player->getTeam());                 
    for (std::list<world::IPlayer*>::const_iterator it = teammates.begin();
         it != teammates.end(); ++it)
    {
        world::IPlayer* const teammate = *it;
        if (teammate->getIsAlive() && teammate != player)
        {
            io::INetworkable* const networkable =
                teammate->getVehicle()->getNetworkable();
            if (!networkable->m_ghostActive)
                continue;
            if (networkable->m_basePriority <= 0.0f)
                continue;

            m_ghostManager->ghostObject(
                io::networkManager->getDescriptor(networkable->m_networkableId),
                0.03f, true);
        }
    }
    return true;
}

 
 
 
void ServerConnection::addScopableGhost(io::NetworkableDescriptor* descriptor, float range)
/* RECON: different 33:58235 */ {
    Mat4 view = Mat4::getIdentity();                      

    world::IPlayer* const player = getPlayer();
    if (player && player->getCamera() && player->getVehicle())
    {
        cameraTransform(player->getCamera(), view);       

        const float fovThreshold = player->getFov() * 0.5f * 1.3333334f;

        Vec3 rootVelocity;
        rootVelocity.x = rootVelocity.y = rootVelocity.z = 0.0f;
        world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(
            world::object_detail::LayoutAccess::physicsNode(
                world::getRootParent(player->getVehicle())));
        if (node)
            rootVelocity = node->getPositionalSpeed();    

        const float priority = calculateObjectPriority(descriptor, fovThreshold, player,
                                                       view, rootVelocity,
                                                       range, range * range, false);
        if (priority > 0.0f)
            m_ghostManager->ghostObject(descriptor, priority, false);
    }
    else if (getIsRecordingConnection())
    {
        m_ghostManager->ghostObject(descriptor, 1.0f, false);    
    }
}

}  
}  
/* RECON: missing 33:11818 std::list::insert */
/* RECON: missing 33:17188 std::_List_base::__clear */
/* RECON: missing 33:25164 std::_List_base::__clear */
/* RECON: missing 33:62125 std::list::insert */
