/* RECON: partial 33:4117 */ #line 1 "Sound/SoldierSound.cpp"
 
#include <iostream>
#include "SoldierSound.h" // [CHOSEN, not recovered] existing class header retained for update
#include "SoundTickArithmetic.h" // [CHOSEN, not recovered] existing dedicated arithmetic header retained
#include "../Core/Debug.h" // [CHOSEN, not recovered] diagnostic header path inferred
#include <string>
#include <cstdio>                                     
#include <cstdlib>
#include <cfloat> // [CHOSEN, not recovered] existing epsilon header retained
#include <cmath> // [CHOSEN, not recovered] existing square root header retained

#include "BfSound.h" // [CHOSEN, not recovered] existing wind interface header retained
#include "NullSound.h" // [CHOSEN, not recovered] existing sound interface header retained
#include "SoundObjectTemplate.h"
#include "../Core/Ids.h" // [CHOSEN, not recovered] existing identifier header retained
#include "../Math/Mat4.h"
#include "../Math/Vec3.h" // [CHOSEN, not recovered] existing stroke vector header retained
#include "../Physics/IPhysicsNode.h" // [CHOSEN, not recovered] existing speed interface header retained
#include "../Physics/MaterialManager.h"
#include "../Physics/SoldierResponse.h" // [CHOSEN, not recovered] existing response type header retained
#include "../Game/Objects/Game/Soldier.h" // [CHOSEN, not recovered] existing soldier interface header retained
#include "../Game/Objects/IPlayer.h" // [CHOSEN, not recovered] existing player interface header retained
#include "../Game/Objects/IObjectTemplate.h" // [CHOSEN, not recovered] existing object template header retained
#include "../Game/Objects/IPlayerControlObjectTemplate.h" // [CHOSEN, not recovered] existing control template header retained
#include "../Game/Objects/ObjectLayoutAccess.h" // [CHOSEN, not recovered] existing physics accessor header retained
#include "../Game/Objects/Base/SimpleObjectTemplate.h"

namespace dice {
namespace hfe {


 

namespace world { extern IBase* materialManager; }

namespace world { Vec3 zeroVec; }


 
SoldierSound::SoldierSound(world::Soldier* soldier)
    : m_soldier(soldier)
    , m_lastMaterial(-1)
    , m_movementSpeedEvaluator(0.0f)
    , m_phaseLatch(true)
    , m_drowningPlaying(false)
{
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
{
    for (int i = 0; i < 9; ++i)
    {
        if (m_sounds[i])
        {
            m_sounds[i]->stop();                                         
            m_sounds[i]->release();                                      
        }
    }
}

 
 
void SoldierSound::initTemplates(world::SimpleObjectTemplate* objectTemplate)
{
    SoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string("Death")));
    soundTemplate->updateFlags(0x400, 0);
    soundTemplate->impl()->setIs3dSound(true);
    soundTemplate->impl()->setLoopCount(1);

    soundTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string("Revive")));
    soundTemplate->updateFlags(0x400, 0);
    soundTemplate->impl()->setIs3dSound(true);
    soundTemplate->impl()->setLoopCount(1);

    soundTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string("Swim")));
    soundTemplate->updateFlags(0x400, 0);
    soundTemplate->impl()->setIs3dSound(true);
    soundTemplate->impl()->setLoopCount(1);

    soundTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string("Swim_Still")));
    soundTemplate->updateFlags(0x400, 0);
    soundTemplate->impl()->setIs3dSound(true);
    soundTemplate->impl()->setLoopCount(1);

    soundTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string("Swim_Sprint")));
    soundTemplate->updateFlags(0x400, 0);
    soundTemplate->impl()->setIs3dSound(true);
    soundTemplate->impl()->setLoopCount(1);
}

 
 
