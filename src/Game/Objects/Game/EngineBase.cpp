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

namespace dice {
namespace hfe {

extern IGame* game;                                           

namespace world {

extern IBase* heightmapCluster;                               

namespace {
     
     
    float* const g_oldTurnMod         = hfe::Vars::getFloat("old-turn-mod", 1.5f);        
    float* const g_oldTurnLimit       = hfe::Vars::getFloat("old-turn-limit", 1.0f);      
    float* const g_engineRunningTimer = hfe::Vars::getFloat("EngineRunningTimer", 5.0f);  

     
     
    const float g_gearRatios[6] = { 0.0f, 4.0f, 2.0f, 1.5f, 1.25f, 1.0f };

    inline float readEngineMappedInput(const io::PlayerInput& input, io::PlayerInputMap map)
    /* RECON: unverified */ {
        const int index = static_cast<int>(map);
        if (index > 63)
            return 0.0f;
        return ((input.mappingFlags >> index) & 1ull) ? input.inputs[index] : 0.0f;
    }

     
    inline void windAffectorSetActive(IObjectComponent* windAffector, bool active)
    /* RECON: unverified */ {
        static_cast<IWindAffector*>(windAffector)->setIsActive(active);
    }
}

 
 
 
 
 
EngineBase::EngineBase(const EngineTemplate* objectTemplate)
    : RotationalBundle(objectTemplate)
    , m_template(objectTemplate)                                                      
/* RECON: different 33:10638 33:34837 */ {
    m_dword1E0 = 0;                                                                   
    m_gear = 1;                                                                       
    m_dword1F0 = 0;                                                                   
     
     
     
    m_float1F4 = 0.0f;
    m_heat = 0.0f; m_accumulatedInput = 0.0f;
    m_soundRpm = 0.0f; m_input = 0.0f; m_float1C8 = 0.0f; m_float1CC = 0.0f;
    m_float1D0 = 0.0f; m_float1D4 = 0.0f; m_currentAngle = 0.0f;
    m_soundInput = 0.0f;                                                              
    m_dword1EC = 0.0f;                                                                   
    m_engineSound = 0;                                                                
    m_lightSource = 0;                                                                
    m_dword204 = 0;                                                                   
    m_runningTimer = 0.0f;                                                            
    m_engineRunning = false;                                                          
    m_wrecked = false;                                                                
    m_byte1DC = false;                                                                
    m_byte208 = false;                                                                
    updateFlags(0u, 0x800u);
}

 
 
EngineBase::~EngineBase()
/* RECON: different 33:18018 33:41986 33:64411 */ {
    if (m_engineSound)
        delete m_engineSound;
}

void EngineBase::init()
/* RECON: different 33:15712 */ {
    RotationalBundle::init();
    initSound();
    if (IObject* light = findFirstMatchingChild(this, CID_LightSource))
        m_lightSource = light;                                                        
    if (m_windAffector)                                                               
        windAffectorSetActive(m_windAffector, false);                                 
    findDriveWheels(&m_driveWheel, 0, this);                                          
}

 
 
 
void EngineBase::initSound()
/* RECON: different 33:50023 */ {
    IObject* root = m_template->m_engineSound.m_byte01 ? getRootParent(this) : this;
    EngineSound* sound = new EngineSound(m_template, this, root, &m_template->m_engineSound, &m_soundRpm);
    if (sound != m_engineSound)
    {
        if (m_engineSound)
            delete m_engineSound;                                                     
        m_engineSound = sound;
    }
}

 
void EngineBase::initSoundTemplates(EngineTemplate* objectTemplate)
{
    EngineSound::initTemplates(objectTemplate);
}

void EngineBase::initNetworkableComp()
/* RECON: different 33:17419 */ {
    if (m_template && m_template->getNetworkableInfo().compare("") != 0)
        setNetworkableComp(this, CID_EngineNetworkable);                              
}

 
 
 
 
void EngineBase::reset()
/* RECON: different 33:24551 */ {
    m_float1F4 = -1.0f;                                                               
    m_heat = 0.0f; m_accumulatedInput = 0.0f; m_soundRpm = 0.0f; m_float1D4 = 0.0f;
    m_input = 0.0f; m_float1C8 = 0.0f; m_float1CC = 0.0f; m_float1D0 = 0.0f;
    m_gear = 1;
    m_soundInput = 0.0f;
    m_currentAngle = 0.0f;
    m_dword1EC = 0;
    m_dword204 = 0;
    m_dword1E0 = 0;
    m_dword1F0 = 0;
    m_lightSource = 0;
    m_engineRunning = false;
    m_wrecked = false;
    m_byte1DC = false;
    m_byte208 = false;
    m_engineSound->setIsRunning(false, true, false);
    updateEngineSound();
    m_rotatesContinuously = true;                                                     
    updateFlags(0u, 0x800u);                                                          
    if (m_windAffector)
        windAffectorSetActive(m_windAffector, false);                                 
}

 
void EngineBase::disableCachedObject()
/* RECON: different 33:40200 */ {
    RotationalBundle::disableCachedObject();
    reset();                                                                          
    if (m_wrecked)
        std::abort();
}

void EngineBase::enableCachedObject()
/* RECON: different 33:67625 */ {
    RotationalBundle::enableCachedObject();
    if (m_windAffector)
        windAffectorSetActive(m_windAffector, false);
    findDriveWheels(&m_driveWheel, 0, this);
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
    return ((float)(engine_arithmetic::wantedAngle(input,maxAngle,defaultAngle)));
#else
    if (input < -1.0f)
        input = -1.0f;
    else if (input > 1.0f)
        input = 1.0f;
    return (defaultAngle + input * (maxAngle - defaultAngle)) * 0.01745329251994329577f;
#endif
}

 
LiveScalar EngineBase::mapWantedAngleToAngle(float wantedAngle, float dt, float angle, float speed)
/* RECON: different 33:34324 */ {
#if DEDICATED && !defined(_MSC_VER)
    return engine_arithmetic::approachAngle(wantedAngle,dt,angle,speed);
#else
    const float step = 0.01745329251994329577f * speed * dt;
    if (angle <= wantedAngle)
    {
        const float advanced = angle + step;
        return wantedAngle > advanced ? advanced : wantedAngle;
    }

    const float advanced = angle - step;
    return wantedAngle <= advanced ? advanced : wantedAngle;
#endif
}

 
 
void EngineBase::accumulate(IPlayer*, Vec3& input, float dt)
/* RECON: different 33:26722 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    input.z=((float)(accumulatedInput(m_accumulatedInput,input.z,dt)));
    m_accumulatedInput=input.z;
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

 
 
 
 
void EngineBase::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                   float dt, unsigned int)
/* RECON: different 33:58260 */ {
    if (m_engineRunning == true && !m_wrecked)
    {
        m_rotationInput.x = readEngineMappedInput(input, m_template->getInputToYaw());
        m_rotationInput.y = readEngineMappedInput(input, m_template->getInputToPitch());
        m_rotationInput.z = readEngineMappedInput(input, m_template->getInputToRoll());

        if (m_template->m_remoteEngineInput != io::PINone)
            m_rotationInput.x = readEngineMappedInput(input, m_template->m_remoteEngineInput);

        if (m_template->getAccumulate() != 0.0f)
            accumulate(player, m_rotationInput, dt);
    }
    else
    {
        m_rotationInput.x = 0.0f;
        m_rotationInput.y = 0.0f;
        m_rotationInput.z = 0.0f;
    }

    if (!m_template->m_canReverse)
    {
        float* const mapped = &m_rotationInput.x;
        const float* const acceleration = &m_template->m_acceleration.x;
        for (int axis = 0; axis < 3; ++axis)
        {
#if DEDICATED && !defined(_MSC_VER)
             
            if ((((0))>((((acceleration[axis]))*((mapped[axis]))))))
#else
            if (acceleration[axis] * mapped[axis] < 0.0f)
#endif
                mapped[axis] = 0.0f;
        }
    }
}

 
 
void EngineBase::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:14416 */ {
    RotationalBundle::handleMessage(message, player, flag);
    const int m = static_cast<int>(message);
    const int engineType = m_template->getEngineType();                               
    bool windOff = false;
    switch (m)
    {
    case 0:
        if (!(engineType & 0x10)) break;
         
    case 4:
        if (!m_wrecked)
        {
            m_engineRunning = true;
            m_float1F4 = -1.0f;
            updateFlags(0x800u, 0u);
            if (m_windAffector)
                windAffectorSetActive(m_windAffector, true);
            m_runningTimer = 0.0f;
            updateFlags(0u, 0x2000u);
        }
        break;
    case 1:
        if (!(engineType & 0x10)) break;
        m_engineRunning = false;                                                      
        m_float1F4 = 0.5f;
        windOff = true;
        break;
    case 5:
        if (!(engineType & 0x21))
        {
            m_engineRunning = false;                                                  
            m_float1F4 = 0.5f;
        }
        else
        {
            const Vec3& pos = getAbsolutePosition();                                  
            static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(pos.x, pos.z);    
            Vec3 normal; normal.x = normal.y = normal.z = 0.0f;
             
             
            if (!isObjectCloseToGround(getRootParent(this), normal, 0.0f))
            {
                m_engineRunning = true;
                if (engineType == 33)
                {
                    m_runningTimer = *g_engineRunningTimer;
                    updateFlags(0x2000u, 0u);
                }
            }
            else
            {
                m_engineRunning = false;
                m_float1F4 = 0.5f;
            }
        }
        windOff = true;
        break;
    case 24:
    {
        m_engineRunning = false;
        m_float1F4 = 0.5f;
        IObjectComponent* armor = 0;
        for (IObject* walk = this; walk; walk = walk->getParent())
        {
            armor = object_detail::LayoutAccess::armorComponent(walk);                
            if (armor)
                break;
        }
        if (armor && static_cast<IArmorGLComp*>(armor)->isSendingMessage())           
            m_wrecked = true;
        windOff = true;
        break;
    }
    default:
        break;
    }
    if (windOff && m_windAffector)
        windAffectorSetActive(m_windAffector, false);
    if (m == 0 || m == 4 || m == 1 || m == 5 || m == 24)
    {
        IGameClient* client = game
            ? static_cast<IGameClient*>(game->queryInterface(IID_IGameClient)) : 0;
        const bool notLocal = !client || client->getIsReady();
        const bool force = m_template->m_constantRpm != 0 || m == 24;                 
        m_engineSound->setIsRunning(m_engineRunning, force, notLocal);
    }
}

 
 
 
 
void EngineBase::updateEngineSound()
/* RECON: different 33:68357 */ {
    IObject* root = getRootParent(this);
    if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(root)))    
        m_engineSound->setVelocity(node->getPositionalSpeed());                       
    float rpm;
    if (m_template->getEngineType() & 0x20)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        using namespace engine_arithmetic;
        float a=(((m_currentAngle))+((m_currentAngle)));
        if (((a)<((-0.5f)))) a=(-0.5f);
        else if (((a)>((0.5f)))) a=(0.5f);
        rpm=((float)(((a)+((0.5f)))));
#else
        float a = m_currentAngle + m_currentAngle;
        if (a < -0.5f) a = -0.5f; else if (a > 0.5f) a = 0.5f;
        rpm = a + 0.5f;
#endif
    }
    else
    {
        rpm = m_input;
        if (rpm < -1.0f) rpm = -1.0f; else if (rpm > 1.0f) rpm = 1.0f;
    }
    m_soundRpm = rpm;                                                                 
    float rotational = 0.0f;
    if (m_engineRunning)
    {
        const int material = getWheelMaterials(m_driveWheel, 0);
        m_engineSound->update(m_rotationInput.z != 0.0f, m_soundInput, material);            
        rotational = m_soundRpm;
    }
    RotationalBundle::updateRotationalSound(false, rotational);
}

 
 
