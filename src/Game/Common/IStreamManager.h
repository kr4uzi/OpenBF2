/* RECON: partial */ #line 1 "Game/Common/IStreamManager.h"
 
 
 
 
 

#ifndef GAME_COMMON_ISTREAMMANAGER_H           
#define GAME_COMMON_ISTREAMMANAGER_H

#include "../../Core/IBase.h"
#include <cstddef>

namespace dice {
namespace hfe {

namespace io { class BitStream; }
struct PacketStatus;                           

class IStreamManager : public IBase
{
public:
     
     
     
     
    int getReadBits() const /* RECON: unverified */ { return m_readBits; }
    int getWriteBits() const /* RECON: unverified */ { return m_writeBits; }
    void setReadBits(int bits) /* RECON: unverified */ { m_readBits = bits; }
    void setWriteBits(int bits) /* RECON: unverified */ { m_writeBits = bits; }

    int m_readBits;   
    int m_writeBits;  

     
     
    virtual int  getStreamManagerId() const                                       = 0;   
    virtual void setStreamManagerId(int id)                                       = 0;   

     
     
    virtual bool processReceivedPacket(io::BitStream* stream)                     = 0;   

     
     
     
    virtual void handlePacketStatus(PacketStatus& status, bool& delivered)        = 0;   

     
    virtual unsigned int transmit(io::BitStream* stream, PacketStatus& status,
                          unsigned int budget)                                    = 0;   

    virtual void setConnectionId(int connectionId)                                = 0;   
    virtual int  getConnectionId()                                                = 0;   

     
     
    virtual int  getError()                                                       = 0;   

protected:
     
     
     
    ~IStreamManager() /* RECON: unverified */ {}
};

#if defined(_WIN64) || defined(__LP64__)
 
 
 
 



#else



#endif



}  
}  

#endif  
