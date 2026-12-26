#line 1 "Game/Common/PlayerActionManager.h"
 
 
 
 

#ifndef GAME_COMMON_PLAYERACTIONMANAGER_H      
#define GAME_COMMON_PLAYERACTIONMANAGER_H

#include "IStreamManager.h"
#include "PlayerAction.h"

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

class PlayerActionManager : public IStreamManager
{
public:
    PlayerActionManager();
    virtual ~PlayerActionManager();

     
    virtual void  addRef();                                       
    virtual int   getRef();                                       
    virtual int   release();                                      
    virtual void* queryInterface(unsigned int iid) const;         

     
    virtual int   getStreamManagerId() const;                     
    virtual void  setStreamManagerId(int id);                     
    virtual bool  processReceivedPacket(io::BitStream* stream);   
    virtual void  handlePacketStatus(PacketStatus& status, bool& delivered);
                                                                  
     
     
    virtual unsigned int transmit(io::BitStream* stream, PacketStatus& status,
                                  unsigned int budget);
    virtual void  setConnectionId(int connectionId);              
    virtual int   getConnectionId();                              
    virtual int   getError();                                     

     
    void setPlayer(world::IPlayer* player);
    bool add(dice::hfe::PlayerAction& action);
    bool processRcvdPlayerActions(int count);

public:
     
     
      volatile int             m_refCount;
      int             m_connectionId;
      int             m_error;
      PlayerAction    m_sendActions[3];
      int             m_sendActionCount;
      int             m_dword70;               
      int             m_streamManagerId;       
      int             m_recvActionHighWater;   
      bool            m_byte7C;                
      int             m_playerInterpolationTime;
      world::IPlayer* m_player;
      PlayerAction    m_recvActions[6];        
};

#if defined(_WIN64) || defined(__LP64__)
 
 





#else




#endif


}  
}  

#endif  
