#line 1 "IO/Network/NetworkableBase.h"
 
 
 

#ifndef IO_NETWORK_NETWORKABLEBASE_H      
#define IO_NETWORK_NETWORKABLEBASE_H

#include "INetworkable.h"

namespace dice {
namespace hfe {
namespace io {

 
 
class NetworkableBase : public INetworkable
{
public:
    NetworkableBase();
    virtual ~NetworkableBase();

    virtual void reset();                    

     
     
    bool makeRoomForNextUpdate(bool ghostActive);

     
     
    virtual unsigned int getGhostStateMask() const;       
    virtual bool         getBaseLine(BaseLineData&);      

protected:
      bool m_forceFullUpdate;       
      int  m_unknown20;             
      int  m_count;                 
      int  m_head;                  
      int  m_tail;                  
      unsigned int m_updateStartBitPos;    
                                              
                                              
                                              
                                              
                                              
                                              
      int  m_prev;                  
      int  m_next;                  
};

}  
}  
}  

#endif
