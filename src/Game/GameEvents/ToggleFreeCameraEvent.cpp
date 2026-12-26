/* RECON: partial 33:513 */ #line 1 "Game/GameEvents/ToggleFreeCameraEvent.cpp"
#include <iostream>
#line 1
#include "ToggleFreeCameraEvent.h"

#include "../Common/IClientConnection.h"           
#include "../IGame.h"                             
#include "../IGameServer.h"                       
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
}
int GEToggleFreeCamera = 40;
namespace {
}  

int ToggleFreeCameraEvent::getType() const
{
    return GEToggleFreeCamera;
}

 
 
void ToggleFreeCameraEvent::executeClient()
/* RECON: different 33:28327 */ {
}

 
 
bool ToggleFreeCameraEvent::executeServer(int connectionId)
{
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    IClientConnection* connection = server->getConnection(connectionId);         
    if (!connection)
        return false;

    world::IPlayer* player = connection->getPlayer();                            
    if (!player)
        return false;

    server->toggleFreeCamera(player);                                            
    return true;
}

 
bool ToggleFreeCameraEvent::deSerialize(io::BitStream* stream)
{
    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
bool ToggleFreeCameraEvent::serialize(io::BitStream* stream)
/* RECON: different 33:16802 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
