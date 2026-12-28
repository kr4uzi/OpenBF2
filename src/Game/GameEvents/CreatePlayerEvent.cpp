/* RECON: partial 33:225 */ #line 1 "Game/GameEvents/CreatePlayerEvent.cpp"
#include <iostream>
#line 1
#include "CreatePlayerEvent.h"

#include <algorithm>
#include <cstring>                            
#include "../Objects/IPlayer.h"
#include "../Common/GameEvent.h"              
#include "../IGame.h"                         
#include "../../Core/Ids.h"                   
#include "../../IO/BitStream.h"               
#include "../../Scene/Object/PlayerManager.h"  
#include "../../Core/Debug.h"                  
#include "../IGameClient.h"                   
#include "../Common/IClientConnection.h"      
#include "../../IO/Network/INetworkable.h"
#include "../../IO/Network/NetworkManager.h"   

#include <string>

namespace dice {
namespace hfe {

 
const int GECreatePlayer = 5;

static inline int minLength(int limit, int length)
/* RECON: unverified */ {
    return limit > length ? length : limit;
}

 
CreatePlayerEvent::CreatePlayerEvent()
    : m_teamId(0)
    , m_spawnGroupId(0)
    , m_isRemote(false)
    , m_isAIPlayer(false)
    , m_playerId(0)
    , m_pad31(0)
    , m_playerNetId(0)
    , m_word34(0)
    , m_pad36(0)
/* RECON: unverified */ {
    std::memset(m_playerName, 0, sizeof(m_playerName));
}

CreatePlayerEvent::CreatePlayerEvent(world::IPlayer* player, bool isRemote)
    : GameEvent()
{
     
     
    int limit = minLength(31, (int)player->getName().size());

    int i = 0;
    for (; i < limit; ++i)
        m_playerName[i] = player->getName()[i];
    m_playerName[i] = 0;

     
    m_playerId     = (unsigned char)player->getId();                         
     
     
     
    m_playerNetId  = player->getNetworkable()->m_networkableId;              
    m_teamId       = (unsigned char)player->getTeam();                       
    m_spawnGroupId = (unsigned char)player->getSpawnGroup();                 
    m_isRemote     = isRemote;
    m_word34       = 0;
    m_isAIPlayer   = player->getIsAIPlayer();                                
}

 
 
void CreatePlayerEvent::logInfo(bool, int) const
/* RECON: unverified */ {
    if (world::playerManager)
        world::playerManager->getPlayerFromId(m_playerId);    
}

 
 
 
bool CreatePlayerEvent::deSerialize(io::BitStream* stream)
{
    m_teamId = stream->readUnsigned(3);
    m_spawnGroupId = stream->readUnsigned(4);
    m_isRemote = stream->readBool();
    m_playerId = stream->readUnsigned(8);

    int playerNetId = 0;
    stream->readBits(&playerNetId, 16);
    m_playerNetId = static_cast<unsigned short>(playerNetId);

    int word34 = 0;
    stream->readBits(&word34, 16);
    m_word34 = static_cast<unsigned short>(word34);

    int isAIPlayer = 0;
    stream->readBits(&isAIPlayer, 1);
    m_isAIPlayer = (isAIPlayer == 1);

    stream->readBits(m_playerName, 256);         

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool CreatePlayerEvent::serialize(io::BitStream* stream)
/* RECON: different 33:63786 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int teamId = m_teamId;
    stream->writeBits(&teamId, 3);

    int spawnGroupId = m_spawnGroupId;
    stream->writeBits(&spawnGroupId, 4);

    if (m_isRemote) { int one = 1; stream->writeBits(&one,  1); }
    else            { int zero = 0; stream->writeBits(&zero, 1); }

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int playerNetId = m_playerNetId;
    stream->writeBits(&playerNetId, 16);

    int word34 = m_word34;
    stream->writeBits(&word34, 16);

    int aiTrue = 1, aiFalse = 0;                 
    int* aiSlot = m_isAIPlayer ? &aiTrue : &aiFalse;
    stream->writeBits(aiSlot, 1);

    stream->writeBits(m_playerName, 256);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
 
void CreatePlayerEvent::executeClient()
/* RECON: different 33:58125 */ {
    IGameClient* const client = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (!client)
        return;                                           

    IClientConnection* const connection = client->getConnection();           
    if (!connection)
        return;                                           

    std::string name(m_playerName);                       
    world::IPlayer* const player =
        world::playerManager->createPlayer(world::CID_Player, name, m_playerId);    
    if (!player)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/CreatePlayerEvent.cpp", 157, "")
            << "Failed to create requested player";
        return;                                           
    }

    if (m_isRemote)
    {
        player->setIsRemote(true);                        
        player->setIsAIPlayer(m_isAIPlayer);              
    }
    else
    {
        world::playerManager->setLocalHumanPlayer(player);    
        player->setSpawnGroup(0);                         
        player->setIsRemote(false);
        connection->setPlayer(player);                    
        world::playerManager->setLocalHumanPlayer(player);    
    }

    player->setTeam(m_teamId, false);                     
    player->setSpawnGroup(0);                             

    io::INetworkable* const networkable =
        static_cast<io::INetworkable*>(player->queryInterface(io::IID_INetworkable));    
    io::networkManager->addNetworkable(networkable, m_playerNetId);
}

int CreatePlayerEvent::getType() const
/* RECON: different 33:27840 */ {
    return GECreatePlayer;
}

}  
}  
