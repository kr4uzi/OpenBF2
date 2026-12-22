/* RECON: partial 33:207 */ #line 1 "Game/GameEvents/ContentCheckEvent.cpp"
#include "ContentCheckEvent.h"

#include <cstring>                                

#include "../IGame.h"                             
#include "../IGameServer.h"                       
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
const int GEContentCheck = 46;

 
}  

 
 
 
ContentCheckEvent::ContentCheckEvent(const io::ChecksumContext* context)
    : GameEvent()
{
    memcpy(m_miscHash,    context->getMiscHash(),    HASH_SIZE);    
    memcpy(m_archiveHash, context->getArchiveHash(), HASH_SIZE);    
    memcpy(m_levelHash,   context->getLevelHash(),   HASH_SIZE);    
}

 
 
ContentCheckEvent::ContentCheckEvent()
    : GameEvent()
/* RECON: unverified */ {
    memset(m_miscHash,    0, HASH_SIZE);
    memset(m_archiveHash, 0, HASH_SIZE);
    memset(m_levelHash,   0, HASH_SIZE);
}

int ContentCheckEvent::getType() const
/* RECON: different 33:21144 */ {
    return GEContentCheck;
}

 
 
bool ContentCheckEvent::executeServer(int connectionId)
/* RECON: unverified 33:37499 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    server->onContentCheckEvent(connectionId, m_miscHash, m_archiveHash, m_levelHash);    
    return true;
}

 
 
 
bool ContentCheckEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:11013 */ {
    stream->readBits(m_miscHash,    HASH_SIZE * 8);
    stream->readBits(m_archiveHash, HASH_SIZE * 8);
    stream->readBits(m_levelHash,   HASH_SIZE * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool ContentCheckEvent::serialize(io::BitStream* stream)
/* RECON: different 33:49591 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(m_miscHash,    HASH_SIZE * 8);
    stream->writeBits(m_archiveHash, HASH_SIZE * 8);
    stream->writeBits(m_levelHash,   HASH_SIZE * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
