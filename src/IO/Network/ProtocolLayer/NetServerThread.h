#line 1 "IO/Network/ProtocolLayer/NetServerThread.h"
 
 

#ifndef IO_NETWORK_PROTOCOLLAYER_NETSERVERTHREAD_H     
#define IO_NETWORK_PROTOCOLLAYER_NETSERVERTHREAD_H

#include "../../../Core/Thread.h"

namespace dice {
namespace hfe {
namespace io {

class NetServer;

class NetServerThread : public Thread
{
public:
    explicit NetServerThread(NetServer* server);
    virtual ~NetServerThread();

     
    virtual void run();

private:
      NetServer* m_netServer;
};

}  
}  
}  

#endif  
