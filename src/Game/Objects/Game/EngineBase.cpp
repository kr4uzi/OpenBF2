/* RECON: partial 33:2670 */ #line 1 "Game/Objects/Game/EngineBase.cpp"
 

#include "EngineBase.h"
#include "CarEngine.h"
#include "Engine.h"
#include <typeinfo>
#include "../../../Physics/EngineArithmetic.h"
#include "../GameLogicComp/IArmorGLComp.h"         

#include <cmath>
#include <cstdlib>
#include <string>
#include <iostream>

#include "../../../Core/Ids.h"
#include "../../../Core/IBase.h"
#include "../../../Game/IGame.h"                              
#include "../../../Game/IGameClient.h"
#include "../../../Game/Utility/Vars.h"                       
#include "../../../Physics/HeightmapCluster.h"                
#include "../../../Physics/IPhysicsNode.h"                    
#include "../../../Physics/PhysicsUtil.h"                     
#include "../../../Scene/Object/ObjectUtil.h"                 
#include "../../../Sound/EngineSound.h"
#include "../EngineTemplate.h"
#include "../IObjectComponent.h"                              
#include "../IWindAffector.h"                                 
#include "../ObjectLayoutAccess.h"                           

namespace {
    int*   const g_square             = dice::hfe::Vars::getInt("tank-square", 1);
    float* const g_oldTurnMod         = dice::hfe::Vars::getFloat("old-turn-mod", 1.5f);
    float* const g_oldTurnLinit       = dice::hfe::Vars::getFloat("old-turn-limit", 1.0f);
    float* const g_flyingHeight       = dice::hfe::Vars::getFloat("flying_height", 110.0f);
    float* const g_engineRunningTimer = dice::hfe::Vars::getFloat("EngineRunningTimer", 5.0f);
}

namespace dice {
namespace hfe {
namespace io { extern const float playerInputAxes[]; }

extern IGame* game;                                           

namespace world {

extern IBase* heightmapCluster;                               

namespace {
    inline float readEngineMappedInput(const io::PlayerInput& input, io::PlayerInputMap map) // [CHOSEN, not recovered] existing helper name and signature
    /* RECON: unverified */ { // [CHOSEN, not recovered] existing mapped input helper scope
        const int index = static_cast<int>(map); // [CHOSEN, not recovered] local name and cast spelling
        if (index <= 63 && input.isMapped(index)) // [CHOSEN, not recovered] combined guard and accessor form
            return input.inputs[index]; // [CHOSEN, not recovered] direct indexed return form
        return 0.0f; // [CHOSEN, not recovered] shared zero return form
    } // [CHOSEN, not recovered] existing mapped input helper scope

    inline void setVector(Vec3& v, float x, float y, float z)
    /* RECON: unverified */ {
        v.x = x;
        v.y = y;
        v.z = z;
    }

    inline float clampValue(float value, float low, float high)
    /* RECON: unverified */ {
        return value < low ? low : (value > high ? high : value);
    }

    inline void windAffectorSetActive(IObjectComponent* windAffector, bool active)
    /* RECON: unverified */ {
        static_cast<IWindAffector*>(windAffector)->setIsActive(active);
    }

