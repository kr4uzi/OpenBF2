/* RECON: partial 33:2241 */ #line 1 "Game/Objects/Networkables/SoldierNetworkable.cpp"
 
 
 
 
 

#include "Networkables.h"
#include "../../../Physics/StateHistoryArithmetic.h"
#include "../../../Physics/SoldierNetworkArithmetic.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

 
 
 

#include <cmath>
#include <cstdio>
#include <map>
#include <vector>

#include "../Game/Soldier.h"                   
#include "../Game/SoldierTemplate.h"           
#include "../Game/Ladder.h"                    
#include "../Game/Zipline.h"                   
#include "../GameLogicComp/ArmorGLComp.h"      
#include "../IItemObject.h"                    
#include "../IWeaponObject.h"
#include "../IPlayer.h"                        
#include "../ICameraObject.h"                  
#include "../ObjectLayoutAccess.h"             
#include "../../../Physics/SoldierPhysicsNode.h"    
#include "../../../Physics/SoldierResponse.h"       
#include "../../../Animation/BoneAnimation/RagDollTemplate.h"    
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"     
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"          
#include "../../../Math/Mat4.h"                
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

 
namespace {

Vec3 zeroVec3()
/* RECON: unverified */ {
    Vec3 v; v.x = 0.0f; v.y = 0.0f; v.z = 0.0f;
    return v;
}

Vec3 s_unusedVec924 = zeroVec3();                
Vec3 s_speedCompressionVector = zeroVec3();      

Vec3 soldierStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 250.0f; c.y = 0.0f; c.z = 0.0f;
    return c;
}

}  

io::RegistredNetworkStats SoldierNetworkable::m_stats("SoldierNetworkable", soldierStatsColour());

 
namespace {
inline int  weaponObjectGetZoom(void* w)        /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->getZoom(); }
inline int  weaponObjectGetWeaponState(void* w) /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->getWeaponState(); }
inline void weaponObjectSetZoom(void* w, int zoom)              /* RECON: unverified */ { static_cast<world::IWeaponObject*>(w)->setZoom(zoom); }
inline void weaponObjectSetWeaponState(void* w, unsigned int s) /* RECON: unverified */ { static_cast<world::IWeaponObject*>(w)->setWeaponState(s); }
}  

 
 
 
 
 
 
 
namespace {

void setSoldierTransformation(world::Soldier* soldier, const Mat4& m, bool updatePrev)
/* RECON: unverified */ {
    typedef world::object_detail::LayoutAccess L;
    if (L::parent(soldier))
        soldier->setRelativeTransformation(m);
    else
        soldier->setAbsoluteTransformation(m);
    if (updatePrev)
    {
        world::SoldierPhysicsNode* const phys =
            static_cast<world::SoldierPhysicsNode*>(L::physicsNode(soldier));
        if (phys)
            phys->setPrevTransformation(m);
    }
}

void predict_setSoldierTransformation(world::Soldier* soldier, const Mat4& m)
/* RECON: unverified */ {
    typedef world::object_detail::LayoutAccess L;
    if (L::parent(soldier))
        soldier->setRelativeTransformation(m);
    else
        soldier->setAbsoluteTransformation(m);
    world::SoldierPhysicsNode* const phys =
        static_cast<world::SoldierPhysicsNode*>(L::physicsNode(soldier));
    if (phys)
        phys->setPrevTransformation(m);
}

 
 
Mat4 identityAt(const Vec3& translation)
/* RECON: unverified */ {
    Mat4 m = Mat4::getIdentity();
    m.m[12] = translation.x;
    m.m[13] = translation.y;
    m.m[14] = translation.z;
    return m;
}

}  

 
SoldierNetworkable::UPDATE::UPDATE()
/* RECON: different 33:38599 33:58924 */ {
    time = 0.0f;
    used = 0;
    absoluteTrans.x = 0.0f;          absoluteTrans.y = 0.0f;          absoluteTrans.z = 0.0f;
    positionalSpeed.x = 0.0f;        positionalSpeed.y = 0.0f;        positionalSpeed.z = 0.0f;
    positionalAcceleration.x = 0.0f; positionalAcceleration.y = 0.0f; positionalAcceleration.z = 0.0f;
    positionalFriction.x = 0.0f;     positionalFriction.y = 0.0f;     positionalFriction.z = 0.0f;
    localLinearSpeed.x = 0.0f;       localLinearSpeed.y = 0.0f;       localLinearSpeed.z = 0.0f;
    facingDegrees = 0.0f;
    lookLeftRightAngle = 0.0f;
    pendingTurn = 0.0f;
    lookUpDownAngle = 0.0f;
    pose = 0;
    requestedPose = 0;
    hitPoints = 0;
    lastDamageType = 0;
    smoothedForward = 0.0f;
    smoothedStrafe = 0.0f;
    itemIndex = 0;
    poseInputLatch = 0;
    currentAbility = 0.0f;
    sprintStamina = 0.0f;
     
    weaponZoom = 0;
    weaponState = 0;
    ladderId = 0;
    ladderState = 0.0f;
    ziplineId = 0;
    ziplineState = 0.0f;
    responseByteFA = 0;
     
}

 
 
 
 
 
 
SoldierNetworkable::SoldierNetworkable()
/* RECON: different 33:58255 33:63933 */ {
    m_refCount = 1;                                   
    m_updates  = 0;                                   
}

 
SoldierNetworkable::~SoldierNetworkable()
{
    if (m_updates)
        delete[] m_updates;
}

 
 
bool SoldierNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                               
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    
    m_updates = new UPDATE[4];                                                     
    return true;
}

void SoldierNetworkable::reset()
{
    if (!m_updates)
        return;
    for (unsigned int slot = 0; slot <= 3; ++slot)
        m_updates[slot].used = 0;
    io::NetworkableBase::reset();
}
bool SoldierNetworkable::getBaseLine(io::BaseLineData& baseLineData)
/* RECON: different 33:39122 */ {
    return static_cast<unsigned int>(baseLineData.m_cursor) + 1 < 513;
}
unsigned int SoldierNetworkable::getGhostStateMask() const
{
    return 0x1950FF;
}

 
 
void  SoldierNetworkable::addRef() { ++m_refCount; }

 
 
 
int   SoldierNetworkable::getRef() { return m_refCount; }

 
int   SoldierNetworkable::release()
/* RECON: different 33:38498 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;
    return r;
}

 
void* SoldierNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:21230 */ {
    SoldierNetworkable* self = const_cast<SoldierNetworkable*>(this);
    if (iid == IID_IBase)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    if (iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    return 0;
}

 
unsigned int SoldierNetworkable::getMinimumBitSize() const
{
    return 100;
}
static int stub_21(int*) /* RECON: stub */ { int a[40]; stub_21(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_21(a); } return x+y+z; }
IBase* SoldierNetworkable::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;
    SoldierNetworkable* self = new SoldierNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
 
io::UpdateInterval SoldierNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:62507 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!m_count) return (0);
    return state_history_arithmetic::interval(m_updates[m_head].time,m_updates[m_tail].time,static_cast<unsigned>(m_count));
#else
    if (m_count == 0)
        return 0.0f;
    return (m_updates[m_head].time - m_updates[m_tail].time) / static_cast<float>(m_count);
#endif
}

 
 
 
SoldierNetworkable::UPDATE* SoldierNetworkable::getUpdate(unsigned int slot)
{
    if (!m_updates || slot > 3)
        return 0;
    return &m_updates[slot];
}

SoldierNetworkable::UPDATE* SoldierNetworkable::getUpdateAndMarkUsed(unsigned int slot)
{
    if (!m_updates || slot > 3)
        return 0;
    UPDATE* const u = &m_updates[slot];
    u->used = 1;
    return u;
}

 
 
bool SoldierNetworkable::getIsUpdateValid(unsigned int slot)
/* RECON: different 33:68334 */ {
    return m_updates[slot].used != 0;
}

 
 
 
 
