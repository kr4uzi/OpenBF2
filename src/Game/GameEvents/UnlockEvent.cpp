/* RECON: partial 33:528 */ #line 1 "Game/GameEvents/UnlockEvent.cpp"
#include <iostream>
#line 1
#include "UnlockEvent.h" // [CHOSEN, not recovered] retained event declaration include

#include "../Objects/IPlayer.h" // [CHOSEN, not recovered] retained player interface include
#include "../../Core/Debug.h" // [CHOSEN, not recovered] guessed engine assertion header
#include "../../Core/EventManager.h" // [CHOSEN, not recovered] retained event manager include
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h" // [CHOSEN, not recovered] retained player manager include

namespace dice {
namespace hfe {

namespace {
 
const int GEUnlock = 42;

 
const unsigned int NOTIFY_UNLOCK = 0x1Fu; // [CHOSEN, not recovered] event value known, name retained

 
const int UNLOCK_SLOTS = 2; // [CHOSEN, not recovered] slot count known, name retained
const int UNLOCK_KITS  = 7; // [CHOSEN, not recovered] kit count known, name retained

 
 
unsigned int bitsToHold(unsigned int highest)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < highest);
    return bits;
}
}  

 
 
UnlockEvent::UnlockEvent()
    : GameEvent()
    , m_unlockType(0)
    , m_playerId(0)
/* RECON: unverified */ {
    for (int slot = 0; slot < UNLOCK_SLOTS; ++slot)
        for (int kit = 0; kit < UNLOCK_KITS; ++kit)
            m_unlocks[slot][kit] = 0;
}

 
 
UnlockEvent::UnlockEvent(UnlockEventTypes type, int playerId, std::map<int, int>* unlocks)
    : GameEvent()
    , m_unlockType(static_cast<int>(type))                    
    , m_playerId(playerId)                                    
{
    for (int slot = 0; slot < UNLOCK_SLOTS; ++slot)
        for (int kit = 0; kit < UNLOCK_KITS; ++kit)
            m_unlocks[slot][kit] = unlocks[slot][kit];         
}

int UnlockEvent::getType() const
/* RECON: different 33:55263 */ {
    return GEUnlock;
}

 
 
void UnlockEvent::executeClient() // [CHOSEN, not recovered] shared interface currently requires void
/* RECON: different 33:27090 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId); // [CHOSEN, not recovered] retained local name and initialization
    BF_ASSERT(player); // [CHOSEN, not recovered] removed diagnostic, text guessed

    std::map<int, int> unlocks[UNLOCK_SLOTS]; // [CHOSEN, not recovered] retained array name and bound spelling
    for (int slot = 0; slot < UNLOCK_SLOTS; ++slot) // [CHOSEN, not recovered] retained outer loop form and name
        for (int kit = 0; kit < UNLOCK_KITS; ++kit) // [CHOSEN, not recovered] retained inner loop form and name
            unlocks[slot][kit] = m_unlocks[slot][kit]; // [CHOSEN, not recovered] retained subscript assignment form

    player->setUnlocks(unlocks); // [CHOSEN, not recovered] retained local names at call

    eventManager->postEvent(ECHud, NOTIFY_UNLOCK, 0, 0.0f); // [CHOSEN, not recovered] retained argument spellings for known values
}

 
bool UnlockEvent::executeServer(int  )
{
    return true;
}

 
bool UnlockEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:10739 */ {
    int unlockType = 0;
    stream->readBits(&unlockType, bitsToHold(2));
    m_unlockType = unlockType;

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    for (int slot = 0; slot < UNLOCK_SLOTS; ++slot)
    {
        for (int kit = 0; kit < UNLOCK_KITS; ++kit)
        {
            int level = 0;
            stream->readBits(&level, 4);
            m_unlocks[slot][kit] = level;
        }
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool UnlockEvent::serialize(io::BitStream* stream)
/* RECON: different 33:19416 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int unlockType = m_unlockType;
    stream->writeBits(&unlockType, bitsToHold(2));

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    for (int slot = 0; slot < UNLOCK_SLOTS; ++slot)
    {
        for (int kit = 0; kit < UNLOCK_KITS; ++kit)
        {
            int level = m_unlocks[slot][kit];
            stream->writeBits(&level, 4);
        }
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
