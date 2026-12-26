/* RECON: partial 33:507 */ #line 1 "Game/GameEvents/TargetDirectionEvent.cpp"
#include <iostream>
#line 1
#include "TargetDirectionEvent.h"

#include <vector>

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IWeaponObject.h"             
#include "../../Core/Debug.h"                     
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/INetworkable.h"        
#include "../../IO/Network/NetworkManager.h"      
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace dice {
namespace hfe {
namespace io { extern NetworkManager* networkManager; }    

namespace world {

 
 
 
int getWeaponIndex(IPlayerControlObject* pco, IObject* weapon)
/* RECON: different 33:52859 */ {
    const std::vector<IObject*>* const weapons =
        static_cast<const std::vector<IObject*>*>(pco->getWeapons());
    std::vector<IObject*>::const_iterator current = weapons->begin();
    const std::vector<IObject*>::const_iterator end = weapons->end();
    int index = 0;
    while (current != end)
    {
        if (*current == weapon)
            return index;
        ++current;
        ++index;
    }
    return -1;
}

}  

namespace {
 
const int GETargetDirection = 47;

 
 
unsigned short networkableGetNetId(io::INetworkable* networkable)
/* RECON: unverified */ {
    return networkable->m_networkableId;
}
}  

 
 
TargetDirectionEvent::TargetDirectionEvent(world::IObject* object, Vec3& field0C, Vec3& field18)
    : GameEvent()
    , m_field0C(field0C)                                      
    , m_field18(field18)                                      
/* RECON: different 33:16081 33:24404 */ {
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = object; o != 0; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }

     
    world::IObject* asObject =
        static_cast<world::IObject*>(pco->queryInterface(world::IID_IObject));
    m_netId = networkableGetNetId(asObject->getNetworkable());         

    m_weaponIndex = static_cast<unsigned char>(world::getWeaponIndex(pco, object));
}

int TargetDirectionEvent::getType() const
/* RECON: different 33:49509 */ {
    return GETargetDirection;
}

 
 
void TargetDirectionEvent::executeClient()
/* RECON: different 33:62322 */ {
    Debug(DEBUGTYPE_6, "Game/GameEvents/TargetDirectionEvent.cpp", 103, "")
        << "This should not be called on clients.";
}

 
 
 
bool TargetDirectionEvent::executeServer(int  )
/* RECON: different 33:10379 */ {
    game->queryInterface(IID_IGameServer);        

    world::IObject* object = io::networkManager->getObject(m_netId);
    if (!object)
        return true;

    world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
        object->queryInterface(world::IID_IPlayerControlObject));

     
    world::IObject** const* weapons =
        static_cast<world::IObject** const*>(pco->getWeapons());                   
    world::IObject* const* begin = weapons[0];
    world::IObject* const* end   = weapons[1];

    if (static_cast<unsigned int>(end - begin) <= m_weaponIndex)
        return true;

    world::IObject* weapon = begin[m_weaponIndex];

    if (pco->getActiveWeapon(0) != weapon &&                                       
        pco->getActiveWeapon(1) != weapon &&
        pco->getActiveWeapon(2) != weapon)
        return true;

    world::IWeaponObject* weaponObject = static_cast<world::IWeaponObject*>(
        weapon->queryInterface(world::IID_IWeaponObject));

     
     
    const Vec3 a = m_field0C;
    const Vec3 b = m_field18;
    weaponObject->setTargetDirection(a, b);                                         

    return true;
}

 
bool TargetDirectionEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:13078 */ {
    int netId = 0;
    stream->readBits(&netId, 16);
    m_netId = static_cast<unsigned short>(netId);

    int weaponIndex = 0;
    stream->readBits(&weaponIndex, 8);
    m_weaponIndex = static_cast<unsigned char>(weaponIndex);

    stream->readBits(&m_field0C.x, 32);
    stream->readBits(&m_field0C.y, 32);
    stream->readBits(&m_field0C.z, 32);
    stream->readBits(&m_field18.x, 32);
    stream->readBits(&m_field18.y, 32);
    stream->readBits(&m_field18.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool TargetDirectionEvent::serialize(io::BitStream* stream)
/* RECON: different 33:26149 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int netId = m_netId;
    stream->writeBits(&netId, 16);

    int weaponIndex = m_weaponIndex;
    stream->writeBits(&weaponIndex, 8);

    stream->writeBits(&m_field0C.x, 32);
    stream->writeBits(&m_field0C.y, 32);
    stream->writeBits(&m_field0C.z, 32);
    stream->writeBits(&m_field18.x, 32);
    stream->writeBits(&m_field18.y, 32);
    stream->writeBits(&m_field18.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