void SoldierNetworkable::setSoldierStateHACK()
{
    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);
    soldier->updateTransformation();
    soldier->updateCameraTransformation();
}

 
void SoldierNetworkable::setOwnerID(int ownerId)
/* RECON: different 33:66885 */ {
    m_ownerId = ownerId;                                                           
    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);
    std::vector<world::IObject*>* const weapons =
        static_cast<std::vector<world::IObject*>*>(soldier->getWeapons());
    std::vector<world::IObject*>::iterator it = weapons->begin();
    while (it != weapons->end())
    {
        world::IObject* const weapon = *it;
        if (weapon->getNetworkable())                                              
        {
            io::INetworkable* const net = weapon->getNetworkable();                
            io::INetworkableObject* const obj = net->m_networkableObject;          
            if (obj)
                obj->setOwnerID(ownerId);
        }
        ++it;
    }
}

 
 
bool SoldierNetworkable::findEmbracingIndices(float t, unsigned int* lo, unsigned int* hi) const
{
    if (static_cast<unsigned int>(m_count) <= 1u)
        return false;
    const unsigned int tail = static_cast<unsigned int>(m_tail);
    if (m_updates[tail].time > t)
        return false;
    *lo = tail;
    *hi = tail;
    for (unsigned int step = 1; step < static_cast<unsigned int>(m_count); ++step)
    {
        const unsigned int idx = (static_cast<unsigned int>(m_tail) + step) & 3;
        *hi = idx;
        if (m_updates[idx].time >= t)
            return true;
        *lo = idx;
    }
    return false;
}

 
 
void SoldierNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:25613 */ {
    typedef world::object_detail::LayoutAccess L;
    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);
    const float eps = 1.1920929e-7f;                        

    m_prev = m_head;                                        
    m_head = (m_head + 1) & 3;                              
    m_next = m_head;                                        

    UPDATE* const rec  = getUpdateAndMarkUsed(static_cast<unsigned int>(m_head));
    UPDATE* const prev = getUpdate(static_cast<unsigned int>(m_prev));

     
    if (!L::parent(soldier))
    {
        const Mat4& abs = soldier->getAbsoluteTransformation();
        bool same = false;
        if (prev->used)
#if DEDICATED && !defined(_MSC_VER)
            same = soldier_network_arithmetic::unchanged(prev->absoluteTrans,Vec3(abs.m[12],abs.m[13],abs.m[14]));
#else
            same = std::fabs(prev->absoluteTrans.x - abs.m[12]) <= eps
                && std::fabs(prev->absoluteTrans.y - abs.m[13]) <= eps
                && std::fabs(prev->absoluteTrans.z - abs.m[14]) <= eps;
#endif
        if (same)
        {
            rec->absoluteTrans = prev->absoluteTrans;
        }
        else
        {
            *stateMask |= 0x1;
            rec->absoluteTrans.x = abs.m[12];
            rec->absoluteTrans.y = abs.m[13];
            rec->absoluteTrans.z = abs.m[14];
        }

        world::SoldierPhysicsNode* const phys =
            static_cast<world::SoldierPhysicsNode*>(L::physicsNode(soldier));
        if (phys)
        {
            const Vec3& speed = phys->getPositionalSpeed();
            same = false;
            if (prev->used)
#if DEDICATED && !defined(_MSC_VER)
            same = soldier_network_arithmetic::unchanged(prev->positionalSpeed,speed);
#else
                same = std::fabs(prev->positionalSpeed.x - speed.x) <= eps
                    && std::fabs(prev->positionalSpeed.y - speed.y) <= eps
                    && std::fabs(prev->positionalSpeed.z - speed.z) <= eps;
#endif
            if (same) rec->positionalSpeed = prev->positionalSpeed;
            else      { *stateMask |= 0x80; rec->positionalSpeed = speed; }

            const Vec3& accel = phys->getPositionalAcceleration();
            same = false;
            if (prev->used)
#if DEDICATED && !defined(_MSC_VER)
            same = soldier_network_arithmetic::unchanged(prev->positionalAcceleration,accel);
#else
                same = std::fabs(prev->positionalAcceleration.x - accel.x) <= eps
                    && std::fabs(prev->positionalAcceleration.y - accel.y) <= eps
                    && std::fabs(prev->positionalAcceleration.z - accel.z) <= eps;
#endif
            if (same) rec->positionalAcceleration = prev->positionalAcceleration;
            else      { *stateMask |= 0x100; rec->positionalAcceleration = accel; }

            const Vec3& friction = phys->getPositionalFriction();
            same = false;
            if (prev->used)
#if DEDICATED && !defined(_MSC_VER)
            same = soldier_network_arithmetic::unchanged(prev->positionalFriction,friction);
#else
                same = std::fabs(prev->positionalFriction.x - friction.x) <= eps
                    && std::fabs(prev->positionalFriction.y - friction.y) <= eps
                    && std::fabs(prev->positionalFriction.z - friction.z) <= eps;
#endif
            if (same) rec->positionalFriction = prev->positionalFriction;
            else      { *stateMask |= 0x200; rec->positionalFriction = friction; }

            const Vec3& linear = phys->getLocalLinearSpeed();
            same = false;
            if (prev->used)
#if DEDICATED && !defined(_MSC_VER)
            same = soldier_network_arithmetic::unchanged(prev->localLinearSpeed,linear);
#else
                same = std::fabs(prev->localLinearSpeed.x - linear.x) <= eps
                    && std::fabs(prev->localLinearSpeed.y - linear.y) <= eps
                    && std::fabs(prev->localLinearSpeed.z - linear.z) <= eps;
#endif
            if (same) rec->localLinearSpeed = prev->localLinearSpeed;
            else      { *stateMask |= 0x40000; rec->localLinearSpeed = linear; }
        }

        if (prev->used && prev->smoothedForward == soldier->m_smoothedForward)
            rec->smoothedForward = prev->smoothedForward;
        else { *stateMask |= 0x400; rec->smoothedForward = soldier->m_smoothedForward; }

        if (prev->used && prev->smoothedStrafe == soldier->m_smoothedStrafe)
            rec->smoothedStrafe = prev->smoothedStrafe;
        else { *stateMask |= 0x800; rec->smoothedStrafe = soldier->m_smoothedStrafe; }

        world::SoldierResponsePhysics* const response =
            static_cast<world::SoldierResponsePhysics*>(L::responsePhysics(soldier));
        if (response)
            rec->responseByteFA = response->m_byteFA;       
    }

     
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        soldier->queryInterface(world::IID_IPlayerControlObject));
    if (pco)
    {
        const float stamina = pco->getSprintStamina();
        if (prev->used && prev->sprintStamina == stamina)
            rec->sprintStamina = prev->sprintStamina;
        else { *stateMask |= 0x4000; rec->sprintStamina = stamina; }

        const unsigned char sprinting = pco->getIsSprinting() ? 1 : 0;
        if (prev->used && sprinting == prev->isSprinting)
            rec->isSprinting = prev->isSprinting;
        else { *stateMask |= 0x4000; rec->isSprinting = sprinting; }
    }

     
    if (prev->used && prev->facingDegrees == soldier->m_facingDegrees)
        rec->facingDegrees = prev->facingDegrees;
    else { *stateMask |= 0x2; rec->facingDegrees = soldier->m_facingDegrees; }

    if (prev->used && prev->lookLeftRightAngle == soldier->m_lookLeftRightAngle)
        rec->lookLeftRightAngle = prev->lookLeftRightAngle;
    else { *stateMask |= 0x4; rec->lookLeftRightAngle = soldier->m_lookLeftRightAngle; }

    if (prev->used && prev->pendingTurn == soldier->m_float214)
        rec->pendingTurn = prev->pendingTurn;
    else { *stateMask |= 0x8; rec->pendingTurn = soldier->m_float214; }

    if (prev->used && prev->lookUpDownAngle == soldier->m_lookUpDownAngle)
        rec->lookUpDownAngle = prev->lookUpDownAngle;
    else { *stateMask |= 0x10; rec->lookUpDownAngle = soldier->m_lookUpDownAngle; }

    if (prev->used && prev->pose == soldier->m_pose)
        rec->pose = prev->pose;
    else { *stateMask |= 0x20; rec->pose = soldier->m_pose; }

    if (prev->used && prev->requestedPose == soldier->m_requestedPose)
        rec->requestedPose = prev->requestedPose;
    else { *stateMask |= 0x20; rec->requestedPose = soldier->m_requestedPose; }

     
    world::IObject* const activeWeapon = pco->getActiveWeapon(0);
    void* weaponObject = 0;
    if (activeWeapon)
        weaponObject = activeWeapon->queryInterface(world::IID_IWeaponObject);
    if (activeWeapon && weaponObject)
    {
        rec->weaponZoom  = weaponObjectGetZoom(weaponObject);           
        rec->weaponState = weaponObjectGetWeaponState(weaponObject);    
    }
    else
    {
        rec->weaponZoom  = 0;
        rec->weaponState = 0;
    }

    rec->isSkyDiving = soldier->m_isSkyDiving ? 1 : 0;      
    rec->isSwimming  = soldier->m_isSwimming ? 1 : 0;

    if (prev->used && soldier->m_weaponStowed == (prev->weaponStowed != 0))
        rec->weaponStowed = prev->weaponStowed;
    else { *stateMask |= 0x1000; rec->weaponStowed = soldier->m_weaponStowed ? 1 : 0; }

     
    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(L::armorComponent(soldier));
    if (armor)
    {
#if DEDICATED && !defined(_MSC_VER)
        
        float hp=(armor->getHitPoints());
        if (!((hp)>((0)))) hp=(0);
        const float ceiled=::ceilf(((float)(hp)));
        const float maximum=armor->getMaxHitPoints();
         
        const int quantised=((int)((((float)((((((ceiled))/((maximum))))*((255))))))));
#else
        float hp = armor->getHitPoints();
        if (hp <= 0.0f)
            hp = 0.0f;
        const int quantised = static_cast<int>(
            std::ceil(hp) / armor->getMaxHitPoints() * 255.0f);
#endif
        if (prev->used && prev->hitPoints == quantised)
            rec->hitPoints = prev->hitPoints;
        else { *stateMask |= 0x40; rec->hitPoints = quantised; }
        rec->lastDamageType = armor->getLastDamageType();   
    }
    else
    {
        rec->hitPoints = 0;
        rec->lastDamageType = 0;
    }

     
    if (prev->used && prev->itemIndex == soldier->m_activeItemIndex)
        rec->itemIndex = prev->itemIndex;
    else { *stateMask |= 0x1000; rec->itemIndex = soldier->m_activeItemIndex; }

    if (prev->used && prev->poseInputLatch == soldier->m_poseInputLatch)
        rec->poseInputLatch = prev->poseInputLatch;
    else { *stateMask |= 0x2000; rec->poseInputLatch = soldier->m_poseInputLatch; }

     
    const unsigned int ladderId = soldier->getLadderId();
    if (prev->used && prev->ladderId == ladderId)
        rec->ladderId = prev->ladderId;
    else { *stateMask |= 0x10000; rec->ladderId = ladderId; }

    if (soldier->getLadderId())
    {
         
         
        world::Ladder* const ladder = world::ladderMap[static_cast<int>(rec->ladderId)];
        const float state = ladder->getCurrentState(soldier);
        if (prev->used && prev->ladderState == state)
            rec->ladderState = prev->ladderState;
        else { *stateMask |= 0x10000; rec->ladderState = state; }

         
         
        if (soldier->getOccupingPlayer())
        {
            world::IPlayer* const occ1 = soldier->getOccupingPlayer();
            if (occ1->getCamera())
            {
                world::IPlayer* const occ2 = soldier->getOccupingPlayer();
                world::ICameraObject* const camera = occ2->getCamera();
                world::IObject* const cameraObject = static_cast<world::IObject*>(
                    camera->queryInterface(world::IID_IObject));
                 
                const Mat4& cameraRel = cameraObject->getRelativeTransformation();
                float zDeg, xDeg, yDeg;
                getRotationZXY(cameraRel, zDeg, xDeg, yDeg);
                const float negY = -yDeg;
                const float negZ = -zDeg;                   
                const float negX = -xDeg;                   
                (void)negZ; (void)negX;
                if (prev->used && prev->pendingTurn == negY)
                    rec->pendingTurn = prev->pendingTurn;
                else { *stateMask |= 0x8; rec->pendingTurn = negY; }
            }
        }
    }

     
    const unsigned int ziplineId = soldier->getZiplineId();
    if (prev->used && prev->ziplineId == ziplineId)
        rec->ziplineId = prev->ziplineId;
    else { *stateMask |= 0x100000; rec->ziplineId = ziplineId; }

    if (soldier->getZiplineId())
    {
        world::Zipline* const zipline = world::ziplineMap[static_cast<int>(rec->ziplineId)];
        const float state = zipline->getCurrentState(soldier);         
        if (prev->used && prev->ziplineState == state)
            rec->ziplineState = prev->ziplineState;
        else { *stateMask |= 0x100000; rec->ziplineState = state; }
    }

    rec->currentAbility = soldier->getCurrentAbility();     

     
    if (soldier->m_byte37C)
    {
        *stateMask |= getGhostStateMask();                  
        soldier->m_byte37C = 0;
    }

     
    const int ammo = soldier->getAmmoStatus();
    if (prev->used && prev->ammoStatus == ammo)
        rec->ammoStatus = prev->ammoStatus;
    else { *stateMask |= 0x80000; rec->ammoStatus = ammo; }

}

 
 