void SoldierSound::update(float  , int* outMaterial) // [CHOSEN, not recovered] unused parameter and file position chosen
{
    float animationLength = 0.0f; // [CHOSEN, not recovered] local name inferred from phase calculation
    float animationTime = 0.0f; // [CHOSEN, not recovered] local name inferred from phase calculation
    if (outMaterial)
        *outMaterial = -1;

    world::IPlayer* player = m_soldier->getOccupingPlayer(); // [CHOSEN, not recovered] existing player local and nesting retained
    if (player)
    {
        world::IObject* vehicle = player->getVehicle(); // [CHOSEN, not recovered] existing vehicle local and nesting retained
        if (vehicle)
        {
            const world::IObjectTemplate* objectTemplate = vehicle->getTemplate(); // [CHOSEN, not recovered] existing template local and nesting retained
            if (objectTemplate)
            {
                world::IPlayerControlObjectTemplate* pcoTemplate = // [CHOSEN, not recovered] existing interface local retained
                    static_cast<world::IPlayerControlObjectTemplate*>( // [CHOSEN, not recovered] source cast form not visible
                        objectTemplate->queryInterface( // [CHOSEN, not recovered] existing query expression retained
                            world::IID_IPlayerControlObjectTemplate)); // [CHOSEN, not recovered] interface identifier retained from existing source
                if (pcoTemplate)
                {
                    const float obstruction = pcoTemplate->getListenerObstruction(); // [CHOSEN, not recovered] existing obstruction local retained
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split not visible
                    if (sound_tick_arithmetic::startWind(obstruction)) // [CHOSEN, not recovered] existing helper and epsilon retained
#else
                    if (!(obstruction > FLT_EPSILON)) // [CHOSEN, not recovered] alternate epsilon test not compiled here
#endif
                        g_bfSound->startWind();
                }
                else if (vehicle->getTemplate()->getClassID() == world::CID_SoldierTemplate) // [CHOSEN, not recovered] existing template reload expression retained
                {
                    g_bfSound->startWind();
                }
            }
        }
    }

    if (!allowMovementSounds()) // [CHOSEN, not recovered] early return form retained
        return;

    m_soldier->getPlayingAnimationInfo(animationLength, animationTime);

    world::IPhysicsNode* physicsNode = static_cast<world::IPhysicsNode*>( // [CHOSEN, not recovered] existing pointer cast retained
        world::object_detail::LayoutAccess::physicsNode(m_soldier)); // [CHOSEN, not recovered] accessor spelling inferred from offset
    if (!physicsNode) // [CHOSEN, not recovered] early return form retained
        return;
    const Vec3& speed = physicsNode->getAbsolutePositionalSpeed(); // [CHOSEN, not recovered] existing reference form retained
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split not visible
    m_movementSpeedEvaluator=sound_tick_arithmetic::speed(speed); // [CHOSEN, not recovered] existing speed helper retained
#else
    m_movementSpeedEvaluator = std::sqrt( // [CHOSEN, not recovered] alternate root expression not compiled here
        speed.x * speed.x + speed.y * speed.y + speed.z * speed.z); // [CHOSEN, not recovered] alternate sum not compiled here
#endif

    world::SoldierResponsePhysics* response = static_cast<world::SoldierResponsePhysics*>( // [CHOSEN, not recovered] existing pointer cast retained
        world::object_detail::LayoutAccess::responsePhysics(m_soldier)); // [CHOSEN, not recovered] accessor spelling inferred from offset
    if (!response) // [CHOSEN, not recovered] early return form retained
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Missing response physics for soldier " << m_soldier; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return;
    }

    const world::SoldierPose pose = m_soldier->getPose(); // [CHOSEN, not recovered] existing pose local retained
    const bool swimming = pose == world::SoldierPose_Swim; // [CHOSEN, not recovered] name inferred from saved pose comparison
    const bool onLadder = m_soldier->getLadderId() != 0; // [CHOSEN, not recovered] existing nonzero test form retained
    if (!swimming && !response->m_byteFA && !onLadder) // [CHOSEN, not recovered] combined return inferred from branch order
        return;

    const int material = onLadder ? 6600 : m_soldier->getLastContactMaterial(); // [CHOSEN, not recovered] ternary inferred from shared ladder path

    updateContactMaterial(material);

#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split not visible
    const bool phase = sound_tick_arithmetic::phase(animationLength, animationTime); // [CHOSEN, not recovered] existing helper and half multiplier retained
    if (m_movementSpeedEvaluator < 0.1f) // [CHOSEN, not recovered] existing speed threshold retained
#else
    const bool phase = 0.5f * animationLength > animationTime; // [CHOSEN, not recovered] alternate phase expression retained
    if (!(m_movementSpeedEvaluator >= 0.1f)) // [CHOSEN, not recovered] preserve alternate unordered comparison behavior
