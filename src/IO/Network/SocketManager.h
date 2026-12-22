#line 1 "IO/Network/SocketManager.h"
 

#ifndef IO_NETWORK_SOCKETMANAGER_H      
#define IO_NETWORK_SOCKETMANAGER_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace io {

class ISocket;

class SocketManager
{
public:
    SocketManager();                                         

     
    virtual bool init();                                     
    virtual void close();                                    
    virtual std::string getHostName();                       
     
    virtual ISocket* connect(const std::string& address, bool);  
     
     
     
    virtual ISocket* listen(const std::string& addressAndPort, bool);    
    virtual ISocket* createSocket();                         
    virtual bool isInitialized();                            
    virtual bool isLinkActive();                             
    virtual void sleep(std::vector<ISocket*>& sockets, float seconds);   

    virtual ~SocketManager();                                

     
};

 
extern SocketManager* socketManager;

 
SocketManager* setSocketManager();
 
void shutdownSocketManager();

}  
}  
}  

#endif  