bool SoldierNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                      unsigned int stateMask, int precision)
/* RECON: different 33:25704 */ {
    typedef world::object_detail::LayoutAccess L;
    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);

    m_updateStartBitPos = stream.getBitPosition();                     
    m_next = m_head;                                                   
    UPDATE* const rec = getUpdate(static_cast<unsigned int>(m_head));

    anim::RagDoll* const ragdoll = soldier->m_ragDoll;
    unsigned int mask = stateMask;
    if (ragdoll && ragdoll->m_awake && soldier->isOccupied())          
        mask = 0x8040;
    else
        mask &= ~0x8000u;

    stream.writeBits(&mask, 21);

    if (L::armorComponent(soldier))
    {
        if (mask & 0x40)
        {
            unsigned int hitPoints = static_cast<unsigned int>(rec->hitPoints);
            stream.writeBits(&hitPoints, 8);
        }
        if (mask & 0x40)
        {
            unsigned int lastDamageType = static_cast<unsigned int>(rec->lastDamageType);
            stream.writeBits(&lastDamageType, 1);
        }
    }

     
     
    if (mask & 0x20)
    {
        const unsigned int pose = static_cast<unsigned int>(rec->pose);
        if (pose > 4)
        {
            stream.setError(4);
            Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                << "(fatal error) Value out of bounds val: " << static_cast<int>(pose)
                << " lower " << 0 << " upper: " << 4;
        }
        else
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 5);
            unsigned int scratch = pose;
            stream.writeBits(&scratch, bits);
        }
    }
    if (mask & 0x20)
    {
        const unsigned int requestedPose = static_cast<unsigned int>(rec->requestedPose);
        if (requestedPose > 4)
        {
            stream.setError(4);
            Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                << "(fatal error) Value out of bounds val: " << static_cast<int>(requestedPose)
                << " lower " << 0 << " upper: " << 4;
        }
        else
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 5);
            unsigned int scratch = requestedPose;
            stream.writeBits(&scratch, bits);
        }
    }

    if (mask & 0x8000u)
    {
        ragdoll->writeCurrentState(&stream);                
    }
    else
    {
         
        if (mask & 0x1)
        {
            if (stream.hasCompressionVector())
            {
                stream.writeCompressedVector(rec->absoluteTrans, stream.getCompressionVector(),
                                             0.001f);
            }
            else
            {
                unsigned int selector = 0;                  
                stream.writeBits(&selector, 2);
                stream.writeBits(&rec->absoluteTrans.x, 32);
                stream.writeBits(&rec->absoluteTrans.y, 32);
                stream.writeBits(&rec->absoluteTrans.z, 32);
            }
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x80)
                stream.writeCompressedVector(rec->positionalSpeed, s_speedCompressionVector, 0.001f);
            if (mask & 0x100)
                stream.writeCompressedVector(rec->positionalAcceleration, s_speedCompressionVector,
                                             0.000099999997f);
            if (mask & 0x200)
                stream.writeCompressedVector(rec->positionalFriction, s_speedCompressionVector,
                                             0.000099999997f);
            if (mask & 0x40000)
                stream.writeCompressedVector(rec->localLinearSpeed, s_speedCompressionVector, 0.001f);
        }
        else if (mask & 0x80)
        {
            stream.writeCompressedVector(rec->positionalSpeed, s_speedCompressionVector,
                                         0.010000001f);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x2)
            {
                float v = rec->facingDegrees;
                stream.writeBits(&v, 32);
            }
            if (mask & 0x4)
            {
                float v = rec->lookLeftRightAngle;
                stream.writeBits(&v, 32);
            }
            if (mask & 0x8)
            {
                float v = rec->pendingTurn;
                stream.writeBits(&v, 32);
            }
            if (mask & 0x10)
            {
                float v = rec->lookUpDownAngle;
                stream.writeBits(&v, 32);
            }
        }
        else
        {
            if (mask & 0x2)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->facingDegrees,360.0f,4095);