#endif
    {
        if (swimming && phase != m_phaseLatch && m_sounds[8]) // [CHOSEN, not recovered] combined tests follow branch order
        {
            const Vec3 position = getSwimStrokePos(m_phaseLatch); // [CHOSEN, not recovered] named stroke vector form retained
            m_sounds[8]->playAt(position);
        }
    }
    else
    {
        if (phase != m_phaseLatch)
        {
            if (outMaterial)
                *outMaterial = material;

            int soundIndex; // [CHOSEN, not recovered] index local spelling retained
            switch (pose) // [CHOSEN, not recovered] switch inferred from pose comparisons
            {
            case world::SoldierPose_Stand:
                soundIndex = m_soldier->getIsSprinting() ? 3 : 0; // [CHOSEN, not recovered] conditional expression inferred from scaling
                break;
            case world::SoldierPose_Crouch:
                soundIndex = 1;
                break;
            case world::SoldierPose_Prone:
                soundIndex = 2;
                break;
            case world::SoldierPose_Swim:
                soundIndex = m_soldier->getIsSprinting() ? 7 : 6; // [CHOSEN, not recovered] conditional expression inferred from addition
                break;
            default: // [CHOSEN, not recovered] unknown pose exit inferred from branches
                return; // [CHOSEN, not recovered] existing default return retained
            }

            if (swimming) // [CHOSEN, not recovered] reuse cached swimming test
            {
                if (m_sounds[soundIndex])
                {
                    const Vec3 position = getSwimStrokePos(m_phaseLatch); // [CHOSEN, not recovered] named stroke vector form retained
                    m_sounds[soundIndex]->playAt(position);
                }
            }
            else if (m_sounds[soundIndex]) // [CHOSEN, not recovered] existing nested sound check retained
            {
                m_sounds[soundIndex]->play();
            }
        }
    }

    m_phaseLatch = phase; // [CHOSEN, not recovered] common latch assignment form retained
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

 
 
const Mat4& SoldierSound::getTransform()
{
    return m_soldier->getAbsoluteTransformation();
}


 
 

const Vec3* SoldierSound::getVelocity()
{
    return 0;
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

static int stub_11(int*) /* RECON: stub 33:16910 */ { int a[40]; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; }  
bool SoldierSound::allowMovementSounds() const
{
    return m_soldier->getOccupingPlayer()
        && (!m_soldier->getParent() || m_soldier->getLadderId());
}


 
 
 
 

 
 
 
static int stub_13(int*) /* RECON: stub 33:51922 */ { int a[40]; a[0] = 0; a[1] = 0; stub_13(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_13(a); } return x+y+z; }  
void SoldierSound::dieHit(int material, float  )
{
    int index = 4;
    ISound* const sound = static_cast<ISound*>(
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getSound(5500u, material, index, false));
    if (sound)
        sound->playAt(m_soldier->getAbsolutePosition());                 
}

 
 
 
void SoldierSound::bulletFlyBy(int material, const Vec3& at)
{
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
{
    if (m_drowningPlaying)
        return;
    g_bfSound->playSound("S_Drowning");
    m_drowningPlaying = true;
}


 
 
 
 

void SoldierSound::stopDrowningSound()
{
    if (!m_drowningPlaying)
        return;
    g_bfSound->stopSound("S_Drowning");
    m_drowningPlaying = false;
}

 
void SoldierSound::updateContactMaterial(int material)
{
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
    float* const evaluator = &m_movementSpeedEvaluator;
    for (int i = 0; i < 4; ++i)
    {
        SoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(
            static_cast<world::MaterialManager*>(world::materialManager)
                ->getSoundTemplate(5500u, static_cast<unsigned int>(material), i));
        if (soundTemplate)
        {
            m_sounds[i] = g_bfSound->createSound(soundTemplate->impl(), m_soldier);
            if (m_sounds[i])
                m_sounds[i]->setParent(this);
            if (m_sounds[i])
            {
                m_sounds[i]->setVolumeEvaluator(0, evaluator);
                if (m_sounds[i])
                    m_sounds[i]->setPitchEvaluator(0, evaluator);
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


 
 
 

 
Vec3 SoldierSound::getSwimStrokePos(bool leftStroke)
{
    Vec3 pos;
    pos.x = leftStroke ? -0.05f : 0.05f;
    pos.y = 0.0f;
    pos.z = 0.4f;
    return pos;
}

}  
}  
