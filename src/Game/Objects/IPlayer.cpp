/* RECON: partial 33:2996 */ #line 1 "Game/Objects/IPlayer.cpp"
 

#include "IPlayer.h"

namespace dice {
namespace hfe {
namespace world {

 
IPlayer::IPlayer()
    : m_weakControl(0)
{
}

 
 
 
IPlayer::~IPlayer()
/* RECON: different 33:26264 33:40447 33:64417 */ {
    WeakPtr<IPlayer>::Ctrl* control = m_weakControl;
    if (control)
    {
        control->target = 0;
        if (control->refCount-- == 1)
            ::operator delete(control);
    }
}

 
WeakPtr<IPlayer> IPlayer::getWeakPtr()
/* RECON: different 33:14111 */ {
    if (!m_weakControl)
    {
        m_weakControl = static_cast<WeakPtr<IPlayer>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<IPlayer>::Ctrl)));
        m_weakControl->refCount = 1;
        m_weakControl->target = this;
    }
    WeakPtr<IPlayer> result;
    result.m_ctrl = m_weakControl;
    ++m_weakControl->refCount;
    return result;
}

 
 
void IPlayer::setIsRemote(bool)          {}
bool IPlayer::getIsRemote() const        { return false; }
void IPlayer::setIsAIPlayer(bool)        {}
bool IPlayer::getIsAIPlayer() const      { return false; }

}  

 
 
Flag32Bits<world::IPlayer> g_playerFlagBit0(0);           
Flag32Bits<world::IPlayer> g_playerFlagBit1(1);           
Flag32Bits<world::IPlayer> g_playerFlagBit2(2);           
Flag32Bits<world::IPlayer> g_playerFlagBit3(3);           

}  
}  
/* RECON: missing 33:13411 dice::hfe::Flag32Bits */