#else
                float n = (rec->facingDegrees / 360.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
            if (mask & 0x4)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->lookLeftRightAngle,90.0f,4095);
#else
                float n = (rec->lookLeftRightAngle / 90.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
            if (mask & 0x8)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->pendingTurn,180.0f,4095);
#else
                float n = (rec->pendingTurn / 180.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
            if (mask & 0x10)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->lookUpDownAngle,90.0f,4095);
#else
                float n = (rec->lookUpDownAngle / 90.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
        }

         
        {
            const unsigned int weaponZoom = static_cast<unsigned int>(rec->weaponZoom);
            if (weaponZoom > 3)
            {
                stream.setError(4);
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << static_cast<int>(weaponZoom)
                    << " lower " << 0 << " upper: " << 3;
            }
            else
            {
                unsigned int bits = 0;
                do
                    ++bits;
                while ((1u << (bits & 31u)) - 1 < 4);               
                unsigned int scratch = weaponZoom;
                stream.writeBits(&scratch, bits);
            }
        }
        {
            const unsigned int weaponState = static_cast<unsigned int>(rec->weaponState);
            if (weaponState > 1)
            {
                stream.setError(4);
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << static_cast<int>(weaponState)
                    << " lower " << 0 << " upper: " << 1;
            }
            else
            {
                unsigned int bits = 0;
                do
                    ++bits;
                while ((1u << (bits & 31u)) - 1 < 2);               
                unsigned int scratch = weaponState;
                stream.writeBits(&scratch, bits);
            }
        }

         
        {
            unsigned int flag = rec->isSkyDiving ? 1u : 0u;
            stream.writeBits(&flag, 1);
        }
        {
            unsigned int flag = rec->isSwimming ? 1u : 0u;
            stream.writeBits(&flag, 1);
        }
        {
            unsigned int flag = rec->weaponStowed ? 1u : 0u;
            stream.writeBits(&flag, 1);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x400)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->smoothedForward,50.0f,65535);
#else
                float n = (rec->smoothedForward / 50.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 65535.0f);
#endif
                stream.writeBits(&q, 16);
            }
            if (mask & 0x800)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->smoothedStrafe,50.0f,65535);
#else
                float n = (rec->smoothedStrafe / 50.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 65535.0f);
#endif
                stream.writeBits(&q, 16);
            }
        }
        else
        {
            if (mask & 0x400)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->smoothedForward,50.0f,1023);
#else
                float n = (rec->smoothedForward / 50.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 1023.0f);
#endif
                stream.writeBits(&q, 10);
            }
            if (mask & 0x800)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::packSigned(rec->smoothedStrafe,50.0f,1023);
#else
                float n = (rec->smoothedStrafe / 50.0f + 1.0f) * 0.5f;
                if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
                unsigned int q = static_cast<unsigned int>(n * 1023.0f);
#endif
                stream.writeBits(&q, 10);
            }
        }

        {
            unsigned int flag = rec->responseByteFA ? 1u : 0u;
            stream.writeBits(&flag, 1);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x4000)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::pack((rec->sprintStamina),127);
#else
                float stamina = rec->sprintStamina;
                if (stamina < 0.0f) stamina = 0.0f; else if (stamina > 1.0f) stamina = 1.0f;
                unsigned int q = static_cast<unsigned int>(stamina * 127.0f);
#endif
                stream.writeBits(&q, 7);
            }
            if (mask & 0x4000)                              
            {
                unsigned int flag = rec->isSprinting ? 1u : 0u;
                stream.writeBits(&flag, 1);
            }
        }
        else if (mask & 0x4000)
        {
#if DEDICATED && !defined(_MSC_VER)
            unsigned int q = soldier_network_arithmetic::pack((rec->sprintStamina),31);
#else
            float stamina = rec->sprintStamina;
            if (stamina < 0.0f) stamina = 0.0f; else if (stamina > 1.0f) stamina = 1.0f;
            unsigned int q = static_cast<unsigned int>(stamina * 31.0f);
#endif
            stream.writeBits(&q, 5);
        }

         
        const int inventorySize =
            static_cast<const world::SoldierTemplate*>(soldier->getTemplate())->getInventorySize();
        if (mask & 0x1000)
        {
#if DEDICATED && !defined(_MSC_VER)
            const unsigned value=static_cast<unsigned>(rec->itemIndex)+1u;
            const unsigned upper=static_cast<unsigned>(inventorySize)+1u;
#else
            const unsigned int value = static_cast<unsigned int>(rec->itemIndex + 1);
            const unsigned int upper = static_cast<unsigned int>(inventorySize + 1);
#endif
            if (value > upper)
            {
                stream.setError(4);
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << static_cast<int>(value)
                    << " lower " << 0 << " upper: " << static_cast<int>(upper);
            }
            else
            {
#if DEDICATED && !defined(_MSC_VER)
                const unsigned bits=object_network_arithmetic::rangeBits(upper);
#else
                unsigned int bits = 0;
                if (inventorySize != -2)
                {
                    do
                        ++bits;
                    while (static_cast<unsigned int>(inventorySize + 2) > (1u << (bits & 31u)) - 1);
                }
#endif
                unsigned int scratch = value;
                stream.writeBits(&scratch, bits);
            }
        }

        if (mask & 0x2000)
        {
            unsigned int latch = static_cast<unsigned int>(rec->poseInputLatch);
            stream.writeBits(&latch, 2);
        }

         
        if (precision == io::StatePrecisionFull && (mask & 0x20000))
        {
#if DEDICATED && !defined(_MSC_VER)
            unsigned int q = soldier_network_arithmetic::packSigned(rec->currentAbility,1.0f,127);
#else
            float n = (rec->currentAbility + 1.0f) * 0.5f;
            if (n < 0.0f) n = 0.0f; else if (n > 1.0f) n = 1.0f;
            unsigned int q = static_cast<unsigned int>(n * 127.0f);
#endif
            stream.writeBits(&q, 7);
        }

         
        if (mask & 0x10000)
        {
            const unsigned int ladderId = rec->ladderId;
            if (ladderId > 0xFF)
            {
                stream.setError(4);
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << static_cast<int>(ladderId)
                    << " lower " << 0 << " upper: " << 255;
            }
            else
            {
                unsigned int bits = 0;
                do
                    ++bits;
                while ((1u << (bits & 31u)) - 1 < 0x100);           
                unsigned int scratch = ladderId;
                stream.writeBits(&scratch, bits);
            }
            if (rec->ladderId)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::pack((rec->ladderState),4095);
#else
                float state = rec->ladderState;
                if (state < 0.0f) state = 0.0f; else if (state > 1.0f) state = 1.0f;
                unsigned int q = static_cast<unsigned int>(state * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
        }

         
        if (mask & 0x100000)
        {
            unsigned int ziplineId = rec->ziplineId;
            stream.writeBits(&ziplineId, 16);
            if (rec->ziplineId)
            {
#if DEDICATED && !defined(_MSC_VER)
                unsigned int q = soldier_network_arithmetic::pack((rec->ziplineState),4095);
#else
                float state = rec->ziplineState;
                if (state < 0.0f) state = 0.0f; else if (state > 1.0f) state = 1.0f;
                unsigned int q = static_cast<unsigned int>(state * 4095.0f);
#endif
                stream.writeBits(&q, 12);
            }
        }

         
        rec->ammoStatus &= 0xF;
        if (mask & 0x80000)
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 0x10);                
            unsigned int scratch = static_cast<unsigned int>(rec->ammoStatus);
            stream.writeBits(&scratch, bits);
        }
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    const bool fullControl =
        stateMask == 0xFFFFFFFFu && precision == io::StatePrecisionFull;

    return true;
}

 
 
