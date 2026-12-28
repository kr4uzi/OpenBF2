/* RECON: partial 33:151 */ #line 1 "Game/GameEvents/ArtilleryEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "ArtilleryEvent.h"

#include "../Objects/IObject.h"                   
#include "../Objects/Game/ArtilleryHandler.h"
#include "../Objects/Weapons/GenericFireArm.h"
#include "../../Core/Debug.h"                     
#include "../../Core/IBase.h"
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/NetworkManager.h"      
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

extern IBase* squadManager;                       
namespace io    { extern NetworkManager* networkManager; }               

namespace {
 
const int GEArtillery = 30;

 
 
const int WEAPON_MESSAGE_FIRE = 7;                

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}
}  

 
ArtilleryEvent::ArtilleryEvent()
    : GameEvent()
/* RECON: unverified */ {
    m_target.x = 0.0f;                            
    m_target.y = 0.0f;                            
}

#if !DEDICATED
 
 
 
 
ArtilleryEvent::ArtilleryEvent(int team, Vec2 target, unsigned int  )
    : GameEvent(), m_target(target), m_team(static_cast<unsigned char>(team)),
      m_artilleryType(ArtilleryTypeRequestFire)
/* RECON: unverified */ {
}
#endif

int ArtilleryEvent::getType() const
/* RECON: different 33:46277 */ {
    return GEArtillery;
}

 
 
 
void ArtilleryEvent::executeClient()
/* RECON: different 33:13715 */ {
    if (m_artilleryType != ArtilleryTypeDidFire)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/ArtilleryEvent.cpp", 128, "")
            << "Should never be sent to client";                   
        return;
    }

    world::IObject* object = io::networkManager->getObject(m_weaponNetId);
    if (!object)
        return;

    world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
        object->queryInterface(world::IID_IPlayerControlObject));   
    if (!pco)
        return;

     
    world::IObject* const* const* weapons =
        static_cast<world::IObject* const* const*>(pco->getWeapons(0));         
    world::IObject* weaponObject = (*weapons)[0];
    if (!weaponObject)
        return;
    world::GenericFireArm* weapon = static_cast<world::GenericFireArm*>(weaponObject);

    world::IPlayer* commander = 0;
    if (squadManager)
    {
        const int commanderId = squadManagerIface()->getCommander(m_team);         
        commander = world::playerManager->getPlayerFromId(commanderId);            
    }

    weapon->m_dword1C4 = m_fireTick;
    weapon->enableWeapon();
    weapon->setPlayer(commander);
    weapon->m_byte208 = true;
    weapon->handleMessage(static_cast<world::TemplateMessage>(WEAPON_MESSAGE_FIRE), 0, false);
}

 
 
 
bool ArtilleryEvent::executeServer(int connectionId)
/* RECON: different 33:56336 */ {
    if (m_artilleryType != ArtilleryTypeRequestFire)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/ArtilleryEvent.cpp", 140, "")
            << "Should never be sent to server";                   
        return false;
    }

    if (!squadManager)
        return true;

     
    if (squadManagerIface()->getCommander(m_team) !=
        static_cast<int>(static_cast<unsigned char>(connectionId)))
        return true;

    if (!world::artilleryManager)
        return true;

    world::ArtilleryHandler* handler =
        world::artilleryManager->getHandler(m_team);                    
    if (!handler)
        return true;

     
     
    Vec2 target;
    target.x = m_target.x;
    target.y = m_target.y;

    if (handler->setTarget(target))
        handler->requestFire();
    else
        handler->failedFire();

    return true;
}

 
 
bool ArtilleryEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:24979 */ {
    int artilleryType = 0;
    stream->readBits(&artilleryType, 2);
    m_artilleryType = artilleryType;

    int team = 0;
    stream->readBits(&team, 32);                  
    m_team = static_cast<unsigned char>(team);

    if (m_artilleryType == ArtilleryTypeRequestFire)
    {
        stream->readBits(&m_target.x, 32);
        stream->readBits(&m_target.y, 32);
    }
    else if (m_artilleryType == ArtilleryTypeDidFire)
    {
        stream->readBits(&m_weaponNetId, 16);     
        stream->readBits(&m_fireTick, 32);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
bool ArtilleryEvent::serialize(io::BitStream* stream)
/* RECON: different 33:17886 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(&m_artilleryType, 2);       

    int team = m_team;                            
    stream->writeBits(&team, 32);

    if (m_artilleryType == ArtilleryTypeRequestFire)
    {
        stream->writeBits(&m_target.x, 32);
        stream->writeBits(&m_target.y, 32);
    }
    else if (m_artilleryType == ArtilleryTypeDidFire)
    {
        stream->writeBits(&m_weaponNetId, 16);
        stream->writeBits(&m_fireTick, 32);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
