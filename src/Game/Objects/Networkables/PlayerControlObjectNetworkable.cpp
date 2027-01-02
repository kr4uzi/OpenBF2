/* RECON: partial 33:2217 */ #line 1 "Game/Objects/Networkables/PlayerControlObjectNetworkable.cpp"
 
#include <iostream>
#include "Networkables.h"

 
 
 

#include <cstdlib>                                    
#include <string>
#include <vector>

#include "../IObject.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"                 
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"       
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {

 
 
namespace {
Vec3 pcoStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 100.0f; c.y = 100.0f; c.z = 100.0f;
    return c;
}
}  
io::RegistredNetworkStats PlayerControlObjectNetworkable::m_stats("PlayerControlObjectNetworkable",
                                                                  pcoStatsColour());

static int stub_1(int*) /* RECON: stub 33:62368 */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
int getWeaponIndex(const std::vector<world::IObject*>& weapons, world::IObject* weapon)
{
    for (unsigned int i = 0; i < weapons.size(); ++i)
    {
        if (weapons[i] == weapon)
            return static_cast<int>(i);
    }

    Debug(DEBUGTYPE_6, "Game/Objects/Networkables/PlayerControlObjectNetworkable.cpp", 63, "")
        << "No matching weapon found";
    return -1;
}

 
 