void SoldierNetworkable::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                                      io::BaseLineData*  , int precision)
/* RECON: different 33:28540 */ {
    typedef world::object_detail::LayoutAccess L;
    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(L::armorComponent(soldier));

    const bool isFullUpdate = makeRoomForNextUpdate(ghostActive);
    UPDATE* const rec = getUpdateAndMarkUsed(static_cast<unsigned int>(m_next));
    if (m_prev != m_next)
        *rec = *getUpdate(static_cast<unsigned int>(m_prev));           
    rec->time = updateTime;

    m_updateStartBitPos = stream.getBitPosition();                      

    unsigned int mask = 0;
    stream.readBits(&mask, 21);
    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/SoldierNetworkable.cpp", 760, __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }

    if (mask & 0x40)
    {
        unsigned int hitPoints = 0;
        stream.readBits(&hitPoints, 8);
        rec->hitPoints = static_cast<int>(hitPoints);
        if (mask & 0x40)
        {
            unsigned int lastDamageType = 0;
            stream.readBits(&lastDamageType, 1);
            rec->lastDamageType = static_cast<int>(lastDamageType);
        }
        if (armor)
        {
            armor->setLastDamageType(rec->lastDamageType);
#if DEDICATED && !defined(_MSC_VER)
            const float fraction=soldier_network_arithmetic::ratio(static_cast<unsigned>(rec->hitPoints),255);
            const float maximum=armor->getMaxHitPoints();
            armor->setHitPoints(((float)((((maximum))*((fraction))))));
#else
            armor->setHitPoints(armor->getMaxHitPoints()
                                * (static_cast<float>(rec->hitPoints) / 255.0f));
#endif
        }
    }

    if (mask & 0x20)
    {
        unsigned int bits = 0;
        do
            ++bits;
        while ((1u << (bits & 31u)) - 1 < 5);
        unsigned int pose = 0;
        stream.readBits(&pose, bits);
        rec->pose = static_cast<int>(pose);
    }
    if (mask & 0x20)
    {
        unsigned int bits = 0;
        do
            ++bits;
        while ((1u << (bits & 31u)) - 1 < 5);
        unsigned int requestedPose = 0;
        stream.readBits(&requestedPose, bits);
        rec->requestedPose = static_cast<int>(requestedPose);
    }

    if (static_cast<short>(mask) < 0)                       
    {
        if (soldier->m_ragDoll)
            soldier->m_ragDoll->readCurrentState(&stream);
        else
            anim::RagDoll::skipCurrentState(&stream);
    }
    else
    {
         
        if (mask & 0x1)
        {
            rec->absoluteTrans =
                stream.readCompressedVector(stream.getCompressionVector(), 0.001f);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x80)
                rec->positionalSpeed =
                    stream.readCompressedVector(s_speedCompressionVector, 0.001f);
            if (mask & 0x100)
                rec->positionalAcceleration =
                    stream.readCompressedVector(s_speedCompressionVector, 0.000099999997f);
            if (mask & 0x200)
                rec->positionalFriction =
                    stream.readCompressedVector(s_speedCompressionVector, 0.000099999997f);
            if (mask & 0x40000)
                rec->localLinearSpeed =
                    stream.readCompressedVector(s_speedCompressionVector, 0.001f);
        }
        else if (mask & 0x80)
        {
            rec->positionalSpeed =
                stream.readCompressedVector(s_speedCompressionVector, 0.010000001f);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x2)
                stream.readBits(&rec->facingDegrees, 32);
            if (mask & 0x4)
                stream.readBits(&rec->lookLeftRightAngle, 32);
            if (mask & 0x8)
                stream.readBits(&rec->pendingTurn, 32);
            if (mask & 0x10)
                stream.readBits(&rec->lookUpDownAngle, 32);
        }
        else
        {
             
            if (mask & 0x2)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->facingDegrees = soldier_network_arithmetic::unpackSigned(q,4095,0.00048840052f,360.0f);
#else
                float centred = static_cast<float>(q) / 4095.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.00048840052f)
                    centred = 0.0f;
                rec->facingDegrees = centred * 360.0f;
#endif
            }
            if (mask & 0x4)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->lookLeftRightAngle = soldier_network_arithmetic::unpackSigned(q,4095,0.00048840052f,90.0f);
#else
                float centred = static_cast<float>(q) / 4095.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.00048840052f)
                    centred = 0.0f;
                rec->lookLeftRightAngle = centred * 90.0f;
#endif
            }
            if (mask & 0x8)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->pendingTurn = soldier_network_arithmetic::unpackSigned(q,4095,0.00048840052f,180.0f);
#else
                float centred = static_cast<float>(q) / 4095.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.00048840052f)
                    centred = 0.0f;
                rec->pendingTurn = centred * 180.0f;
#endif
            }
            if (mask & 0x10)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->lookUpDownAngle = soldier_network_arithmetic::unpackSigned(q,4095,0.00048840052f,90.0f);
#else
                float centred = static_cast<float>(q) / 4095.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.00048840052f)
                    centred = 0.0f;
                rec->lookUpDownAngle = centred * 90.0f;
#endif
            }
        }

         
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 4);
            unsigned int weaponZoom = 0;
            stream.readBits(&weaponZoom, bits);
            rec->weaponZoom = static_cast<int>(weaponZoom);
        }
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 2);
            unsigned int weaponState = 0;
            stream.readBits(&weaponState, bits);
            rec->weaponState = static_cast<int>(weaponState);
        }
        {
            unsigned int flag = 0;
            stream.readBits(&flag, 1);
            rec->isSkyDiving = (flag == 1);
        }
        {
            unsigned int flag = 0;
            stream.readBits(&flag, 1);
            rec->isSwimming = (flag == 1);
        }
        {
            unsigned int flag = 0;
            stream.readBits(&flag, 1);
            rec->weaponStowed = (flag == 1);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x400)
            {
                unsigned int q = 0;
                stream.readBits(&q, 16);
#if DEDICATED && !defined(_MSC_VER)
                rec->smoothedForward = soldier_network_arithmetic::unpackSigned(q,65535,0.000030518044f,50.0f);
#else
                float centred = static_cast<float>(q) / 65535.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.000030518044f)
                    centred = 0.0f;
                rec->smoothedForward = centred * 50.0f;
#endif
            }
            if (mask & 0x800)
            {
                unsigned int q = 0;
                stream.readBits(&q, 16);
#if DEDICATED && !defined(_MSC_VER)
                rec->smoothedStrafe = soldier_network_arithmetic::unpackSigned(q,65535,0.000030518044f,50.0f);
#else
                float centred = static_cast<float>(q) / 65535.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.000030518044f)
                    centred = 0.0f;
                rec->smoothedStrafe = centred * 50.0f;
