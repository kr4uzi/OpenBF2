/* RECON: partial 33:165 */ #line 1 "Game/GameEvents/ChallengeEvent.cpp"
#include <iostream>
#line 1
#include "ChallengeEvent.h"

#include <cstring>                                

#include "../IGame.h"                             
#include "../IGameClient.h"
#include "../../Core/Debug.h"                     
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
const int GEChallenge = 1;

inline size_t minimum(size_t a, size_t b)
/* RECON: unverified */ {
    return a < b ? a : b;
}

}  

 
ChallengeEvent::ChallengeEvent(const char* challengeString, const std::string& modName)
    : GameEvent()
{
    memset(m_challengeString, 0, CHALLENGE_SIZE + 1);

    for (int i = 0; i < CHALLENGE_SIZE; ++i)
        m_challengeString[i] = challengeString[i];

    if (modName.size() > static_cast<std::string::size_type>(MAX_MOD_NAME_LENGTH))
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/ChallengeEvent.cpp", 44, "")
            << "modName to long " << modName;    
    }

     
    m_modNameLength = minimum(strlen(modName.c_str()), MAX_MOD_NAME_LENGTH);
    strncpy(m_modName, modName.c_str(), m_modNameLength);
    m_modName[m_modNameLength] = '\0';
}

 
 
ChallengeEvent::ChallengeEvent()
    : GameEvent()
/* RECON: unverified */ {
    m_challengeString[CHALLENGE_SIZE] = '\0';
    memset(m_challengeString, 0, CHALLENGE_SIZE);
    memset(m_modName, 0, MOD_NAME_BUFFER_SIZE);
}

int ChallengeEvent::getType() const
/* RECON: different 33:23747 */ {
    return GEChallenge;
}

 
void ChallengeEvent::executeClient()
/* RECON: different 33:62070 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->handleChallenge(this);
}

 
 
 
 
bool ChallengeEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:62838 */ {
    memset(m_challengeString, 0, CHALLENGE_SIZE + 1);

    stream->readBits(m_challengeString, CHALLENGE_SIZE * 8);

    int length = 0;
    stream->readBits(&length, 8);

    m_modNameLength = length;
    stream->readBits(m_modName, (length & 0xFF) * 8);
    m_modName[m_modNameLength] = '\0';

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool ChallengeEvent::serialize(io::BitStream* stream)
/* RECON: different 33:24534 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(m_challengeString, CHALLENGE_SIZE * 8);

    int length = m_modNameLength;
    stream->writeBits(&length, 8);

    stream->writeBits(m_modName, static_cast<unsigned int>(m_modNameLength) * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  

/* RECON: second source of this file record */ #include "Game/GameEvents/ChallengeResponseEvent.cpp"
/* RECON: missing 33:57451 dice::hfe::GameEvent::executeClient */
/* RECON: missing 33:60647 dice::hfe::GameEvent::executeServer */
