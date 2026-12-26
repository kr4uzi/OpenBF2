/* RECON: partial 33:422 */ #line 1 "Game/GameEvents/RankEvent.cpp"
#include <iostream>
#line 1
#include "RankEvent.h"

#include "../IGameLogic.h"                        
#include "../Objects/IPlayer.h"                   
#include "../../Core/Debug.h"                     
#include "../../Core/EventManager.h"              
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     
#include "../../Scene/Object/PlayerScoreData.h"   

namespace dice {
namespace hfe {

extern const int GERank;

namespace {

 
 
const unsigned int NOTIFY_RANK = 0x26u;

 
 
const int RANK_TYPE_PROMOTION = 1;

 
 
unsigned int bitsToHold(unsigned int highest)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < highest);
    return bits;
}

void writeRangedBits(io::BitStream* stream, unsigned int value,
                     unsigned int lower, unsigned int upper)
/* RECON: unverified */ {
    if (value > upper)
    {
        stream->setError(4);                      
        Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
            << "(fatal error) Value out of bounds val: " << value
            << " lower " << lower
            << " upper: " << upper;
        return;                                   
    }

    int scratch = static_cast<int>(value);
    stream->writeBits(&scratch, bitsToHold(upper + 1));
}
}  

 
 
RankEvent::RankEvent(RankEventTypes type, unsigned int newRank,
                     unsigned int field14, int playerId)
    : GameEvent()
    , m_rankType(static_cast<int>(type))                      
    , m_newRank(newRank)                                      
    , m_field14(field14)                                      
    , m_playerId(playerId)                                    
{
    if (gameLogic->isServer() && world::playerManager->getLocalHumanPlayer())    
        executeClient();
}

bool RankEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:38134 */ {
    int rankType = 0;
    stream->readBits(&rankType, bitsToHold(2));
    m_rankType = rankType;

    int newRank = 0;
    stream->readBits(&newRank, bitsToHold(32));
    m_newRank = static_cast<unsigned int>(newRank - 1);        

    int field14 = 0;
    stream->readBits(&field14, 32);
    m_field14 = static_cast<unsigned int>(field14);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
bool RankEvent::serialize(io::BitStream* stream)
/* RECON: different 33:31712 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int rankType = m_rankType;
    stream->writeBits(&rankType, bitsToHold(2));

    writeRangedBits(stream, m_newRank + 1u, 0u, 31u);          

    int field14 = static_cast<int>(m_field14);
    stream->writeBits(&field14, 32);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
void RankEvent::executeClient()
/* RECON: different 33:21137 */ {
    if (m_rankType != RANK_TYPE_PROMOTION)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/RankEvent.cpp", 102, "")
            << m_rankType << " is an unknown type.";          
        return;
    }

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;

    world::PlayerScoreData* scoreData = player->getScoreData();                    
    scoreData->setRank(m_newRank, player);

    eventManager->postEvent(ECHud, NOTIFY_RANK, player, 0.0f);                     
}

 
static int stub_6(int*) /* RECON: stub 33:21137 */ { int a[40]; a[0] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
bool RankEvent::executeServer(int  )
{
    Debug(DEBUGTYPE_6, "Game/GameEvents/RankEvent.cpp", 112, "")
        << "Server shouldnt get rankevents from outside.";
    return true;
}

 
 
 
int RankEvent::getType() const
{
    return GERank;
}

}  
}  
