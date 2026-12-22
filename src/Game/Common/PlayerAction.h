/* RECON: partial */ #line 1 "Game/Common/PlayerAction.h"
 
 

#ifndef GAME_COMMON_PLAYERACTION_H      
#define GAME_COMMON_PLAYERACTION_H
#include "PlayerActionArithmetic.h"

namespace dice {
namespace hfe {

namespace io { class PlayerInput; class BitStream; }

 
 
 
ActionAxisResult convertAxisToInternalResolution(float value);

class PlayerAction                            
{
public:
    PlayerAction() /* RECON: unverified */ {}                         
                                              
                                              

    void set(const io::PlayerInput& input);

     
     
     
     
    void set(const PlayerAction& other);

     
     
     
     
    bool get(io::PlayerInput& out) const;
    void print() const;                       

     
     
    void setAxis(const io::PlayerInput& input, int axis);

     
    void getAxis(io::PlayerInput& out, int axis) const;

     
     
     
    bool readFromStream(io::BitStream* stream);
    bool writeToStream(io::BitStream* stream);

      int            m_inputIndex;
      short          m_axis[6];     
      unsigned int   m_buttonMaskLow;
      unsigned int   m_buttonMaskHigh;
      unsigned char  m_flag;
      unsigned char  m_pad19[3];    
};

}  
}  

#endif  
