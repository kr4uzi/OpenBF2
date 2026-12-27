/* RECON: partial 33:2332 */ #line 1 "Game/Objects/Weapons/DeviationComponents/SoldierDeviationComp.cpp"
 
 
 
 
#include <iostream>
#include "SoldierDeviationComp.h"
#include "../../../../Platform/X87Compat.h"

#include <cmath>
#include <cstddef>
#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../Game/Soldier.h"
#include "../../IObject.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Input/PlayerInput.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/IResponsePhysics.h"
#include "../../../../Physics/SoldierResponse.h"      
#include "../../../../Scene/Object/ObjectUtil.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

float mappedInput(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    const unsigned int bit = static_cast<unsigned int>(index);
    return (input.mappingFlags & (1ULL << bit)) ? input.inputs[bit] : 0.0f;
}

float decayedValue(float value, float decrement)
/* RECON: unverified */ {
    const float result = value - decrement;
    return (0.0f > result) ? 0.0f : result;
}

float updatedValue(float value, float addition, float decrement, float maximum)
/* RECON: unverified */ {
    if (addition == 0.0f)
        return decayedValue(value, decrement);
    if (!(maximum > value))
    {
        const float result = value - decrement;
        return (maximum > result) ? maximum : result;
    }
    const float result = value + (addition - decrement);
    if (result > maximum)
        return maximum;
    return (0.0f > result) ? 0.0f : result;
}

void decayToZero(float& value, float decrement)
/* RECON: unverified */ {
    value -= decrement;
    if (value < 0.0f)
        value = 0.0f;
}

 
 
void updateDecayingAccumulator(float& value, float addition, float decrement, float maximum)
/* RECON: unverified */ {
    if (addition == 0.0f)
    {
        decayToZero(value, decrement);
    }
    else if (value >= maximum)
    {
        value -= decrement;
        if (value < maximum)
            value = maximum;
    }
    else
    {
        value += addition - decrement;
        if (value > maximum)
            value = maximum;
        if (value < 0.0f)
            value = 0.0f;
    }
}

}  

const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

SoldierDeviationComp::SoldierDeviationComp(SoldierDeviationCompTemplate* objectTemplate)
    : DeviationComp(objectTemplate)
    , m_soldierRefCount(1)
    , m_turnDeviation(0.0f)
    , m_speedDeviation(0.0f)
    , m_miscDeviation(0.0f)
    , m_poseModifier(1.0f)
    , m_zoomModifier(1.0f)
    , m_zoomed(false)
    , m_soldierRandom()
    , m_aiDeviation(0.0f)
    , m_soldierTemplate(objectTemplate)
{
     
}

 
SoldierDeviationComp::~SoldierDeviationComp()
{
}

void SoldierDeviationComp::addRef() { ++m_soldierRefCount; }
int SoldierDeviationComp::getRef() { return m_soldierRefCount; }

