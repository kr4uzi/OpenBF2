/* RECON: partial 33:2203 */ #line 1 "Game/Objects/Networkables/KitNetworkable.cpp"
 
#include <iostream>
#include "Networkables.h"
#include "../../../Physics/StateHistoryArithmetic.h"

#include "../../../Core/Ids.h"        

namespace dice {
namespace hfe {

 
namespace {
Vec3 kitStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 120.0f; c.y = 10.0f; c.z = 120.0f;
    return c;
}
}  
io::RegistredNetworkStats KitNetworkable::m_stats("KitObjectNetworkable", kitStatsColour());

 
 
 
 
IBase* KitNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:27910 */ {
    if (outer)
        return 0;
    KitNetworkable* self = new KitNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
KitNetworkable::KitNetworkable()
/* RECON: unverified */ {
    m_refCount  = 1;                                  
    m_baselines = 0;                                  
}

 
 
 
KitNetworkable::~KitNetworkable()
{
}

 
void  KitNetworkable::addRef() { ++m_refCount; }
int   KitNetworkable::getRef() { return m_refCount; }
int   KitNetworkable::release()
{
    int r = m_refCount;
    --r;
    m_refCount = r;
    if (r == 0)
        delete this;                                  
    return r;
}

 
void* KitNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:38927 */ {
    void* result = const_cast<KitNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return result;
    if (iid == io::IID_INetworkableObject)
        result = static_cast<io::INetworkableObject*>(const_cast<KitNetworkable*>(this));
    else
        result = 0;
    return result;
}

 
 
 
 
bool KitNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    
    return true;
}

 
void KitNetworkable::updateStateMask(unsigned int*)
{
}

 
void KitNetworkable::addedToManager()
{
}

void KitNetworkable::removedFromManager()
{
    io::INetworkable::removedFromManager();           
}

 
 
bool KitNetworkable::getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int)
{
    return true;
}

 
void KitNetworkable::setNetUpdate(io::BitStream&, float, bool, io::BaseLineData*, int)
{
}

void KitNetworkable::predict(float)
{
}

 
 
 
 
 
unsigned int KitNetworkable::getMinimumBitSize() const
{
    return 38;
}

 
 
 
 
 
io::UpdateInterval KitNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:32601 */ {
#if 0
    if (!m_count) return 0.0f;
    return state_history_arithmetic::interval(m_baselines[m_head].time,m_baselines[m_tail].time,static_cast<unsigned>(m_count));
#else
    if (!m_count)                                     
        return 0.0f;
    return (m_baselines[m_head].time - m_baselines[m_tail].time)      
           / static_cast<float>(static_cast<unsigned int>(m_count));
#endif
}

}  
}  
