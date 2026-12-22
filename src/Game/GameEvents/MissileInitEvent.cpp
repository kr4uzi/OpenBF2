/* RECON: partial 33:385 */ #line 1 "Game/GameEvents/MissileInitEvent.cpp"
 

#include "MissileInitEvent.h"

#include "../Objects/IObject.h"                   
#include "../Objects/IPlayer.h"                   
#include "../Objects/IWeaponObject.h"             
#include "../Objects/Weapons/GenericFireArm.h"    
#include "../Objects/Projectiles/GenericProjectile.h"     
                                                  
                                                  
#include "../../Core/Debug.h"                     
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/NetworkManager.h"      
#include "../../Scene/Object/PlayerManager.h"     
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
                                                  

namespace dice {
namespace hfe {
namespace io { extern NetworkManager* networkManager; }       

namespace {
 
const int GEMissileInit = 43;

 
 
const unsigned int PROJECTILE_FLAGS_SET   = 0u;
const unsigned int PROJECTILE_FLAGS_CLEAR = 2u;

 
world::IPlayerControlObject* findPlayerControlObject(world::IObject* start)
/* RECON: unverified */ {
    for (world::IObject* o = start; o != 0; o = o->getParent())
    {
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}
}  

 
MissileInitEvent::MissileInitEvent(unsigned short projectileNetId, int playerId, int weaponSlot,
                                   bool useDefaultVehicle)
    : GameEvent()
    , m_projectileNetId(projectileNetId)                      
    , m_playerId(static_cast<unsigned char>(playerId))        
    , m_weaponSlot(static_cast<unsigned char>(weaponSlot))    
    , m_useDefaultVehicle(useDefaultVehicle)                  
{
}

int MissileInitEvent::getType() const
/* RECON: different 33:36490 */ {
    return GEMissileInit;
}

 
void MissileInitEvent::logInfo(bool, int)
{
}

 
 
 
 
void MissileInitEvent::executeClient()
/* RECON: different 33:64872 */ {
    world::IObject* projectile = io::networkManager->getObject(m_projectileNetId);
    if (!projectile)
        return;                                               

    world::IProjectileObject* const proj = static_cast<world::IProjectileObject*>(
        projectile->queryInterface(world::IID_IProjectileObject));                 
    if (!proj)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/MissileInitEvent.cpp", 107, "")
            << "Destination projectile not existing on client!" << "\n";           
        return;
    }

     
    world::GenericProjectile* const target = static_cast<world::GenericProjectile*>(proj);

    target->activate();                                                            
    projectile->updateFlags(PROJECTILE_FLAGS_SET, PROJECTILE_FLAGS_CLEAR);         

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;

    world::IObject* start = m_useDefaultVehicle ? player->getDefaultVehicle()      
                                                : player->getVehicle();           
    if (!start)
        return;

    world::IPlayerControlObject* pco = findPlayerControlObject(start);
    if (!pco)
        return;

     
    world::IPlayerControlObject* weaponSource = pco;
    if (pco->isChildSoldierActive())                                              
    {
        world::IObject* occupied = pco->getOccupingObject();                      
        weaponSource = occupied ? findPlayerControlObject(occupied) : 0;
    }

     
     
    world::IObject** const* weapons =
        static_cast<world::IObject** const*>(weaponSource->getWeapons());          
    world::IObject* const* begin = weapons[0];

    world::IObject* found = 0;
    if (m_weaponSlot < static_cast<unsigned int>(weapons[1] - begin))
    {
        for (world::IObject* const* p = begin; p != weapons[1]; ++p)    
        {
            if (!*p)
                continue;
            world::IWeaponObject* w = static_cast<world::IWeaponObject*>(
                (*p)->queryInterface(world::IID_IWeaponObject));
            if (w && m_weaponSlot == w->getNetworkSafeItemIndex())                 
            {
                found = *p;
                break;
            }
        }
    }

     
    world::IObject* controlObject = static_cast<world::IObject*>(
        pco->queryInterface(world::IID_IObject));
    if (!found)
        return;

    world::IPlayer* owner = world::playerManager->getPlayerFromId(m_playerId);     

     
     
     
     
    target->setLauncherWeapon(found);                                             
    target->setPlayer(owner);                                                     
    target->setLauncherVehicle(controlObject);                                    
    target->setTeam(owner ? owner->getTeam() : 0);                                
    target->postInit();                                                           

    world::GenericFireArm* firearm = static_cast<world::GenericFireArm*>(found);
    firearm->setCurrentProjectile(projectile);

    if (projectile->isCreatedByLocalPlayer())                                     
    {
         
         
         
         
        target->setLocalPredictedProjectile(firearm->getLocalPredictedProjectile());    
    }
}

 
 
bool MissileInitEvent::executeServer(int  )
/* RECON: different 33:43281 */ {
    Debug(DEBUGTYPE_6, "Game/GameEvents/MissileInitEvent.cpp", 200, "")
        << "This should only be sent FROM the server." << "\n";
    return true;
}

 
 
bool MissileInitEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:36152 */ {
    int projectileNetId = 0;
    stream->readBits(&projectileNetId, 16);
    m_projectileNetId = static_cast<unsigned short>(projectileNetId);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int weaponSlot = 0;
    stream->readBits(&weaponSlot, 4);             
    m_weaponSlot = static_cast<unsigned char>(weaponSlot);

    int useDefaultVehicle = 0;
    stream->readBits(&useDefaultVehicle, 1);
    m_useDefaultVehicle = (useDefaultVehicle == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
bool MissileInitEvent::serialize(io::BitStream* stream)
/* RECON: different 33:16222 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int projectileNetId = m_projectileNetId;
    stream->writeBits(&projectileNetId, 16);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int weaponSlot = m_weaponSlot;
    stream->writeBits(&weaponSlot, 4);

    int useDefaultVehicle = m_useDefaultVehicle ? 1 : 0;
    stream->writeBits(&useDefaultVehicle, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