int SoldierDeviationComp::release()
{
    int remaining = m_soldierRefCount; --remaining; m_soldierRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* SoldierDeviationComp::queryInterface(unsigned int iid) const
/* RECON: different 33:62044 */ {
    void* result = const_cast<SoldierDeviationComp*>(this);
    if (iid != IID_IBase && iid != IID_IObjectComponent)
    {
        if (iid == IID_IWeaponComp)
            result = static_cast<IWeaponDeviationComp*>(const_cast<SoldierDeviationComp*>(this));
        else
            result = (iid == IID_IWeaponDeviationComp)
                ? static_cast<IWeaponDeviationComp*>(const_cast<SoldierDeviationComp*>(this)) : 0;
    }
    return result;
}

unsigned int SoldierDeviationComp::getInterfaceID() const
{
    extern const unsigned int IID_IWeaponDeviationComp;
    return IID_IWeaponDeviationComp;
}

void SoldierDeviationComp::updateComponent(float, unsigned int)
{
}

 
 
void SoldierDeviationComp::updateDeviation(io::PlayerInput input,
                                            bool movementState,
                                            bool firing)
/* RECON: different 33:22611 */ {
    IObject* const soldierObject = findClosestParentHavingNetworkable(m_initObject);
    if (soldierObject && soldierObject->getTemplate()
        && soldierObject->getTemplate()->getClassID() == CID_SoldierTemplate)
    {
        const float yaw = mappedInput(input, io::PIYaw);
        const float throttle = mappedInput(input, io::PIThrottle);
        const float mouseX = mappedInput(input, io::PIMouseLookX);
        const float mouseY = mappedInput(input, io::PIMouseLookY);

#if DEDICATED && !defined(_MSC_VER)
         
         
        
        float speedAddition = (0);
        if (((fabsf((throttle)))>((0.0099999998f))))
            speedAddition = (((m_soldierTemplate->getSpeedDevAddForward()))+(speedAddition));
        if (((fabsf((yaw)))>((0.0099999998f))))
            speedAddition = ((speedAddition)+((m_soldierTemplate->getSpeedDevAddStrafe())));
        const float speedMaximum = m_soldierTemplate->getSpeedDevMax();
        if (speedAddition == (0))
            m_speedDeviation = decayedValue(m_speedDeviation,m_soldierTemplate->getSpeedDevSub());
        else if ((((speedMaximum))>((m_speedDeviation)))) {
            const float result = ((speedAddition)+((m_speedDeviation)));
            m_speedDeviation = ((float)(((result)>((speedMaximum))) ? (speedMaximum) : result));
        } else {
            const float result = (((m_speedDeviation))-((m_soldierTemplate->getSpeedDevSub())));
            m_speedDeviation = ((float)((((speedMaximum))>(result)) ? (speedMaximum) : result));
        }
        float turnAddition = (0);
        if (((fabsf((mouseY)))>((0.0099999998f))))
            turnAddition = ((((fabsf((mouseY)))*((m_soldierTemplate->getTurnDevAddPitch()))))+(turnAddition));
        if (((fabsf((mouseX)))>((0.0099999998f))))
            turnAddition = ((((fabsf((mouseX)))*((m_soldierTemplate->getTurnDevAddYaw()))))+(turnAddition));
        m_turnDeviation = updatedValue(m_turnDeviation,turnAddition,
            m_soldierTemplate->getTurnDevSub(),m_soldierTemplate->getTurnDevMax());
        const float miscAddition = movementState ? (((0))+((m_soldierTemplate->getMiscDevAddJump()))) : (0);
        m_miscDeviation = updatedValue(m_miscDeviation,miscAddition,
            m_soldierTemplate->getMiscDevSub(),m_soldierTemplate->getMiscDevMax());
#else
        float speedAddition = 0.0f;
        if (std::fabs(throttle) > 0.0099999998f)
            speedAddition += m_soldierTemplate->getSpeedDevAddForward();
        if (std::fabs(yaw) > 0.0099999998f)
            speedAddition += m_soldierTemplate->getSpeedDevAddStrafe();

         
        if (speedAddition == 0.0f)
        {
            decayToZero(m_speedDeviation, m_soldierTemplate->getSpeedDevSub());
        }
        else if (m_speedDeviation >= m_soldierTemplate->getSpeedDevMax())
        {
            m_speedDeviation -= m_soldierTemplate->getSpeedDevSub();
            if (m_speedDeviation < m_soldierTemplate->getSpeedDevMax())
                m_speedDeviation = m_soldierTemplate->getSpeedDevMax();
        }
        else
        {
            m_speedDeviation += speedAddition;
            if (m_speedDeviation > m_soldierTemplate->getSpeedDevMax())
                m_speedDeviation = m_soldierTemplate->getSpeedDevMax();
        }

        float turnAddition = 0.0f;
        if (std::fabs(mouseY) > 0.0099999998f)
            turnAddition += std::fabs(mouseY) * m_soldierTemplate->getTurnDevAddPitch();
        if (std::fabs(mouseX) > 0.0099999998f)
            turnAddition += std::fabs(mouseX) * m_soldierTemplate->getTurnDevAddYaw();
        updateDecayingAccumulator(m_turnDeviation, turnAddition,
                                  m_soldierTemplate->getTurnDevSub(),
                                  m_soldierTemplate->getTurnDevMax());

        const float miscAddition = movementState
            ? m_soldierTemplate->getMiscDevAddJump()
            : 0.0f;
        updateDecayingAccumulator(m_miscDeviation, miscAddition,
                                  m_soldierTemplate->getMiscDevSub(),
                                  m_soldierTemplate->getMiscDevMax());
#endif

        SoldierPose pose = static_cast<Soldier*>(soldierObject)->getPose();
        if (!soldierObject->getParent())
        {
             
             
#if defined(_M_IX86)
            

#endif
            const SoldierResponsePhysics* const response =
                static_cast<const SoldierResponsePhysics*>(static_cast<IResponsePhysics*>(
                    object_detail::LayoutAccess::responsePhysics(soldierObject)));
            if (!response->m_byteFA)
                pose = SoldierPose_Stand;
        }

        switch (pose)
        {
        case SoldierPose_Stand:
        case SoldierPose_Swim:
            m_poseModifier = m_soldierTemplate->getDevModStand();
            break;
        case SoldierPose_Crouch:
            m_poseModifier = m_soldierTemplate->getDevModCrouch();
            break;
        case SoldierPose_Prone:
            m_poseModifier = m_soldierTemplate->getDevModLie();
            break;
        default:
            Debug(DEBUGTYPE_6,
                  "Game/Objects/Weapons/DeviationComponents/SoldierDeviationComp.cpp", 186, "")
                << "Unknown pose type";
            break;
        }

        m_zoomModifier = m_zoomed ? m_soldierTemplate->getDevModZoom() : 1.0f;
    }

    if (!firing)
#if DEDICATED && !defined(_MSC_VER)
    {
        const float value = m_fireDeviation - m_soldierTemplate->getFireDevSub();
        m_fireDeviation = ((float)((((0))>(value))
            ? (0) : value));
    }
#else
        decayToZero(m_fireDeviation, m_soldierTemplate->getFireDevSub());
#endif

#if DEDICATED && !defined(_MSC_VER)
     
     
    
    m_deviation = ((float)((((((((((((((m_fireDeviation))+((m_soldierTemplate->getMinDev()))))+((m_speedDeviation))))+((m_turnDeviation))))+((m_miscDeviation))))*((m_poseModifier))))*((m_zoomModifier)))));
#else
    const float fireAndMinimum = m_fireDeviation + m_soldierTemplate->getMinDev();
    m_deviation = (fireAndMinimum + m_speedDeviation + m_turnDeviation + m_miscDeviation)
                * m_poseModifier * m_zoomModifier;
#endif

    if (m_initObject)
    {
        IPlayer* const player = firearm()->getPlayer();
        if (player && player->getIsAIPlayer())
            m_deviation += m_aiDeviation;
    }
}

void SoldierDeviationComp::setZoom(int zoom)
{
    m_zoomed = zoom > 0;
}

 
void SoldierDeviationComp::reset()
{
    m_zoomed = false;
}

 
void SoldierDeviationComp::disable()
{
    m_zoomed = false;
}

float SoldierDeviationComp::getMinDeviation() const
{
    return m_soldierTemplate->getMinDev() * m_soldierTemplate->getDevModLie();
}

float SoldierDeviationComp::getMaxDeviation() const
/* RECON: different 33:49139 */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((float)(getMaxDeviationExtended()));
#else
    return (m_soldierTemplate->getFireDevMax()
          + m_soldierTemplate->getMinDev()
          + m_soldierTemplate->getTurnDevMax()
          + m_soldierTemplate->getSpeedDevMax()
          + m_soldierTemplate->getMiscDevMax())
          * m_soldierTemplate->getDevModStand();
#endif
}

