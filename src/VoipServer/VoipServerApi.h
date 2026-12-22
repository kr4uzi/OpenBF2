#line 1 "VoipServer/VoipServerApi.h"
 
 
 
 
 
 
 
 
 

#ifndef BF2_VOIPSERVER_VOIPSERVERAPI_H    
#define BF2_VOIPSERVER_VOIPSERVERAPI_H

#include <string>
#include <vector>

#include "../Core/Mutex.h"
#include "VoipResult.h"

namespace dice { namespace hfe { namespace io { class SocketManager; } } }

namespace BF2VoipServer {

class CBF2VoipServerInstance;

 
 
class CBF2VoipServer
{
public:
    CBF2VoipServer();
    ~CBF2VoipServer();

     
     
    VOIP::VRESULT Initialize(bool local);

     
     
     
    VOIP::VRESULT CreateInstance(unsigned int port, std::string password, int& outId);

     
    VOIP::VRESULT Update();

     
     
    VOIP::VRESULT Shutdown();

    bool IsRunning();

    unsigned int getNumInstances();

     
    CBF2VoipServerInstance* getInstance(unsigned int index);

     
    VOIP::VRESULT ReleaseInstance(int id);

     
    VOIP::VRESULT ReleaseAllInstances();

private:
    bool mRunning;                                           
    dice::hfe::io::SocketManager* mSocketManager;            
    dice::hfe::Mutex mMutex;                                 
    std::vector<CBF2VoipServerInstance*> mInstances;         
    unsigned int mNextInstanceId;                            
};

}  

#endif  
