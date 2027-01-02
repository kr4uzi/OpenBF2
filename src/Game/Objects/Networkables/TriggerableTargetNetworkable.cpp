/* RECON: partial 33:2265 */ #line 1 "Game/Objects/Networkables/TriggerableTargetNetworkable.cpp"
 
 
#include <iostream>
#include "Networkables.h" // [CHOSEN, not recovered] retained existing class declaration include
#include "../../../Physics/SoldierNetworkArithmetic.h" // [CHOSEN, not recovered] retained existing arithmetic helper include

#include <cmath> // [CHOSEN, not recovered] retained existing comparison math include

#include "../IObject.h" // [CHOSEN, not recovered] retained existing object interface include
#include "../Game/Triggerable.h" // [CHOSEN, not recovered] retained existing target declaration include
#include "../../../Core/Debug.h" // [CHOSEN, not recovered] retained existing diagnostic include
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/BitStream.h"
#include "../../../Math/Mat4.h" // [CHOSEN, not recovered] retained existing transform helper include

namespace dice {
namespace hfe {
namespace {
Vec3 triggerableStatsColour() /* RECON: unverified */ { const Vec3 colour(255,0,0); return colour; }
void writeTriggerVector(io::BitStream& stream,const float* values)
/* RECON: unverified */ {
    const Vec3 vector(values[0],values[1],values[2]);
    if (stream.hasCompressionVector())
        stream.writeCompressedVector(vector,stream.getCompressionVector(),0.001f);
    else
    {
        const unsigned int zero=0;
        stream.writeBits(&zero,2);
        stream.writeBits(&values[0],32);
        stream.writeBits(&values[1],32);
        stream.writeBits(&values[2],32);
    }
}
void writeTriggerInteger(io::BitStream& stream,int value)
/* RECON: unverified */ {
    const unsigned int encoded=static_cast<unsigned int>(value)+1u;
    if (encoded>65u)
    {
        stream.setError(4);
        Debug(DEBUGTYPE_7,"IO/BitStream.inl",59,"")
            << "(fatal error) Value out of bounds val: " << encoded << " lower " << 0 << " upper: " << 65;
    }
    else stream.writeBits(&encoded,7);
}
void triggerReadError(io::BitStream& stream,int line)
/* RECON: unverified */ {
    Debug(DEBUGTYPE_6,"Game/Objects/Networkables/TriggerableTargetNetworkable.cpp",line,"")
        << formatString("error reading data");
    stream.clearError();
}
}
io::RegistredNetworkStats TriggerableTargetNetworkable::m_stats(
    "TriggerableTargetNetworkable",triggerableStatsColour());
 
TriggerableTargetNetworkable::UPDATE::UPDATE()
    : time(0),used(0)
{
    float* p=position;
    p[0]=0; p[1]=0; p[2]=0;
    float* r=rotation;
    r[0]=0; r[1]=0; r[2]=0;
    field14C=0;
    field154=0;
}
TriggerableTargetNetworkable::TriggerableTargetNetworkable() : m_refCount(1),m_records(0) /* RECON: different 33:19157 33:24769 */ {}
TriggerableTargetNetworkable::~TriggerableTargetNetworkable()
{
    if (m_records) delete[] m_records;
}
TriggerableTargetNetworkable::Record* TriggerableTargetNetworkable::getUpdate(unsigned int slot)
{
    if (!m_records || slot > 3)
        return 0;
    return m_records + slot;
}
TriggerableTargetNetworkable::Record*
TriggerableTargetNetworkable::getUpdateAndMarkUsed(unsigned int slot)
{
    if (!m_records || slot > 3)
        return 0;

    Record* const record = m_records + slot;
    record->used = 1;                                 
    return record;
}
bool TriggerableTargetNetworkable::getIsUpdateValid(unsigned int slot) /* RECON: different 33:24792 */ { return m_records[slot].used; }
bool TriggerableTargetNetworkable::init(void* object)
{
    m_object=static_cast<world::IObject*>(object);
    m_networkableObject=static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));
    m_records=new Record[4];
    return true;  
}
unsigned int TriggerableTargetNetworkable::getGhostStateMask() const { return 15; }
void TriggerableTargetNetworkable::addRef() { ++m_refCount; }
int TriggerableTargetNetworkable::getRef() { return m_refCount; }
int TriggerableTargetNetworkable::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
void* TriggerableTargetNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:29147 */ {
    TriggerableTargetNetworkable* self=const_cast<TriggerableTargetNetworkable*>(this);
    if (iid==IID_IBase) return static_cast<io::INetworkable*>(self);
    if (iid==io::IID_INetworkableObject) return static_cast<io::INetworkableObject*>(self);
    return (iid==io::IID_INetworkable) ? static_cast<io::INetworkable*>(self) : 0;
}
unsigned int TriggerableTargetNetworkable::getMinimumBitSize() const { return 100; }

 
void TriggerableTargetNetworkable::predict(float) {}  
static int stub_18(int*) /* RECON: stub */ { int a[40]; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }
IBase* TriggerableTargetNetworkable::create(unsigned int iid,IBase* outer)
{
    if (outer) return 0;
    TriggerableTargetNetworkable* self=new TriggerableTargetNetworkable();
    IBase* result=static_cast<IBase*>(self->queryInterface(iid));
    if (!result) self->release();
    return result;
}

 
 
