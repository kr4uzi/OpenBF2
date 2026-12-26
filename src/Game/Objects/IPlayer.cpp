/* RECON: partial 33:2996 */ #line 1 "Game/Objects/IPlayer.cpp"
 
#include <iostream>
#include "IPlayer.h"

namespace dice {
namespace hfe {
namespace world {

 
IPlayer::IPlayer()
    : m_weakControl(0)
{
}

 
 
 
IPlayer::~IPlayer()
{
    if (m_weakControl)
    {
        m_weakControl->target = 0;
        WeakPtr<IPlayer>::Ctrl* control = m_weakControl;
        if (--control->refCount == 0)
            ::operator delete(control);
    }
}

 
WeakPtr<IPlayer> IPlayer::getWeakPtr()
{
    if (!m_weakControl)
    {
        WeakPtr<IPlayer>::Ctrl* control = static_cast<WeakPtr<IPlayer>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<IPlayer>::Ctrl)));
        control->refCount = 1;
        control->target = this;
        m_weakControl = control;
    }
    return WeakPtr<IPlayer>(m_weakControl);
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
/* RECON: missing 33:13411 dice::hfe::Flag32Bits::Flag32Bits */