    inline IObjectComponent* findEngineArmorComponent(IObject* object)
    /* RECON: unverified */ {
        while (object)
        {
            IObjectComponent* armor = object->getArmorComponent();
            if (armor)
                return armor;
            object = object->getParent();
        }
        return 0;
    }
}

 
 
 
 
 
EngineBase::EngineBase(const EngineTemplate* objectTemplate)
    : RotationalBundle(objectTemplate)
    , m_template(objectTemplate)
    , m_dword1E0(0)
    , m_gear(1)
    , m_dword1F0(0)
/* RECON: different 33:10638 33:34837 */ {
    m_heat = 0.0f; m_accumulatedInput = 0.0f;
    m_soundRpm = 0.0f; m_input = 0.0f; m_float1C8 = 0.0f; m_float1CC = 0.0f;
    m_float1D0 = 0.0f; m_float1D4 = 0.0f; m_currentAngle = 0.0f;
    m_soundInput = 0.0f;                                                              
    m_dword1EC = 0.0f;                                                                   
    m_lightSource = 0;                                                                
    m_dword204 = 0;                                                                   
    m_runningTimer = 0.0f;                                                            
    m_engineRunning = false;                                                          
    m_wrecked = false;                                                                
    m_byte1DC = false;                                                                
    m_byte208 = false;                                                                
    updateFlags(0u, 0x800u);
}

 
static int stub_3(int*) /* RECON: stub 33:34837 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
EngineBase::~EngineBase()
{
}

void EngineBase::init()
{
    RotationalBundle::init();
    initSound();
    if (IObject* light = findFirstMatchingChild(this, CID_LightSource))
        m_lightSource = light;                                                        
    if (IWindAffector* windAffector = static_cast<IWindAffector*>(m_windAffector))
        windAffector->setIsActive(false);
    findDriveWheels(&m_driveWheel, 0, this);
}

 
 
 
void EngineBase::disableCachedObject()
/* RECON: different 33:40200 */ {
    RotationalBundle::disableCachedObject();
    reset();                                                                          
    if (m_wrecked)
        std::abort();
}

 
void EngineBase::enableCachedObject()
{
    RotationalBundle::enableCachedObject();
    if (IWindAffector* windAffector = static_cast<IWindAffector*>(m_windAffector))
        windAffector->setIsActive(false);
    findDriveWheels(&m_driveWheel, 0, this);
}

void EngineBase::reset()
{
    m_float1F4 = -1.0f;                                                               
    m_heat = 0.0f; m_accumulatedInput = 0.0f; m_soundRpm = 0.0f; m_float1D4 = 0.0f;
    m_input = 0.0f; m_float1C8 = 0.0f; m_float1CC = 0.0f; m_float1D0 = 0.0f;
    m_gear = 1;
    m_soundInput = 0.0f;
    m_currentAngle = 0.0f;
    m_dword1EC = 0;
    m_dword204 = 0;
    EngineSound* engineSound = m_engineSound.get();
    m_dword1E0 = 0;
    m_dword1F0 = 0;
    m_lightSource = 0;
    m_engineRunning = false;
    m_wrecked = false;
    m_byte1DC = false;
    m_byte208 = false;
    engineSound->setIsRunning(false, true, false);
    updateEngineSound();
    m_rotatesContinuously = true;                                                     
    updateFlags(0u, 0x800u);                                                          
    if (IWindAffector* windAffector = static_cast<IWindAffector*>(m_windAffector))
        windAffector->setIsActive(false);
}

 
 
 
 
void EngineBase::initSound()
/* RECON: different 33:50023 */ {
    const EngineSoundTemplate* soundTemplate = &m_template->m_engineSound;
    IObject* root = soundTemplate->m_byte01 ? getRootParent(this) : this;
    m_engineSound = std::auto_ptr<EngineSound>(
        new EngineSound(m_template, this, root, &m_template->m_engineSound, &m_soundRpm));
}

 
void EngineBase::initNetworkableComp()
/* RECON: different 33:17419 */ {
    if (m_template && m_template->getNetworkableInfo().compare("") != 0)
        setNetworkableComp(this, CID_EngineNetworkable);                              
}

void EngineBase::initSoundTemplates(EngineTemplate* objectTemplate)
{
    EngineSound::initTemplates(objectTemplate);
}

 
 
void EngineBase::handleFrameUpdate(float dt)
{
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    if ((((m_runningTimer))>((0)))) {
        const float next=(((m_runningTimer))-((dt)));
        m_runningTimer=((float)(next));
        if ((((0))>=(next))) {
            m_engineRunning=false; m_float1F4=0.5f;
            updateFlags(0u,0x2000u);
        }
    }
#else
    if (m_runningTimer > 0.0f)
    {
        m_runningTimer -= dt;
        if (m_runningTimer <= 0.0f)
        {
            m_engineRunning = false;
            m_float1F4 = 0.5f;
            updateFlags(0u, 0x2000u);
        }
    }
#endif
}

 
 
 
float EngineBase::mapInputToWantedAngle(float input, float maxAngle, float defaultAngle)
/* RECON: different 33:65223 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float value = clampValue(input, -1.0f, 1.0f);
    const float mapped = (maxAngle - defaultAngle) * value + defaultAngle;
    return ((mapped + mapped) * 3.1415927f) / 360.0f;
#else
    if (input < -1.0f)
        input = -1.0f;
    else if (input > 1.0f)
        input = 1.0f;
    return (defaultAngle + input * (maxAngle - defaultAngle)) * 0.01745329251994329577f;
#endif
}

 
LiveScalar EngineBase::mapWantedAngleToAngle(float wantedAngle, float dt, float angle, float speed)
{
    static const float degToRad = 0.017453292f;
    const float step = degToRad * speed * dt;
    if (angle > wantedAngle)
    {
        const float advanced = angle - step;
        return wantedAngle > advanced ? wantedAngle : advanced;
    }

    const float advanced = angle + step;
    return wantedAngle > advanced ? advanced : wantedAngle;
}

 
 
void EngineBase::accumulate(IPlayer*, Vec3& input, float dt)
/* RECON: different 33:26722 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    static float scale = 2.5f;
    m_accumulatedInput += input.z * scale * dt;
    input.z = clampValue(m_accumulatedInput, -1.0f, 1.0f);
    m_accumulatedInput = input.z;
#else
    static const float scale = 2.5f;
    m_accumulatedInput += input.z * scale * dt;
    if (m_accumulatedInput < -1.0f)
        input.z = -1.0f;
    else if (m_accumulatedInput > 1.0f)
        input.z = 1.0f;
    else
        input.z = m_accumulatedInput;
    m_accumulatedInput = input.z;
#endif
}

 
 
 
 
void EngineBase::handlePlayerInput(IPlayer* player, const io::PlayerInput& input, // [CHOSEN, not recovered] parameter names retained from reconstruction
                                   float dt, unsigned int) // [CHOSEN, not recovered] retained dt and unnamed parameter
{
    if (m_engineRunning == true && !m_wrecked) // [CHOSEN, not recovered] retained combined flag test
    {
        Vec3& rotationInput = m_rotationInput; // [CHOSEN, not recovered] vector reference name and form
        rotationInput.set(readEngineMappedInput(input, m_template->getInputToYaw()), // [CHOSEN, not recovered] vector setter and mapped input helper
                          readEngineMappedInput(input, m_template->getInputToPitch()), // [CHOSEN, not recovered] mapped input helper for pitch
                          readEngineMappedInput(input, m_template->getInputToRoll())); // [CHOSEN, not recovered] mapped input helper for roll

        if (m_template->m_remoteEngineInput != io::PINone) // [CHOSEN, not recovered] retained sentinel and test spelling
            rotationInput.x = readEngineMappedInput(input, m_template->m_remoteEngineInput); // [CHOSEN, not recovered] mapped input helper for override

        if (m_template->getAccumulate() != 0.0f) // [CHOSEN, not recovered] retained explicit nonzero test
            accumulate(player, rotationInput, dt); // [CHOSEN, not recovered] pass vector through local reference
    }
    else // [CHOSEN, not recovered] retained inactive branch form
    {
        m_rotationInput.set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] vector setter for zero stores
    }

    if (!m_template->m_canReverse) // [CHOSEN, not recovered] retained reverse guard form
    {
        float* rotation = &m_rotationInput.x; // [CHOSEN, not recovered] local pointer name and form
        for (int axis = 0; axis < 3; ++axis) // [CHOSEN, not recovered] axis name and loop form
        {
            float& mapped = rotation[axis]; // [CHOSEN, not recovered] local component reference and name
            const float& acceleration = (&m_template->m_acceleration.x)[axis]; // [CHOSEN, not recovered] acceleration reference name and indexing
            if (mapped * acceleration < 0.0f) // [CHOSEN, not recovered] product order and test spelling
                mapped = 0.0f; // [CHOSEN, not recovered] assignment through component reference
        }
    }
}

 
 
inline bool EngineBase::hasConstantRpm() const  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    return m_template->m_constantRpm;
}

void EngineBase::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:14416 */ {
    RotationalBundle::handleMessage(message, player, flag);
    const int m = static_cast<int>(message);
    switch (m)
    {
    case 0:
        if (!(m_template->getEngineType() & 0x10)) break;
         
    case 4:
        if (!m_wrecked)
        {
            m_engineRunning = true;
            m_float1F4 = -1.0f;
            updateFlags(0x800u, 0u);
            if (IWindAffector* windAffector = static_cast<IWindAffector*>(m_windAffector))
                windAffector->setIsActive(true);
            m_runningTimer = 0.0f;
            updateFlags(0u, 0x2000u);
        }
        break;
    case 1:
        if (!(m_template->getEngineType() & 0x10)) break;
        m_engineRunning = false;
        m_float1F4 = 0.5f;
        if (m_windAffector)
            windAffectorSetActive(m_windAffector, false);
        break;
    case 5:  // [CHOSEN, not recovered] behaviour of this case is unconfirmed
        if ((m_template->getEngineType() & 1) || (m_template->getEngineType() & 0x21))
        {
            const Vec3& position = getAbsolutePosition();
            const Vec3 pos(position.x, position.y, position.z);
            static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(pos.x, pos.z);
            Vec3 normal;
            if (!isObjectCloseToGround(getRootParent(this), normal, 0.0f))
            {
                m_engineRunning = true;
                if (m_template->getEngineType() == 33)
                {
                    m_runningTimer = *g_engineRunningTimer;
                    updateFlags(0x2000u, 0u);
                }
                if (m_windAffector)
                    windAffectorSetActive(m_windAffector, false);
            }
            else
            {
                m_engineRunning = false;
                m_float1F4 = 0.5f;
                if (m_windAffector)
                    windAffectorSetActive(m_windAffector, false);
            }
        }
        else
        {
            m_engineRunning = false;
            m_float1F4 = 0.5f;
            if (m_windAffector)
                windAffectorSetActive(m_windAffector, false);
        }
        break;
    case 24:
    {
        m_engineRunning = false;
        m_float1F4 = 0.5f;
        IObjectComponent* armor = findEngineArmorComponent(this);
        if (armor && static_cast<IArmorGLComp*>(armor)->isSendingMessage())           
            m_wrecked = true;
        if (m_windAffector)
            windAffectorSetActive(m_windAffector, false);
        break;
    }
    default:
        break;
    }
    if (m == 0 || m == 4 || m == 1 || m == 5 || m == 24)
    {
        IGameClient* client = game
            ? static_cast<IGameClient*>(game->queryInterface(IID_IGameClient)) : 0;
        const bool notLocal = !client || client->getIsReady();
        m_engineSound->setIsRunning(m_engineRunning, hasConstantRpm() || m == 24, notLocal);
    }
}

 
 
 
 
void EngineBase::updateEngineSound()
/* RECON: different 33:68357 */ {
    IObject* root = getRootParent(this);
    if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(root)))    
        m_engineSound->setVelocity(node->getPositionalSpeed());                       
    float rpm;
    if (m_template->getEngineType() & 0x20)
        rpm = clampValue(m_currentAngle + m_currentAngle, -0.5f, 0.5f) + 0.5f;
    else
        rpm = clampValue(m_input, -1.0f, 1.0f);
    m_soundRpm = rpm;                                                                 
    float rotational;
    if (!m_engineRunning)
    {
        rotational = 0.0f;
    }
    else
    {
        const bool engineOn = m_rotationInput.z != 0.0f;
        const int material = getWheelMaterials(m_driveWheel, 0);
        m_engineSound->update(engineOn, m_soundInput, material);
        rotational = m_soundRpm;
    }
    RotationalBundle::updateRotationalSound(false, rotational);
}

 
 
float EngineBase::getEngineIntensity()
{
#if DEDICATED && !defined(_MSC_VER)
     
    const int type = m_template->getEngineType();
    float value;
    if (type & 0x20) {
        const float angle = m_currentAngle;
        value = angle / (m_template->getMaxAngleOfAttack() * 0.017453292f);
    } else value = m_input;
    return std::fabs(clampValue(value, -1.0f, 1.0f));
#else
    float v;
    if (m_template->getEngineType() & 0x20)
        v = m_currentAngle / (m_template->getMaxAngleOfAttack() * 0.017453292f);      
    else
        v = m_input;
    if (v < -1.0f) v = -1.0f; else if (v > 1.0f) v = 1.0f;
    return std::fabs(v);
#endif
}

 
 
float EngineBase::getCurrentDifferentialRPM(float relativeX) const
/* RECON: different 33:23798 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    static float c1 = 1.0f;
    static float c2_maxSpeed = 20.0f;

    float rpm = m_input;
    float turn = *g_oldTurnMod;
    const IPhysicsNode* node = static_cast<const IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));
    if (node)
    {
        const Vec3& v = node->getPositionalSpeed();
        float fade = c1 - sqrtf(v.x * v.x + v.y * v.y + v.z * v.z) / c2_maxSpeed;
        turn *= clampValue(fade, 0.0f, 1.0f);
    }

    if (m_template->getEngineType() & 4)
    {
        if (relativeX < 0.0f)
            rpm = clampValue((turn * m_float1D4 + 1.0f) * m_input,
                             -*g_oldTurnLinit, *g_oldTurnLinit);
        else if (relativeX > 0.0f)
            rpm = clampValue((1.0f - turn * m_float1D4) * m_input,
                             -*g_oldTurnLinit, *g_oldTurnLinit);
    }
    return rpm;
#else
    
    static const float c1 = 1.0f;                              
    static const float c2_maxSpeed = 20.0f;                    

    float turn = *g_oldTurnMod;                                                       

    const IPhysicsNode* node = static_cast<const IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));               
    if (node)
    {
        const Vec3& v = node->getPositionalSpeed();                                   
        float fade = ((c1)-(((sqrtf(((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z))))))/(c2_maxSpeed))));
#if !DEDICATED || defined(_WIN32)
         
        fade = (((float)(fade)));
        if (fade >= (1.0f)) fade = 1.0f;
        if (!(fade >= (0.0f))) fade = 0.0f;
#else
         
        if (fade < (0.0f)) fade = 0.0f;
        else if (fade > (1.0f)) fade = 1.0f;
#endif
        turn = ((float)(((fade)*(turn))));
    }

    if (!(m_template->getEngineType() & 4))                                           
        return m_input;                                                               

    float rpm;
    if (relativeX > 0.0f)
    {
        rpm = ((((1.0f)-(((turn)*(m_float1D4)))))*(m_input));
    }
    else if (relativeX < 0.0f)
    {
        rpm = ((((((turn)*(m_float1D4)))+(1.0f)))*(m_input));
    }
    else return (m_input);  
    if (rpm < -(*g_oldTurnLinit)) rpm = -(*g_oldTurnLinit);
    if (rpm > (*g_oldTurnLinit)) return (*g_oldTurnLinit);
     
    return rpm;
#endif
}


 
int   EngineBase::getEngineType()              { return m_template->getEngineType(); }        
float EngineBase::getGearRatio(int gear) const
/* RECON: different 33:32201 */ {
    int i = 1;
    if (gear > 0)
        i = gear >= 6 ? 5 : gear;
    return io::playerInputAxes[8 + i];
}
int   EngineBase::getGearChange() const        { return 0; }
void  EngineBase::setGearChange(int)           {}
float EngineBase::getCurrentTorque() const { return (m_template->m_torque); }

}  
}  
}  