void TriggerableTargetNetworkable::setNetUpdate(io::BitStream& stream,float updateTime,
                                               bool ghostActive,io::BaseLineData*,int)
/* RECON: different 33:44987 */ {
    world::TriggerableTarget* target=static_cast<world::TriggerableTarget*>(m_object);
    unsigned int stateMask=0;
    makeRoomForNextUpdate(ghostActive);
    Record* record=getUpdateAndMarkUsed(static_cast<unsigned int>(m_next));
     
    if (m_prev!=m_next) *record=*getUpdate(static_cast<unsigned int>(m_prev));
    record->time=updateTime;
    m_updateStartBitPos=stream.getBitPosition();
    stream.readBits(&stateMask,4);
    if (stream.hasError()) { triggerReadError(stream,183); return; }
    if (stateMask&1)
    {
        const Vec3 value=stream.readCompressedVector(stream.getCompressionVector(),0.001f);
        record->position[0]=value.x; record->position[1]=value.y; record->position[2]=value.z;
    }
    if (stateMask&2)
    {
        const Vec3 value=stream.readCompressedVector(stream.getCompressionVector(),0.001f);
        record->rotation[0]=value.x; record->rotation[1]=value.y; record->rotation[2]=value.z;
    }
    if (stateMask&4)
    {
        unsigned int value=0; stream.readBits(&value,7);
        m_records[m_next].field14C=static_cast<int>(value)-1;
    }
    if (stateMask&8)
    {
        unsigned int value=0; stream.readBits(&value,7);
        m_records[m_next].field154=static_cast<int>(value)-1;
    }
     
    m_stats.m_readBits+=stream.getBitPosition()-m_updateStartBitPos;
    if (stream.hasError()) { triggerReadError(stream,196); return; }
    if (target)
    {
        if (stateMask&1) { const Vec3 value(record->position[0],record->position[1],record->position[2]); target->setPos(value); }
        if (stateMask&2) { const Vec3 value(record->rotation[0],record->rotation[1],record->rotation[2]); target->setRot(value); }
    }
    if ((stateMask&4) && target && m_records[m_next].field14C!=-1)
        target->m_state=m_records[m_next].field14C;
    if ((stateMask&8) && target && m_records[m_next].field154!=-1)
        target->m_cyclesRemaining=m_records[m_next].field154;
}

