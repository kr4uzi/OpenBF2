/* RECON: partial 33:479 */ #line 1 "Game/GameEvents/StickyProjectileEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "StickyProjectileEvent.h"

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IPlayer.h"                   
#include "../Objects/Projectiles/GenericProjectile.h"  
#include "../Objects/IWeaponObject.h"             
#include "../Objects/ObjectLayoutAccess.h"        
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/INetworkable.h"        
#include "../../IO/Network/NetworkManager.h"      
#include "../../Scene/Object/ObjectUtil.h"         
#include "../../Scene/Object/PlayerManager.h"     
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace dice {
namespace hfe {

std::string defaultSquadNames[] = {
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

namespace io { extern NetworkManager* networkManager; }       

namespace {
 
const int GEStickyProjectile = 32;

inline Vec3 readStickyVector(io::BitStream* stream)
/* RECON: unverified */ {
    Vec3 value(0.0f, 0.0f, 0.0f);
    stream->readBits(&value.x, 32);
    stream->readBits(&value.y, 32);
    stream->readBits(&value.z, 32);
    return value;
}

 
 
void  genericProjectileStick(world::IObject* projectile, world::IObject* target,
                             const Mat4& transform)
/* RECON: unverified */ {
    static_cast<world::GenericProjectile*>(projectile)->stick(target, transform);
}
void genericProjectileStickAbsolute(world::IObject* projectile, const Mat4& transform)
/* RECON: unverified */ {
    static_cast<world::GenericProjectile*>(projectile)->stickAbsolute(transform);
}
void genericFireArmAddProjectileReference(void* weaponObject, world::IObject* projectile)
/* RECON: unverified */ {
    static_cast<world::IWeaponObject*>(weaponObject)->addProjectileReference(projectile);
}

 
 
world::IObject* internalGetObjectFromNetIdCount(world::IObject* node, int wanted, int& counter)
/* RECON: unverified */ {
    if (!node)
        return 0;

    if (node->getNetworkable())                   
    {
        if (wanted == counter)
            return node;
        ++counter;
    }

    world::IObject* found = internalGetObjectFromNetIdCount(node->getChild(), wanted, counter);
    if (!found)
    {
        found = internalGetObjectFromNetIdCount(
            world::object_detail::LayoutAccess::sibling(node), wanted, counter);    
    }
    return found;
}

world::IObject* getObjectFromNetIdCount(unsigned short netId, int wanted)
/* RECON: unverified */ {
    world::IObject* root = io::networkManager->getObject(netId);
    if (!root)
        return 0;

    int counter = 0;
    return internalGetObjectFromNetIdCount(root, wanted, counter);
}

 
 
 
 
world::IObject* findFirstRealNetworkable(world::IObject* object)
/* RECON: unverified */ {
    while (object)
    {
         
        if (object->getNetworkable() && object->getNetworkable()->m_networkableId != 0)
            return object;
        object = object->getParent();
    }
    return 0;
}

bool internalGetNetIdCount(world::IObject* node, world::IObject* wanted, int& count)
/* RECON: unverified */ {
    if (!node)
        return false;
    if (node == wanted)
        return true;

    if (node->getNetworkable())
        ++count;

    if (internalGetNetIdCount(node->getChild(), wanted, count))
        return true;
    return internalGetNetIdCount(
        world::object_detail::LayoutAccess::sibling(node), wanted, count);
}

void getNetIdCount(world::IObject* object, unsigned short& netId, int& count)
/* RECON: unverified */ {
    netId = 0;
    count = 0;

    world::IObject* const realNetworkable = findFirstRealNetworkable(object);
    if (realNetworkable)
    {
        netId = realNetworkable->getNetworkable()->m_networkableId;
        internalGetNetIdCount(realNetworkable, object, count);
    }
}
}  

 
StickyProjectileEvent::StickyProjectileEvent()
    : GameEvent()
/* RECON: unverified */ {
    for (int i = 0; i < 16; ++i)
        m_transform.m[i] = 0.0f;
    m_transform.m[0]  = 1.0f;                     
    m_transform.m[5]  = 1.0f;                     
    m_transform.m[10] = 1.0f;                     
    m_transform.m[15] = 1.0f;                     
}

 
 
 
bool StickyProjectileEvent::deSerialize(io::BitStream* stream) // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:48794 */ {
    m_projectileNetId = static_cast<unsigned short>(stream->readUnsigned(16));
    m_targetNetId = static_cast<unsigned short>(stream->readUnsigned(16));

    if (m_targetNetId != 0)
    {
        m_targetNetIdCount = static_cast<unsigned char>(stream->readUnsigned(8));
        m_childIndex = static_cast<unsigned char>(stream->readUnsigned(8));
    }

    m_playerId = static_cast<unsigned char>(stream->readUnsigned(8));

    Vec3& right = reinterpret_cast<Vec3&>(m_transform.m[0]);
    Vec3& position = reinterpret_cast<Vec3&>(m_transform.m[12]);

    m_transform.m[15] = 1.0f;
    m_transform.m[12] = 0.0f;
    m_transform.m[13] = 0.0f;
    m_transform.m[14] = 0.0f;

    Vec3& forward = reinterpret_cast<Vec3&>(m_transform.m[8]);
    forward = readStickyVector(stream);
    right = readStickyVector(stream);
    Vec3& up = reinterpret_cast<Vec3&>(m_transform.m[4]);
    up = readStickyVector(stream);
    position = readStickyVector(stream);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

StickyProjectileEvent::StickyProjectileEvent(world::GenericProjectile* projectile,
                                             world::IObject* target, const Mat4& transform)
    : GameEvent()
/* RECON: different 33:13361 33:27140 */ {
    for (int i = 0; i < 16; ++i)
        m_transform.m[i] = 0.0f;
    m_transform.m[0]  = 1.0f;
    m_transform.m[5]  = 1.0f;
    m_transform.m[10] = 1.0f;
    m_transform.m[15] = 1.0f;

    m_projectileNetId  = 0;                       
    m_targetNetId      = 0;                       
    m_targetNetIdCount = 0;                       
    m_playerId         = static_cast<unsigned char>(-1);    
    m_childIndex       = 0;                       

    world::IObject* anchor = world::findClosestParentHavingNetworkable(target);

    if (projectile)
    {
        m_projectileNetId = projectile->getNetworkable()->m_networkableId;

        world::IPlayer* owner = projectile->getPlayer();
        if (owner)
            m_playerId = static_cast<unsigned char>(owner->getId());           
    }

    if (anchor)
    {
        m_transform = transform;                  

        int count = 0;
        getNetIdCount(anchor, m_targetNetId, count);
        m_targetNetIdCount = static_cast<unsigned char>(count);

        int childIndex = 0;
        world::getChildIndexOfType(
            anchor, target, world::CID_RotationalBundleTemplate, childIndex);
        m_childIndex = static_cast<unsigned char>(childIndex);
    }
    else
    {
         
        m_transform = reinterpret_cast<world::IObject*>(projectile)->getAbsoluteTransformation();
    }
}

int StickyProjectileEvent::getType() const
/* RECON: different 33:57658 */ {
    return GEStickyProjectile;
}

 
void StickyProjectileEvent::logInfo(bool, int)
{
}

 
 
 
void StickyProjectileEvent::executeClient()
/* RECON: different 33:65175 */ {
    if (!m_projectileNetId)
        return;

    world::IObject* projectile = io::networkManager->getObject(m_projectileNetId);
    if (!projectile)
        return;

    static_cast<world::GenericProjectile*>(projectile)->activate();

    world::IObject* stickTo = 0;
    if (m_targetNetId != 0)
    {
        world::IObject* anchor = getObjectFromNetIdCount(m_targetNetId, m_targetNetIdCount);
        if (anchor)
        {
            int out = 0;
            stickTo = world::findChildTypeIndex(anchor, m_childIndex,
                                         world::CID_RotationalBundleTemplate, out);
        }
    }

    if (stickTo)
        genericProjectileStick(projectile, stickTo, m_transform);
    else
        genericProjectileStickAbsolute(projectile, m_transform);

    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();       
    if (!local || local->getId() != m_playerId)                                
        return;

    world::IObject* vehicle = local->getVehicle();                             
    if (!vehicle)
        return;

    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = vehicle; o != 0; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (!pco)
        return;

    world::IObject* weapon = pco->getActiveWeapon(0);                          
    if (!weapon)
        return;

    void* asWeaponObject = weapon->queryInterface(world::IID_IWeaponObject);
    if (asWeaponObject)
        genericFireArmAddProjectileReference(asWeaponObject, projectile);

     
     
    void* weaponAsObject = static_cast<world::IWeaponObject*>(asWeaponObject)
        ->queryInterface(world::IID_IObject);
    static_cast<world::GenericProjectile*>(projectile)->setLauncherWeapon(
        static_cast<world::IObject*>(weaponAsObject));
}

 
bool StickyProjectileEvent::executeServer(int  )
{
    return game->queryInterface(IID_IGameServer) != 0;
}

 
 
bool StickyProjectileEvent::serialize(io::BitStream* stream)
/* RECON: different 33:57216 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int projectileNetId = m_projectileNetId;
    stream->writeBits(&projectileNetId, 16);

    int targetNetId = m_targetNetId;
    stream->writeBits(&targetNetId, 16);

    if (m_targetNetId != 0)
    {
        int count = m_targetNetIdCount;
        stream->writeBits(&count, 8);

        int childIndex = m_childIndex;
        stream->writeBits(&childIndex, 8);
    }

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    static const int rows[4] = { 8, 0, 4, 12 };
    for (int r = 0; r < 4; ++r)
    {
        stream->writeBits(&m_transform.m[rows[r] + 0], 32);
        stream->writeBits(&m_transform.m[rows[r] + 1], 32);
        stream->writeBits(&m_transform.m[rows[r] + 2], 32);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
