/* RECON: partial 33:4117 */ #line 1 "Sound/SoldierSound.cpp"
 

#include "SoldierSound.h"
#include "SoundTickArithmetic.h"

#include <string>
#include <cstdio>                                     
#include <cstdlib>
#include <cfloat>
#include <cmath>

#include "BfSound.h"                                   
#include "NullSound.h"                                 
#include "SoundObjectTemplate.h"
#include "../Core/Ids.h"
#include "../Math/Mat4.h"
#include "../Math/Vec3.h"
#include "../Physics/IPhysicsNode.h"
#include "../Physics/MaterialManager.h"
#include "../Physics/SoldierResponse.h"
#include "../Game/Objects/Game/Soldier.h"
#include "../Game/Objects/IPlayer.h"
#include "../Game/Objects/IObjectTemplate.h"
#include "../Game/Objects/IPlayerControlObjectTemplate.h"
#include "../Game/Objects/ObjectLayoutAccess.h"
#include "../Game/Objects/Base/SimpleObjectTemplate.h"

namespace dice {
namespace hfe {


 

namespace world { extern IBase* materialManager; }


 
void SoldierSound::initTemplates(world::SimpleObjectTemplate* objectTemplate)
/* RECON: different 33:35685 */ {
    const char* const names[] = { "Death", "Revive", "Swim", "Swim_Still", "Swim_Sprint" };
    for (int i = 0; i < 5; ++i)
    {
        const char* name = names[i];
        world::ObjectTemplate* const child = objectTemplate->addSoundTemplate(std::string(name));
        child->updateFlags(0x400, 0);
        SoundObjectTemplate* const soundTemplate = static_cast<SoundObjectTemplate*>(child);
        soundTemplate->impl()->setIs3dSound(true);
        soundTemplate->impl()->setLoopCount(1);
    }
}


 

SoldierSound::SoldierSound(world::Soldier* soldier)
    : m_soldier(soldier)
    , m_lastMaterial(-1)
    , m_movementSpeedEvaluator(0.0f)
    , m_phaseLatch(true)
    , m_drowningPlaying(false)
/* RECON: different 33:52155 */ {
    for (int i = 0; i < 9; ++i)
        m_sounds[i] = 0;

    const world::SimpleObjectTemplate* t =
        static_cast<const world::SimpleObjectTemplate*>(soldier->getTemplate());

    m_sounds[4] = static_cast<ISound*>(t->createSoundFromTemplate(std::string("Death"), soldier));
    if (m_sounds[4])
    {
        m_sounds[4]->setParent(this);                                    
        m_sounds[4]->setVolumeEvaluator(0, &m_movementSpeedEvaluator);    
        m_sounds[4]->setPitchEvaluator(0, &m_movementSpeedEvaluator);     
    }

    m_sounds[5] = static_cast<ISound*>(t->createSoundFromTemplate(std::string("Revive"), soldier));
    if (m_sounds[5])
        m_sounds[5]->setParent(this);

    m_sounds[6] = static_cast<ISound*>(t->createSoundFromTemplate(std::string("Swim"), soldier));
    if (m_sounds[6])
        m_sounds[6]->setParent(this);

    m_sounds[7] = static_cast<ISound*>(t->createSoundFromTemplate(std::string("Swim_Sprint"), soldier));
    if (m_sounds[7])
        m_sounds[7]->setParent(this);

    m_sounds[8] = static_cast<ISound*>(t->createSoundFromTemplate(std::string("Swim_Still"), soldier));
    if (m_sounds[8])
        m_sounds[8]->setParent(this);
}

 
 
SoldierSound::~SoldierSound()
/* RECON: different 33:13468 33:18108 33:33108 */ {
    for (int i = 0; i < 9; ++i)
    {
        if (m_sounds[i])
        {
            m_sounds[i]->stop();                                         
            m_sounds[i]->release();                                      
        }
    }
}

 
 
const Mat4& SoldierSound::getTransform()
{
    return m_soldier->getAbsoluteTransformation();
}

 
 
const Vec3* SoldierSound::getVelocity()
{
    return 0;
}


 


 
 
 
void SoldierSound::jump()             { playJumpSample(); }
void SoldierSound::trigger3PLanding() { playJumpSample(); }

 
 
void SoldierSound::trigger1PLanding()
{
    world::IPlayer* player = m_soldier->getOccupingPlayer();
    if (!player)
        return;
    if (!player->hasFirstPersonView())                                   
        return;
    playJumpSample();
}

 
 
void SoldierSound::playJumpSample()
{
    if (!allowMovementSounds())
        return;
    if (m_sounds[3])
    {
        m_sounds[3]->play();                                             
        return;
    }
    if (m_sounds[0])
        m_sounds[0]->play();
}


 
 

bool SoldierSound::allowMovementSounds() const
/* RECON: different 33:12684 */ {
    if (!m_soldier->getOccupingPlayer())                                 
        return false;
    if (!m_soldier->getParent())                                         
        return true;
    return m_soldier->getLadderId() != 0;                                
}


 


 
 
void SoldierSound::die(bool firstPersonOnly)
{
    world::IPlayer* player = m_soldier->getOccupingPlayer();
    if (firstPersonOnly)
    {
        if (!player || !player->hasFirstPersonView())
            return;
    }
    if (m_sounds[4])
        m_sounds[4]->play();
}

 
void SoldierSound::revive()
{
    if (m_sounds[5])
        m_sounds[5]->play();
}


 
 
 
 

void SoldierSound::update(float  , int* outMaterial)
/* RECON: different 33:55154 */ {
    float animationLength = 0.0f;
    float animationTime = 0.0f;
    if (outMaterial)
        *outMaterial = -1;

    world::IPlayer* player = m_soldier->getOccupingPlayer();
    if (player)
    {
        world::IObject* vehicle = player->getVehicle();
        if (vehicle)
        {
            const world::IObjectTemplate* objectTemplate = vehicle->getTemplate();
            if (objectTemplate)
            {
                world::IPlayerControlObjectTemplate* pcoTemplate =
                    static_cast<world::IPlayerControlObjectTemplate*>(
                        objectTemplate->queryInterface(
                            world::IID_IPlayerControlObjectTemplate));
                if (pcoTemplate)
                {
                    const float obstruction = pcoTemplate->getListenerObstruction();
#if DEDICATED && !defined(_MSC_VER)
                    if (sound_tick_arithmetic::startWind(obstruction))
#else
                    if (!(obstruction > FLT_EPSILON))
#endif
                        g_bfSound->startWind();
                }
                else if (vehicle->getTemplate()->getClassID() == world::CID_SoldierTemplate)
                {
                    g_bfSound->startWind();
                }
            }
        }
    }

    if (!allowMovementSounds())
        return;

    m_soldier->getPlayingAnimationInfo(animationLength, animationTime);

    world::IPhysicsNode* physicsNode = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(m_soldier));
    if (!physicsNode)
        return;
    const Vec3& speed = physicsNode->getAbsolutePositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
    m_movementSpeedEvaluator=sound_tick_arithmetic::speed(speed);
#else
    m_movementSpeedEvaluator = std::sqrt(
        speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
#endif

    world::SoldierResponsePhysics* response = static_cast<world::SoldierResponsePhysics*>(
        world::object_detail::LayoutAccess::responsePhysics(m_soldier));
    if (!response)
        return;

    const world::SoldierPose pose = m_soldier->getPose();
    const bool onLadder = m_soldier->getLadderId() != 0;
    int material;
    if (pose == world::SoldierPose_Swim || response->m_byteFA)
    {
        material = onLadder ? 6600 : m_soldier->getLastContactMaterial();
    }
    else
    {
        if (!onLadder)
            return;
        material = 6600;
    }

    updateContactMaterial(material);

#if DEDICATED && !defined(_MSC_VER)
    const bool phase=sound_tick_arithmetic::phase(animationLength,animationTime);
    if (sound_tick_arithmetic::movementArm(m_movementSpeedEvaluator))
#else
    const bool phase = 0.5f * animationLength > animationTime;
    if (m_movementSpeedEvaluator >= 0.1f)
#endif
    {
        if (phase != m_phaseLatch)
        {
            if (outMaterial)
                *outMaterial = material;

            int soundIndex;
            switch (pose)
            {
            case world::SoldierPose_Stand:
                soundIndex = m_soldier->getIsSprinting() ? 3 : 0;
                break;
            case world::SoldierPose_Crouch:
                soundIndex = 1;
                break;
            case world::SoldierPose_Prone:
                soundIndex = 2;
                break;
            case world::SoldierPose_Swim:
                soundIndex = m_soldier->getIsSprinting() ? 7 : 6;
                break;
            default:
                return;
            }

            if (pose == world::SoldierPose_Swim)
            {
                if (m_sounds[soundIndex])
                {
                    const Vec3 position = getSwimStrokePos(m_phaseLatch);
                    m_sounds[soundIndex]->playAt(position);
                }
            }
            else if (m_sounds[soundIndex])
            {
                m_sounds[soundIndex]->play();
            }
        }
    }
    else if (pose == world::SoldierPose_Swim
             && phase != m_phaseLatch
             && m_sounds[8])
    {
        const Vec3 position = getSwimStrokePos(m_phaseLatch);
        m_sounds[8]->playAt(position);
    }

    m_phaseLatch = phase;
}

 
 
 
 
void SoldierSound::updateContactMaterial(int material)
/* RECON: different 33:20012 */ {
    if (material == m_lastMaterial)
        return;

    for (int i = 0; i < 4; ++i)
    {
        if (m_sounds[i])
        {
            m_sounds[i]->release();
            m_sounds[i] = 0;
        }
    }

    m_lastMaterial = material;
    for (int i = 0; i < 4; ++i)
    {
        world::IObjectTemplate* base =
            static_cast<world::MaterialManager*>(world::materialManager)
                ->getSoundTemplate(5500u, static_cast<unsigned int>(material), i);
        if (base)
        {
            SoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(base);
            m_sounds[i] = g_bfSound->createSound(soundTemplate->impl(), m_soldier);
            if (m_sounds[i])
                m_sounds[i]->setParent(this);
            if (m_sounds[i])
            {
                m_sounds[i]->setVolumeEvaluator(0, &m_movementSpeedEvaluator);
                if (m_sounds[i])
                    m_sounds[i]->setPitchEvaluator(0, &m_movementSpeedEvaluator);
            }
        }
        else if (i != 0)
        {
            m_sounds[i] = m_sounds[0];
            if (m_sounds[0])
                m_sounds[0]->addRef();
        }
    }
}

 
 
 
void SoldierSound::dieHit(int material, float  )
/* RECON: different 33:49728 */ {
    ISound* const sound = static_cast<ISound*>(
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getSound(5500u, static_cast<unsigned int>(material), 4, false));
    if (sound)
        sound->playAt(m_soldier->getAbsolutePosition());                 
}

 
void SoldierSound::bulletFlyBy(int material, const Vec3& at)
/* RECON: different 33:62606 */ {
    if (!m_soldier->getOccupingPlayer())
        return;
    if (!m_soldier->getOccupingPlayer()->hasFirstPersonView())
        return;

    ISound* const sound = static_cast<ISound*>(
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getSound(5501u, static_cast<unsigned int>(material), 0, true));
    if (sound)
        sound->playAt(at);                                                
}


 
 
 
 

void SoldierSound::playDrowningSound()
/* RECON: different 33:61212 */ {
    if (m_drowningPlaying)
        return;
    g_bfSound->playSound(std::string("S_Drowning"));                     
    m_drowningPlaying = true;
}

 
void SoldierSound::stopDrowningSound()
/* RECON: different 33:25958 */ {
    if (!m_drowningPlaying)
        return;
    g_bfSound->stopSound(std::string("S_Drowning"));                     
    m_drowningPlaying = false;
}


 
 
 

 
Vec3 SoldierSound::getSwimStrokePos(bool leftStroke) const
/* RECON: unverified */ {
    Vec3 pos;
    pos.x = leftStroke ? -0.05f : 0.05f;
    pos.y = 0.0f;
    pos.z = 0.4f;
    return pos;
}

}  
}  
