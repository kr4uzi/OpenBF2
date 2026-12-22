/* RECON: partial 33:3346 */ #line 1 "Physics/IResponsePhysics.cpp"
 

#include "IResponsePhysics.h"

#include "CollisionStats.h"              
#include "ResponsePhysicsManager.h"      

namespace dice {
namespace hfe {
namespace world {

 
 
CollisionStatsData  collisionStatsData_internal = {0};       
CollisionStatsData* collisionStatsData = &collisionStatsData_internal;    

 
 
IResponsePhysics::IResponsePhysics()
{
    m_listPrev = 0;
    m_listNext = 0;
    m_listTag = 0;
}

 
 
 
 
IResponsePhysics::~IResponsePhysics() /* RECON: different 33:30295 33:30523 33:54532 */ {}

 
unsigned char IResponsePhysics::isInList() const
{
    return m_listTag;
}

 
bool IResponsePhysics::pushBackOnList(ResponsePhysicsList& list, unsigned char tag)
/* RECON: different 33:18346 */ {
    if (m_listTag != 0)                     
        return false;

    if (!list.head)                         
    {
        list.head = this;
        list.tail = this;
        m_listNext = 0;
        m_listPrev = 0;
    }
    else
    {
        if (list.tail->m_listNext)          
        {                                   
            m_listNext = 0;
            m_listPrev = 0;
            return false;
        }
        list.tail->m_listNext = this;       
        m_listNext = 0;
        m_listPrev = list.tail;
        list.tail = this;
    }

    m_listTag = tag;                        
    return true;
}

 
 
bool IResponsePhysics::removeFromList(ResponsePhysicsList& list)
/* RECON: different 33:35004 */ {
    if (m_listTag == 0)                     
        return false;

    if (list.head == this)                  
    {
        if (m_listPrev)                     
            return false;
        if (list.tail == this)              
        {
            list.head = 0;
            list.tail = 0;
        }
        else                                
        {
            IResponsePhysics* next = m_listNext;
            next->m_listPrev = 0;
            list.head = next;
        }
    }
    else if (list.tail == this || m_listNext == 0)    
    {
        IResponsePhysics* prev = m_listPrev;
        if (!prev || !list.head)            
            return false;
        prev->m_listNext = 0;
        list.tail = prev;
    }
    else                                    
    {
        IResponsePhysics* prev = m_listPrev;
        if (!prev)
            return false;
        prev->m_listNext = m_listNext;
        m_listNext->m_listPrev = prev;
    }

    m_listNext = 0;
    m_listPrev = 0;
    m_listTag  = 0;
    return true;
}

}  
}  
}  