#endif
            }
        }
        else
        {
            if (mask & 0x400)
            {
                unsigned int q = 0;
                stream.readBits(&q, 10);
#if DEDICATED && !defined(_MSC_VER)
                rec->smoothedForward = soldier_network_arithmetic::unpackSigned(q,1023,0.0019550342f,50.0f);
#else
                float centred = static_cast<float>(q) / 1023.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.0019550342f)
                    centred = 0.0f;
                rec->smoothedForward = centred * 50.0f;
#endif
            }
            if (mask & 0x800)
            {
                unsigned int q = 0;
                stream.readBits(&q, 10);
#if DEDICATED && !defined(_MSC_VER)
                rec->smoothedStrafe = soldier_network_arithmetic::unpackSigned(q,1023,0.0019550342f,50.0f);
#else
                float centred = static_cast<float>(q) / 1023.0f;
                centred = centred + centred - 1.0f;
                if (std::fabs(centred) <= 0.0019550342f)
                    centred = 0.0f;
                rec->smoothedStrafe = centred * 50.0f;
#endif
            }
        }

        {
            unsigned int flag = 0;
            stream.readBits(&flag, 1);
            rec->responseByteFA = (flag == 1);
        }

         
        if (precision == io::StatePrecisionFull)
        {
            if (mask & 0x4000)
            {
                unsigned int q = 0;
                stream.readBits(&q, 7);
#if DEDICATED && !defined(_MSC_VER)
                rec->sprintStamina = soldier_network_arithmetic::ratio(q,127);
#else
                rec->sprintStamina = static_cast<float>(q) / 127.0f;
#endif
            }
            if (mask & 0x4000)
            {
                unsigned int flag = 0;
                stream.readBits(&flag, 1);
                rec->isSprinting = (flag == 1);
            }
        }
        else if (mask & 0x4000)
        {
            unsigned int q = 0;
            stream.readBits(&q, 5);
#if DEDICATED && !defined(_MSC_VER)
            rec->sprintStamina = soldier_network_arithmetic::ratio(q,31);
#else
            rec->sprintStamina = static_cast<float>(q) / 31.0f;
#endif
        }

         
        const int inventorySize =
            static_cast<const world::SoldierTemplate*>(soldier->getTemplate())->getInventorySize();
        if (mask & 0x1000)
        {
#if DEDICATED && !defined(_MSC_VER)
            const unsigned bits=object_network_arithmetic::rangeBits(static_cast<unsigned>(inventorySize)+1u);
#else
            unsigned int bits = 0;
            if (inventorySize != -2)
            {
                do
                    ++bits;
                while (static_cast<unsigned int>(inventorySize + 2) > (1u << (bits & 31u)) - 1);
            }
#endif
            unsigned int value = 0;
            stream.readBits(&value, bits);
            rec->itemIndex = static_cast<int>(value) - 1;
        }

        if (mask & 0x2000)
        {
            unsigned int latch = 0;
            stream.readBits(&latch, 2);
            rec->poseInputLatch = static_cast<int>(latch);
        }

        if (precision == io::StatePrecisionFull && (mask & 0x20000))
        {
            unsigned int q = 0;
            stream.readBits(&q, 7);
#if DEDICATED && !defined(_MSC_VER)
            rec->currentAbility = soldier_network_arithmetic::unpackSigned(q,127,0.015748031f,1.0f);
#else
            float centred = static_cast<float>(q) / 127.0f;
            centred = centred + centred - 1.0f;
            if (std::fabs(centred) <= 0.015748031f)
                centred = 0.0f;
            rec->currentAbility = centred;
#endif
        }

         
        if (mask & 0x10000)
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 0x100);
            unsigned int ladderId = 0;
            stream.readBits(&ladderId, bits);
            rec->ladderId = ladderId;
            if (rec->ladderId)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->ladderState = soldier_network_arithmetic::ratio(q,4095);
#else
                rec->ladderState = static_cast<float>(q) / 4095.0f;
#endif
            }
        }
        if (mask & 0x100000)
        {
            unsigned int ziplineId = 0;
            stream.readBits(&ziplineId, 16);
            rec->ziplineId = ziplineId;
            if (rec->ziplineId)
            {
                unsigned int q = 0;
                stream.readBits(&q, 12);
#if DEDICATED && !defined(_MSC_VER)
                rec->ziplineState = soldier_network_arithmetic::ratio(q,4095);
#else
                rec->ziplineState = static_cast<float>(q) / 4095.0f;
#endif
            }
        }

        if (mask & 0x80000)
        {
            unsigned int bits = 0;
            do
                ++bits;
            while ((1u << (bits & 31u)) - 1 < 0x10);
            unsigned int ammo = 0;
            stream.readBits(&ammo, bits);
            rec->ammoStatus = static_cast<int>(ammo);
        }
    }

     
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/SoldierNetworkable.cpp", 870, __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }

    if (static_cast<short>(mask) < 0)
        return;                                             

     

     
    const unsigned int currentLadderId = soldier->getLadderId();
    if (rec->ladderId != currentLadderId)
    {
        if (currentLadderId)
        {
            world::Ladder* const oldLadder = world::ladderMap[static_cast<int>(currentLadderId)];
            if (oldLadder)
                oldLadder->detachSoldier(soldier);
        }
        setSoldierTransformation(soldier, identityAt(rec->absoluteTrans), isFullUpdate);
        if (rec->ladderId)
        {
            world::Ladder* const newLadder = world::ladderMap[static_cast<int>(rec->ladderId)];
            if (newLadder)
                newLadder->attachSoldier(soldier);
        }
    }

     
    const unsigned int currentZiplineId = soldier->getZiplineId();
    if (rec->ziplineId != currentZiplineId)
    {
        if (currentZiplineId)
        {
            world::Zipline* const oldZipline = world::ziplineMap[static_cast<int>(currentZiplineId)];
            if (oldZipline)
                oldZipline->detachSoldier(soldier);
        }
        {
            const Mat4 m = identityAt(rec->absoluteTrans);
            if (L::parent(soldier))
                soldier->setRelativeTransformation(m);
            else
                soldier->setAbsoluteTransformation(m);
        }
        if (rec->ziplineId)
        {
            world::Zipline* const newZipline = world::ziplineMap[static_cast<int>(rec->ziplineId)];
            if (newZipline)
                newZipline->attachSoldier(soldier);
        }
    }

    soldier->m_byte315 = 1;                                 

    world::SoldierPhysicsNode* const phys =
        static_cast<world::SoldierPhysicsNode*>(L::physicsNode(soldier));

    if (isFullUpdate)
    {
         
        if (soldier->getLadderId())
        {
            world::Ladder* const ladder = world::ladderMap[static_cast<int>(rec->ladderId)];
            ladder->setCurrentState(soldier, rec->ladderState);
        }
        if (soldier->getZiplineId())
        {
            world::Zipline* const zipline = world::ziplineMap[static_cast<int>(rec->ziplineId)];
            zipline->setCurrentState(soldier, rec->ziplineState);
        }
        if (!L::parent(soldier) && !soldier->m_ragDoll)
            setSoldierTransformation(soldier, identityAt(rec->absoluteTrans), true);

        if (mask & 0x2)
            soldier->m_facingDegrees = rec->facingDegrees;
        if (mask & 0x4)
            soldier->m_lookLeftRightAngle = rec->lookLeftRightAngle;
        if (mask & 0x8)
            soldier->m_float214 = rec->pendingTurn;
        if (mask & 0x10)
            soldier->m_lookUpDownAngle = rec->lookUpDownAngle;
        if (mask & 0x20)
        {
            soldier->m_pose = rec->pose;
            soldier->m_requestedPose = rec->requestedPose;
        }

        if (phys)
        {
            if (phys->getIsMobile())
            {
                 
                float yawRate = 0.0f;
                if (static_cast<unsigned int>(m_count) > 1u)
                {
                    UPDATE* const before =
                        getUpdate((static_cast<unsigned int>(m_next) + 3) & 3);
                    if (before)
                    {
#if DEDICATED && !defined(_MSC_VER)
                        const __typeof__((((rec->time))-((before->time)))) dt = (((rec->time))-((before->time)));
                        if (((dt)>((0))))
                            yawRate=soldier_network_arithmetic::yawRate(before->facingDegrees,rec->facingDegrees,dt);
#else
                        const float dt = rec->time - before->time;
                        if (dt > 0.0f)
                            yawRate = (rec->facingDegrees - before->facingDegrees) / (dt / 1000.0f);
#endif
                    }
                }
                phys->setPositionalSpeed(rec->positionalSpeed);
                Vec3 rotational;
                rotational.x = 0.0f; rotational.y = yawRate; rotational.z = 0.0f;
                phys->setRotationalSpeed(rotational);
            }
            if (mask & 0x100)
                phys->setPositionalAcceleration(rec->positionalAcceleration);
            if (mask & 0x200)
                phys->setPositionalFriction(rec->positionalFriction);
            if (mask & 0x40000)
                phys->setLocalLinearSpeed(rec->localLinearSpeed);

             
             
            Vec3 zero;
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            phys->setRotationalFriction(zero);
            phys->setRotationalSpeed(zero);
            phys->setRotationalAcceleration(zero);
        }

        if (mask & 0x400)
            soldier->m_smoothedForward = rec->smoothedForward;
        if (mask & 0x800)
            soldier->m_smoothedStrafe = rec->smoothedStrafe;

        world::SoldierResponsePhysics* const response =
            static_cast<world::SoldierResponsePhysics*>(L::responsePhysics(soldier));
        if (response)
            response->m_byteFA = rec->responseByteFA;

        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            soldier->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
        {
            pco->setSprintStamina(rec->sprintStamina);
            if (precision == io::StatePrecisionFull)
                pco->setIsSprinting(rec->isSprinting != 0);
        }

        if (mask & 0x20000)
            soldier->setCurrentAbility(rec->currentAbility);

        setSoldierStateHACK();
    }

    soldier->setIsSkyDiving(rec->isSkyDiving != 0);         
    soldier->m_isSwimming = rec->isSwimming != 0;

     
    if (mask & 0x1000)
    {
         
         
        world::IPlayer* const occupant =
            static_cast<world::ISoldier*>(soldier)->getOccupingPlayer();
        if (occupant)
            occupant->setFlags(g_playerFlagBit3);

        soldier->m_weaponStowed = rec->weaponStowed != 0;

        if (rec->itemIndex != -1)
        {
             
            world::IPlayerControlObject* pco = 0;
            for (world::IObject* holder = soldier; holder;
                 holder = L::parent(holder))
            {
                pco = static_cast<world::IPlayerControlObject*>(
                    holder->queryInterface(world::IID_IPlayerControlObject));
                if (pco)
                    break;
            }
            std::vector<world::IObject*>* const weapons =
                static_cast<std::vector<world::IObject*>*>(pco->getWeapons(0));
            for (std::vector<world::IObject*>::iterator it = weapons->begin();
                 it != weapons->end(); ++it)
            {
                world::IObject* const firearm = *it;
                world::IItemObject* itemFace = 0;
                if (firearm)
                    itemFace = static_cast<world::IItemObject*>(
                        firearm->queryInterface(world::IID_IItemObject));
                 
                 
                if (itemFace->getItemIndex() == rec->itemIndex)
                {
                    if (pco->getActiveWeapon(0) != firearm)
                        pco->setActiveWeapon(firearm, 0);
                    break;
                }
            }
        }

        soldier->enableItem(static_cast<char>(rec->itemIndex));    

        const int activeIndex = soldier->m_activeItemIndex;
        soldier->m_weaponStowed = rec->weaponStowed != 0;          
        if (activeIndex != -1)
        {
            world::IObject* const item = soldier->getItem(activeIndex);
            world::IItemObject* itemFace = 0;
            if (item)
                itemFace = static_cast<world::IItemObject*>(
                    item->queryInterface(world::IID_IItemObject));
             
            if (rec->weaponStowed)
                itemFace->disableItem();
            else
                itemFace->enableItem();
        }

        if (occupant)
        {
            Flag32Bits<world::IPlayer> inverse;
            inverse.set   = g_playerFlagBit3.clear;
            inverse.clear = g_playerFlagBit3.set;
            occupant->setFlags(inverse);
        }
    }

    if (mask & 0x2000)
        soldier->m_poseInputLatch = rec->poseInputLatch;

     
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            soldier->queryInterface(world::IID_IPlayerControlObject));
        world::IObject* const activeWeapon = pco->getActiveWeapon(0);   
        void* weaponObject = 0;
        if (activeWeapon)
            weaponObject = activeWeapon->queryInterface(world::IID_IWeaponObject);
        if (weaponObject)
        {
            world::IPlayer* occupant = 0;
            if (soldier)
                occupant = soldier->getOccupingPlayer();
            if (!soldier || !occupant || occupant->getIsRemote())
            {
                weaponObjectSetZoom(weaponObject, rec->weaponZoom);               
                weaponObjectSetWeaponState(weaponObject,
                                           static_cast<unsigned int>(rec->weaponState));    
            }
        }
    }

    if (mask & 0x80000)
        soldier->setAmmoStatus(rec->ammoStatus);

    soldier->m_byte315 = 0;
}

 
 
 
 
 
 