#if DEDICATED && !defined(_MSC_VER)
float SoldierDeviationComp::getMaxDeviationExtended() const
/* RECON: unverified */ {
     
    
    return (((((((((((m_soldierTemplate->getFireDevMax()))+((m_soldierTemplate->getMinDev()))))+((m_soldierTemplate->getTurnDevMax()))))+((m_soldierTemplate->getSpeedDevMax()))))+((m_soldierTemplate->getMiscDevMax()))))*((m_soldierTemplate->getDevModStand())));
}
#endif

SoldierDeviationCompTemplate::SoldierDeviationCompTemplate()
    : DeviationCompTemplate()
    , m_soldierRefCount(1)
    , m_turnDevAddPitch(0.0f)
    , m_turnDevAddYaw(0.0f)
    , m_turnDevSub(0.0f)
    , m_turnDevMax(0.0f)
    , m_speedDevAddForward(0.0f)
    , m_speedDevAddStrafe(0.0f)
    , m_speedDevSub(0.0f)
    , m_speedDevMax(0.0f)
    , m_miscDevAddJump(0.0f)
    , m_miscDevSub(0.0f)
    , m_miscDevMax(0.0f)
    , m_devModStand(1.0f)
    , m_devModCrouch(1.0f)
    , m_devModLie(1.0f)
    , m_devModZoom(1.0f)
{
     
}