void PlayerControlObjectNetworkable::updateStateMask(unsigned int* stateMask) // [CHOSEN, not recovered] parameter name follows existing declaration
{
    if (m_object->getFlags() & 1) // [CHOSEN, not recovered] direct bit test through accessor
        return; // [CHOSEN, not recovered] early return for disabled object

    world::IPlayerControlObject* pco; // [CHOSEN, not recovered] local name and declaration form
    for (world::IObject* o = m_object; o; o = o->getParent()) // [CHOSEN, not recovered] loop and iterator spelling
    {
        pco = static_cast<world::IPlayerControlObject*>( // [CHOSEN, not recovered] cast query result directly
            o->queryInterface(world::IID_IPlayerControlObject)); // [CHOSEN, not recovered] invoke query through local
        if (pco) // [CHOSEN, not recovered] test typed query result
            goto found; // [CHOSEN, not recovered] jump past null assignment
    }
    pco = 0; // [CHOSEN, not recovered] assign null after traversal

found: // [CHOSEN, not recovered] label for successful lookup
    if (pco->getOwnCameras()->empty()) // [CHOSEN, not recovered] empty test and branch form
    {
        if (pco->isChildSoldierActive()) // [CHOSEN, not recovered] nested child delegation test
        {
            world::IObject* const occupant = pco->getOccupingObject(); // [CHOSEN, not recovered] retain named occupant local
            io::INetworkable* const networkable = occupant->getNetworkable(); // [CHOSEN, not recovered] retain named networkable local
            networkable->updateStateMask(stateMask); // [CHOSEN, not recovered] dispatch through named local
        }
    }
    else // [CHOSEN, not recovered] ring update in alternate branch
    {
        m_prev = m_head; // [CHOSEN, not recovered] separate ring index assignments
        m_head = (m_head + 1) & 3; // [CHOSEN, not recovered] express wrap with bitwise mask
        m_next = m_head; // [CHOSEN, not recovered] copy updated head separately

        if (pco->getActiveWeapon(0)) // [CHOSEN, not recovered] explicit branch for this slot
        {
            m_records[m_next].weaponIndex[0] = getWeaponIndex( // [CHOSEN, not recovered] direct assignment with nested calls
                *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(0)), // [CHOSEN, not recovered] cast from existing void pointer
                pco->getActiveWeapon(0)); // [CHOSEN, not recovered] inline second argument expression
            if (m_records[m_next].weaponIndex[0] != m_records[m_prev].weaponIndex[0]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x01; // [CHOSEN, not recovered] set mask within this branch
        }
        else // [CHOSEN, not recovered] explicit fallback for missing weapon
        {
            m_records[m_next].weaponIndex[0] = -1; // [CHOSEN, not recovered] signed spelling of all bits set
            if (m_records[m_next].weaponIndex[0] != m_records[m_prev].weaponIndex[0]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x01; // [CHOSEN, not recovered] set mask within this branch
        }

        if (pco->getActiveWeapon(1)) // [CHOSEN, not recovered] explicit branch for this slot
        {
            m_records[m_next].weaponIndex[1] = getWeaponIndex( // [CHOSEN, not recovered] direct assignment with nested calls
                *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(1)), // [CHOSEN, not recovered] cast from existing void pointer
                pco->getActiveWeapon(1)); // [CHOSEN, not recovered] inline second argument expression
            if (m_records[m_next].weaponIndex[1] != m_records[m_prev].weaponIndex[1]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x02; // [CHOSEN, not recovered] set mask within this branch
        }
        else // [CHOSEN, not recovered] explicit fallback for missing weapon
        {
            m_records[m_next].weaponIndex[1] = -1; // [CHOSEN, not recovered] signed spelling of all bits set
            if (m_records[m_next].weaponIndex[1] != m_records[m_prev].weaponIndex[1]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x02; // [CHOSEN, not recovered] set mask within this branch
        }

        if (pco->getActiveWeapon(2)) // [CHOSEN, not recovered] explicit branch for this slot
        {
            m_records[m_next].weaponIndex[2] = getWeaponIndex( // [CHOSEN, not recovered] direct assignment with nested calls
                *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(2)), // [CHOSEN, not recovered] cast from existing void pointer
                pco->getActiveWeapon(2)); // [CHOSEN, not recovered] inline second argument expression
            if (m_records[m_next].weaponIndex[2] != m_records[m_prev].weaponIndex[2]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x04; // [CHOSEN, not recovered] set mask within this branch
        }
        else // [CHOSEN, not recovered] explicit fallback for missing weapon
        {
            m_records[m_next].weaponIndex[2] = -1; // [CHOSEN, not recovered] signed spelling of all bits set
            if (m_records[m_next].weaponIndex[2] != m_records[m_prev].weaponIndex[2]) // [CHOSEN, not recovered] compare within each assignment branch
                *stateMask |= 0x04; // [CHOSEN, not recovered] set mask within this branch
        }

        m_records[m_next].isDucking = pco->getIsDucking(); // [CHOSEN, not recovered] direct assignment of boolean result
        if (m_records[m_next].isDucking != m_records[m_prev].isDucking) // [CHOSEN, not recovered] compare new record first
            *stateMask |= 0x08; // [CHOSEN, not recovered] literal spelling of mask bit
    }
}

 
 
 
IBase* PlayerControlObjectNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:43562 */ {
    if (outer)
        return 0;
    PlayerControlObjectNetworkable* self = new PlayerControlObjectNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
PlayerControlObjectNetworkable::PlayerControlObjectNetworkable()
/* RECON: unverified */ {
    m_refCount = 1;                                   
    m_records  = 0;                                   
}

 
 
 
PlayerControlObjectNetworkable::~PlayerControlObjectNetworkable()
{
    if (m_records)
        delete[] m_records;
}

 
void  PlayerControlObjectNetworkable::addRef() { ++m_refCount; }
int   PlayerControlObjectNetworkable::getRef() { return m_refCount; }
int   PlayerControlObjectNetworkable::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

 
void* PlayerControlObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:54663 */ {
    void* result = static_cast<io::INetworkable*>(const_cast<PlayerControlObjectNetworkable*>(this));
    if (iid != IID_IBase && iid != io::IID_INetworkable)
    {
        result = 0;
        if (iid == io::IID_INetworkableObject)
            result = static_cast<io::INetworkableObject*>(const_cast<PlayerControlObjectNetworkable*>(this));
    }
    return result;
}

 
 
 
 
bool PlayerControlObjectNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    Record* ring = new Record[4];
    m_records = ring;
    if (!ring)
        return false;
    m_next = 0;                                                                   
    return true;
}

 
 
 
namespace {
unsigned int bitsToHold(unsigned int n)               
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while ((1u << (bits & 31u)) - 1u < n);
    return bits;
}

void writeRangedBits(io::BitStream& stream, unsigned int value,
                     unsigned int lower, unsigned int upper)
/* RECON: unverified */ {
    if (value > upper)
    {
        stream.setError(4);                           
        Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
            << "(fatal error) Value out of bounds val: " << value
            << " lower " << lower
            << " upper: " << upper;
        return;                                       
    }
    int scratch = static_cast<int>(value);
    stream.writeBits(&scratch, bitsToHold(upper + 1));
}
}  

 
 
 
bool PlayerControlObjectNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData* baseline,
                                                  unsigned int stateMask, int precision)
