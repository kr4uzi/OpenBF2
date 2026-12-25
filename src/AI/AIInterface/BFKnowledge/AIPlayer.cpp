/* RECON: partial 33:4162 */ #line 1 "AI/AIInterface/BFKnowledge/AIPlayer.cpp"
 
 

#include "AIPlayer.h"
#include "../../../Platform/X87Compat.h"

#include <cmath>
#include <cstdlib>

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../../Core/Ids.h"                         
#include "../../../Game/GameLogic/Player.h"            
#include "../../../Game/Objects/IObject.h"             
#include "../../../Game/Objects/IObjectTemplate.h"     
#include "../../../Game/Objects/ICameraObject.h"       
#include "../../../Math/Mat4.h"                        
#include "../../../Scene/Object/PlayerManager.h"       
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "AIPlayerFactory.h"
#include "../../../Game/IGameLogic.h"                  
#include "../AIInstance.h"                             
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"    

namespace dice {
namespace hfe {
namespace ai {

 
Mat4* AIPlayer::identityMatrix = 0;

 
 
IAIPlayer::~IAIPlayer()
/* RECON: unverified */ {
}

 
 
AIPlayer::AIPlayer(world::IPlayer* player)
    : m_player(player)
    , m_i8(0)
    , m_viewDistance(0.0f)
/* RECON: different 33:37547 33:49360 */ {
    m_viewDistance = m_player->getViewDistance();

    if (!identityMatrix)
    {
        Mat4* const matrix = new Mat4;
        identityMatrix = checkPointer(matrix);

         
        matrix->m[0]  = 1.0f;  matrix->m[1]  = 0.0f;  matrix->m[2]  = 0.0f;  matrix->m[3]  = 0.0f;
        matrix->m[4]  = 0.0f;  matrix->m[5]  = 1.0f;  matrix->m[6]  = 0.0f;  matrix->m[7]  = 0.0f;
        matrix->m[8]  = 0.0f;  matrix->m[9]  = 0.0f;  matrix->m[10] = 1.0f;  matrix->m[11] = 0.0f;
        matrix->m[12] = 0.0f;  matrix->m[13] = 0.0f;  matrix->m[14] = 0.0f;  matrix->m[15] = 1.0f;
    }
}

 
AIPlayer::AIPlayer()
    : m_player(0)
    , m_i8(0)
    , m_viewDistance(0.0f)
/* RECON: different 33:38448 33:66454 */ {
    if (!identityMatrix)
    {
        Mat4* const matrix = new Mat4;
        identityMatrix = checkPointer(matrix);
        matrix->m[0]  = 1.0f;  matrix->m[1]  = 0.0f;  matrix->m[2]  = 0.0f;  matrix->m[3]  = 0.0f;
        matrix->m[4]  = 0.0f;  matrix->m[5]  = 1.0f;  matrix->m[6]  = 0.0f;  matrix->m[7]  = 0.0f;
        matrix->m[8]  = 0.0f;  matrix->m[9]  = 0.0f;  matrix->m[10] = 1.0f;  matrix->m[11] = 0.0f;
        matrix->m[12] = 0.0f;  matrix->m[13] = 0.0f;  matrix->m[14] = 0.0f;  matrix->m[15] = 1.0f;
    }
}

 
 
 
AIPlayer::~AIPlayer()
/* RECON: different 33:23838 33:52049 33:57235 */ {
    if (g_aiInstance && !aiInstance()->isShuttingDown() && m_player && getIsAIPlayer())
        static_cast<IAISettingsModifier*>(CommonSingletonServer::m_iaiSettingsModifier)
            ->setBotNameUnused(m_player->getName());
}

 

 
 
 
void AIPlayer::reset()
{
    m_i8 = 0;
}

 
world::IPlayer* AIPlayer::getPlayer() const
{
    return m_player;
}

 
 
 
void AIPlayer::setPlayer(int playerId)
/* RECON: unverified 33:35429 */ {
    setPlayer(world::playerManager->getPlayerFromId(playerId));
}

 
 
 
void AIPlayer::setPlayer(world::IPlayer* player)
/* RECON: different 33:42882 */ {
    IAIPlayerFactory* const factory =
        static_cast<IAIPlayerFactory*>(CommonSingletonServer::m_iaiPlayerFactory);

    if (m_player)
        factory->removeIdToPlayerMapping(this);

    m_player = player;

    if (m_player)
#if DEDICATED && !defined(_MSC_VER)
         
        static_cast<IAIPlayerFactory*>(CommonSingletonServer::m_iaiPlayerFactory)
            ->setIdToPlayerMapping(this);
#else
        factory->setIdToPlayerMapping(this);
#endif

    if (m_player && m_viewDistance == 0.0f)
        m_viewDistance = m_player->getViewDistance();
}

 
 
const std::string& AIPlayer::getName() const
{
    return m_player->getName();
}

 
 
int AIPlayer::getId() const
{
    return m_player->getId();
}

 
 
 
int AIPlayer::getInputId() const
{
    return m_player->getInputId();
}

 
 
bool AIPlayer::getIsAlive() const
{
    return m_player->getIsAlive();
}

 
 
void AIPlayer::setIsAlive(bool alive)
{
    m_player->setIsAlive(alive);
}

 
 
bool AIPlayer::isManDown() const
{
    return m_player->getIsManDown();
}

 
 
bool AIPlayer::isClimbingLadder() const
{
    world::IObject* const vehicle = m_player->getVehicle();

    if (!vehicle)
        return false;

    return vehicle->getTemplate()->getClassID() == world::CID_LadderContainerTemplate;
}

 
bool AIPlayer::isParachuting() const
{
    world::IObject* const vehicle = m_player->getVehicle();

    if (!vehicle)
        return false;

    return vehicle->getTemplate()->getClassID() == world::CID_ParachuteTemplate;
}

 
 
void AIPlayer::setSpawnGroup(int group)
{
    m_player->setSpawnGroup(group);
}

 
 
 
void AIPlayer::setSpawnKit(int kit)
{
    m_player->setKit(kit);
}

 
 
 
float AIPlayer::getFieldOfView()
{
    return m_player->getFov();
}

 
 
 
const void* AIPlayer::getPlayerInput() const
{
    return m_player->getAIPlayerInput();
}

 
int AIPlayer::getSpawnGroup() const
{
     
    return m_player->getSpawnGroup();
}

 
int AIPlayer::getSpawnKit() const
{
     
    return m_player->getKit();
}

 
 
 
 
 
namespace {
world::IPlayerControlObject* findControlObject(world::IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        world::IPlayerControlObject* const control = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (control)
            return control;
    }
    return 0;
}
}  

 
unsigned int AIPlayer::getPlayerControlObjectId()
/* RECON: different 33:38042 */ {
     
     
     
    world::IObject* const vehicle = m_player->getVehicle();
    if (!vehicle)
        return static_cast<unsigned int>(-1);
    const unsigned int classId = vehicle->getTemplate()->getClassID();
    if (classId == world::CID_LadderContainerTemplate || classId == world::CID_ParachuteTemplate ||
        classId == world::CID_ZiplineContainerTemplate ||
        classId == world::CID_GrapplingHookRopeContainerTemplate)
    {
        world::IObject* const occupied = findControlObject(vehicle)->getOccupingObject();
        return static_cast<unsigned int>(findControlObject(occupied)->getPcoId());
    }
    return static_cast<unsigned int>(findControlObject(vehicle)->getPcoId());
}

 
 
 
IAIObject* AIPlayer::getSoldier()
/* RECON: different 33:65839 */ {
    if (!m_player->getDefaultVehicle())
        std::abort();
    return static_cast<IAIObject*>(m_player->getDefaultVehicle()->getAIComponent());
}

 
 
IAIObject* AIPlayer::getDefaultVehicle()
{
    return static_cast<IAIObject*>(m_player->getDefaultVehicle()->getAIComponent());
}

 
IAIObject* AIPlayer::getCurrentVehicle()
{
     
     
    world::IObject* vehicle = m_player->getVehicle();
    if (!vehicle)
        return 0;

    const unsigned int classId = vehicle->getTemplate()->getClassID();
    if (classId == world::CID_LadderContainerTemplate ||
        classId == world::CID_ParachuteTemplate ||
        classId == world::CID_ZiplineContainerTemplate ||
        classId == world::CID_GrapplingHookRopeContainerTemplate)
    {
        world::IPlayerControlObject* control = static_cast<world::IPlayerControlObject*>(
            vehicle->queryInterface(world::IID_IPlayerControlObject));
        return static_cast<IAIObject*>(control->getOccupingObject()->getAIComponent());
    }
    return static_cast<IAIObject*>(vehicle->getAIComponent());
}

 
 
 
 
bf2x87::AIExtendedReturn AIPlayer::getFieldOfViewModifier()
/* RECON: different 33:25879 */ {
    if (!m_player->getCamera())
        return 1.0f;
    static bool s_initialised = false;
    static float s_standardCotangent;
    if (!s_initialised)
    {
        const float standard = 0.6f;
#if DEDICATED && !defined(_MSC_VER)
         
        const float cosine = cosf(standard);  
        const float sine = sinf(standard);  
        s_initialised = true;
        s_standardCotangent = ((float)((((1))/((((cosine))/(sine))))));
#else
        s_initialised = true;
        s_standardCotangent = 1.0f / (sinf(standard) / cosf(standard));
#endif
    }
    const float half = m_player->getFov() * 0.5f;
#if DEDICATED && !defined(_MSC_VER)
     
    const float cosine = cosf(half);  
    return (((((cosine))/(sinf(half))))*((s_standardCotangent)));  
#else
    return (cosf(half) / sinf(half)) * s_standardCotangent;
#endif
}

 
 
float AIPlayer::getStandardFieldOfView()
{
    return 1.2f;
}

 
 
 
float AIPlayer::getViewDistance()
{
    if (getPlayer()->isPlayerInNightMap())
        return 0.2f * m_viewDistance;
    return m_viewDistance;
}

 
 
void AIPlayer::setViewDistance(float distance)
{
    m_viewDistance = distance;
}

 
int AIPlayer::getSide()
{
     
    return m_player->getTeam();
}

 
 
 
void AIPlayer::setSide(int side)
{
    m_player->setTeam(side, false);
}

 
 
int AIPlayer::getNumShotsFired(IWeapon*)
{
    return 0;
}

 
 
 
 
 
 
void AIPlayer::removePlayerFromGame()
/* RECON: different 33:50993 */ {
    if (aiInstance()->isShuttingDown())
        return;
    if (m_player && m_player->getIsAlive())
        gameLogic->killPlayer(m_player, true, false);
}

 
 
void AIPlayer::setName(const std::string& name)
{
    m_player->setName(name);
}

 
 
 
int AIPlayer::getScore()
{
    world::PlayerScoreData* const data = m_player->getScoreData();
    return data ? *reinterpret_cast<const int*>(data) : 0;
}

 
 
void AIPlayer::setIsAIPlayer(bool isAI)
{
    m_player->setIsAIPlayer(isAI);
}

 
 
 
bool AIPlayer::getIsAIPlayer()
{
    return m_player->getIsAIPlayer();
}

 
 
 
 
const void* AIPlayer::getCameraTransformation() const
/* RECON: different 33:42211 */ {
    world::ICameraObject* const camera = m_player->getCamera();
    if (!camera)
        return identityMatrix;
    const world::IObject* const object =
        static_cast<const world::IObject*>(camera->queryInterface(world::IID_IObject));
    return &object->getAbsoluteTransformation();
}

}  
}  
}  