IObjectComponent* SoldierDeviationCompTemplate::createComponent()
{
    return new SoldierDeviationComp(this);
}
static int stub_22(int*) /* RECON: stub 33:21521 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }
bool SoldierDeviationCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!DeviationCompTemplate::makeScript(stream))
        return false;

     
    script << "ObjectTemplate.deviation.setTurnDev "
           << m_turnDevMax << " " << m_turnDevAddPitch << " "
           << m_turnDevAddYaw << " " << m_turnDevSub << std::endl;
    script << "ObjectTemplate.deviation.setSpeedDev "
           << m_speedDevMax << " " << m_speedDevAddForward << " "
           << m_speedDevAddStrafe << " " << m_speedDevSub << std::endl;
    script << "ObjectTemplate.deviation.setMiscDev "
           << m_miscDevMax << " " << m_miscDevAddJump << " "
           << m_miscDevSub << std::endl;

    if (m_devModStand != 1.0f)
        script << "ObjectTemplate.deviation.devModStand " << m_devModStand << std::endl;
    if (m_devModCrouch != 1.0f)
        script << "ObjectTemplate.deviation.devModCrouch " << m_devModCrouch << std::endl;
    if (m_devModLie != 1.0f)
        script << "ObjectTemplate.deviation.devModLie " << m_devModLie << std::endl;
    if (m_devModZoom != 1.0f)
        script << "ObjectTemplate.deviation.devModZoom " << m_devModZoom << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}
void SoldierDeviationComp::setAIDeviation(float deviation)
{
    m_aiDeviation = deviation;
}

SoldierDeviationCompTemplate::~SoldierDeviationCompTemplate()
/* RECON: different 33:56003 33:64602 */ {
}

void SoldierDeviationCompTemplate::addRef() { ++m_soldierRefCount; }

int SoldierDeviationCompTemplate::getRef() { return m_soldierRefCount; }

int SoldierDeviationCompTemplate::release()
{
    int remaining = m_soldierRefCount; --remaining; m_soldierRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* SoldierDeviationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:39371 */ {
    void* result = const_cast<SoldierDeviationCompTemplate*>(this);
    if (iid != IID_IBase && iid != IID_IObjectTemplateComponent
        && iid != IID_IWeaponCompTemplate)
        result = (iid == io::IID_IConsoleSaveable)
            ? static_cast<io::IConsoleSaveable*>(const_cast<SoldierDeviationCompTemplate*>(this)) : 0;
    return result;
}

unsigned int SoldierDeviationCompTemplate::getInterfaceID()
{
    extern const unsigned int IID_IWeaponDeviationCompTemplate;
    return IID_IWeaponDeviationCompTemplate;
}
void SoldierDeviationCompTemplate::objectCreated(IObject*) {}
void SoldierDeviationCompTemplate::objectDestroyed(IObject*) {}

void SoldierDeviationCompTemplate::setTemplate(IObjectTemplate*) {}

 
void* SoldierDeviationCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_SoldierDeviationCompTemplate)
        return this;
    return (classId == CID_DeviationCompTemplate) ? this : 0;
}

unsigned int SoldierDeviationCompTemplate::getClassID() const
{
    extern const unsigned int CID_SoldierDeviationCompTemplate;
    return CID_SoldierDeviationCompTemplate;
}

}  
}  
}  
