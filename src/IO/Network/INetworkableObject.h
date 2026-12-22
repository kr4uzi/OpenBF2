/* RECON: partial */ #line 1 "IO/Network/INetworkableObject.h"
 
 
 
 
 

#ifndef IO_NETWORK_INETWORKABLEOBJECT_H      
#define IO_NETWORK_INETWORKABLEOBJECT_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world { class IObject; }
namespace io {

class INetworkableObject : public ::dice::hfe::IBase
{
public:
    virtual void setOwnerID(int ownerId) { m_ownerId = ownerId; }    
    virtual void predict(float dt) = 0;                              

      int             m_ownerId;       
      world::IObject* m_object;        
                                                 
};

 
class NetworkableObjectBase : public INetworkableObject
{
public:
    NetworkableObjectBase()
    /* RECON: unverified */ {
        m_ownerId = -1;
        m_object  = 0;
        m_dword0C = 0;
        m_dword10 = -1;
    }
     
     
      int m_dword0C;       
      int m_dword10;       
};

}  
}  
}  

#endif  