/* RECON: different 33:23653 */ {
     
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }

    if (!pco->getOwnCameras()->empty())
    {
        m_updateStartBitPos = stream.getBitPosition();                            
        m_next = m_head;                                                          

        unsigned int mask = stateMask;
        stream.writeBits(&mask, 4);

        const Record& rec = m_records[m_next];
        if (stateMask & 0x01)
            writeRangedBits(stream, static_cast<unsigned int>(rec.weaponIndex[0] + 1), 0, 8);
        if (stateMask & 0x02)
            writeRangedBits(stream, static_cast<unsigned int>(rec.weaponIndex[1] + 1), 0, 8);
        if (stateMask & 0x04)
            writeRangedBits(stream, static_cast<unsigned int>(rec.weaponIndex[2] + 1), 0, 8);
        if (stateMask & 0x08)
        {
            if (rec.isDucking)
            {
                unsigned int one = 1;
                stream.writeBits(&one, 1);
            }
            else
            {
                unsigned int zero = 0;
                stream.writeBits(&zero, 1);
            }
        }

        if (stream.hasError())
        {
            stream.clearError();
            return false;
        }
        m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
        return true;
    }

     
    io::BSPosition mark;
    if (stream.m_readWriteSwitch == 1)
    {
        mark.m_readWriteSwitch = 1;
        mark.m_position        = stream.m_readBitPos;
    }
    else
    {
        mark.m_readWriteSwitch = stream.m_readWriteSwitch;
        mark.m_position        = stream.m_bitPos;
    }
    stream.skipBits(11);                                                          
    const unsigned int payloadStart = stream.getBitPosition();

    if (pco->isChildSoldierActive())
    {
        world::IObject* const occupant = pco->getOccupingObject();
        io::INetworkable* const networkable = occupant->getNetworkable();
        if (!networkable->getNetUpdate(stream, baseline, stateMask, precision))
            return false;                             
    }

    const unsigned int payloadBits = stream.getBitPosition() - payloadStart;
    if (payloadBits > 0x7FF)
        std::abort();                                 

    stream.setWritePosition(mark);
    unsigned int length = payloadBits;
    stream.writeBits(&length, 11);
    if (stream.m_canResetWritePosition)
    {
        stream.m_canResetWritePosition = false;
        stream.setPosition(*reinterpret_cast<io::BSPosition*>(&stream.m_dword24));
    }
    else
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
            << formatString("Call to resetWritePosition without prior call to setPosition");
    }
    return true;
}

 
 
void PlayerControlObjectNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                                  bool ghostActive, io::BaseLineData* baseline,
                                                  int precision)
/* RECON: different 33:56155 */ {
     
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }

    if (!pco->getOwnCameras()->empty())
    {
        unsigned int mask = 0;
        makeRoomForNextUpdate(ghostActive);                                       
        if (m_prev != m_next)
            m_records[m_next] = m_records[m_prev];                                
        m_records[m_next].time = updateTime;
        m_updateStartBitPos = stream.getBitPosition();                            

        stream.readBits(&mask, 4);
        if (stream.hasError())
        {
             
            Debug(DEBUGTYPE_6, "Game/Objects/Networkables/PlayerControlObjectNetworkable.cpp", 219,
                  __FUNCTION__)
                << formatString("error reading data");
            stream.clearError();
            return;
        }

        Record& rec = m_records[m_next];
        for (int slot = 0; slot < 3; ++slot)
        {
            if (mask & (1u << slot))
            {
                unsigned int value = 0;
                stream.readBits(&value, bitsToHold(9));                           
                rec.weaponIndex[slot] = static_cast<int>(value) - 1;
            }
        }
        if (mask & 0x08)
        {
            unsigned int ducking = 0;
            stream.readBits(&ducking, 1);
            rec.isDucking = (ducking == 1);
        }

        m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

        if (stream.hasError())
        {
             
            Debug(DEBUGTYPE_6, "Game/Objects/Networkables/PlayerControlObjectNetworkable.cpp", 229,
                  __FUNCTION__)
                << formatString("error reading data");
            stream.clearError();
        }
        else if (io::StatePrecisionFull == precision || pco->getOccupingPlayer())
        {
            for (int slot = 0; slot < 3; ++slot)
            {
                if ((mask & (1u << slot)) && rec.weaponIndex[slot] != -1)
                {
                    const std::vector<world::IObject*>& weapons =
                        *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(slot));
                    pco->setActiveWeapon(weapons[rec.weaponIndex[slot]], slot);
                }
            }
            if (mask & 0x08)
                pco->setIsDucking(rec.isDucking);
        }
        return;
    }

     
    unsigned int length = 0;
    stream.readBits(&length, 11);
    if (length)
    {
        if (pco->isChildSoldierActive())
        {
            world::IObject* const occupant = pco->getOccupingObject();
            io::INetworkable* const networkable = occupant->getNetworkable();
            networkable->setNetUpdate(stream, updateTime, ghostActive, baseline, precision);
        }
        else
        {
            stream.skipBits(length);                  
        }
    }
}

 
 
unsigned int PlayerControlObjectNetworkable::getMinimumBitSize() const
{
    return 8;
}

 
 
unsigned int PlayerControlObjectNetworkable::getGhostStateMask() const
{
    return 0xFFFFFFFFu;
}

 
void PlayerControlObjectNetworkable::predict(float)
{
}

}  
}  