void SoldierNetworkable::predict(float now)
/* RECON: different 33:60628 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=soldier_network_arithmetic;
    typedef world::object_detail::LayoutAccess L;
    if (m_forceFullUpdate) return;
    m_next=m_head;
    world::SoldierPhysicsNode* const phys=static_cast<world::SoldierPhysicsNode*>(L::physicsNode(m_object));
    UPDATE* const newest=getUpdate(static_cast<unsigned>(m_head));
    if (!newest) return;
    UPDATE* const previous=getUpdate((static_cast<unsigned>(m_head)+3)&3);
    if (!previous) return;
    float ringDt=(0);
    if (phys) {
        float yaw=0;
        if (static_cast<unsigned>(m_count)>1) {
            ringDt=(((newest->time))-((previous->time)));
            if (((ringDt)>((0)))) yaw=a::yawRate(previous->facingDegrees,newest->facingDegrees,ringDt);
        }
         
        const float savedDt=((float)(ringDt));
        if (phys->getIsMobile()) {
            phys->setPositionalSpeed(newest->positionalSpeed);
            phys->setRotationalSpeed(Vec3(0,yaw,0));
        }
        ringDt=(savedDt);
    }
     
    float t=(((now))-((static_cast<unsigned>(io::networkManager->getInterpolationTime()))));
    if (((t)>((newest->time)))) {
        const float limit=(static_cast<unsigned>(io::networkManager->getExtrapolationTime()));
        const float elapsed=((t)-((newest->time)));
        if (!((limit)>=(elapsed))) {
            world::Soldier* const soldier=static_cast<world::Soldier*>(m_object);
            if (!L::parent(soldier)) {
                if (!soldier->m_ragDoll) predict_setSoldierTransformation(soldier,identityAt(newest->absoluteTrans));
                m_dword10=0;
            }
            setPredictedState(static_cast<world::Soldier*>(m_object),0,newest,0);
            return;
        }
        float span=ringDt;
        if (span==(0)) span=limit;
        world::Soldier* const soldier=static_cast<world::Soldier*>(m_object);
        if (!L::parent(soldier) && !soldier->m_ragDoll) {
            const Vec3 position=a::extrapolate(newest->absoluteTrans,newest->positionalSpeed,elapsed,span);
            if (!soldier->m_ragDoll) predict_setSoldierTransformation(soldier,identityAt(position));
            m_dword10=1;
        }
        setPredictedState(static_cast<world::Soldier*>(m_object),0,newest,0);
        return;
    }
     
    const float searchTime=((float)(t));
    const double savedTime=((double)(t));
    unsigned lo=0,hi=0;
    UPDATE* high=0;
    UPDATE* low=0;
    bool bracketed=findEmbracingIndices(searchTime,&lo,&hi);
    if (bracketed) {
        high=getUpdate(hi);
        low=getUpdate(lo);
        bracketed=high && low;
    }
    t=(savedTime);
    float span=(0);
    if (bracketed) span=(((high->time))-((low->time)));
    if (!bracketed || !((span)>((0))) || !(((500))>(span))) {
        world::Soldier* const soldier=static_cast<world::Soldier*>(m_object);
        if (!L::parent(soldier)) {
            if (!soldier->m_ragDoll) predict_setSoldierTransformation(soldier,identityAt(newest->absoluteTrans));
            m_dword10=0;
        }
        setPredictedState(static_cast<world::Soldier*>(m_object),0,newest,0);
        return;
    }
    float fraction=1;
    if (((span)>((1)))) fraction=((float)(((((t)-((low->time))))/(span))));
    Mat4 m=Mat4::getIdentity();
    setRotationZXY(m,a::interpolate(low->facingDegrees,high->facingDegrees,fraction),
        a::interpolate(low->lookUpDownAngle,high->lookUpDownAngle,fraction),0);
    m.m[12]=a::interpolate(low->absoluteTrans.x,high->absoluteTrans.x,fraction);
    m.m[13]=a::interpolate(low->absoluteTrans.y,high->absoluteTrans.y,fraction);
    m.m[14]=a::interpolate(low->absoluteTrans.z,high->absoluteTrans.z,fraction);
    world::Soldier* const soldier=static_cast<world::Soldier*>(m_object);
    if (!L::parent(soldier) && !soldier->m_ragDoll) {
        predict_setSoldierTransformation(soldier,m);
        m_dword10=2;
    }
    setPredictedState(static_cast<world::Soldier*>(m_object),low,high,fraction);
#else
    typedef world::object_detail::LayoutAccess L;

    if (m_forceFullUpdate)
        return;

    world::Soldier* const soldier = static_cast<world::Soldier*>(m_object);
    m_next = m_head;
    world::SoldierPhysicsNode* const phys =
        static_cast<world::SoldierPhysicsNode*>(L::physicsNode(soldier));

    UPDATE* const newest = getUpdate(static_cast<unsigned int>(m_head));
    if (!newest)
        return;
    UPDATE* const previous = getUpdate((static_cast<unsigned int>(m_head) + 3) & 3);
    if (!previous)
        return;

    float ringDt = 0.0f;
    if (phys)
    {
        float yawRate = 0.0f;
        if (static_cast<unsigned int>(m_count) > 1u)
        {
            ringDt = newest->time - previous->time;
            if (ringDt > 0.0f)
                yawRate = (newest->facingDegrees - previous->facingDegrees) / (ringDt / 1000.0f);
        }
        if (phys->getIsMobile())
        {
            phys->setPositionalSpeed(newest->positionalSpeed);
            Vec3 rotational;
            rotational.x = 0.0f; rotational.y = yawRate; rotational.z = 0.0f;
            phys->setRotationalSpeed(rotational);
        }
    }

    const float t = now - static_cast<float>(io::networkManager->getInterpolationTime());

    if (t > newest->time)
    {
        if (static_cast<float>(io::networkManager->getExtrapolationTime()) < t - newest->time)
        {
             
            if (!L::parent(soldier))
            {
                if (!soldier->m_ragDoll)
                    predict_setSoldierTransformation(soldier, identityAt(newest->absoluteTrans));
                m_dword10 = 0;
            }
            setPredictedState(soldier, 0, newest, 0.0f);
            return;
        }

         
        float span = ringDt;
        if (span == 0.0f)
            span = static_cast<float>(io::networkManager->getExtrapolationTime());
        if (!L::parent(soldier) && !soldier->m_ragDoll)
        {
            const float fraction = (t - newest->time) / span;
            const float seconds  = span / 1000.0f;
            Vec3 step;
            step.x = newest->positionalSpeed.x * seconds;
            step.y = newest->positionalSpeed.y * seconds;
            step.z = newest->positionalSpeed.z * seconds;
            Vec3 position;
            position.x = step.x * fraction + newest->absoluteTrans.x;
            position.y = step.y * fraction + newest->absoluteTrans.y;
            position.z = step.z * fraction + newest->absoluteTrans.z;
            if (!soldier->m_ragDoll)
                predict_setSoldierTransformation(soldier, identityAt(position));
            m_dword10 = 1;
        }
        setPredictedState(soldier, 0, newest, 0.0f);
        return;
    }

     
    unsigned int lo = 0, hi = 0;
    UPDATE* hiRec = 0;
    UPDATE* loRec = 0;
    bool bracketed = findEmbracingIndices(t, &lo, &hi);
    if (bracketed)
    {
        hiRec = getUpdate(hi);
        loRec = getUpdate(lo);
        bracketed = (hiRec != 0) && (loRec != 0);
    }
    float span2 = 0.0f;
    if (bracketed)
        span2 = hiRec->time - loRec->time;
    if (!bracketed || span2 <= 0.0f || span2 >= 500.0f)
    {
         
        if (!L::parent(soldier))
        {
            if (!soldier->m_ragDoll)
                predict_setSoldierTransformation(soldier, identityAt(newest->absoluteTrans));
            m_dword10 = 0;
        }
        setPredictedState(soldier, 0, newest, 0.0f);
        return;
    }

    float fraction = 1.0f;
    if (span2 > 1.0f)
        fraction = (t - loRec->time) / span2;

    Mat4 m = Mat4::getIdentity();
    const float facing   = fraction * (hiRec->facingDegrees - loRec->facingDegrees)
                         + loRec->facingDegrees;
    const float lookUpDown = loRec->lookUpDownAngle
                           + (hiRec->lookUpDownAngle - loRec->lookUpDownAngle) * fraction;
    setRotationZXY(m, facing, lookUpDown, 0.0f);
    Vec3 position;
    position.x = (hiRec->absoluteTrans.x - loRec->absoluteTrans.x) * fraction + loRec->absoluteTrans.x;
    position.y = (hiRec->absoluteTrans.y - loRec->absoluteTrans.y) * fraction + loRec->absoluteTrans.y;
    position.z = (hiRec->absoluteTrans.z - loRec->absoluteTrans.z) * fraction + loRec->absoluteTrans.z;
    m.m[12] = position.x;
    m.m[13] = position.y;
    m.m[14] = position.z;

    if (!L::parent(soldier) && !soldier->m_ragDoll)
    {
        predict_setSoldierTransformation(soldier, m);
        m_dword10 = 2;
    }
    setPredictedState(soldier, loRec, hiRec, fraction);
#endif
}

 
 
 
 
 
void SoldierNetworkable::setPredictedState(world::Soldier* soldier, const UPDATE* update1,
                                           const UPDATE* update2, float fraction)
/* RECON: different 33:67086 */ {
    typedef world::object_detail::LayoutAccess L;

    UPDATE* const current = getUpdate(static_cast<unsigned int>(m_next));

    world::SoldierResponsePhysics* const response =
        static_cast<world::SoldierResponsePhysics*>(L::responsePhysics(soldier));

    soldier->m_facingDegrees      = update2->facingDegrees;
    soldier->m_lookLeftRightAngle = update2->lookLeftRightAngle;
    soldier->m_float214           = update2->pendingTurn;
    soldier->m_lookUpDownAngle    = update2->lookUpDownAngle;
    soldier->m_pose               = update2->pose;
    soldier->m_requestedPose      = update2->requestedPose;
    if (response)
        response->m_byteFA = update2->responseByteFA;

    world::Soldier* const ownSoldier = static_cast<world::Soldier*>(m_object);
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        ownSoldier->queryInterface(world::IID_IPlayerControlObject));
    if (pco)
    {
        float stamina = update2->sprintStamina;
        if (update1)
#if DEDICATED && !defined(_MSC_VER)
            stamina = soldier_network_arithmetic::interpolate(update1->sprintStamina,stamina,fraction);
#else
            stamina = update1->sprintStamina + (stamina - update1->sprintStamina) * fraction;
#endif
        pco->setSprintStamina(stamina);
    }

    const unsigned int ladderId = soldier->getLadderId();
    if (ladderId)
    {
#if DEDICATED && !defined(_MSC_VER)
        if (update1)
        {
            const float state = soldier_network_arithmetic::interpolate(update1->ladderState, update2->ladderState, fraction);
            world::ladderMap[static_cast<int>(ladderId)]->setCurrentState(soldier, state);
        }
        else
        {
            world::Ladder* const ladder = world::ladderMap[static_cast<int>(ladderId)];
            ladder->setCurrentState(soldier, current->ladderState);
        }
#else
        world::Ladder* const ladder = world::ladderMap[static_cast<int>(ladderId)];
        if (update1)
        {
            const float state = update1->ladderState
                              + (update2->ladderState - update1->ladderState) * fraction;
            ladder->setCurrentState(soldier, state);
        }
        else
        {
            ladder->setCurrentState(soldier, current->ladderState);
        }
#endif
    }

    const unsigned int ziplineId = soldier->getZiplineId();
    if (ziplineId)
    {
#if DEDICATED && !defined(_MSC_VER)
        if (update1)
        {
            const float state = soldier_network_arithmetic::interpolate(update1->ziplineState, update2->ziplineState, fraction);
            world::ziplineMap[static_cast<int>(ziplineId)]->setCurrentState(soldier, state);
        }
        else
        {
            world::Zipline* const zipline = world::ziplineMap[static_cast<int>(ziplineId)];
            zipline->setCurrentState(soldier, current->ziplineState);
        }
#else
        world::Zipline* const zipline = world::ziplineMap[static_cast<int>(ziplineId)];
        if (update1)
        {
            const float state = update1->ziplineState
                              + (update2->ziplineState - update1->ziplineState) * fraction;
            zipline->setCurrentState(soldier, state);
        }
        else
        {
            zipline->setCurrentState(soldier, current->ziplineState);
        }
#endif
    }

    setSoldierStateHACK();
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:2250 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
