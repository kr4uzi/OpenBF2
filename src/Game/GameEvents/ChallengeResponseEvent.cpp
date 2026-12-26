/* RECON: partial */ #line 1 "Game/GameEvents/ChallengeEvent.cpp"
#include "ChallengeResponseEvent.h"

#include <cstring>                                

#include "../IGame.h"                             
#include "../IGameServer.h"                       
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
const int GEChallengeResponse = 2;
}  

 
 
ChallengeResponseEvent::ChallengeResponseEvent(char* response, unsigned int field58)
    : GameEvent()
/* RECON: different 33:19788 33:22391 */ {
    memset(m_response, 0, RESPONSE_SIZE);
    memcpy(m_response, response, RESPONSE_SIZE);
    m_field58 = field58;                                      
     
}

 
 
ChallengeResponseEvent::ChallengeResponseEvent()
    : GameEvent()
    , m_field58(0)
    , m_netVersion(0)
    , m_gameId(0)
/* RECON: unverified */ {
    memset(m_response, 0, RESPONSE_SIZE);
}

int ChallengeResponseEvent::getType() const
/* RECON: different 33:20614 */ {
    return GEChallengeResponse;
}

 
 
 
 
bool ChallengeResponseEvent::executeServer(int connectionId)
{
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    server->challengeResponse(connectionId, this);            
    return true;
}

 
 
bool ChallengeResponseEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:14976 */ {
    memset(m_response, 0, RESPONSE_SIZE);

    stream->readBits(m_response, RESPONSE_SIZE * 8);

    int field58 = 0;
    stream->readBits(&field58, 32);
    m_field58 = static_cast<unsigned int>(field58);

    int netVersion = 0;
    stream->readBits(&netVersion, 32);
    m_netVersion = static_cast<unsigned int>(netVersion);

    int negative = 0;
    stream->readBits(&negative, 1);

    int magnitude = 0;
    stream->readBits(&magnitude, 31);
    m_gameId = (negative == 1) ? -magnitude : magnitude;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool ChallengeResponseEvent::serialize(io::BitStream* stream)
/* RECON: different 33:55007 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(m_response, RESPONSE_SIZE * 8);

    int field58 = static_cast<int>(m_field58);
    stream->writeBits(&field58, 32);

    int netVersion = static_cast<int>(m_netVersion);
    stream->writeBits(&netVersion, 32);

    if (m_gameId < 0)
    {
        int negative = 1;
        stream->writeBits(&negative, 1);
        int magnitude = -m_gameId;                            
        stream->writeBits(&magnitude, 31);
    }
    else
    {
        int negative = 0;
        stream->writeBits(&negative, 1);
        int magnitude = m_gameId;
        stream->writeBits(&magnitude, 31);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
