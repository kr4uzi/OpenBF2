/* RECON: partial 33:4585 */ #line 1 "IO/Network/NetworkableBase.cpp"
 

#include "NetworkableBase.h"

namespace dice {
namespace hfe {
namespace io {

 
 
NetworkableBase::NetworkableBase()
{
    m_forceFullUpdate = true;    
    m_unknown20 = 0;             
    m_count     = 0;             
    m_head      = 0;             
    m_tail      = 0;             
    m_updateStartBitPos = 0;     
    m_prev      = 0;             
    m_next      = 0;             
}

 
 
 
NetworkableBase::~NetworkableBase()
{
}

 
void NetworkableBase::reset()
{
    m_forceFullUpdate = true;    
    m_count = 0;                 
    m_head  = 0;                 
    m_tail  = 0;                 
    m_unknown20 = 0;             
    m_updateStartBitPos = 0;     
    m_prev  = 0;                 
    m_next  = 0;                 

     
     
    m_ghostActive = true;        
}

 
bool NetworkableBase::makeRoomForNextUpdate(bool ghostActive)
/* RECON: different 33:34241 */ {
    bool full = ghostActive;

     
     
     
    if (m_forceFullUpdate)
    {
        m_forceFullUpdate = false;
        full = true;
    }

     
     
     
    if (full)
        m_count = 0;

    if (m_count == 0)
    {
         
        m_next = 0;
        m_prev = 0;
        m_head = 0;
        m_tail = 0;
        m_count = 1;
        return full;
    }

     
     
     
    if (m_count == 4)
    {
        m_count = 3;
        m_tail  = (m_tail + 1) & 3;       
    }

    m_prev  = m_head;                     
    m_next  = (m_head + 1) & 3;
    m_head  = m_next;
    m_count = m_count + 1;

    return full;
}

 
unsigned int NetworkableBase::getGhostStateMask() const
{
    return 0xFFFFFFFFu;
}

 
 
 
bool NetworkableBase::getBaseLine(BaseLineData&)
{
    return true;
}

}  
}  
}  
