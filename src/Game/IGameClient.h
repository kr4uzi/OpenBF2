#line 1 "Game/IGameClient.h"
 
 
 
 

#ifndef GAME_IGAMECLIENT_H      
#define GAME_IGAMECLIENT_H

#include <string>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

class ChallengeEvent;                               
class DemoRecorder;                                 
class IClientConnection;                            
namespace io {
    class  BitStream;
    struct ConnectionStatus;                        
}

class IGameClient : public IBase
{
public:
     
    virtual bool handleControlObjectState(io::BitStream* stream, unsigned short networkableId,
                                          int actionBufferEntries, unsigned int tick, float period) = 0;
     
    virtual bool playDemo(DemoRecorder* recorder) = 0;
     
    virtual void handleChallenge(ChallengeEvent* event) = 0;
     
     
    virtual int  joinServer(const std::string& address, int port, const std::string& password,
                            float timeoutSeconds, bool punkBuster) = 0;
     
    virtual IClientConnection* getConnection() = 0;
     
    virtual bool createObject(unsigned int templateId, unsigned short networkableId,
                              const Vec3* position, const Vec3* rotation) = 0;
     
    virtual bool createKit(unsigned int templateId, unsigned short networkableId,
                           unsigned int creationIndex, int unlockLevel,
                           const Vec3* position, const Vec3& rotation) = 0;
     
    virtual bool destroyPlayer(int playerId) = 0;
     
    virtual bool destroyObject(unsigned short networkableId) = 0;
     
    virtual bool enterVehicle(int playerId, unsigned short networkableId, bool setAsDefaultVehicle) = 0;
     
    virtual bool exitVehicle(int playerId, bool field0D) = 0;
     
    virtual bool getConnectionStatus(io::ConnectionStatus& out) = 0;
     
    virtual std::string getServerAddress() = 0;
     
    virtual void slot44(int) = 0;
     
    virtual void restartDemo() = 0;
     
    virtual void demoSwitchPlayer(bool next) = 0;
     
     
    virtual void demoNextCamera() = 0;
    virtual int  demoGetCurrentPlayerId() = 0;
    virtual bool demoIsFreeFlying() = 0;
     
    virtual void togglePause() = 0;
     
    virtual void setPause(bool paused) = 0;
     
    virtual bool getPause() = 0;
     
    virtual bool isDemoAtEnd() = 0;
     
     
    virtual void addDemoBookmark(const std::string& url, const std::string& mapName) = 0;
     
    virtual bool getDisconnectRequested() = 0;
     
     
    virtual bool getIsReady() = 0;
     
    virtual std::string getServerAddressCopy() = 0;
     
     
    virtual void sendUDPPacket(const char* address, unsigned short port, void* data, int size) = 0;
};

}  
}  

#endif  