float EngineBase::getEngineIntensity()
/* RECON: different 33:53386 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    const int type=m_template->getEngineType();
    float value;
    if (type&0x20) {
        const float angle=m_currentAngle;
        value=(((angle))/((((m_template->getMaxAngleOfAttack()))*((0.017453292f)))));
    } else value=(m_input);
    if (((value)<((-1)))) value=(-1);
    else if (((value)>((1)))) value=(1);
    return std::fabs(((float)(value)));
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
     
    using namespace engine_arithmetic;
    const float input=m_input;
    float turn=*g_oldTurnMod;
    __typeof__(static_cast<const IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(getRootParent(this)))) node = static_cast<const IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(getRootParent(this)));
    if (node) {
        const Vec3& v=node->getPositionalSpeed();
        const float length=(((((((v.x))*((v.x))))+((((v.y))*((v.y))))))+((((v.z))*((v.z)))));
        float root=sqrtf(length);
        if (((root)!=(root))) root=(sqrtf(((float)(length))));
        float fade=(((1))-(((root)/((20)))));
        if (((fade)<((0)))) fade=(0);
        else if (((fade)>((1)))) fade=(1);
        turn=((float)(((fade)*((turn)))));
    }
    if (!(m_template->getEngineType()&4)) return (input);
    const float x=(relativeX);
    if (!((x)<((0))) && !((x)>((0)))) return (input);
    const float steering=(((turn))*((m_float1D4)));
    const float rpm=((((x)<((0))) ? ((steering)+((1))) : (((1))-(steering)))*((m_input)));
    const float limit=(*g_oldTurnLimit);
    const float low=((-limit)>(rpm)) ? -limit : rpm;
    return ((low)>(limit)) ? limit : low;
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
    if (rpm < -(*g_oldTurnLimit)) rpm = -(*g_oldTurnLimit);
    if (rpm > (*g_oldTurnLimit)) return (*g_oldTurnLimit);
     
    return rpm;
#endif
}


 
float EngineBase::getCurrentTorque() const { return (m_template->m_torque); }
int   EngineBase::getEngineType()              { return m_template->getEngineType(); }        
float EngineBase::getGearRatio(int gear) const
/* RECON: different 33:32201 */ {
    int i = 1;
    if (gear > 0)
        i = gear >= 6 ? 5 : gear;
    return g_gearRatios[i];
}
int   EngineBase::getGearChange() const        { return 0; }
void  EngineBase::setGearChange(int)           {}

}  
}  
}  