void TriggerableTargetNetworkable::updateStateMask(unsigned int* stateMask) // [CHOSEN, not recovered] between reader and writer for register selection
/* RECON: different 33:55606 */ {
    const world::TriggerableTarget* const target = static_cast<const world::TriggerableTarget*>(m_object); // [CHOSEN, not recovered] retained cast for target fields

    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    Record* const next = getUpdateAndMarkUsed(static_cast<unsigned int>(m_next)); // [CHOSEN, not recovered] retained explicit unsigned conversion
    Record* const prev = getUpdate(static_cast<unsigned int>(m_prev)); // [CHOSEN, not recovered] retained explicit unsigned conversion
    BF_ASSERT(next && prev); // [CHOSEN, not recovered] removed diagnostic, text guessed

    struct UpdateContext // [CHOSEN, not recovered] group three saved pointers
    { // [CHOSEN, not recovered] local context layout inferred
        unsigned int* mask; // [CHOSEN, not recovered] inferred first saved pointer
        Record* destination; // [CHOSEN, not recovered] inferred second saved pointer
        const Record* previous; // [CHOSEN, not recovered] inferred third saved pointer

        bool positionDiffers(const Vec3& oldValue, const Vec3& value) const // [CHOSEN, not recovered] inline inverted position comparison
        { // [CHOSEN, not recovered] inferred comparison method body
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained platform arithmetic split
            return !soldier_network_arithmetic::unchanged(oldValue, value); // [CHOSEN, not recovered] retained comparator and its tolerance
#else // [CHOSEN, not recovered] retained alternate comparison path
            const float eps = 1.1920929e-7f; // [CHOSEN, not recovered] retained tolerance literal not visible
            const bool same = std::fabs(oldValue.x - value.x) <= eps // [CHOSEN, not recovered] retained alternate component comparison
                           && std::fabs(oldValue.y - value.y) <= eps // [CHOSEN, not recovered] retained alternate component comparison
                           && std::fabs(oldValue.z - value.z) <= eps; // [CHOSEN, not recovered] retained alternate component comparison
            return !same; // [CHOSEN, not recovered] invert materialized comparison result
#endif // [CHOSEN, not recovered] retained platform arithmetic split
        } // [CHOSEN, not recovered] inferred comparison method body

        bool sameRotation(const Vec3& oldValue, const Vec3& value) const // [CHOSEN, not recovered] inline rotation equality test
        { // [CHOSEN, not recovered] inferred comparison method body
            const float eps = 1.1920929e-7f; // [CHOSEN, not recovered] retained tolerance literal not visible
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained platform arithmetic split
            return eps >= fabsf(oldValue.x - value.x) // [CHOSEN, not recovered] retained dedicated component comparison
                && eps >= fabsf(oldValue.y - value.y) // [CHOSEN, not recovered] retained dedicated component comparison
                && eps >= fabsf(oldValue.z - value.z); // [CHOSEN, not recovered] retained dedicated component comparison
#else // [CHOSEN, not recovered] retained alternate comparison path
            return std::fabs(oldValue.x - value.x) <= eps // [CHOSEN, not recovered] retained alternate component comparison
                && std::fabs(oldValue.y - value.y) <= eps // [CHOSEN, not recovered] retained alternate component comparison
                && std::fabs(oldValue.z - value.z) <= eps; // [CHOSEN, not recovered] retained alternate component comparison
#endif // [CHOSEN, not recovered] retained platform arithmetic split
        } // [CHOSEN, not recovered] inferred comparison method body

        bool rotationDiffers(const Vec3& oldValue, const Vec3& value) const // [CHOSEN, not recovered] inline inverted rotation comparison
        { // [CHOSEN, not recovered] inferred comparison method body
            return !sameRotation(oldValue, value); // [CHOSEN, not recovered] invert rotation equality result
        } // [CHOSEN, not recovered] inferred comparison method body

        Vec3 getRotation(const Mat4& transform) const // [CHOSEN, not recovered] group angle extraction and negation
        { // [CHOSEN, not recovered] inferred rotation method body
            float zDegrees, xDegrees, yDegrees; // [CHOSEN, not recovered] output locals in rotation method
            getRotationZXY(transform, zDegrees, xDegrees, yDegrees); // [CHOSEN, not recovered] call inside inferred rotation method
            return Vec3(-yDegrees, -xDegrees, -zDegrees); // [CHOSEN, not recovered] return vector of negated angles
        } // [CHOSEN, not recovered] inferred rotation method body
    } update = { stateMask, next, prev }; // [CHOSEN, not recovered] aggregate form for saved pointers

    Record& destination = *update.destination; // [CHOSEN, not recovered] keep destination across transform calls
    Vec3& newPosition = *reinterpret_cast<Vec3*>(destination.position); // [CHOSEN, not recovered] view record floats as vector
    const Vec3& oldPosition = *reinterpret_cast<const Vec3*>(prev->position); // [CHOSEN, not recovered] view record floats as vector
    const Mat4& forPosition = m_object->getParent() ? m_object->getRelativeTransformation() // [CHOSEN, not recovered] retained parent conditional expression
                                                    : m_object->getAbsoluteTransformation(); // [CHOSEN, not recovered] retained absolute transform alternative
    const Vec3& live = forPosition.getTranslation(); // [CHOSEN, not recovered] use existing translation accessor
    const Vec3* position; // [CHOSEN, not recovered] selected source expressed as pointer
    if (!update.previous->used || update.positionDiffers(oldPosition, live)) // [CHOSEN, not recovered] short circuit before inverted comparison
    {
        *update.mask |= 0x01; // [CHOSEN, not recovered] access through inferred context
        position = &live; // [CHOSEN, not recovered] selected source expressed as pointer
    }
    else // [CHOSEN, not recovered] select unchanged field separately
        position = &oldPosition; // [CHOSEN, not recovered] selected source expressed as pointer
    newPosition.set(&position->x); // [CHOSEN, not recovered] vector setter loads before storing

    Vec3& newRotation = *reinterpret_cast<Vec3*>(destination.rotation); // [CHOSEN, not recovered] view record floats as vector
    const Vec3& oldRotation = *reinterpret_cast<const Vec3*>(prev->rotation); // [CHOSEN, not recovered] view record floats as vector
    const Mat4& forRotation = m_object->getParent() ? m_object->getRelativeTransformation() // [CHOSEN, not recovered] retained parent conditional expression
                                                    : m_object->getAbsoluteTransformation(); // [CHOSEN, not recovered] retained absolute transform alternative
    const Vec3& liveRotation = update.getRotation(forRotation); // [CHOSEN, not recovered] bind result of rotation method
    const Vec3* rotation; // [CHOSEN, not recovered] selected source expressed as pointer
    if (!update.previous->used || update.rotationDiffers(oldRotation, liveRotation)) // [CHOSEN, not recovered] short circuit before inverted comparison
    {
        *update.mask |= 0x02; // [CHOSEN, not recovered] access through inferred context
        rotation = &liveRotation; // [CHOSEN, not recovered] selected source expressed as pointer
    }
    else // [CHOSEN, not recovered] select unchanged field separately
        rotation = &oldRotation; // [CHOSEN, not recovered] selected source expressed as pointer
    newRotation.set(&rotation->x); // [CHOSEN, not recovered] vector setter loads before storing

    const int& oldValue14C = prev->field14C; // [CHOSEN, not recovered] name previous field before comparison
    const int live14C = target->m_state;
    const int* state; // [CHOSEN, not recovered] selected source expressed as pointer
    if (!update.previous->used || oldValue14C != live14C) // [CHOSEN, not recovered] short circuit on unused record
    {
        *update.mask |= 0x04; // [CHOSEN, not recovered] access through inferred context
        state = &live14C; // [CHOSEN, not recovered] selected source expressed as pointer
    }
    else // [CHOSEN, not recovered] select unchanged field separately
        state = &oldValue14C; // [CHOSEN, not recovered] selected source expressed as pointer
    destination.field14C = *state; // [CHOSEN, not recovered] copy selected value through context

    const int& oldValue154 = prev->field154; // [CHOSEN, not recovered] name previous field before comparison
    const int live154 = target->m_cyclesRemaining;
    const int* cycles; // [CHOSEN, not recovered] selected source expressed as pointer
    if (!update.previous->used || oldValue154 != live154) // [CHOSEN, not recovered] short circuit on unused record
    {
        *update.mask |= 0x08; // [CHOSEN, not recovered] access through inferred context
        cycles = &live154; // [CHOSEN, not recovered] selected source expressed as pointer
    }
    else // [CHOSEN, not recovered] select unchanged field separately
        cycles = &oldValue154; // [CHOSEN, not recovered] selected source expressed as pointer
    destination.field154 = *cycles; // [CHOSEN, not recovered] copy selected value through context
}

bool TriggerableTargetNetworkable::getNetUpdate(io::BitStream& stream,io::BaseLineData*, // [CHOSEN, not recovered] writer placement for register selection
                                               unsigned int stateMask,int)
/* RECON: different 33:24156 */ {
    m_updateStartBitPos=stream.getBitPosition();
    m_next=m_head;
    Record* record=getUpdate(static_cast<unsigned int>(m_head));
    stream.writeBits(&stateMask,4);
    if (stateMask&1) writeTriggerVector(stream,record->position);
    if (stateMask&2) writeTriggerVector(stream,record->rotation);
    if (stateMask&4) writeTriggerInteger(stream,m_records[m_next].field14C);
    if (stateMask&8) writeTriggerInteger(stream,m_records[m_next].field154);
    if (stream.hasError()) { stream.clearError(); return false; }
    m_stats.m_writeBits+=stream.getBitPosition()-m_updateStartBitPos;
    return true;
}

}  
}  
