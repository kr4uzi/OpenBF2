/* RECON: partial 33:2165 */ #line 1 "Game/Objects/Networkables/DestroyableWindowsBundleNetworkable.cpp"
 
 
#include "Networkables.h"
#include "../Game/DestroyableWindowsBundle.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/BitStream.h"

namespace dice { namespace hfe {
namespace {
Vec3 windowsStatsColour() /* RECON: unverified */ { const Vec3 colour(140, 40, 210); return colour; }
}
io::RegistredNetworkStats DestroyableWindowsBundleNetworkable::m_stats(
    "DestroyableWindowsBundleNetworkable", windowsStatsColour());

 
DestroyableWindowsBundleNetworkable::DestroyableWindowsBundleNetworkable()
    : m_refCount(1), m_baselines(0) /* RECON: unverified */ {}
IBase* DestroyableWindowsBundleNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:26317 */ {
    if (outer) return 0;
    DestroyableWindowsBundleNetworkable* self = new DestroyableWindowsBundleNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result) self->release();
    return result;
}
 
DestroyableWindowsBundleNetworkable::~DestroyableWindowsBundleNetworkable()
/* RECON: different 33:18600 33:29962 33:50331 */ {
    if (m_baselines) { delete[] m_baselines; m_baselines = 0; }
}
void DestroyableWindowsBundleNetworkable::addRef() { ++m_refCount; }
int DestroyableWindowsBundleNetworkable::getRef() { return m_refCount; }
int DestroyableWindowsBundleNetworkable::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
void* DestroyableWindowsBundleNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:30668 */ {
    DestroyableWindowsBundleNetworkable* self = const_cast<DestroyableWindowsBundleNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable) return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject) return static_cast<io::INetworkableObject*>(self);
    return 0;
}
bool DestroyableWindowsBundleNetworkable::init(void* object)
/* RECON: different 33:45609 */ {
    m_object = static_cast<world::IObject*>(object);
    m_bundle = static_cast<world::DestroyableWindowsBundle*>(m_object);
    m_networkableObject = static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));
    BaseLine* ring = new BaseLine[4];
    for (int i = 0; i < 4; ++i) { ring[i].time = 0.0f; ring[i].byte04 = false; }
    m_baselines = ring;
    m_next = 0;
     
    ring[0].paneState = m_bundle->m_states;
    return m_baselines != 0;
}
void DestroyableWindowsBundleNetworkable::updateStateMask(unsigned int* stateMask)
{
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;
    m_baselines[m_next].paneState = m_bundle->m_states;
    if (m_baselines[m_next].paneState != m_baselines[m_prev].paneState) *stateMask |= 1u;
}
bool DestroyableWindowsBundleNetworkable::getNetUpdate(
    io::BitStream& stream, io::BaseLineData*, unsigned int, int)
/* RECON: unverified 33:65058 */ {
    m_updateStartBitPos = stream.getBitPosition();
    m_next = m_head;
    const unsigned int states = m_baselines[m_head].paneState;
    stream.writeBits(&states, m_bundle->getNumStates());
    if (stream.hasError()) { stream.clearError(); return false; }
    m_stats.m_writeBits += stream.getBitPosition() - m_updateStartBitPos;
    return true;
}
void DestroyableWindowsBundleNetworkable::setNetUpdate(
    io::BitStream& stream, float updateTime, bool ghostActive, io::BaseLineData*, int)
/* RECON: different 33:58498 */ {
    m_updateStartBitPos = stream.getBitPosition();
    makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next) m_baselines[m_next] = m_baselines[m_prev];
    m_baselines[m_next].time = updateTime;
    unsigned int states = 0;
    stream.readBits(&states, m_bundle->getNumStates());
    m_baselines[m_next].paneState = states;
    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableWindowsBundleNetworkable.cpp", 122, "")
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += stream.getBitPosition() - m_updateStartBitPos;
    m_bundle->updateStates(m_baselines[m_next].paneState);
}
 
void DestroyableWindowsBundleNetworkable::predict(float) {}
 
unsigned int DestroyableWindowsBundleNetworkable::getMinimumBitSize() const { return 32; }
} }
