#line 1 "IO/Network/INetworkable.h"
 
 

#ifndef IO_NETWORK_INETWORKABLE_H      
#define IO_NETWORK_INETWORKABLE_H

#include "../../Core/IBase.h"
#include "UpdateInterval.h"

namespace dice {
namespace hfe {
namespace io {

 
class INetworkableObject;    
class INetworkableInfo;      
struct BaseLineData;         
class BitStream;

 
class INetworkable : public ::dice::hfe::IBase
{
public:
    INetworkable();
    virtual ~INetworkable();                               

    virtual bool init(void*) = 0;                          
    virtual void reset();                                  
    virtual void addedToManager();                         
    virtual void removedFromManager();                     
    virtual unsigned int getGhostStateMask() const = 0;    
    virtual void updateStateMask(unsigned int*) = 0;       
    virtual bool getNetUpdate(BitStream&, BaseLineData*,
                              unsigned int stateMask, int precision) = 0;      
    virtual void setNetUpdate(BitStream&, float updateTime, bool ghostActive,
                              BaseLineData*, int precision) = 0;               
    virtual bool getBaseLine(BaseLineData&) = 0;           
    virtual void setGhostActive(bool);                     
    virtual unsigned int getMinimumBitSize() const;        
    virtual UpdateInterval getAverageUpdateDeltaTime() const;       

     
    void setNetworkableInfo(INetworkableInfo* info);

 
public:
      unsigned short m_networkableId;    
 
      INetworkableInfo* m_networkableInfo;  
     
public:
      bool           m_ghostActive;      
protected:
 
public:
      float          m_basePriority;  
     
public:
      bool           m_isInNetwork;      
public:                                            
      INetworkableObject* m_networkableObject;   
};

}  
}  
}  

#endif
