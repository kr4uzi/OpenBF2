/* RECON: partial 33:843 */ #line 1 "Game/GameLogic/Player.cpp"
 
 
 
 
#include <iostream>
#include "Player.h"
#include "../../Platform/X87Compat.h"
#include "../Objects/ActiveObjectArithmetic.h"

#include "../../Core/Debug.h"
#include "../../Core/SettingsRepostitory.h"
#include "../../IO/Stream/IStream.h"
#include "ClientGameLogic.h"                    
#include "../Main/Game.h"                       
#if !DEDICATED
#include "../VoipClient/BF2VoipClient.h"          
#endif
#include "../GeneralSettings.h"                 
#include "../../Core/ClassManager.h"
#include "../../Core/EventManager.h"
#include "../../AI/AIInterface/AIInstance.h"       
#include "../../IO/Network/INetworkable.h"
#include "../../Core/Ids.h"                  
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
                                                                         
                                                                         
#include "../Objects/IObject.h"              
#include "../Objects/IWeaponObject.h"        
#include "../Objects/Projectiles/GenericProjectile.h"  
#include "../Objects/PlayerControlObjectTemplate.h"  
#include "../../IO/BitStream.h"              
#include "../Objects/GameLogicComp/ArmorGLComp.h"    
#include "../../Math/Mat4.h"                 
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../../IO/Network/NetworkManager.h"   
#include "../../IO/Network/NetworkStats.h"     
#include "../../IO/Network/INetworkableObject.h"   
#include "../../Core/System.h"                  
#include "../../IO/Console/Console.h"           
#include "../../Sound/BfSound.h"                
#include "../SingletonServer.h"                 
#include "../Common/ClientVoteManager.h"        
#include "../IGameLogic.h"                     
#include "../Objects/Game/KitTemplate.h"       
#include "../../Scene/Object/PlayerManager.h"  
#include "../../Geom/ParticleSystem/ParticleSystemManager.h"  

#include <cfloat>     
#include <cmath>      
#include <cstdio>     
#include <cstdlib>
#include <cstring>    
#include <vector>     
#include "../Objects/Fx/PersistentExplosionEffectManager.h"   
#include "../Objects/FreeCameraTemplate.h"      
#include "../Objects/ObjectLayoutAccess.h"      
#include "../Objects/ICameraObject.h"           
#include "../../IO/Input/PlayerInput.h"         
#include "../GameServer/ServerInfo.h"           
#include "../IGame.h"                           
#include "../Common/GameEvent.h"                
#include "../GameEvents/VoipOnOffEvent.h"        
#include "../GameEvents/SetNightVisionEvent.h"   
#include "../GameEvents/VerifyPlayerTeamEvent.h"
#include "../GameEvents/PlayerTearGassedEvent.h"
#include "../GameServer/VoipServerConnection.h"  
#include "SquadManager/ISquadManager.h"          
#include "../Objects/Game/CommanderToolsManager.h"  

#include "../../Scene/Object/PlayerScoreData.h"    
#include <list>                                    
#include <set>                                     
#include "../../Scene/Object/ObjectManager.h"      
#include "../../Scene/Object/ObjectPredicator.h"   
#include "../Objects/Game/Soldier.h"               
#include "../Objects/Game/SoldierTemplate.h"       
#include "../Objects/Game/Kit.h"                   
#include "../Objects/GameLogicComp/IArmorGLComp.h"    
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "ActionBuffer.h"                          
#include "../Objects/Game/ObjectSpawner.h"   
#include "../Objects/Game/EngineBase.h"      
#if !DEDICATED
 
#include "PlayerVOHelp.h"
 
#include "../Main/BF2ClientSeams.h"            
#include "../../Menu/BF2HudManager.h"          
#include "../../Menu/HudInformationAdapter.h"  
#include "../../RendMisc/IRenderer.h"          
#if !defined(_MSC_VER)
 
#include "../../RendMisc/NativePostProductionSlots.h"
#endif
#endif

namespace dice {
namespace hfe {

#if DEDICATED
 
 
 
struct PlayerVOHelp
{
    PlayerVOHelp();  
    ~PlayerVOHelp() /* RECON: unverified */ {}  

    bool played[82];
    bool disabled[82];
    int minimumExperience[82];
    bool messageActive;
    float messageDuration;
    float messageElapsed;
    float nextMessageDelay;
    bool enabled;
    bool inVehicle;
    std::string labels[82];  
    struct Timer { float interval, remaining; } timers[82];
};
#endif

 
 
 
extern IBase* squadManager;
extern ClassManager* classManager;

 
 
class IGame;
extern IGame*      game;
extern IGameLogic* gameLogic;

#if !DEDICATED
namespace {
 
 
 
 
#if defined(_MSC_VER)
#define PLAYER_POST_VCALL __thiscall
#else
#define PLAYER_POST_VCALL
#endif
template<class Function> Function playerPostSlot(void* object, unsigned int peOrdinal)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int ordinal = peOrdinal;
#elif defined(BF2_STATIC_PLUGINS)
     
    const unsigned int ordinal = dx9rend::native_post::slot(peOrdinal);
#else
    const unsigned int ordinal = peOrdinal + 1;
#endif
    return ((Function)((*static_cast<void***>(object))[ordinal]));
}
void* postProductionFrameWork()
/* RECON: unverified */ {
    return g_bf2Render->getPostProductionFrameWork();                     
}
void postSetGasMaskBlend(void* post, float value)
/* RECON: unverified */ { playerPostSlot<void (PLAYER_POST_VCALL*)(void*, float)>(post, 13)(post, value); }
float postGetNightVisionMaxPower(void* post)        
/* RECON: unverified */ { return playerPostSlot<float (PLAYER_POST_VCALL*)(void*)>(post, 21)(post); }
float postGetNightVisionRechargeRate(void* post)    
/* RECON: unverified */ { return playerPostSlot<float (PLAYER_POST_VCALL*)(void*)>(post, 22)(post); }
void postSetNoiseTextureName(void* post, const std::string& name)
/* RECON: unverified */ { playerPostSlot<void (PLAYER_POST_VCALL*)(void*, const std::string&)>(post, 23)(post, name); }
#undef PLAYER_POST_VCALL

void setNightVisionGaugeShown(bool shown)
/* RECON: unverified */ {
    hudManager->getInformationAdapter()->setBool(std::string("ShowNightVisionGauge"), shown);
}
}  
#endif

 
 
static float MAX_MASK_TIMEOUT_OFF_TIME = 0.95f; // [CHOSEN, not recovered] static linkage and value not shown
static float MAX_MASK_TIMEOUT_ON_TIME  = 0.95f; // [CHOSEN, not recovered] static linkage and value not shown

#if !DEDICATED
namespace {
 
 
#if defined(_MSC_VER)
#define COMMANDER_POST_CALL __thiscall
#else
#define COMMANDER_POST_CALL
#endif
template<class Function> Function commanderPostSlot(void* post, unsigned int ordinal)
/* RECON: unverified */ {
#if !defined(_MSC_VER)
     
    ordinal = dx9rend::native_post::slot(ordinal);
#endif
    return ((Function)((*static_cast<void***>(post))[ordinal]));
}
Vec4 getCommanderFog(void* post)
/* RECON: unverified */ {
    Vec4 fog;
    return *commanderPostSlot<Vec4* (COMMANDER_POST_CALL*)(void*, Vec4*)>(post, 10)(post, &fog);
}
void setCommanderFog(void* post, const Vec4& fog)
/* RECON: unverified */ {
    commanderPostSlot<void (COMMANDER_POST_CALL*)(void*, const Vec4*)>(post, 9)(post, &fog);
}
dx9rend::IRenderer* commanderRenderer()
/* RECON: unverified */ {
    return static_cast<dx9rend::IRenderer*>(g_renderer);
}
#undef COMMANDER_POST_CALL
}  
#endif

 
 
 
Player::Player(int index, world::CPersistentExplosionEffectManager* explosionEffects)
    : m_refs(1)
    , m_kitTimestamp(0.0)
    , m_kit(0)
    , m_flags(0)
     
    , m_field60(0)
    , m_vehicleWeak(0)
    , m_camera(0)
    , m_freeCameraWeak(0)
    , m_freeCameraEnabled(true)
    , m_overheadCameraEnabled(false)
    , m_overheadCameraTopDownView(false)
    , m_commanderCamOverhead(false)
    , m_savedCommanderFog()
    , m_inputId(-1)
    , m_playerId(index)
    , m_updateFrequencyType(0)
    , m_endFov(0.0f)
    , m_fov(0.0f)
    , m_fovRate(0.0f)
    , m_defaultVehicleWeak(0)
    , m_fieldB4(-1)
    , m_isAI(false)
    , m_isAlive(false)
    , m_suicide(false)
    , m_team(-1)
    , m_verifyTeamSendCount(0)
    , m_verifyTeamPending(false)
    , m_spawnAtTick(0)
    , m_isManDown(false)
    , m_manDownAtTick(0)
    , m_spawnGroup(0)
    , m_fieldD8(false)
    , m_ping(0)
    , m_interpolationTime(0)
    , m_worldTime(-99999.0f)
    , m_fieldE8(false)
    , m_scoreData(0)                             
    , m_squadId(0)
    , m_isCommander(false)
    , m_isSquadLeader(false)
    , m_uavIsReady(false)
    , m_satelliteIsReady(false)
     
     
    , m_fieldF8(false)
    , m_fieldF9(false)
    , m_fieldFA(false)
    , m_fieldFC(0)
    , m_field100(0)
    , m_field104(0)
    , m_isInsideCP(false)
    , m_lastTimeCommander(-99999.0)              
    , m_commanderReapplyWaitTime(0.0)
    , m_squadInviteMask(0)
    , m_field120(0)
    , m_flagHolder(false)
    , m_healRepairedAtTick(0)
    , m_gaveAmmoAtTick(0)
    , m_failedExitAtTick(0)
    , m_isGivingAbility(false)
    , m_isRepairing(false)
    , m_isGivingReplenish(false)
    , m_closeMineCheckTimer(0.0f)                
    , m_radioSpamFlagCount(0)                    
    , m_radioSpamBlockedFlagCount(0)             
    , m_radioSpamFilterFlagTimer(-1.0f)          
    , m_actionBuffer(0)                          
    , m_aiPlayerInput(0)
    , m_field168(-1.0)
    , m_field170(false)
    , m_field174(-1.0)
    , m_isConnected(false)
    , m_timeConnected(-1.0)
    , m_hitFromDirection(0.0f)
    , m_someHitCounter(0)
    , m_cameraShake(0.0f)               
    , m_field194(0)
    , m_weaponSlotActive()                       

    , m_currentFiringButton(io::PINone)          
    , m_personalDecalTemplate(0)
    , m_field204(false)
    , m_firePressCount(0)
    , m_netUpdateBuffer(0)                        
    , m_reloadState(false)
    , m_tickCount(0)
    , m_timeOutSideWorld(0.0f)
    , m_field250(0)
    , m_field254(0)
    , m_field258(0)
    , m_crossHairFadeValue(0.0f)
    , m_hitIndicator(0)                          
    , m_field264(-1)
    , m_field268(0)
    , m_field26C(0)
    , m_networkable(0)                           
    , m_voHelp(0)
    , m_field2A8(false)
    , m_peerAddress("N/A")                       
    , m_voipEnabled(false)
    , m_voipSessionId(0)
    , m_isMuted(false)
    , m_lastTalkTime(0.0)
    , m_stopTalkingThreshold(0.5)
    , m_votingStatus(0)
    , m_participateInVoting(true)
    , m_targetOfVote(false)
    , m_field2D0(0)
    , m_checkVoip(true)
    , m_profileId(0)
    , m_field2E0(1.0f)
    , m_field2E4(0.0f)
    , m_tearGasPosition()
    , m_field2F4(0.0f)
    , m_field2F8(1.0f)
    , m_gasDamage(0.0f)
    , m_blurValue(0.0f)
    , m_isGasMaskOn(false)
    , m_isNearGasCloud(false)
    , m_playerGasMaskChangeTimer(0.0f)
    , m_playerNightVisionChangeTimer(0.0f)
    , m_nightVisionVisualTransitionTimer(0.0f)
    , m_tracePlayerId(-1)
    , m_autoReload(false)
    , m_field31C(0.0f)
    , m_nightVision(false)
    , m_byte321(false)
    , m_field324(9999.0f)
    , m_byte328(false)
    , m_byte329(false)
    , m_byte32A(true)
    , m_byte32B(true)
    , m_byte32C(false)
    , m_byte32D(false)
    , m_byte32E(false)
    , m_isInTearGas(false)
    , m_byte330(false)
    , m_byte331(false)
    , m_explosionEffects(explosionEffects)
/* RECON: different 33:36154 33:48330 */ {
     
     
    for (int i = 0; i < 3; ++i)
    {
        m_ammoCountWeap1[i] = 0; m_magSizeWeap1[i] = 0; m_array1B4[i] = 0; m_array1C0[i] = 0;
        m_currNbMagsWeap1[i] = 0; m_maxNrOfMagsWeap1[i] = 0; m_weaponHeat[i] = 0.0f; m_array1F0[i] = 0;
    }
     
    for (int i = 0; i <= 0x3F; ++i)
        m_playerInput.inputs[i] = 0.0f;

    for (int i = 0; i < 8; ++i)
        m_field160[i] = false;

    m_scoreData = new world::PlayerScoreData();      

     
     
    m_networkable = static_cast<io::NetworkableBase*>(this);

    m_actionBuffer = new ActionBuffer();             
    if (!m_actionBuffer)
    {
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/Player.cpp", 275, __FILE__)
            << "Failed to create actionBuffer";
        return;                                      
    }

     
     
    init(0);

#if !DEDICATED
     
    if (!isDedicated())
    {
        m_voHelp = new PlayerVOHelp();
        m_voHelp->loadPlayed();
    }
#endif

     
     
    if (ai::g_aiInstance)
        eventManager->postEvent(static_cast<EventCategory>(3), 12, this, 0.0f);    

     
    for (int m = 0; m < 2; ++m)
        for (int k = 0; k <= 6; ++k)
            m_unlockMaps[2 + m][k] = 0;

    allocateFreeCamera();
}


 
 
 
 
namespace {
 
 
 
 
inline int&            slotDword(NetUpdateSlot* s, int off) /* RECON: unverified */ { return *reinterpret_cast<int*>(&s->buff[off]); }
inline unsigned short& slotWord (NetUpdateSlot* s, int off) /* RECON: unverified */ { return *reinterpret_cast<unsigned short*>(&s->buff[off]); }
inline float&          slotFloat(NetUpdateSlot* s, int off) /* RECON: unverified */ { return *reinterpret_cast<float*>(&s->buff[off]); }
 
inline int clampScore(int v, const int lo, const int hi) /* RECON: unverified */ { return v < lo ? lo : (v <= hi ? v : hi); }  // [CHOSEN, not recovered] invented helper and name
inline int minValue(int a, int b) /* RECON: unverified */ { return a < b ? a : b; }  // [CHOSEN, not recovered] invented helper and name
inline int maxValue(int a, int b) /* RECON: unverified */ { return a > b ? a : b; }  // [CHOSEN, not recovered] invented helper and name

struct NetFireState  // [CHOSEN, not recovered] invented view of the slot
{
    bool          firing;
    int           ammo;
    int           magazines;
    unsigned char flag;
    float         heat;
    int           value;
};

struct NetUpdateState  // [CHOSEN, not recovered] invented view of the slot
{
    int            someVal;
    unsigned char  unk04;
    bool           isAlive;
    int            score10;
    int            score14;
    int            score04;
    int            score18;
    int            score;
    int            team;
    int            field54;
    int            field58;
    int            field5C;
    int            viewMode;
    int            spawnGroup;
    int            squadId;
    int            rank;
    bool           isSquadLeader;
    bool           isCommander;
    bool           uavIsReady;
    bool           satelliteIsReady;
    bool           fieldF8;
    bool           fieldF9;
    bool           fieldFA;
    float          fieldFC;
    float          field100;
    float          field104;
    bool           flagHolder;
    bool           callForMedic;
    int            firePressCount;
    NetFireState   fire[3];
    bool           sprint;
    bool           sprintLastTick;
    int            spawnAtTick;
    bool           isManDown;
    unsigned short ping;
    unsigned char  timeOutSideWorld;
    unsigned char  kitAndUnlockLevel;
    bool           viewModeFlag;
    bool           freeCameraEnabled;
    bool           overheadCameraEnabled;
    unsigned char  squadInviteMask;
    int            tracePlayerId;
    int            maskSetting;
};
}

 
 
 
 
void Player::updateStateMask(unsigned int* mask)
{
     
#define NET_STATE(index) (reinterpret_cast<NetUpdateState*>(m_netUpdateBuffer)[index])  // [CHOSEN, not recovered] invented macro inside the function
    m_prev = m_head;
    m_head = (m_head + 1) & 1;
    m_next = m_head;


    NET_STATE(m_next).isAlive = getIsAlive();
    if (NET_STATE(m_next).isAlive != NET_STATE(m_prev).isAlive)
        *mask |= 0x1u;


    NET_STATE(m_next).spawnGroup = getSpawnGroup();
    if (NET_STATE(m_next).spawnGroup != NET_STATE(m_prev).spawnGroup)
        *mask |= 0x2u;
    if (getSpawnGroup() < 0 || getSpawnGroup() > 255)
        NET_STATE(m_next).spawnGroup = 0;


    NET_STATE(m_next).score = clampScore(m_scoreData->m_score, -2047, 2047);
    if (NET_STATE(m_next).score != NET_STATE(m_prev).score)
        *mask |= 0x8u;
    NET_STATE(m_next).score10 = clampScore(m_scoreData->m_field10, 0, 2047);
    if (NET_STATE(m_next).score10 != NET_STATE(m_prev).score10)
        *mask |= 0x8u;
    NET_STATE(m_next).score14 = clampScore(m_scoreData->m_field14, 0, 2047);
    if (NET_STATE(m_next).score14 != NET_STATE(m_prev).score14)
        *mask |= 0x8u;
    NET_STATE(m_next).score04 = clampScore(m_scoreData->m_field04, -2047, 2047);
    if (NET_STATE(m_next).score04 != NET_STATE(m_prev).score04)
        *mask |= 0x8u;
    NET_STATE(m_next).score18 = clampScore(m_scoreData->m_field18, 0, 2047);
    if (NET_STATE(m_next).score18 != NET_STATE(m_prev).score18)
        *mask |= 0x8u;


    NET_STATE(m_next).flagHolder = m_flagHolder;
    if (NET_STATE(m_next).flagHolder != NET_STATE(m_prev).flagHolder)
        *mask |= 0x200000u;


    NET_STATE(m_next).callForMedic = m_field160[7];
    if (NET_STATE(m_next).callForMedic != NET_STATE(m_prev).callForMedic)
        *mask |= 0x10u;

     
    if (m_reloadState)
    {
        *mask |= 0x10000u;
        m_reloadState = false;
    }

     
    NET_STATE(m_next).firePressCount = m_firePressCount;
    if (NET_STATE(m_next).firePressCount != NET_STATE(m_prev).firePressCount)
        *mask |= 0x2000000u;


    unsigned int firingBits[3] = { 0x40u, 0x80u, 0x20000u };
    int firing[3] = { m_field160[0], m_field160[1], m_field160[2] };
    for (int w = 0; w < 3; ++w)
    {
        NET_STATE(m_next).fire[w].firing = firing[w] != 0;

        if (NET_STATE(m_next).fire[w].firing != NET_STATE(m_prev).fire[w].firing || (*mask & 0x10000u) != 0)
            *mask |= firingBits[w];

        NET_STATE(m_next).fire[w].ammo = maxValue(minValue(m_ghostFire20C[w], 62), -1);
        NET_STATE(m_next).fire[w].magazines = m_ghostFire218[w];
        NET_STATE(m_next).fire[w].heat = m_ghostFire228[w];
        NET_STATE(m_next).fire[w].flag = m_ghostFire224[w];
        NET_STATE(m_next).fire[w].value = m_ghostFire234[w];
    }


    NET_STATE(m_next).sprint = m_field160[3];
    if (NET_STATE(m_next).sprint != NET_STATE(m_prev).sprint)
        *mask |= 0x40000u;
    if ((*mask & 0x40000u) != 0)
        NET_STATE(m_next).sprintLastTick = m_field160[4];


    if (m_healRepairedAtTick + 10 > static_cast<unsigned int>(WorldPref::getTickCount()))
        *mask |= 0x80000u;
    if (m_gaveAmmoAtTick + 10 > static_cast<unsigned int>(WorldPref::getTickCount()))
        *mask |= 0x100000u;


    NET_STATE(m_next).team = m_team;
    if (NET_STATE(m_next).team != NET_STATE(m_prev).team)
        *mask |= 0x200u;
    if ((*mask & 0x200u) != 0)
    {
        static int frameDelayCount = 20;
        m_field258 = frameDelayCount;
        *mask -= 0x200u;
    }
    if (m_field258 > 0)
    {
        --m_field258;
        if (m_field258 <= 2) *mask |= 0x200u;
    }

     
    NET_STATE(m_next).ping = static_cast<unsigned short>(getPing());
    if (NET_STATE(m_next).ping != NET_STATE(m_prev).ping)
        *mask |= 0x100u;


    NET_STATE(m_next).spawnAtTick = m_spawnAtTick;
    if (NET_STATE(m_next).spawnAtTick != NET_STATE(m_prev).spawnAtTick)
        *mask |= 0x20u;


    NET_STATE(m_next).isManDown = m_isManDown;
    if (NET_STATE(m_next).isManDown != NET_STATE(m_prev).isManDown)
        *mask |= 0x20u;

     
     
     
    if (getCamera())
    {
        NET_STATE(m_next).viewMode = static_cast<int>(getCamera()->getViewMode());
        if (NET_STATE(m_next).viewMode != NET_STATE(m_prev).viewMode)
            *mask |= 0x400u;
        NET_STATE(m_next).viewModeFlag = false;
    }


    NET_STATE(m_next).timeOutSideWorld =
        static_cast<unsigned char>(static_cast<int>(static_cast<float>(::floor(static_cast<double>(m_timeOutSideWorld)))));
    if (NET_STATE(m_next).timeOutSideWorld != NET_STATE(m_prev).timeOutSideWorld)
        *mask |= 0x800u;


    NET_STATE(m_next).rank = m_scoreData->m_rank;
    if (NET_STATE(m_next).rank != NET_STATE(m_prev).rank)
        *mask |= 0x4000u;
    NET_STATE(m_next).field54 = m_scoreData->m_field54;
    if (NET_STATE(m_next).field54 != NET_STATE(m_prev).field54)
        *mask |= 0x4000u;
    NET_STATE(m_next).field58 = m_scoreData->m_field58;
    if (NET_STATE(m_next).field58 != NET_STATE(m_prev).field58)
        *mask |= 0x4000u;
    NET_STATE(m_next).field5C = m_scoreData->m_field5C;
    if (NET_STATE(m_next).field5C != NET_STATE(m_prev).field5C)
        *mask |= 0x4000u;


    NET_STATE(m_next).kitAndUnlockLevel = static_cast<unsigned char>(
        (getKit() & 0xF) | ((getChosenUnlockLevel(getKit(), getTeam()) << 4) & 0xF0));
    if (NET_STATE(m_next).kitAndUnlockLevel != NET_STATE(m_prev).kitAndUnlockLevel)
        *mask |= 0x1000u;


    NET_STATE(m_next).squadId = m_squadId;
    if (NET_STATE(m_next).squadId != NET_STATE(m_prev).squadId)
        *mask |= 0x2000u;


    NET_STATE(m_next).freeCameraEnabled = m_freeCameraEnabled;
    if (NET_STATE(m_next).freeCameraEnabled != NET_STATE(m_prev).freeCameraEnabled)
        *mask |= 0x8000u;
    NET_STATE(m_next).overheadCameraEnabled = m_overheadCameraEnabled;
    if (NET_STATE(m_next).overheadCameraEnabled != NET_STATE(m_prev).overheadCameraEnabled)
        *mask |= 0x400000u;


    NET_STATE(m_next).squadInviteMask = static_cast<unsigned char>(m_squadInviteMask);
    if (NET_STATE(m_next).squadInviteMask != NET_STATE(m_prev).squadInviteMask)
        *mask |= 0x800000u;


    NET_STATE(m_next).tracePlayerId = m_tracePlayerId;
    if (NET_STATE(m_next).tracePlayerId != NET_STATE(m_prev).tracePlayerId)
        *mask |= 0x1000000u;


    NET_STATE(m_next).isSquadLeader = m_isSquadLeader;
    NET_STATE(m_next).isCommander = m_isCommander;
    if (NET_STATE(m_next).isCommander != NET_STATE(m_prev).isCommander)
        *mask |= 0x4000000u;
    NET_STATE(m_next).uavIsReady = getUAVIsReady();
    if (NET_STATE(m_next).uavIsReady != NET_STATE(m_prev).uavIsReady)
        *mask |= 0x4000000u;
    NET_STATE(m_next).satelliteIsReady = getSatelliteIsReady();
    if (NET_STATE(m_next).satelliteIsReady != NET_STATE(m_prev).satelliteIsReady)
        *mask |= 0x4000000u;
    NET_STATE(m_next).fieldF8 = m_fieldF8;
    if (NET_STATE(m_next).fieldF8 != NET_STATE(m_prev).fieldF8)
        *mask |= 0x4000000u;
    NET_STATE(m_next).fieldF9 = m_fieldF9;
    if (NET_STATE(m_next).fieldF9 != NET_STATE(m_prev).fieldF9)
        *mask |= 0x4000000u;
    NET_STATE(m_next).fieldFA = m_fieldFA;
    if (NET_STATE(m_next).fieldFA != NET_STATE(m_prev).fieldFA)
        *mask |= 0x4000000u;
    NET_STATE(m_next).fieldFC = reinterpret_cast<const float&>(m_fieldFC);
    if (NET_STATE(m_next).fieldFC != NET_STATE(m_prev).fieldFC)
        *mask |= 0x4000000u;
    NET_STATE(m_next).field100 = reinterpret_cast<const float&>(m_field100);
    if (NET_STATE(m_next).field100 != NET_STATE(m_prev).field100)
        *mask |= 0x4000000u;
    NET_STATE(m_next).field104 = reinterpret_cast<const float&>(m_field104);
    if (NET_STATE(m_next).field104 != NET_STATE(m_prev).field104)
        *mask |= 0x4000000u;


    NET_STATE(m_next).maskSetting = getMaskSetting();
    if (NET_STATE(m_next).maskSetting != NET_STATE(m_prev).maskSetting)
        *mask |= 0x8000000u;
#undef NET_STATE  // [CHOSEN, not recovered] invented macro inside the function
}

 
 
 
 
namespace {

Vec3 playerStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 240.0f; c.y = 100.0f; c.z = 100.0f;
    return c;
}
io::RegistredNetworkStats g_playerStats("Player", playerStatsColour());

void netWriteBit(io::BitStream& stream, bool value)
/* RECON: unverified */ {
    unsigned int bit = value ? 1u : 0u;
    stream.writeBits(&bit, 1);
}

 
void netWriteRanged(io::BitStream& stream, int value, int lower, int upper)
/* RECON: unverified */ {
    if (value >= lower && value <= upper)
    {
        const unsigned int range = static_cast<unsigned int>(upper - lower);
        unsigned int bits = 0;
        do
            ++bits;
        while (range + 1 > (1u << bits) - 1);
        unsigned int scratch = static_cast<unsigned int>(value - lower);
        stream.writeBits(&scratch, bits);
    }
    else
    {
        stream.setError(4);
        Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
            << "(fatal error) Value out of bounds val: " << value
            << " lower " << lower << " upper: " << upper;
    }
}


 
bool netReadBit(io::BitStream& stream)
/* RECON: unverified */ {
    unsigned int bit = 0;
    stream.readBits(&bit, 1);
    return bit != 0;
}

 
 
int netReadRanged(io::BitStream& stream, int lower, int upper)
/* RECON: unverified */ {
    const unsigned int span = static_cast<unsigned int>(upper - lower) + 1u;
    unsigned int bits = 0;
    if (span != 0)                                   
    {
        do
            ++bits;
        while (span > (1u << bits) - 1);
    }
    unsigned int scratch = 0;
    stream.readBits(&scratch, bits);
    return static_cast<int>(scratch) + lower;
}

 
int netReadSigned(io::BitStream& stream, unsigned int bits)
/* RECON: unverified */ {
    unsigned int scratch = 0;
    stream.readBits(&scratch, 1);
    const bool negative = (scratch == 1);
    scratch = 0;
    stream.readBits(&scratch, bits - 1);
    return negative ? -static_cast<int>(scratch) : static_cast<int>(scratch);
}

}  

bool Player::init(void*)  // [CHOSEN, not recovered] after network helpers for register state
{
    NetUpdateSlot* buffer = new NetUpdateSlot[kNetUpdateSlots];  // [CHOSEN, not recovered] local buffer name inferred
    NetUpdateSlot* slot = buffer;  // [CHOSEN, not recovered] cursor for the construction loop
    for (int i = kNetUpdateSlots; i--; ++slot)  // [CHOSEN, not recovered] explicit countdown models array construction
    {
        *reinterpret_cast<float*>(&slot->someVal) = 0.0f;  // [CHOSEN, not recovered] time type from setNetUpdate
        slot->unk04 = 0;  // [CHOSEN, not recovered] explicit store through construction cursor
    }

    m_netUpdateBuffer = buffer;  // [CHOSEN, not recovered] local buffer name inferred
    if (!buffer)  // [CHOSEN, not recovered] local buffer name inferred
        return false;

    m_next = m_head;

#define NET_STATE(index) (reinterpret_cast<NetUpdateState*>(m_netUpdateBuffer)[index])  // [CHOSEN, not recovered] slot view from updateStateMask
    for (unsigned int idx = 0; idx < kNetUpdateSlots; ++idx)  // [CHOSEN, not recovered] local index name inferred
    {
        m_next = idx;  // [CHOSEN, not recovered] local index name inferred

        NET_STATE(m_next).spawnGroup = getSpawnGroup();  // [CHOSEN, not recovered] slot view from updateStateMask
        if (getSpawnGroup() < 0 || getSpawnGroup() > 255)
            NET_STATE(m_next).spawnGroup = 0;  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).flagHolder = m_flagHolder;  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).score = m_scoreData->m_score;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).score14 = m_scoreData->m_field14;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).score04 = m_scoreData->m_field04;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).score10 = m_scoreData->m_field10;  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).callForMedic = m_field160[7];  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).firePressCount = m_firePressCount;  // [CHOSEN, not recovered] slot view from updateStateMask

        bool firing[3] = { m_field160[0], m_field160[1], m_field160[2] };  // [CHOSEN, not recovered] local firing array name inferred
        for (int w = 0; w < 3; ++w)  // [CHOSEN, not recovered] weapon index name inferred
        {
            NET_STATE(m_next).fire[w].firing = firing[w];  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).fire[w].ammo = 0;  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).fire[w].magazines = 0;  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).fire[w].flag = 0;  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).fire[w].heat = 0.0f;  // [CHOSEN, not recovered] heat type from updateStateMask
            NET_STATE(m_next).fire[w].value = 0;  // [CHOSEN, not recovered] slot view from updateStateMask
        }

        NET_STATE(m_next).sprint = m_field160[3];  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).sprintLastTick = m_field160[4];  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).team = m_team;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).ping = static_cast<unsigned short>(m_ping);  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).spawnAtTick = m_spawnAtTick;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).isManDown = m_isManDown;  // [CHOSEN, not recovered] slot view from updateStateMask

        if (getCamera())
        {
            NET_STATE(m_next).viewMode = static_cast<int>(getCamera()->getViewMode());  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).viewModeFlag = false;  // [CHOSEN, not recovered] separate flag store per camera path
        }
        else
        {
            NET_STATE(m_next).viewMode = 0;  // [CHOSEN, not recovered] slot view from updateStateMask
            NET_STATE(m_next).viewModeFlag = false;  // [CHOSEN, not recovered] separate flag store per camera path
        }

        NET_STATE(m_next).timeOutSideWorld =  // [CHOSEN, not recovered] slot view from updateStateMask
            static_cast<unsigned char>(static_cast<int>(static_cast<float>(::floor(static_cast<double>(m_timeOutSideWorld)))));

        NET_STATE(m_next).field54 = m_scoreData->m_field54;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).field58 = m_scoreData->m_field58;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).field5C = m_scoreData->m_field5C;  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).kitAndUnlockLevel = getKitAndUnlockLevelNetworkValue();  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).isSquadLeader = m_isSquadLeader;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).isCommander = m_isCommander;  // [CHOSEN, not recovered] slot view from updateStateMask

        NET_STATE(m_next).tracePlayerId = m_tracePlayerId;  // [CHOSEN, not recovered] slot view from updateStateMask
        NET_STATE(m_next).maskSetting = getMaskSetting();  // [CHOSEN, not recovered] slot view from updateStateMask
    }
#undef NET_STATE  // [CHOSEN, not recovered] limit slot view to init

    std::memset(m_ghostFire20C, 0, sizeof m_ghostFire20C);  // [CHOSEN, not recovered] memset inferred from bulk clear
    std::memset(m_ghostFire218, 0, sizeof m_ghostFire218);  // [CHOSEN, not recovered] memset inferred from bulk clear
    std::memset(m_ghostFire224, 0, sizeof m_ghostFire224);  // [CHOSEN, not recovered] memset inferred from three cleared bytes
    std::memset(m_ghostFire228, 0, sizeof m_ghostFire228);  // [CHOSEN, not recovered] memset inferred from bulk clear
    std::memset(m_ghostFire234, 0, sizeof m_ghostFire234);  // [CHOSEN, not recovered] memset inferred from bulk clear

    m_next = m_head;
    return true;
}

 
 
 
 
bool Player::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                          unsigned int stateMask, int precision)
/* RECON: different 33:53025 */ {
    m_updateStartBitPos = stream.getBitPosition();
    NetUpdateSlot* const c = &m_netUpdateBuffer[m_head];

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 28);

    if (stateMask & 0x1)
        netWriteBit(stream, c->isAlive != 0);

    if (stateMask & 0x2)
        netWriteRanged(stream, slotDword(c, 36), 0, 255);                    

    if (stateMask & 0x8)                                                     
    {
        const int totalScore = slotDword(c, 12);
        if (totalScore < 0)
        {
            netWriteBit(stream, true);
            unsigned int magnitude = static_cast<unsigned int>(-totalScore);
            stream.writeBits(&magnitude, 11);
        }
        else
        {
            netWriteBit(stream, false);
            unsigned int magnitude = static_cast<unsigned int>(totalScore);
            stream.writeBits(&magnitude, 11);
        }
    }
    if (stateMask & 0x8)
        netWriteRanged(stream, c->someScore2, 0, 2047);
    if (stateMask & 0x8)
        netWriteRanged(stream, slotDword(c, 0), 0, 2047);
    if (stateMask & 0x8)
    {
        const int score4 = slotDword(c, 4);
        if (score4 < 0)
        {
            netWriteBit(stream, true);
            unsigned int magnitude = static_cast<unsigned int>(-score4);
            stream.writeBits(&magnitude, 11);
        }
        else
        {
            netWriteBit(stream, false);
            unsigned int magnitude = static_cast<unsigned int>(score4);
            stream.writeBits(&magnitude, 11);
        }
    }
    if (stateMask & 0x8)
        netWriteRanged(stream, slotDword(c, 8), 0, 2047);

    if (stateMask & 0x200000)
        netWriteBit(stream, c->buff[68] != 0);                               
    if (stateMask & 0x10)
        netWriteBit(stream, c->buff[69] != 0);

     
    if (io::StatePrecisionGhost == precision)
    {
        world::IPlayerControlObject* pco = 0;
        if (getVehicle())                                 
            pco = getWeaponVehicle();

        static const unsigned int firingBits[3] = { 0x40u, 0x80u, 0x20000u };

        if (stateMask & 0x2000000)
        {
            unsigned int presses = static_cast<unsigned int>(slotDword(c, 72)) & 3u;
            stream.writeBits(&presses, 2);
        }

        for (int w = 0; w <= 2; ++w)
        {
            if ((firingBits[w] & stateMask) == 0 && (stateMask & 0x10000) == 0)
                continue;

            const bool firing = c->buff[24 * w + 76] != 0;
            netWriteBit(stream, firing);

            if (!firing && (stateMask & 0x10000) == 0)
                continue;

            netWriteRanged(stream, slotDword(c, 24 * w + 80) + 1, 0, 63);    
            {
                unsigned int scratch = static_cast<unsigned int>(slotDword(c, 24 * w + 84));
                stream.writeBits(&scratch, 2);
            }
            netWriteBit(stream, c->buff[24 * w + 88] != 0);

             
            bool hot = false;
            if (pco)
            {
                world::IObject* const weapon = pco->getActiveWeapon(w);      
                if (weapon)
                {
                    world::IWeaponObject* const weaponInterface =
                        static_cast<world::IWeaponObject*>(
                            weapon->queryInterface(world::IID_IWeaponObject));
                    if (weaponInterface && weaponInterface->getUsesHeat())
                        hot = slotFloat(c, 24 * w + 92) >= 1.0f;
                }
            }
            netWriteBit(stream, hot);
            if (hot)
            {
                double scaled = slotFloat(c, 24 * w + 92) / 10.0;
                if (scaled < 0.0)
                    scaled = 0.0;
                else if (scaled > 1.0)
                    scaled = 1.0;
                unsigned int quantised = static_cast<unsigned int>(scaled * 255.0);
                stream.writeBits(&quantised, 8);
            }
            else
            {
                double scaled = slotFloat(c, 24 * w + 92);
                if (scaled < 0.0)
                    scaled = 0.0;
                else if (scaled > 1.0)
                    scaled = 1.0;
                unsigned int quantised = static_cast<unsigned int>(scaled * 63.0);
                stream.writeBits(&quantised, 6);
            }

            {
                unsigned int scratch = static_cast<unsigned int>(slotDword(c, 24 * w + 96));
                stream.writeBits(&scratch, 4);
            }
        }
    }

    if (stateMask & 0x40000)
        netWriteBit(stream, c->buff[148] != 0);                              
    if (stateMask & 0x40000)
        netWriteBit(stream, c->buff[149] != 0);                              

    if (stateMask & 0x100)
        netWriteRanged(stream, slotWord(c, 158), 0, 1023);                   

    if (stateMask & 0x20)
    {
        unsigned int spawnTick = static_cast<unsigned int>(slotDword(c, 152));
        stream.writeBits(&spawnTick, 32);
    }
    if (stateMask & 0x20)
        netWriteBit(stream, c->buff[156] != 0);                              

    if (stateMask & 0x200)
        netWriteRanged(stream, slotDword(c, 16) + 1, 0, 3);                  

    if (stateMask & 0x400)
        netWriteRanged(stream, slotDword(c, 32), 0, 8);                      
    if (stateMask & 0x400)
        netWriteBit(stream, c->buff[162] != 0);

     
     
    if (stateMask & 0x800)
    {
        unsigned int timeOutside = c->buff[160];                             
        stream.writeBits(&timeOutside, 9);
    }
    if (stateMask & 0x1000)
    {
        unsigned int kitByte = c->buff[161];                                 
        stream.writeBits(&kitByte, 9);
    }

    if (stateMask & 0x2000)
        netWriteRanged(stream, slotDword(c, 40), 0, 15);                     
    if (stateMask & 0x4000)
        netWriteRanged(stream, slotDword(c, 44) + 1, 0, 31);                 
    if (stateMask & 0x4000)
        netWriteRanged(stream, slotDword(c, 20), 0, 255);
    if (stateMask & 0x4000)
        netWriteRanged(stream, slotDword(c, 24), 0, 255);
    if (stateMask & 0x4000)
        netWriteRanged(stream, slotDword(c, 28), 0, 255);

    if (stateMask & 0x8000)
        netWriteBit(stream, c->buff[163] != 0);                              
    if (stateMask & 0x400000)
        netWriteBit(stream, c->buff[164] != 0);                              
    if (stateMask & 0x800000)
    {
        unsigned int inviteMask = c->buff[165];
        stream.writeBits(&inviteMask, 8);
    }
    if (stateMask & 0x1000000)
        netWriteRanged(stream, slotDword(c, 168) + 1, 0, 65536);             

    netWriteBit(stream, c->buff[48] != 0);           

    if (stateMask & 0x4000000)                                               
    {
        const bool commander = c->buff[49] != 0;
        netWriteBit(stream, commander);
        if (commander)
        {
            netWriteBit(stream, c->buff[50] != 0);                           
            netWriteBit(stream, c->buff[51] != 0);                           
            netWriteBit(stream, c->buff[52] != 0);
            netWriteBit(stream, c->buff[53] != 0);
            netWriteBit(stream, c->buff[54] != 0);

            for (int f = 0; f < 3; ++f)
            {
                double scaled = slotFloat(c, 56 + 4 * f);
                if (scaled < 0.0)
                    scaled = 0.0;
                else if (scaled > 1.0)
                    scaled = 1.0;
                unsigned int quantised = static_cast<unsigned int>(scaled * 255.0);
                stream.writeBits(&quantised, 8);
            }
        }
    }

    netWriteBit(stream, m_isConnected);              

    if (stateMask & 0x8000000)
        netWriteRanged(stream, slotDword(c, 172), 0, 3);                     

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    g_playerStats.m_writeBits +=
        static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    return true;
}

void Player::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                          io::BaseLineData*  , int  )
/* RECON: different 33:14411 */ {
     
     
     
    m_updateStartBitPos = stream.getBitPosition();
    makeRoomForNextUpdate(ghostActive);

    if (m_head != m_next)
        m_netUpdateBuffer[m_next] = m_netUpdateBuffer[m_head];    

    NetUpdateSlot* const c = &m_netUpdateBuffer[m_next];
     
     
     
    *reinterpret_cast<float*>(&c->someVal) = updateTime;

    unsigned int stateMask = 0;
    stream.readBits(&stateMask, 28);                      

    if (stateMask & 0x1)
        c->isAlive = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);

    if (stateMask & 0x2)
        slotDword(c, 36) = netReadRanged(stream, 0, 255);           

    if (stateMask & 0x8) slotDword(c, 12) = netReadSigned(stream, 12);       
    if (stateMask & 0x8) c->someScore2    = netReadRanged(stream, 0, 2047);
    if (stateMask & 0x8) slotDword(c, 0)  = netReadRanged(stream, 0, 2047);
    if (stateMask & 0x8) slotDword(c, 4)  = netReadSigned(stream, 12);
    if (stateMask & 0x8) slotDword(c, 8)  = netReadRanged(stream, 0, 2047);

    if (stateMask & 0x200000)
        c->buff[68] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
    if (stateMask & 0x10)
        c->buff[69] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);

     
     
    if (stateMask & 0x80000)
        m_healRepairedAtTick = WorldPref::getTickCount();
    if (stateMask & 0x100000)
        m_gaveAmmoAtTick = WorldPref::getTickCount();

     
     
    {
        world::IPlayerControlObject* pco = 0;
        if (getVehicle())                                 
            pco = getWeaponVehicle();

        static const unsigned int firingBits[3] = { 0x40u, 0x80u, 0x20000u };

        if (stateMask & 0x2000000)
        {
            unsigned int presses = 0;
            stream.readBits(&presses, 2);
            slotDword(c, 72) = static_cast<int>(presses);
        }

        for (int w = 0; w <= 2; ++w)
        {
            if ((firingBits[w] & stateMask) == 0 && (stateMask & 0x10000) == 0)
                continue;

            const bool firing = netReadBit(stream);
            c->buff[24 * w + 76] = static_cast<unsigned char>(firing ? 1 : 0);

            if (!firing && (stateMask & 0x10000) == 0)
                continue;

            slotDword(c, 24 * w + 80) = netReadRanged(stream, 0, 63) - 1;    
            {
                unsigned int scratch = 0;
                stream.readBits(&scratch, 2);
                slotDword(c, 24 * w + 84) = static_cast<int>(scratch);
            }
            c->buff[24 * w + 88] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);

            const bool hot = netReadBit(stream);
            if (hot)
            {
                unsigned int raw = 0;
                stream.readBits(&raw, 8);
                double heat = static_cast<double>(raw);
                heat = heat * (1.0 / 255.0);              
                heat = heat * 10.0;                       
                slotFloat(c, 24 * w + 92) = static_cast<float>(heat);
            }
            else
            {
                unsigned int raw = 0;
                stream.readBits(&raw, 6);
                double heat = static_cast<double>(raw);
                heat = heat * (1.0 / 63.0);               
                slotFloat(c, 24 * w + 92) = static_cast<float>(heat);
            }

             
             
            if (pco)
            {
                world::IObject* const weapon = pco->getActiveWeapon(w);       
                if (weapon)
                {
                    world::IWeaponObject* const weaponInterface =
                        static_cast<world::IWeaponObject*>(
                            weapon->queryInterface(world::IID_IWeaponObject));
                    if (weaponInterface && !weaponInterface->getUsesHeat())
                        slotFloat(c, 24 * w + 92) = 0.0f;
                }
            }

            {
                unsigned int scratch = 0;
                stream.readBits(&scratch, 4);
                slotDword(c, 24 * w + 96) = static_cast<int>(scratch);
            }
        }
    }

    if (stateMask & 0x40000)
        c->buff[148] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
    if (stateMask & 0x40000)
        c->buff[149] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    

    if (stateMask & 0x100)
        slotWord(c, 158) =
            static_cast<unsigned short>(netReadRanged(stream, 0, 1023));    

    if (stateMask & 0x20)
    {
        unsigned int spawnTick = 0;
        stream.readBits(&spawnTick, 32);
        slotDword(c, 152) = static_cast<int>(spawnTick);
    }
    if (stateMask & 0x20)
        c->buff[156] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    

    if (stateMask & 0x200)
        slotDword(c, 16) = netReadRanged(stream, 0, 3) - 1;         

    if (stateMask & 0x400)
        slotDword(c, 32) = netReadRanged(stream, 0, 8);             
    if (stateMask & 0x400)
        c->buff[162] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);

     
     
    if (stateMask & 0x800)
        c->buff[160] = static_cast<unsigned char>(netReadRanged(stream, 0, 255));
    if (stateMask & 0x1000)
        c->buff[161] = static_cast<unsigned char>(netReadRanged(stream, 0, 255));

    if (stateMask & 0x2000)
        slotDword(c, 40) = netReadRanged(stream, 0, 15);            
    if (stateMask & 0x4000)
        slotDword(c, 44) = netReadRanged(stream, 0, 31) - 1;        
    if (stateMask & 0x4000)
        slotDword(c, 20) = netReadRanged(stream, 0, 255);
    if (stateMask & 0x4000)
        slotDword(c, 24) = netReadRanged(stream, 0, 255);
    if (stateMask & 0x4000)
        slotDword(c, 28) = netReadRanged(stream, 0, 255);

    if (stateMask & 0x8000)                               
        c->buff[163] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
    if (stateMask & 0x400000)
        c->buff[164] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
    if (stateMask & 0x800000)
    {
        unsigned int inviteMask = 0;
        stream.readBits(&inviteMask, 8);
        c->buff[165] = static_cast<unsigned char>(inviteMask);
    }
    if (stateMask & 0x1000000)
        slotDword(c, 168) = netReadRanged(stream, 0, 65536) - 1;    

    c->buff[48] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
                                                          

    if (stateMask & 0x4000000)                            
    {
        const bool commander = netReadBit(stream);
        c->buff[49] = static_cast<unsigned char>(commander ? 1 : 0);
        if (commander)
        {
            c->buff[50] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
            c->buff[51] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);    
            c->buff[52] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);
            c->buff[53] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);
            c->buff[54] = static_cast<unsigned char>(netReadBit(stream) ? 1 : 0);

            for (int f = 0; f < 3; ++f)
            {
                unsigned int raw = 0;
                stream.readBits(&raw, 8);
                float value = static_cast<float>(static_cast<double>(raw) * (1.0 / 255.0));
                 
                 
                if (std::fabs(value) <= 0.001953125f)
                    value = 0.0f;
                slotFloat(c, 56 + 4 * f) = value;
            }
        }
    }

    m_isConnected = netReadBit(stream);                   

    if (stateMask & 0x8000000)
        slotDword(c, 172) = netReadRanged(stream, 0, 3);

     
     
    if (stream.hasError())                                
        stream.clearError();

    g_playerStats.m_readBits +=
        static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (stateMask == 0)                                   
        return;

     
     
     

    if (stateMask & 0x1)
        setIsAlive(c->isAlive != 0);                           

    if (stateMask & 0x2)
        setSpawnGroup(slotDword(c, 36));                       

    if (stateMask & 0x10)
        setCallForMedic(c->buff[69] != 0);
         
    if (world::playerManager->getLocalHumanPlayer() != this)    
    {
        static const unsigned int firingBits[3] = { 0x40u, 0x80u, 0x20000u };
        unsigned int firedMask = 0;

        for (int w = 0; w < 3; ++w)
        {
            if ((firingBits[w] & stateMask) == 0)
                continue;

            const bool firing = c->buff[24 * w + 76] != 0;
            if (w == 0)
            {
                setFiringState(firing);                        
                 
                if (firing)
                    m_field204 = true;
            }
            else if (w == 1)
                setAltFiringState(firing);                     
            else
                setFlareFiringState(firing);                   

            if (firing || (stateMask & 0x10000) != 0)
                firedMask |= (1u << w);
        }

         
         
         
        if (firedMask != 0 || (stateMask & 0x10000) != 0)
            forceSetRemoteClientAmmo(firedMask);

         
        if (stateMask & 0x2000000)
        {
            const int delta = slotDword(c, 72) - slotDword(&m_netUpdateBuffer[m_head], 72);
            if ((delta & 3) != 0)
                m_field204 = true;
        }
        m_firePressCount = slotDword(c, 72);       

        if (stateMask & 0x40000)
        {
            setSprintState(c->buff[148] != 0);                 
            setSprintStateLastTick(c->buff[149] != 0);         
        }
    }

    if (stateMask & 0x10000)
        m_reloadState = true;                      

     
    if (stateMask & 0x8) m_scoreData->m_score   = slotDword(c, 12);
    if (stateMask & 0x8) m_scoreData->m_field10 = c->someScore2;
    if (stateMask & 0x8) m_scoreData->m_field14 = slotDword(c, 0);
    if (stateMask & 0x8) m_scoreData->m_field04 = slotDword(c, 4);
    if (stateMask & 0x8) m_scoreData->m_field18 = slotDword(c, 8);

    if (stateMask & 0x200000)
        setFlagHolder(c->buff[68] != 0);                       

    if (stateMask & 0x100)
        m_ping = slotWord(c, 158);                             

    if (stateMask & 0x20)
    {
        m_spawnAtTick = slotDword(c, 152);
        m_isManDown   = c->buff[156] != 0;                     
    }

    if (stateMask & 0x200)
        setTeam(slotDword(c, 16), false);                      

    if (stateMask & 0x400)
    {
         
         
         
         
        if (getCamera())                                       
            getCamera()->setViewMode(
                static_cast<world::CameraViewMode>(slotDword(c, 32)), 0, false);    
    }

    if (stateMask & 0x800)
        m_timeOutSideWorld = static_cast<float>(c->buff[160]);    

    if (stateMask & 0x1000)
    {
         
         
        setKit(c->buff[161] & 0xF);                            
        setChosenUnlockLevel(c->buff[161] & 0xF, getTeam(), c->buff[161] >> 4);    
    }

    if (stateMask & 0x2000)
        setSquadId(static_cast<unsigned int>(slotDword(c, 40)));    

    if (stateMask & 0x4000)
        m_scoreData->setRank(static_cast<unsigned int>(slotDword(c, 44)), this);
    if (stateMask & 0x4000) m_scoreData->m_field54 = slotDword(c, 20);
    if (stateMask & 0x4000) m_scoreData->m_field58 = slotDword(c, 24);
    if (stateMask & 0x4000) m_scoreData->m_field5C = slotDword(c, 28);

    if (stateMask & 0x8000)
        setFreeCameraEnabled(c->buff[163] != 0);               
    if (stateMask & 0x400000)
        setOverheadCameraEnabled(c->buff[164] != 0);           
    if (stateMask & 0x800000)
        m_squadInviteMask = c->buff[165];                      
    if (stateMask & 0x1000000)
        m_tracePlayerId = slotDword(c, 168);                   

    m_isSquadLeader = c->buff[48] != 0;            

     
    if (c->buff[49] != static_cast<unsigned char>(m_isCommander))
        setIsCommander(c->buff[49] != 0);                      

     
    if (m_isCommander)
    {
        m_uavIsReady       = c->buff[50] != 0;
        m_satelliteIsReady = c->buff[51] != 0;
        m_fieldF8          = c->buff[52] != 0;
        m_fieldF9          = c->buff[53] != 0;
        m_fieldFA          = c->buff[54] != 0;
        m_fieldFC          = slotDword(c, 56);
        m_field100         = slotDword(c, 60);
        m_field104         = slotDword(c, 64);
    }

     
    if (stateMask & 0x8000000)
    {
        if (world::playerManager->getLocalHumanPlayer() != this)
            setMaskSetting(slotDword(c, 172));
    }
}

 
 
 
int Player::getSpawnGroup() const
{
    return m_spawnGroup;
}


namespace {

 
 

inline int inputPressed(const io::PlayerInput& input, io::PlayerInputMap index) // [CHOSEN, not recovered] name guessed, int result from zero extension
/* RECON: unverified */ {
    return input.isMapped(index) // [CHOSEN, not recovered] conditional form guessed from zero store
        ? input.inputs[index] > 0.5f // [CHOSEN, not recovered] threshold value not shown by listing
        : 0; // [CHOSEN, not recovered] conditional form guessed from zero store
}

 
 
world::ICameraObject* cameraFromControlObjectChain(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* obj = object; obj != 0; obj = obj->getParent())
    {
         
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            obj->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco->getActiveCamera();                      
    }
    return 0;
}

}  

 
 
namespace world {

ICameraObject* getCommanderCameraForPlayer(const IPlayer* player)
/* RECON: different 33:62026 */ {
    if (!player)
        return 0;
    if (!playerManager)
        return 0;
    if (player != playerManager->getLocalHumanPlayer())
        return 0;
    if (!player->getIsCommander())
        return 0;
    if (!squadManager)                                   
        return 0;

    bool overheadOk = false;
    if (player->getOverheadCameraTopDownView())
        overheadOk = player->getCommanderCamOverhead();

     
    if (player->getIsCommander() && !overheadOk)
        return 0;

    IObject* cam = static_cast<IObject*>(
        static_cast<ISquadManager*>(squadManager)->getCommanderCam(player->getTeam()));
    if (!cam)
        return 0;

    ICameraObject* camera =
        static_cast<ICameraObject*>(cam->queryInterface(IID_ICameraObject));
    if (!camera)
        abort();                                         
    return camera;
}

}  

 
 
world::ICameraObject* Player::getCamera() const
/* RECON: different 33:51938 */ {
    world::ICameraObject* camera = world::getCommanderCameraForPlayer(this);
    if (camera)
        return camera;

    if (getFreeCameraEnabled())                          
    {
         
         
        world::IObject* target = 0;
        if (m_freeCameraWeak)
            target = static_cast<WeakPtr<world::IObject>::Ctrl*>(m_freeCameraWeak)->target;
        if (target)
            camera = cameraFromControlObjectChain(target);
    }
    if (camera)
        return camera;

    if (!getVehicle())                                   
        return 0;
    world::IObject* vehicle = getVehicle();              
    if (!vehicle)
        return 0;

    return cameraFromControlObjectChain(vehicle);
}

bool Player::hasFirstPersonView() const
/* RECON: different 33:58237 */ {
    world::IPlayer* const localPlayer = world::playerManager->getLocalHumanPlayer();
    if (localPlayer != this)
        return false;

    world::ICameraObject* camera = 0;
    if (m_overheadCameraEnabled || m_freeCameraEnabled)
        camera = cameraFromControlObjectChain(localPlayer->getVehicle());
    else
        camera = localPlayer->getCamera();

    return camera
        && (camera->getViewMode() == static_cast<world::CameraViewMode>(1)
            || camera->getViewMode() == static_cast<world::CameraViewMode>(2));
}

 
 
void Player::setCamera(world::ICameraObject* camera)
{
    m_camera = camera;                                                         
}

 
 
bool Player::getFreeCameraEnabled() const
{
    return m_freeCameraEnabled;
}

 
 
bool Player::getOverheadCameraTopDownView() const
{
    return m_isCommander && m_overheadCameraEnabled && m_overheadCameraTopDownView;
}

 
void Player::toggleFreeCameraEnabled()
{
    setFreeCameraEnabled(!m_freeCameraEnabled);
}

 
 
void Player::setOverheadCameraTopDownView(bool topDown)
/* RECON: different 33:46613 */ {
    setCommanderCamOverhead(topDown);                                 
    if (topDown == m_overheadCameraTopDownView)
        return;
#if !DEDICATED
     
     
     
    if (!isDedicated() && world::playerManager->getLocalHumanPlayer() == this)
    {
        if (topDown)
        {
            world::IObject* object = static_cast<world::IObject*>(
                static_cast<ISquadManager*>(squadManager)->getCommanderCam(getTeam()));
            if (object)
            {
                world::ICameraObject* camera = static_cast<world::ICameraObject*>(
                    object->queryInterface(world::IID_ICameraObject));
                setFov(camera->getActiveFOV(), 0.0f);
                void* post = classManager->getSingleton(std::string("PostProductionFrameWork"));
                m_savedCommanderFog = getCommanderFog(post);
                setCommanderFog(post, Vec4(0.0f, 10000.0f, 0.0f, 1.0f));
                m_savedCommanderRendererDistance = commanderRenderer()->slot_0x7C();
                commanderRenderer()->slot_0x78(500.0f);
                m_savedCommanderRoadDistance = commanderRenderer()->slot_0x84();
                commanderRenderer()->slot_0x80(10.0f);
                m_savedCommanderRoadBias = commanderRenderer()->slot_0x8C();
                commanderRenderer()->slot_0x88(-0.000001f);
                m_savedCommanderDynamicShadows = commanderRenderer()->slot_0x94();
                commanderRenderer()->slot_0x90(false);
                m_savedCommanderTerrainFlag = commanderRenderer()->slot_0x9C();
                commanderRenderer()->slot_0x98(true);
                m_savedCommanderViewDistance = settings->intGet(std::string("GSViewDistance"), 500);
                settings->intSet(std::string("GSViewDistance"), 500);
            }
        }
        else
        {
            setFov(0.0f, 0.0f);
            void* post = classManager->getSingleton(std::string("PostProductionFrameWork"));
            setCommanderFog(post, m_savedCommanderFog);
            commanderRenderer()->slot_0x78(m_savedCommanderRendererDistance);
            commanderRenderer()->slot_0x80(m_savedCommanderRoadDistance);
            commanderRenderer()->slot_0x88(m_savedCommanderRoadBias);
            commanderRenderer()->slot_0x90(m_savedCommanderDynamicShadows);
            commanderRenderer()->slot_0x98(m_savedCommanderTerrainFlag);
            settings->intSet(std::string("GSViewDistance"), m_savedCommanderViewDistance);
        }
    }
#endif
    m_overheadCameraTopDownView = topDown;
}

 
world::IObject* Player::getFreeCamera() const
{
    unsigned char* block = static_cast<unsigned char*>(m_freeCameraWeak);
    if (!block)
        return 0;
    return reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target;
}

void Player::setFreeCameraEnabled(bool enabled)
/* RECON: different 33:18144 */ {
     
    if (enabled && m_overheadCameraEnabled)                     
        return;

    m_freeCameraEnabled = enabled;                              
    if (!enabled)
        return;

    unsigned char* block = static_cast<unsigned char*>(m_freeCameraWeak);    
    if (!(block ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target : 0))
        return;

     
    world::IObject* freeCamera = block ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target : 0;

    world::ICameraObject* camera = cameraFromControlObjectChain(freeCamera);
    if (camera)
        camera->setViewMode(static_cast<world::CameraViewMode>(1), 0, true);    
}

 
void Player::setCommanderCamOverhead(bool overhead)
{
    m_commanderCamOverhead = overhead;
}

 
 
 
bool Player::getCommanderCamOverhead() const
{
    return m_commanderCamOverhead;
}

 
 
void Player::setOverheadCameraEnabled(bool enabled)
{
    m_overheadCameraEnabled = enabled;                     
    if (!enabled)
        setOverheadCameraTopDownView(false);                
#if !DEDICATED
     
     
    if (!isDedicated() && world::playerManager->getLocalHumanPlayer() == this)
        eventManager->postEvent(ECHud, 31, 0, 1.0f);
#endif
}

 
bool Player::getOverheadCameraEnabled() const
{
    return m_overheadCameraEnabled;                        
}

void Player::setSpawnAtTick(unsigned int tick)
{
    m_spawnAtTick = static_cast<int>(tick);                
}

 
unsigned int Player::getSpawnAtTick() const
{
    return static_cast<unsigned int>(m_spawnAtTick);       
}

 
float Player::getManDownTimeLeft() const
{
    if (!m_isManDown)
        return 0.0f;
    return getTimeToSpawn();                               
}

 
bool Player::getIsManDown()
{
    return m_isManDown;                                    
}

 
unsigned int Player::getManDownAtTick()
{
    if (m_isManDown)
        return static_cast<unsigned int>(m_manDownAtTick);
    return 0;
}

 
 
 
float Player::getTimeToSpawn() const
{
    const int ticks = static_cast<int>(static_cast<unsigned int>(m_spawnAtTick) -
                                       WorldPref::getTickCount());
#if defined(_WIN32)
    const float seconds = static_cast<float>(static_cast<double>(ticks) * (1.0f / 30.0f));
#else
    const float seconds = static_cast<float>(ticks) / 30.0f;
#endif
    return seconds < 0.0f ? 0.0f : seconds;
}

 
 
 
world::IObject* Player::getVehicle() const
/* RECON: different 33:41342 */ {
    unsigned char* block = static_cast<unsigned char*>(m_vehicleWeak);

    world::IObject* target = 0;
    if (block)
        target = reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target;
    if (!target)
        return 0;

    if (world::object_detail::LayoutAccess::flags(target) & 0x20)
        return 0;

    Player* self = const_cast<Player*>(this);

    if (block)
    {
        int* refcount = reinterpret_cast<int*>(block);
        if (--(*refcount) == 0)
        {
            ::operator delete(block);
            return 0;
        }
    }
    self->m_vehicleWeak = 0;

    return 0;
}

 
bool Player::setVehicle(world::IObject* vehicle, int seat) // [CHOSEN, not recovered] position in file chosen by register state
{
    world::IObject* current = getVehicle();

    BF_ASSERT(seat >= -1); // [CHOSEN, not recovered] guessed assertion condition

    if (vehicle == current && seat == getInputId())
        return true;

    if (!vehicle)
    {
        if (!current)
            return true;
    }
    else if (!current &&
             vehicle->getTemplate()->getClassID() != world::CID_FreeCameraTemplate)
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/Player.cpp", 901).getStream()
            << "trying to set " << vehicle->getTemplate()->getName()
            << " without first having a freeCamera as vehicle";
    }

    if (vehicle && current &&
        current->getTemplate()->getClassID() == world::CID_FreeCameraTemplate)
        game->exitVehicle(this, true, true);

    if (!_setVehicle(vehicle, seat))
        return false;

    m_inputId = seat;
    clearObjectList();

    if (reinterpret_cast<const WeakPtr<world::IObject>*>(&m_vehicleWeak)->get())
    {
        buildObjectList(static_cast<world::IObject*>(
                            reinterpret_cast<const WeakPtr<world::IObject>*>(&m_vehicleWeak)->get()
                                ->queryInterface(world::IID_IObject)), m_inputId);
    }
    return true;
}

void Player::setCallForMedic(bool state)
{
    return;
    if (!state)
    {
        m_field160[7] = false;
        m_field168    = 0.0;                     
        return;
    }

    world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();    
    if (!local)
        return;                                  
    if (local->getTeam() != getTeam())            
        return;                                  

    m_field168    = WorldPref::getWorldTime();
    m_field160[7] = state;                       
}

 
 
void Player::setCallForEngineer(bool  )
{
}

 
 
unsigned char Player::getKitAndUnlockLevelNetworkValue() const
{
    const int kit    = getKit() & 0x0F;                                   
    const int team   = getTeam();                                         
    const int unlock = getChosenUnlockLevel(getKit(), team);              

    const int value = kit | ((unlock << 4) & 0xF0);
    return value;
}

 
 
int Player::getChosenUnlockLevel(int kit, int slot) const
/* RECON: different 33:58341 */ {
    const std::map<int,int>& m = m_unlockMaps[1 + slot];      

    std::map<int,int>::const_iterator it = m.find(kit);
    if (it == m.end())
        return 0;
    return it->second;
}

 
void Player::setMaskSetting(unsigned int setting)
/* RECON: different 33:50602 */ {
    if (setting == 0)                                    
    {
        m_playerGasMaskChangeTimer     = 0.0f;           
        m_playerNightVisionChangeTimer = 0.0f;           
        setIsGasMaskOn(false, false);                    
        setNightVision(true, false);                     
    }
    else if (setting == 1)                               
    {
        m_playerGasMaskChangeTimer     = 0.0f;
        m_playerNightVisionChangeTimer = 0.0f;
        setIsGasMaskOn(true, false);
        setNightVision(false, false);
    }
    else if (setting == 2)                               
    {
        m_playerGasMaskChangeTimer     = 0.0f;
        m_playerNightVisionChangeTimer = 0.0f;
        setIsGasMaskOn(false, false);
        setNightVision(false, false);
    }
}

 
 
 
int Player::getMaskSetting() const
/* RECON: different 33:39581 */ {
    if (getIsGasMaskOn())                
        return 1;
    return 2 * !getNightVision();
}

 
 
void Player::toggleNightVision()
{
    m_nightVision = !m_nightVision;
    setNightVision(m_nightVision, false);
}

bool Player::getNightVision() const
{
    return m_nightVision;
}

 
int Player::getTeam() const
{
    return m_team;
}

 
 
 
 
void Player::setKit(int kit)
{
    m_kit = kit;                                          
}

 
int Player::getKit() const
{
    return m_kit;
}

 
float Player::getBlurValue() const
{
    return m_blurValue;                                     
}

 
bool Player::getIsGasMaskOn() const
{
    return m_isGasMaskOn;
}

#if !DEDICATED
 
 
void Player::setNightVisionMaskOverlay(bool enabled)
/* RECON: unverified */ {
    if (isDedicated() || enabled == m_byte32C)
        return;
    const std::string texture(enabled ? "menu/hud/texture/Ingame/Player/nightvision.tga" : "");
    postSetNoiseTextureName(postProductionFrameWork(), texture);
    m_byte32C = enabled;
}
#endif

 
 
void Player::handleFrameUpdate(float deltaTime)
/* RECON: different 33:63959 */ {
    if (m_byte32B && world::playerManager->getLocalHumanPlayer() == this)
    {
        m_byte32B = false;
        setNightVision(false, true);
    }

    m_crossHairFadeValue -= deltaTime * 3.0f;
    if (m_crossHairFadeValue <= 0.0001f)
        m_crossHairFadeValue = 0.0f;

    if (m_fov > m_endFov)
    {
        m_fov -= deltaTime * m_fovRate;
        if (m_fov <= m_endFov)
            m_fov = m_endFov;
    }
    else if (m_fov < m_endFov)
    {
        m_fov += deltaTime * m_fovRate;
        if (m_fov >= m_endFov)
            m_fov = m_endFov;
    }

#if !DEDICATED
     
     
    bool commanderShown = false;
    if (!isDedicated())
        commanderShown = hudManager->isCommanderShown();
    if (world::playerManager->getLocalHumanPlayer() == this)
    {
        world::ICameraObject* camera = m_camera;
        if (camera && !commanderShown && !camera->isOverheadCamera())
        {
#else
    if (world::playerManager->getLocalHumanPlayer() == this)
    {
        world::ICameraObject* camera = m_camera;
        if (camera && !camera->isOverheadCamera())
        {
#endif
             
             
            if (static_cast<int>(camera->getViewMode()) == 0
                || static_cast<int>(camera->getViewMode()) == 1
                || m_isManDown
                || !m_isAlive)
            {
                setGasMaskHudItem(getIsGasMaskOn());
                setNightVisionMaskOverlay(getNightVision());
            }
            else
            {
                if (getIsGasMaskOn())
                    setGasMaskHudItem(false);
                if (getNightVision())
                    setNightVisionMaskOverlay(false);
            }
        }
    }

#if !DEDICATED
     
     
     
     
    if (!isDedicated() && hudManager->isCommanderShown() != m_byte328)
    {
        m_byte328 = hudManager->isCommanderShown();
        if (world::playerManager->getLocalHumanPlayer() == this)
        {
            if (hudManager->isCommanderShown())
            {
                m_byte321 = getNightVision();
                setNightVision(false, true);
                setNightVision(true, true);
                setNightVisionHudItem(false);
                setNightVisionGaugeShown(false);
                if (getIsGasMaskOn())
                    setGasMaskHudItem(false);
            }
            else
            {
                setNightVision(false, true);
                setNightVision(m_byte321, true);
                if (getIsGasMaskOn())
                    setGasMaskHudItem(true);
            }
        }
    }
#endif

    handleGasClouds(deltaTime);
    handleNightVision(deltaTime);

    if (m_playerGasMaskChangeTimer > 0.0f)
        m_playerGasMaskChangeTimer -= deltaTime;
    if (m_nightVisionVisualTransitionTimer > 0.0f)
        m_nightVisionVisualTransitionTimer -= deltaTime;
}

 
float Player::getCrossHairFadeValue() const
{
    return m_crossHairFadeValue;
}

 
bool Player::getIsNearGasCloud() const
{
    return m_isNearGasCloud;
}

 
 
 
 
#if !DEDICATED
void Player::setGasMaskHudItem(bool enabled)
/* RECON: unverified */ {
    if (isDedicated() || world::playerManager->getLocalHumanPlayer() != this)
        return;
    if (m_byte32D == enabled)
        return;
    const std::string texture(enabled ? "menu/hud/texture/Ingame/Player/gasmask" : "");
    postSetNoiseTextureName(postProductionFrameWork(), texture);
    m_byte32D = enabled;
}
#else
void Player::setGasMaskHudItem(bool  )
{
}
#endif

float Player::getPlayerGasMaskChangeTimer() const
{
    return m_playerGasMaskChangeTimer;
}

float Player::getPlayerNightVisionChangeTimer() const
{
    return m_playerNightVisionChangeTimer;
}

#if !DEDICATED
 
float Player::getNormalizedNightVisionPower()
/* RECON: unverified */ {
    if (g_bf2Render && postProductionFrameWork())
        return m_field324 / postGetNightVisionMaxPower(postProductionFrameWork());
    return 1.0f;
}
#else
float Player::getNormalizedNightVisionPower()
{
    return 1.0f;
}
#endif

 
 
 
bool Player::hasGasCloudImmunity() const
{
    bool openVehicle = true;

    unsigned char* vehicleBlock = static_cast<unsigned char*>(m_vehicleWeak);
    world::IObject* vehicle = vehicleBlock
        ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(vehicleBlock)->target
        : 0;

    if (vehicle)
    {
        unsigned char* defaultBlock = static_cast<unsigned char*>(m_defaultVehicleWeak);
        world::IObject* defaultVehicle = defaultBlock
            ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(defaultBlock)->target
            : 0;

        if (defaultVehicle)
        {

            defaultVehicle = defaultBlock
                ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(defaultBlock)->target
                : 0;
            vehicle = vehicleBlock
                ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(vehicleBlock)->target
                : 0;

            if (defaultVehicle != vehicle)
            {
                vehicle = vehicleBlock
                    ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(vehicleBlock)->target
                    : 0;
                const world::PlayerControlObjectTemplate* vehicleTemplate =
                    static_cast<const world::PlayerControlObjectTemplate*>(vehicle->getTemplate());
                openVehicle = vehicleTemplate->m_isOpenVehicle;
            }
        }
    }

    return m_isGasMaskOn || !openVehicle;
}

 
#if !DEDICATED
 
 
 
 
 
 
 
void Player::handleNightVision(float deltaTime)
/* RECON: unverified */ {
     
    if (g_system->getExactTime() - m_field31C >= 1.0)
    {
        m_field31C = static_cast<float>(g_system->getExactTime());
        bool commanderShown = false;
        if (!isDedicated())
            commanderShown = hudManager->isCommanderShown();

        if (m_nightVision && !(commanderShown && !m_byte321))
        {
            if (!isDedicated() && !hudManager->isCommanderShown() && !m_byte329)
                m_field324 = m_field324 - 1.0f;
        }
        else if (g_bf2Render && postProductionFrameWork())
        {
            m_field324 = postGetNightVisionRechargeRate(postProductionFrameWork()) + m_field324;
        }
    }

    if (m_field324 <= 0.0f)
    {
        if (getNightVision())
        {
            setNightVision(false, false);
            if (!gameLogic->isServer()
                && world::playerManager->getLocalHumanPlayer() == this)
            {
                game->sendGameEventToAllPlaying(new SetNightVisionEvent(getId(), false));
            }
        }
        m_field324 = 0.0f;
    }

    if (g_bf2Render && postProductionFrameWork()
        && postGetNightVisionMaxPower(postProductionFrameWork()) <= m_field324)
    {
        m_field324 = postGetNightVisionMaxPower(postProductionFrameWork());
        if (!isDedicated() && !getNightVision()
            && world::playerManager->getLocalHumanPlayer() == this)
            setNightVisionGaugeShown(false);
    }

    if (m_playerNightVisionChangeTimer > 0.0f)
        m_playerNightVisionChangeTimer -= deltaTime;

    if (isDedicated())
        return;

    if (m_byte329 && getNightVision() && !playerInHelicopter())
    {
        setNightVision(false, true);
        setNightVision(true, true);
        m_byte329 = false;
    }
    else if (!m_byte329 && getNightVision() && playerInHelicopter())
    {
        setNightVision(true, true);
        setNightVisionGaugeShown(false);
        m_byte329 = true;
    }

    if (m_byte32C && m_byte329)
        setNightVisionGaugeShown(false);
}
#else
 
 
void Player::handleNightVision(float deltaTime)
{
    if (g_system->getExactTime() - m_field31C >= 1.0)
        m_field31C = static_cast<float>(g_system->getExactTime());

    if (m_field324 <= 0.0f)
    {
        if (getNightVision())
        {
            setNightVision(false, false);
            if (!gameLogic->isServer()
                && this == world::playerManager->getLocalHumanPlayer())
            {
                game->sendGameEventToAllPlaying(new SetNightVisionEvent(getId(), false));
            }
        }
        m_field324 = 0.0f;
    }

#if DEDICATED && !defined(_MSC_VER)
    active_object_arithmetic::nightVisionTimer(m_playerNightVisionChangeTimer,deltaTime);
#else
    if (m_playerNightVisionChangeTimer > 0.0f)
        m_playerNightVisionChangeTimer -= deltaTime;
#endif
}
#endif

 
void Player::setNightVision(bool enabled, bool force)
/* RECON: different 33:57906 */ {
#if !DEDICATED
     
     
    if (g_bf2Render && g_bf2Render->getRenderer() && !g_bf2Render->getRenderer()->isExpansionPack())
        return;
#endif
    if (force
        || m_playerNightVisionChangeTimer <= 0.0f
        || (world::playerManager->getLocalHumanPlayer() != this && !gameLogic->isServer()))
    {
        m_playerNightVisionChangeTimer = 0.95f;
        setVisualNightVision(enabled);
        m_nightVision = enabled;
    }
}

#if !DEDICATED
 
void Player::rechargeNightVision()
/* RECON: unverified */ {
    if (g_bf2Render && postProductionFrameWork())
        m_field324 = postGetNightVisionMaxPower(postProductionFrameWork());
}
#else
 
void Player::rechargeNightVision()
{
}
#endif

 
 
void Player::setVisualNightVision(bool enabled)
{
    if (this == world::playerManager->getLocalHumanPlayer())
    {
         
         
        const std::string basePath = game->getCurrentMapLevelPath() + game->getCurrentMapName();

        if (enabled)
        {
#if !DEDICATED
             
             
             
            if (!isDedicated())
            {
                if (hudManager->isCommanderShown())
                {
                    io::mainConsole->run(basePath + "/commandervision.con",
                                         std::string(), std::string(), std::string(), std::string(),
                                         std::string(), std::string(), std::string(), std::string(),
                                         io::Console::ignoredString_);
                }
                else if (playerInHelicopter())
                {
                    io::mainConsole->run(basePath + "/helicoptervision.con",
                                         std::string(), std::string(), std::string(), std::string(),
                                         std::string(), std::string(), std::string(), std::string(),
                                         io::Console::ignoredString_);
                    m_byte329 = true;
                }
                else
                {
                    io::mainConsole->run(basePath + "/nightvision.con",
                                         std::string(), std::string(), std::string(), std::string(),
                                         std::string(), std::string(), std::string(), std::string(),
                                         io::Console::ignoredString_);
                }
            }
            if (m_nightVisionVisualTransitionTimer <= 0.0f)
            {
                if (!isDedicated() && !hudManager->isCommanderShown())
                    g_bfSound->playSound(std::string("activate_nightvision"));
                m_nightVisionVisualTransitionTimer = 0.95f;
            }
#else
            if (m_nightVisionVisualTransitionTimer <= 0.0f)
                m_nightVisionVisualTransitionTimer = 0.95f;
#endif
        }
        else
        {
            io::mainConsole->run(basePath + "/normal.con",
                                 std::string(""), std::string(""), std::string(""), std::string(""),
                                 std::string(""), std::string(""), std::string(""), std::string(""),
                                 io::Console::ignoredString_);
        }

        setNightVisionHudItem(enabled);
    }

    if (enabled && m_byte32A)
    {
        rechargeNightVision();
        m_byte32A = false;
    }
}

#if !DEDICATED
 
 
 
void Player::setNightVisionHudItem(bool enabled)
/* RECON: unverified */ {
    if (isDedicated() || enabled == m_byte32C)
        return;
    if (enabled)
    {
        const std::string texture("menu/hud/texture/Ingame/Player/nightvision");
        postSetNoiseTextureName(postProductionFrameWork(), texture);
        setNightVisionGaugeShown(enabled);
    }
    else
    {
        const std::string texture("");
        postSetNoiseTextureName(postProductionFrameWork(), texture);
    }
    m_byte32C = enabled;
}

#else
 
 
void Player::setNightVisionHudItem(bool  )
{
}

void Player::setNightVisionMaskOverlay(bool  )
{
}
#endif

 
 
 
 
bool Player::playerInHelicopter()
/* RECON: different 33:28881 */ {
    if (getDefaultVehicle() == getVehicle())
        return false;
    world::IObject* engine = 0;
    world::getEngineFromChildsAndSiblings(getVehicle(), engine);
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* object = getVehicle(); object;
         object = world::object_detail::LayoutAccess::parent(object))
    {
        pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    return pco->getPcoId() == 0 && engine
        && static_cast<world::EngineBase*>(engine)->getEngineType() == 0x21;
}

 
 
 
static float s_tearGasRefreshThreshold = 0.1f;

static inline void copyPosition(Vec3& to, const Vec3& from)
/* RECON: unverified */ {
    const float x = from.x;
    const float y = from.y;
    const float z = from.z;
    to.x = x;
    to.y = y;
    to.z = z;
}

void Player::setBlurryVision(float fadeTime, float holdTime, float damage)
/* RECON: different 33:60158 */ {
    if (m_field2F4 <= 0.0f && fadeTime > 0.0f && !m_byte32E
        && this == world::playerManager->getLocalHumanPlayer())
    {
        g_bfSound->playSound("S_TearGas");
        m_byte32E = true;
    }

    if (!(fadeTime + holdTime > m_field2F4 + m_gasDamage))
        return;

    if (m_field2F4 <= s_tearGasRefreshThreshold && fadeTime > 0.0f)
    {
        WeakPtr<world::IObject>::Ctrl* const control =
            static_cast<WeakPtr<world::IObject>::Ctrl*>(m_defaultVehicleWeak);
        world::IObject* const vehicle = control ? control->target : 0;
        if (vehicle)
            copyPosition(m_tearGasPosition, vehicle->getAbsolutePosition());
    }
    m_field2E4 = damage;
    m_field2F4 = fadeTime;
    m_field2F8 = fadeTime;
    m_gasDamage = holdTime;
    if (!game->queryInterface(IID_IGameServer))
        game->sendGameEventToAllPlaying(
            new PlayerTearGassedEvent(getId(), m_field2F4, m_gasDamage, m_field2E4));
}

 
 
void Player::getCloseMines(std::vector<IObject*>& out) const
{
    for (std::map<WeakPtr<world::IObject>, ItemStatus>::const_iterator it = m_closeMines.begin();
         it != m_closeMines.end(); ++it)
    {
        world::IObject* const object = it->first.get();
        if (object)
            out.push_back(object);
    }
}

 
 
 
void Player::disableFlashBangEffect()
{
    if (this == world::playerManager->getLocalHumanPlayer())               
    {
        if (world::g_pPersistentExplosionEffectManager)                                 
            world::g_pPersistentExplosionEffectManager->killAllEffects();
    }
}

 
 
 
void Player::resetOnDeath()
{
    world::IObject* const body = getDefaultVehicle();                     
    if (body && world::object_detail::LayoutAccess::objectTemplate(body)->getClassID()
                    == world::CID_SoldierTemplate)
        static_cast<world::Soldier*>(body)->stopDrowningSound();
    m_byte321 = false;                                                    
    disableBlurryVision();                                                
    disableFlashBangEffect();                                             
}

 
 
void Player::disableBlurryVision()
/* RECON: different 33:19972 */ {
    m_blurValue = 0.0f;                                                   
    m_field2E4  = 0.0f;                                                   
    m_field2F4  = 0.0f;                                                   
    m_gasDamage = 0.0f;                                                   

    if (this != world::playerManager->getLocalHumanPlayer())              
        return;

    if (m_byte32E)
    {
        g_bfSound->stopSound(std::string("S_TearGas"));                   
        m_byte32E = false;
    }
    if (m_isInTearGas)
    {
        g_bfSound->stopSound(std::string("S_GasMaskTearGas"));
        m_isInTearGas = false;
    }
    if (m_byte331)
    {
        g_bfSound->stopSound(std::string("S_Poisoned"));
        m_byte331 = false;
    }
#if !DEDICATED
     
    if (g_bf2Render && postProductionFrameWork())
        postSetGasMaskBlend(postProductionFrameWork(), 0.0f);
#endif
}

 
 
void Player::resetStats()
/* RECON: different 33:22634 */ {
    m_worldTime        = -99999.0f;                                       
    m_timeOutSideWorld = 0.0f;                                            
    m_field250         = 0;                                               

    m_scoreData->reset();                                                 
}

 
 
 
static inline void normalizeHitVector(Vec3& v, float epsilon = FLT_EPSILON) // [CHOSEN, not recovered] placement chosen for register state
/* RECON: unverified */ {
    const float lengthSquared = v.x * v.x + v.y * v.y + v.z * v.z;

    if (std::fabs(lengthSquared - 1.0f) < epsilon)
        return;

    if (std::fabs(lengthSquared) < epsilon)
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return;
    }

    const float inverseLength = 1.0f / std::sqrt(lengthSquared);
    v.x *= inverseLength;
    v.y *= inverseLength;
    v.z *= inverseLength;
}

float Player::updateHitFromDirection(const Vec3& direction) // [CHOSEN, not recovered] placement chosen for register state
/* RECON: different 33:20698 */ {
    const float x = direction.x;
    const float z = direction.z;
    Vec3 horizontal(x, 0.0f, z);
    normalizeHitVector(horizontal);

    const float angle = std::fmod(std::atan2(horizontal.x, horizontal.z), 6.2831855f);
    m_hitFromDirection = angle;
    m_someHitCounter = 2;
    return angle;
}

 
float Player::getHitFromDirection() const // [CHOSEN, not recovered] placement chosen for register state
{
    return m_hitFromDirection;                                           
}

 
 
void Player::resetTickCounter()    { m_tickCount = 0; } // [CHOSEN, not recovered] placement chosen for register state

namespace {
inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] helper for grouped matrix stores
/* RECON: unverified */ { // [CHOSEN, not recovered] helper for grouped matrix stores
    row[0] = x; row[1] = y; // [CHOSEN, not recovered] helper for grouped matrix stores
    row[2] = z; row[3] = w; // [CHOSEN, not recovered] helper for grouped matrix stores
} // [CHOSEN, not recovered] helper for grouped matrix stores
struct CameraMatrix // [CHOSEN, not recovered] model missing matrix copy constructor
{ // [CHOSEN, not recovered] model missing matrix copy constructor
    Vec4 rows[4]; // [CHOSEN, not recovered] model four default constructed matrix rows
    explicit CameraMatrix(const Mat4& source) // [CHOSEN, not recovered] model missing matrix copy constructor
    /* RECON: unverified */ { // [CHOSEN, not recovered] model missing matrix copy constructor
        const float* m = source.m; // [CHOSEN, not recovered] local pointer for row reads
        setRow(&rows[0].x, m[0], m[1], m[2], m[3]); // [CHOSEN, not recovered] helper for grouped matrix stores
        setRow(&rows[1].x, m[4], m[5], m[6], m[7]); // [CHOSEN, not recovered] helper for grouped matrix stores
        setRow(&rows[2].x, m[8], m[9], m[10], m[11]); // [CHOSEN, not recovered] helper for grouped matrix stores
        setRow(&rows[3].x, m[12], m[13], m[14], m[15]); // [CHOSEN, not recovered] helper for grouped matrix stores
    } // [CHOSEN, not recovered] model missing matrix copy constructor
}; // [CHOSEN, not recovered] model missing matrix copy constructor
}

void Player::allocateFreeCamera() // [CHOSEN, not recovered] placement chosen for register state
{
    if (m_playerId == -1) // [CHOSEN, not recovered] early exit for invalid id
        return;
    world::IObject* existing = m_freeCameraWeak // [CHOSEN, not recovered] local name and conditional form
        ? static_cast<WeakPtr<world::IObject>::Ctrl*>(m_freeCameraWeak)->target : 0; // [CHOSEN, not recovered] explicit cast for weak target
    if (existing) // [CHOSEN, not recovered] early exit for existing camera
        return;
    world::IObjectTemplate* tmpl = // [CHOSEN, not recovered] template pointer name and type
        world::objectTemplateManager->getTemplate(std::string("MultiPlayerFreeCamera")); // [CHOSEN, not recovered] explicit temporary string construction
    if (!tmpl) // [CHOSEN, not recovered] early exit for missing template
        return;
    CameraMatrix matrix(Mat4::getIdentity()); // [CHOSEN, not recovered] model missing matrix copy constructor
    Mat4& xf = *reinterpret_cast<Mat4*>(matrix.rows); // [CHOSEN, not recovered] view four rows as matrix
    { // [CHOSEN, not recovered] scope for reused vector storage
        const Vec3 dir = gameLogic->getBeforeSpawnCameraDirection(); // [CHOSEN, not recovered] named direction temporary
        const float x = -dir.x, y = -dir.y, z = -dir.z; // [CHOSEN, not recovered] evaluate angles before rotation call
        setRotationZXY(xf, z, y, x); // [CHOSEN, not recovered] use named angle components
    }
    { // [CHOSEN, not recovered] scope for reused vector storage
        const Vec3 pos = gameLogic->getBeforeSpawnCameraPosition(); // [CHOSEN, not recovered] named position temporary
        xf.m[12] = pos.x; // [CHOSEN, not recovered] direct translation component assignment
        xf.m[13] = pos.y; // [CHOSEN, not recovered] direct translation component assignment
        xf.m[14] = pos.z; // [CHOSEN, not recovered] direct translation component assignment
    }
    world::IObject* camera = static_cast<world::FreeCameraTemplate*>(tmpl)->createObject(); // [CHOSEN, not recovered] local name and template downcast
    camera->setAbsoluteTransformation(xf); // [CHOSEN, not recovered] local object and matrix names
    camera->init(); // [CHOSEN, not recovered] local object name inferred
    std::string cameraName = getName() + "_Camera"; // [CHOSEN, not recovered] named string and concatenation form
    camera->setName(cameraName); // [CHOSEN, not recovered] local object and string names
    *reinterpret_cast<WeakPtr<world::IObject>*>(&m_freeCameraWeak) = camera->getWeakPtr(); // [CHOSEN, not recovered] cast for weak pointer assignment
    world::IObject* target = m_freeCameraWeak // [CHOSEN, not recovered] local name and conditional form
        ? static_cast<WeakPtr<world::IObject>::Ctrl*>(m_freeCameraWeak)->target : 0; // [CHOSEN, not recovered] explicit cast for weak target
    BF_ASSERT(target); // [CHOSEN, not recovered] removed diagnostic, text guessed
    io::INetworkable* networkable = target->getNetworkable(); // [CHOSEN, not recovered] local networkable name inferred
    const unsigned short netId = static_cast<unsigned short>(getId() + 257); // [CHOSEN, not recovered] explicit narrowing and decimal spelling
    io::networkManager->addNetworkable(networkable, netId); // [CHOSEN, not recovered] local names for network arguments
    game->confirmGhost(getId(), netId); // [CHOSEN, not recovered] reuse named network id
    world::IObject* vehicle = m_vehicleWeak // [CHOSEN, not recovered] local name and conditional form
        ? static_cast<WeakPtr<world::IObject>::Ctrl*>(m_vehicleWeak)->target : 0; // [CHOSEN, not recovered] explicit cast for weak target
    if (!vehicle) // [CHOSEN, not recovered] test through local vehicle pointer
        _setVehicle(0, 0); // [CHOSEN, not recovered] literal null and seat spelling
}


void Player::reset()
{
    m_firePressCount = 0;                                                 

    resetStats();

    setVehicle(0, -1);                                                    
    setDefaultVehicle(0);                                                 

    m_camera          = 0;                                                
    m_spawnGroup      = 0;                                                
    m_squadInviteMask = 0;                                                
    m_isInsideCP      = false;                                            
    m_kitTimestamp    = 0.0;                                              
    m_isCommander     = false;                                            

    if (gameLogic->isLevelLoadedXP())                                     
        setNightVision(false, true);                                      

    setIsGasMaskOn(false, true);                                          
    disableBlurryVision();                                                
}

 
 
 
bool Player::getIsThisASpam(bool countIt)
/* RECON: different 33:37867 */ {
    int maxFlagCount = serverInfo->m_block.radioMaxSpamFlagCount;         
    if (getIsCommander())                                                 
        maxFlagCount *= 2;

    const bool spam = getRadioSpamFlagCount() >= maxFlagCount;            
    if (spam)
    {
        if (!getRadioSpamBlockedFlagCount())                              
            setRadioSpamFilterFlagTimer(static_cast<float>(WorldPref::getWorldTime()));    
        setRadioSpamBlockedFlagCount(getRadioSpamBlockedFlagCount() + 1);    
    }
    else if (countIt)
    {
        if (getRadioSpamFilterFlagTimer() < 0.0f)                         
            setRadioSpamFilterFlagTimer(static_cast<float>(WorldPref::getWorldTime()));
        setRadioSpamFlagCount(getRadioSpamFlagCount() + 1);               
    }
    return spam;
}

namespace {
 
 
 
void releasePlayerWeakBlock(void* block)
/* RECON: unverified */ {
    if (!block)
        return;
    int* const count = static_cast<int*>(block);
    if ((*count)-- == 1)
        ::operator delete(block);
}
}  

 
 
 
Player::~Player()
/* RECON: different 33:35707 33:38983 33:44725 */ {
    if (ai::g_aiInstance)                                                 
        eventManager->postEvent(ECAI, 13, this, 0.0f);                    

    if (world::IObject* const freeCamera = getFreeCamera())               
        game->destroyObject(freeCamera);                                  

    {
        unsigned char* const block = static_cast<unsigned char*>(m_vehicleWeak);    
        world::IObject* const vehicle =
            block ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target : 0;
        if (vehicle)
        {
            world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
                vehicle->queryInterface(world::IID_IPlayerControlObject));
            pco->exit();                                                  
        }
    }

    delete m_actionBuffer;                                                
    delete[] m_netUpdateBuffer;                                           

    delete m_voHelp;                                                      

    delete m_scoreData;                                                   
    delete m_aiPlayerInput;                                               

    releasePlayerWeakBlock(m_defaultVehicleWeak);                         
    releasePlayerWeakBlock(m_freeCameraWeak);                             
    releasePlayerWeakBlock(m_vehicleWeak);                                
}

const std::string& Player::getName() const
{
    return m_playerName;
}

 
int Player::getId() const
{
    return m_playerId;
}

 
int Player::getInputId() const
{
    return m_inputId;                                         
}

 
void Player::setPersonalDecalTemplate(const world::IObjectTemplate* decal)
{
    m_personalDecalTemplate = decal;                          
}

const world::IObjectTemplate* Player::getPersonalDecalTemplate() const
{
    return m_personalDecalTemplate;                           
}

 
#if !DEDICATED
 
 
void Player::enableVOHelp(bool enabled)
/* RECON: unverified */ {
    if (m_voHelp)
        m_voHelp->enable(enabled);
}
 
void Player::enableVOHelpMessage(int id)
/* RECON: unverified */ {
    if (m_voHelp)
        m_voHelp->disableMessage(id, false);
}
 
void Player::disableVOHelpMessage(int id)
/* RECON: unverified */ {
    if (m_voHelp)
        m_voHelp->disableMessage(id, true);
}
 
bool Player::getVOHelpMessagePlayed(int id)
/* RECON: unverified */ {
    return m_voHelp && m_voHelp->messagePlayed(id);
}
#else
void Player::enableVOHelp(bool)
{
}

void Player::enableVOHelpMessage(int)
{
}

void Player::disableVOHelpMessage(int)
{
}

bool Player::getVOHelpMessagePlayed(int)
{
    return true;
}
#endif

 
 
void Player::setName(const std::string& name)
{
    if (world::playerManager->getPlayerFromName(name))
        return;                                      

    world::playerManager->renamePlayer(this, name);  
    m_playerName = name;
}

 
unsigned int Player::updateFlags(unsigned int word, const Flag32Bits<IPlayer>& flags)
{
    return (word | flags.set) & ~flags.clear;
}

void Player::setFlags(const Flag32Bits<IPlayer>& flags)
{
    m_flags = static_cast<int>(updateFlags(static_cast<unsigned int>(m_flags), flags));
}

bool Player::testFlags(const Flag32Bits<IPlayer>& flags) const
/* RECON: different 33:23464 */ {
    const unsigned int word = static_cast<unsigned int>(m_flags);
    return ((word & flags.set) == flags.set) &&
           ((~word & flags.clear) == flags.clear);
}

 
 
 
 
io::INetworkable* Player::getNetworkable()
{
    return m_networkable;
}

 
 
void Player::addRef()
{
    ++m_refs;
}

int Player::getRef()
{
    return m_refs;
}

 
 
 
 
 
int Player::release()
{
    int refs = m_refs; --refs; m_refs = refs;
    if (refs == 0)
        delete this;                 
    return refs;
}

void* Player::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<Player*>(this);
    if (iid == world::IID_IPlayer)
        return const_cast<Player*>(this);

     
     
    if (iid == io::IID_INetworkable)
        return static_cast<io::NetworkableBase*>(const_cast<Player*>(this));

    return 0;
}

 
unsigned int Player::getClassID() const
{
    return world::CID_Player;
}

 
 
void Player::setIsConnected(bool connected)
{
    m_isConnected = connected;
    if (connected)
        m_timeConnected = g_system->getExactTime();    
}

 
 
void Player::updateClientSettings()
{
#if !DEDICATED
    if (isDedicated())
        return;
    IBase* settings;
    {
        const std::string name("GeneralSettings");            
        settings = classManager->getSingleton(name);          
    }
    if (settings)
        setAutoReload(static_cast<IGeneralSettings*>(settings)->getAutoReload());    
#endif
}

 
 
unsigned short Player::getVoipSessionId()
{
    return m_voipSessionId;
}

 
 
 
 
void Player::setVoipSessionId(unsigned short sessionId)
{
    m_voipSessionId = sessionId;
#if !DEDICATED
     
    if (bf2VoipClient && this == world::playerManager->getLocalHumanPlayer())
        bf2VoipClient->setPlayerId(sessionId);
#endif
}

 
ActionBuffer* Player::getActionBuffer()
{
    return m_actionBuffer;
}

 
int  Player::getTickCount() const  { return m_tickCount; }    
void Player::addTick()             { ++m_tickCount; }          
void Player::subTick()             { --m_tickCount; }          
 
void Player::setInterpolationTime(unsigned int time)
{
    unsigned int clamped = 0x200;
    if (clamped > time)
        clamped = time;
    m_interpolationTime = clamped;
}

unsigned int Player::getInterpolationTime() const
{
    return m_interpolationTime;
}

 
 
 
void Player::setHasSimulatedFrame(bool simulated)
{
    m_field160[6] = simulated;
}

 
 
bool Player::getHasSimulatedFrame() const
{
    return m_field160[6];
}

 
 
 
namespace {

 
world::IPlayerControlObject* armedControlObjectFrom(world::IObject* start)
/* RECON: unverified */ {
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* obj = start; obj != 0; obj = obj->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  obj->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (!pco)
        return 0;

     
    const std::vector<world::IObject*>* weapons =
        static_cast<const std::vector<world::IObject*>*>(pco->getWeapons());
    return weapons->empty() ? 0 : pco;
}

}  

world::IPlayerControlObject* Player::getWeaponVehicle()
/* RECON: different 33:50961 */ {
    if (world::IPlayerControlObject* pco = armedControlObjectFrom(getVehicle()))
        return pco;
    return armedControlObjectFrom(getDefaultVehicle());
}

 
 
 
void Player::forceSetRemoteClientAmmo(unsigned int firedMask)
/* RECON: different 33:58444 */ {
    if (!getVehicle())
        return;
    world::IPlayerControlObject* const pco = getWeaponVehicle();
    if (!pco)
        return;

    for (int w = 0; w <= 2; ++w)
    {
        if (!(firedMask & (1 << w)))
            continue;
        world::IWeaponObject* weaponInterface = 0;
        world::IObject* const weapon = pco->getActiveWeapon(w);
        if (weapon)
            weaponInterface =
                static_cast<world::IWeaponObject*>(weapon->queryInterface(world::IID_IWeaponObject));
        if (!weaponInterface)
            continue;

        weaponInterface->setAmmoInMag(0,
            *reinterpret_cast<int*>(&m_netUpdateBuffer[m_next].buff[24 * w + 80]));
        weaponInterface->setFireRate(static_cast<world::FireRate>(
            *reinterpret_cast<int*>(&m_netUpdateBuffer[m_next].buff[24 * w + 84])));
        if (weaponInterface->getUsesHeat())
            weaponInterface->setHeat(
                *reinterpret_cast<float*>(&m_netUpdateBuffer[m_next].buff[24 * w + 92]));
        if (m_netUpdateBuffer[m_next].buff[24 * w + 88])
            weaponInterface->setCurrentNrOfMags(2);
        else
            weaponInterface->setCurrentNrOfMags(1);
        weaponInterface->setFlags(static_cast<unsigned int>(
            *reinterpret_cast<int*>(&m_netUpdateBuffer[m_next].buff[24 * w + 96])));
    }
}

 
 
 
void Player::updateGhostFiringState()
/* RECON: different 33:55140 */ {
    world::IPlayerControlObject* weaponVehicle = getWeaponVehicle();
    if (!weaponVehicle)
    {
        std::memset(m_ghostFire20C, 0, 12);
        std::memset(m_ghostFire218, 0, 12);
        std::memset(m_ghostFire224, 0,  3);
        std::memset(m_ghostFire228, 0, 12);
        std::memset(m_ghostFire234, 0, 12);
        return;
    }

    for (int i = 0; i <= 2; ++i)
    {
        world::IObject* weapon = weaponVehicle->getActiveWeapon(i);
        world::IWeaponObject* w = 0;
        bool usable = false;
        if (weapon)
        {
            w = static_cast<world::IWeaponObject*>(
                weapon->queryInterface(world::IID_IWeaponObject));
            if (w)
                usable = !(weapon->getFlags() & 1);
        }

        if (usable && w->getMagSize() != 0)
        {
            m_ghostFire20C[i] = w->getAmmoInMag(0);
            m_ghostFire218[i] = w->getFireRate();
            m_ghostFire224[i] = (w->getCurrentNrOfMags() > 1) ? 1 : 0;  
            m_ghostFire228[i] = w->getHeat();
            m_ghostFire234[i] = w->getFlags();
        }
        else
        {
            m_ghostFire20C[i] = 0;
            m_ghostFire218[i] = 0;
            m_ghostFire224[i] = 0;
            m_ghostFire228[i] = 0.0f;
            m_ghostFire234[i] = 0;
        }
    }
}

 
bool Player::getHitIndicator() const
/* RECON: different 33:57682 */ {
    const unsigned char value = m_hitIndicator;
    m_hitIndicator = 0;
    return value != 0;
}

 
 
 
void Player::updateCameraShake(float amount)
{
    m_cameraShake = amount;
    m_field194 = 2;
}

 
float Player::getCameraShake() const
{
    return m_cameraShake;                                                
}

 
 
 
 
void Player::forceSetClientAmmo(unsigned int slotMask)
{
    if (!getVehicle())
    {
        std::memset(m_ammoCountWeap1, 0, sizeof(m_ammoCountWeap1));
        return;
    }

    world::IPlayerControlObject* const pco = getWeaponVehicle();
    if (!pco)
        return;

    for (int slot = 0; slot <= 2; ++slot)
    {
        const unsigned int slotBit = 1u << slot;
        if (!(slotMask & slotBit))
            continue;

        world::IObject* const object = pco->getActiveWeapon(slot);
        if (!object)
            continue;

        world::IWeaponObject* const weapon = static_cast<world::IWeaponObject*>(
            object->queryInterface(world::IID_IWeaponObject));
        if (!weapon)
            continue;

        world::WeaponState state;
        state.ammoInMag       = m_ammoCountWeap1[slot];
        state.fireRate        = static_cast<world::FireRate>(m_array1B4[slot]);
        state.currentNrOfMags = m_currNbMagsWeap1[slot];
        state.camera          = m_array1C0[slot];
        state.flags           = static_cast<unsigned int>(m_array1F0[slot]);
        state.heat            = m_weaponHeat[slot];
        weapon->setStateSync(state);
    }
}

 
 
 
static inline world::IPlayerControlObject* playerControlObjectFrom(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* walk = object; walk != 0; walk = walk->getParent())
    {
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            walk->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

void Player::updateWeaponLimits(world::IObject* object)
{
    if (!object)
        return;

    world::IPlayerControlObject* const pco = playerControlObjectFrom(object);
    if (!pco)
        return;

    if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/GameLogic/Player.cpp", __LINE__, "")
            << "updateWeaponLimits";

    for (int slot = 0; slot <= 2; ++slot)
    {
        world::IObject* const objectForSlot = pco->getActiveWeapon(slot);
        world::IWeaponObject* const weapon = objectForSlot
            ? static_cast<world::IWeaponObject*>(
                  objectForSlot->queryInterface(world::IID_IWeaponObject))
            : 0;
        if (!weapon)
            continue;

        m_maxNrOfMagsWeap1[slot] = weapon->getMaxNrOfMags();
        const int maxMagsProbe = weapon->getMaxNrOfMags();
        m_currNbMagsWeap1[slot] =
            maxMagsProbe != -1 ? weapon->getCurrentNrOfMags() : -1;
        m_magSizeWeap1[slot] = weapon->getMagSize();
        if (m_currNbMagsWeap1[slot] > m_maxNrOfMagsWeap1[slot])
            m_currNbMagsWeap1[slot] = m_maxNrOfMagsWeap1[slot];
    }
}

 
 
 
 
void Player::updateFiringState(unsigned int slotMask, world::IObject* object)
/* RECON: different 33:66094 */ {
    world::IPlayerControlObject* pco = 0;
    if (object)
    {
        for (world::IObject* walk = object; walk != 0; walk = walk->getParent())
        {
            pco = static_cast<world::IPlayerControlObject*>(
                      walk->queryInterface(world::IID_IPlayerControlObject));
            if (pco)
                break;
        }
    }
    else
    {
        pco = getWeaponVehicle();
    }

    if (!pco)
    {
        std::memset(m_ammoCountWeap1, 0, 12);             
        return;
    }

    for (int slot = 0; slot <= 2; ++slot)
    {
        if (((1u << slot) & slotMask) == 0)
            continue;

        world::IObject* const weapon = pco->getActiveWeapon(slot);               
        world::IWeaponObject* const w = weapon ? static_cast<world::IWeaponObject*>(
            weapon->queryInterface(world::IID_IWeaponObject)) : 0;

        if (w != 0 && (weapon->getFlags() & 1) == 0)      
        {
            m_weaponSlotActive[slot] = true;
            m_ammoCountWeap1[slot]   = w->getAmmoInMag(0);
            const int magsProbe      = w->getMaxNrOfMags();                      
            m_currNbMagsWeap1[slot]  = (magsProbe != -1) ? w->getCurrentNrOfMags() : -1;
            m_array1B4[slot]         = w->getFireRate();

             
             
            {
                static int frArmed = -1;
                if (frArmed < 0)
                    frArmed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
                const int frId = frArmed ? getId() : -1;
                if (frArmed && frId >= 0 && frId < 64)
                {
                     
                     
                    static int frLast[64][3];
                    static bool frInit = false;
                    if (!frInit)
                    {
                        frInit = true;
                        for (int a = 0; a < 64; ++a)
                            for (int b = 0; b < 3; ++b)
                                frLast[a][b] = -1;
                    }
                    if (frLast[frId][slot] != m_array1B4[slot])
                    {
                        frLast[frId][slot] = m_array1B4[slot];
                        std::fprintf(stderr,
                                     "[FRTRACE] cache p%d slot=%d fireRate=%d weapon=%s\n",
                                     frId, slot, m_array1B4[slot],
                                     weapon->getTemplate()->getName().c_str());
                        std::fflush(stderr);
                    }
                }
            }
            m_array1C0[slot]         = w->getZoom();
            m_array1F0[slot]         = w->getFlags();
            m_weaponHeat[slot]       = w->getHeat();
            m_maxNrOfMagsWeap1[slot] = w->getMaxNrOfMags();                      
            m_magSizeWeap1[slot]     = w->getMagSize();
            if (m_currNbMagsWeap1[slot] > m_maxNrOfMagsWeap1[slot])
                m_currNbMagsWeap1[slot] = m_maxNrOfMagsWeap1[slot];
        }
        else
        {
            m_ammoCountWeap1[slot] = 0;
            m_weaponSlotActive[slot] = false;
        }
    }
}

 
 
 
bool Player::getStateSync(io::BitStream* stream, world::IObject* object)
/* RECON: different 33:38885 */ {
    typedef world::object_detail::LayoutAccess L;
    const unsigned int stateSyncStart = stream->getBitPosition();

    stream->writeBool(getHitIndicator());  // [CHOSEN, not recovered] form of this call chosen
    stream->writeBool(m_isGivingReplenish);
    stream->writeBool(m_isGivingAbility);
    stream->writeBool(m_isRepairing);

    stream->writeBits(&m_squadInviteMask, 8);

    const bool hasHitDirection = m_someHitCounter != 0;
    stream->writeBool(hasHitDirection);
    if (hasHitDirection)
    {
        double scaled = (m_hitFromDirection / 6.2831855 + 1.0) * 0.5;
        if (scaled < 0.0)
            scaled = 0.0;
        else if (scaled > 1.0)
            scaled = 1.0;
        unsigned int direction = static_cast<unsigned int>(scaled * 255.0);
        stream->writeBits(&direction, 8);
        --m_someHitCounter;
    }

    const bool hasCameraShake = m_field194 != 0;
    stream->writeBool(hasCameraShake);
    if (hasCameraShake)
    {
        float shake = m_cameraShake;
        if (shake >= 25.0f)
            shake = 25.0f;
        double scaled = shake / 25.0;
        if (scaled < 0.0)
            scaled = 0.0;
        else if (scaled > 1.0)
            scaled = 1.0;
        unsigned int amount = static_cast<unsigned int>(scaled * 255.0);
        stream->writeBits(&amount, 8);
        --m_field194;
    }

    if (object)
    {
        updateFiringState(static_cast<unsigned int>(-1), object);

        world::IPlayerControlObject* pco = 0;
        for (world::IObject* walk = object; walk != 0; walk = walk->getParent())
        {
            pco = static_cast<world::IPlayerControlObject*>(
                      walk->queryInterface(world::IID_IPlayerControlObject));
            if (pco)
                break;
        }

        for (int slot = 0; slot <= 2; ++slot)
        {
            const bool active = m_weaponSlotActive[slot];
            stream->writeBool(active);
            if (!active)
            {
                 
                 
                static int frInactiveArmed = -1;
                if (frInactiveArmed < 0)
                    frInactiveArmed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
                if (frInactiveArmed && slot == 0)
                {
                    static bool frInactiveSeen = false;
                    if (!frInactiveSeen)
                    {
                        frInactiveSeen = true;
                        std::fprintf(stderr,
                                     "[FRTRACE] SENT slot=0 INACTIVE - no fire rate on the wire"
                                     " (player=%d)\n", getId());
                        std::fflush(stderr);
                    }
                }
                continue;
            }

            {
                unsigned int scratch = static_cast<unsigned int>(m_array1C0[slot]);
                stream->writeBits(&scratch, 2);
            }
            {
                unsigned int scratch = static_cast<unsigned int>(m_array1F0[slot]);
                stream->writeBits(&scratch, 2);
            }
            {
                unsigned int scratch = static_cast<unsigned int>(m_array1B4[slot]);
                stream->writeBits(&scratch, 2);

                 
                 
                 
                static int frSendArmed = -1;
                if (frSendArmed < 0)
                    frSendArmed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
                const int frSendId = frSendArmed ? getId() : -1;
                if (frSendArmed && slot == 0 && frSendId >= 0 && frSendId < 64)
                {
                    static unsigned int frSendLast[64];
                    static bool frSendInit = false;
                    if (!frSendInit)
                    {
                        frSendInit = true;
                        for (int a = 0; a < 64; ++a)
                            frSendLast[a] = 0xFFFFFFFFu;
                    }
                    if (frSendLast[frSendId] != scratch)
                    {
                        frSendLast[frSendId] = scratch;
                        std::fprintf(stderr, "[FRTRACE] SENT p%d slot=0 fireRate=%u\n",
                                     frSendId, scratch);
                        std::fflush(stderr);
                    }
                }
            }

             
            {
                const int value = m_ammoCountWeap1[slot] + 1;
                const int lower = 0;
                const int upper = 1023;
                if (value >= lower && value <= upper)
                {
                    const unsigned int range = static_cast<unsigned int>(upper - lower);
                    unsigned int bits = 0;
                    do
                        ++bits;
                    while (range + 1 > (1u << bits) - 1);
                    unsigned int scratch = static_cast<unsigned int>(value - lower);
                    stream->writeBits(&scratch, bits);
                }
                else
                {
                    stream->setError(4);
                    Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                        << "(fatal error) Value out of bounds val: " << value
                        << " lower " << lower << " upper: " << upper;
                }
            }

             
            {
                const int value = m_currNbMagsWeap1[slot] + 1;
                const int lower = 0;
                const int upper = 511;
                if (value >= lower && value <= upper)
                {
                    const unsigned int range = static_cast<unsigned int>(upper - lower);
                    unsigned int bits = 0;
                    do
                        ++bits;
                    while (range + 1 > (1u << bits) - 1);
                    unsigned int scratch = static_cast<unsigned int>(value - lower);
                    stream->writeBits(&scratch, bits);
                }
                else
                {
                    stream->setError(4);
                    Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                        << "(fatal error) Value out of bounds val: " << value
                        << " lower " << lower << " upper: " << upper;
                }
            }

             
            if (pco)
            {
                world::IObject* const weapon = pco->getActiveWeapon(slot);       
                if (weapon)
                {
                    world::IWeaponObject* const w = static_cast<world::IWeaponObject*>(
                        weapon->queryInterface(world::IID_IWeaponObject));
                    if (w && w->getUsesHeat())
                    {
                        float heat = m_weaponHeat[slot];
                        if (heat < 0.0f)
                            heat = 0.0f;
                        else if (heat > 6.0f)
                            heat = 6.0f;
                        double scaled = heat / 6.0;
                        if (scaled > 1.0)
                            scaled = 1.0;
                        unsigned int quantised = static_cast<unsigned int>(scaled * 255.0);
                        stream->writeBits(&quantised, 8);
                    }
                }
            }
        }
    }

    stream->writeBits(&m_spawnAtTick, 32);

    stream->writeBool(m_isManDown);

    int healthByte = 0;
    {
        unsigned char* const block = static_cast<unsigned char*>(m_defaultVehicleWeak);
        world::IObject* const soldier =
            block ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target : 0;    

        if (soldier &&
            soldier->getTemplate()->getClassID() == world::CID_SoldierTemplate)   
        {
            world::ArmorGLComp* const armor =
                static_cast<world::ArmorGLComp*>(L::armorComponent(soldier));    
            if (armor)
            {
                float hitPoints = armor->getHitPoints();
                if (hitPoints <= 0.0f)
                    hitPoints = 0.0f;
                 
                 
                healthByte = static_cast<int>(
                    std::ceil(hitPoints) / armor->getMaxHitPoints() * 255.0f);
            }
        }
    }
    if (healthByte < 0)
    {
        unsigned int negative = 1;
        stream->writeBits(&negative, 1);
        unsigned int magnitude = static_cast<unsigned int>(-healthByte);
        stream->writeBits(&magnitude, 8);
    }
    else
    {
        unsigned int negative = 0;
        stream->writeBits(&negative, 1);
        unsigned int magnitude = static_cast<unsigned int>(healthByte);
        stream->writeBits(&magnitude, 8);
    }

    stream->writeBool(m_isInsideCP);
    stream->writeBool(m_field160[3]);
    stream->writeBool(m_field160[4]);

    return true;
}

 
 
 
 
 
static inline float readUnitFloat(io::BitStream* stream, unsigned int bits)  // [CHOSEN, not recovered] helper name and place guessed
/* RECON: unverified */ {
    const unsigned int value = stream->readUnsigned(bits);
    const unsigned int maxValue = (1u << bits) - 1u;
    return static_cast<float>(static_cast<double>(value) / static_cast<double>(maxValue));
}

static inline int readRangedInt(io::BitStream* stream, int lower, int upper)  // [CHOSEN, not recovered] helper name and place guessed
/* RECON: unverified */ {
    const unsigned int range = static_cast<unsigned int>(upper - lower);
    unsigned int bits = 0;
    do
        ++bits;
    while (range + 1 > (1u << bits) - 1);
    return static_cast<int>(stream->readUnsigned(bits)) + lower;
}

bool Player::setStateSync(io::BitStream* stream, world::IObject* object, double  )
{
    typedef world::object_detail::LayoutAccess L;

    if (stream->readUnsigned(1) == 1)
        setHitIndicator(true);

    m_isGivingReplenish = stream->readUnsigned(1) == 1;
    m_isGivingAbility = stream->readUnsigned(1) == 1;
    m_isRepairing = stream->readUnsigned(1) == 1;
    setSquadInviteMask(stream->readUnsigned(8));

    if (stream->readUnsigned(1) == 1)
    {
        float direction = readUnitFloat(stream, 8) * 2.0f - 1.0f;
        if (std::fabs(direction) <= 0.0078431377f)
            direction = 0.0f;

        m_hitFromDirection = direction * 6.2831855f;
        if (m_someHitCounter == 0)
            eventManager->postEvent(ECHud, 52, 0, 0.0f);
        m_someHitCounter = 2;
    }
    if (m_someHitCounter)
        --m_someHitCounter;

    if (stream->readUnsigned(1) == 1)
    {
        m_cameraShake = readUnitFloat(stream, 8) * 25.0f;
        if (m_field194 == 0 && getCamera())
            getCamera()->handleExplosion(m_cameraShake);
        m_field194 = 2;
    }
    if (m_field194)
        --m_field194;

    world::IPlayerControlObject* const pco = playerControlObjectFrom(object);
    if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/GameLogic/Player.cpp", __LINE__, "")  // [CHOSEN, not recovered] arguments of dead statement guessed
            << "setStateSync" << std::string();  // [CHOSEN, not recovered] dead text and string guessed for stack space

    if (pco)
    {
        updateWeaponLimits(static_cast<world::IObject*>(
            pco->queryInterface(world::IID_IObject)));

        for (int slot = 0; slot <= 2; ++slot)
        {
            if ((m_weaponSlotActive[slot] = stream->readBool()))
            {
                m_array1C0[slot] = static_cast<int>(stream->readUnsigned(2));
                m_array1F0[slot] = static_cast<int>(stream->readUnsigned(2));
                m_array1B4[slot] = static_cast<int>(stream->readUnsigned(2));
                m_ammoCountWeap1[slot] = readRangedInt(stream, 0, 1023) - 1;
                m_currNbMagsWeap1[slot] = readRangedInt(stream, 0, 511) - 1;

                world::IObject* const weaponObject = pco->getActiveWeapon(slot);
                if (weaponObject)
                {
                    world::IWeaponObject* const weapon = static_cast<world::IWeaponObject*>(
                        weaponObject->queryInterface(world::IID_IWeaponObject));
                    if (weapon)
                    {
                        if (weapon->getUsesHeat())
                            m_weaponHeat[slot] = readUnitFloat(stream, 8) * 6.0f;
                        else
                            m_weaponHeat[slot] = 0.0f;
                    }
                }
            }
        }

        unsigned int slotMask = 0;
        for (int slot = 0; slot <= 2; ++slot)
            slotMask |= static_cast<unsigned int>(m_weaponSlotActive[slot]) << slot;
        forceSetClientAmmo(slotMask);
    }

    m_spawnAtTick = stream->readUnsigned(32);
    m_isManDown = stream->readUnsigned(1) == 1;

    const int healthByte = stream->readUnsigned(1) == 1
        ? -static_cast<int>(stream->readUnsigned(8))
        : static_cast<int>(stream->readUnsigned(8));

    unsigned char* const block = static_cast<unsigned char*>(m_defaultVehicleWeak);
    world::IObject* const soldier =
        block ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target : 0;    
    if (soldier &&
        soldier->getTemplate()->getClassID() == world::CID_SoldierTemplate)
    {
        world::ArmorGLComp* const armor =
            static_cast<world::ArmorGLComp*>(L::armorComponent(soldier));
        if (armor)
        {
            const float healthFraction = static_cast<float>(healthByte) / 255.0f;
            armor->setHitPoints(healthFraction * armor->getMaxHitPoints());
        }
    }

    m_isInsideCP = stream->readUnsigned(1) == 1;
    m_field160[3] = stream->readUnsigned(1) == 1;
    m_field160[4] = stream->readUnsigned(1) == 1;

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
world::IObject* Player::getDefaultVehicle()
/* RECON: different 33:37502 */ {
    WeakPtr<world::IObject>& vehicle =
        *reinterpret_cast<WeakPtr<world::IObject>*>(&m_defaultVehicleWeak);
    world::IObject* target = vehicle.get();

    if (target && (world::object_detail::LayoutAccess::flags(target) & 0x20))
    {
        vehicle = WeakPtr<world::IObject>();
        return 0;
    }

    return target;
}

 
 
 
 
bool Player::getIsAIPlayer() const
{
    return m_isAI;
}

 
 
bool Player::getIsConnected() const
{
    return m_isConnected;
}


namespace {

     
    GameEvent* createVerifyPlayerTeamEvent(world::IPlayer* localPlayer, Player* player)
    /* RECON: unverified */ {
        return new VerifyPlayerTeamEvent(localPlayer, player);
    }

}  

 
 
void Player::setIsAlive(bool alive)
{
    if (!alive)
        m_isManDown = false;                               
    m_isAlive = alive;                                     
    m_tracePlayerId = -1;                                  
}

 
void Player::setIsManDown(bool manDown)
/* RECON: different 33:22871 */ {
    if (manDown == m_isManDown)                            
        return;

     
     
    SingletonServer::m_iNametagManager->addTouchItem(this);             

    m_isManDown = manDown;
    if (manDown)
        m_manDownAtTick = WorldPref::getTickCount();       
}

 
void Player::setSuicide(bool suicide)
{
    m_suicide = suicide;                                   
}

 
bool Player::getSuicide() const
{
    return m_suicide;                                      
}

 
void Player::setTracePlayerId(int id)
{
    m_tracePlayerId = id;                                  
}

 
int Player::getTracePlayerId()
{
    return m_tracePlayerId;                                
}

bool Player::getIsSquadLeader() const
{
    return m_isSquadLeader;                                
}

 
 
 
 
static void voipKeepAliveOnRoleChange(int value, bool localOnly, const world::IPlayer* self)
/* RECON: unverified */ {
    if (isDedicated() || value == 0)
        return;
    if (localOnly && self != world::playerManager->getLocalHumanPlayer())
        return;
#if !DEDICATED
    bf2VoipClient->sendKeepAlive();
#else
    (void)self;
    (void)localOnly;
#endif
}

 
void Player::setSquadId(unsigned int id)
{
    setSquadId(static_cast<unsigned short>(id));
}


 
void Player::setSquadId(unsigned short id)
/* RECON: different 33:50208 */ {
    m_squadId = id;                                       

    if (SingletonServer::m_iNametagManager)               
    {
        world::IPlayer* const localPlayer =
            world::playerManager->getLocalHumanPlayer();
        if (localPlayer && getId() == localPlayer->getId())
            static_cast<ISquadManager*>(squadManager)->updateOrderMarkers(localPlayer);
    }

    if (gameLogic->isServer() && !m_isAI)
        VoipServerConnection::GetInstance()->UpdatePlayerRouting(this);

    voipKeepAliveOnRoleChange(id, false, this);           
}

 
void Player::setIsSquadLeader(bool leader)
{
    setIsSquadLeader(leader ? 1 : 0);
}


 
void Player::setIsSquadLeader(int leader)
/* RECON: different 33:13725 */ {
    m_isSquadLeader = leader != 0;                        

    if (gameLogic->isServer() && !m_isAI)
        VoipServerConnection::GetInstance()->UpdatePlayerRouting(this);

    static_cast<ISquadManager*>(squadManager)->updateOrderMarkers(this);

    voipKeepAliveOnRoleChange(leader, false, this);       
}

 
void Player::setIsCommander(bool commander)
{
    setIsCommander(commander ? 1 : 0);
}


 
void Player::setIsCommander(int commander)
/* RECON: different 33:49554 */ {
    const bool wasCommander = m_isCommander;

    if (commander)
        m_commanderReapplyWaitTime = 0.0;

    if (wasCommander && !commander)
    {
        setLastTimeCommander(g_system->getExactTime());
        if (gameLogic->isServer())
            static_cast<ISquadManager*>(squadManager)->setCommanderToSoldierMode(getId());
    }

    m_isCommander = commander != 0;                        

    if (gameLogic->isServer())
        VoipServerConnection::GetInstance()->UpdatePlayerRouting(this);

    voipKeepAliveOnRoleChange(commander, true, this);     
}

 
 
int Player::getSquadId() const
{
    return m_squadId;                                      
}

 
bool Player::getIsAlive() const
{
    return m_isAlive;                                      
}

 
bool Player::getIsRemote() const
{
    return m_field160[5];                                  
}

 
void Player::setIsRemote(bool remote)
{
    m_field160[5] = remote;                                
}

 
void Player::setProfileId(int id)
{
    m_profileId = id;
}

 
void Player::setPeerAddress(const std::string& address)
{
    m_peerAddress.assign(address);
}

 
 
const std::string& Player::getPeerAddress() const
{
    return m_peerAddress;
}

 
 
int Player::getProfileId()
{
    return m_profileId;                                   
}

 
void Player::setVoipEnabled(bool enabled)
{
    m_voipEnabled = enabled;

    void* const asGameServer = game->queryInterface(IID_IGameServer);    
    if (game
        && this == world::playerManager->getLocalHumanPlayer())
    {
        if (!asGameServer)
            game->sendGameEvent(0xFFFFFFFFu, new VoipOnOffEvent(m_playerId, m_voipEnabled));    
#if !DEDICATED
         
        else if (!isDedicated())
            game->sendGameEventToAllConnected(new VoipOnOffEvent(m_playerId, enabled));
#endif
    }
}

 
bool Player::getVoipEnabled()
{
    return m_voipEnabled;
}

 
 
void Player::setUnlocks(std::map<int, int>* unlocks)
{
    m_unlockMaps[0] = unlocks[0];
    m_unlockMaps[1] = unlocks[1];
}

 
 
 
std::map<int, int>* Player::getUnlocks()
{
    return m_unlockMaps;                                   
}

 
 
 
void Player::setChosenUnlockLevel(int kit, int slot, int level)
{
    m_unlockMaps[slot + 1][kit] = level;                   
}

int Player::getUnlockLevel(int kit, int slot)
/* RECON: different 33:36436 */ {
     
    const world::KitTemplate* const kitTemplate =
        static_cast<world::KitTemplate*>(gameLogic->getKitTemplate(slot, kit));    

    int creationIndex = kitTemplate->m_creationIndex;
    std::map<int, int>& unlocks = m_unlockMaps[slot - 1];
    std::map<int, int>::iterator it = unlocks.find(creationIndex);
    int level = 0;
    if (it != unlocks.end())
        level = it->second;
    return level;
}

bool Player::isUnlocked(int kit, int slot, int level)
/* RECON: different 33:16123 */ {
    world::KitTemplate* const kitTemplate =
        static_cast<world::KitTemplate*>(gameLogic->getKitTemplate(slot, kit));
    const int creationIndex = kitTemplate->m_creationIndex;  
    std::map<int, int>& unlocks = m_unlockMaps[slot - 1];
    std::map<int, int>::iterator it = unlocks.find(creationIndex);
    if (it == unlocks.end() || it->second < level)
        return false;
    if (kitTemplate->getHighestUnlockLevel() >= level)
        return true;
    return false;
}

 
 
bool Player::makeScript(IStream* stream)
/* RECON: different 33:29363 */ {
    std::ostringstream script;
    const std::string& name = getName();
    const std::string& className = world::playerManager->getClassNameFromPlayerClassID(getClassID());
    script << "Player.create " << className << " " << name << std::endl;
    if (testFlags(g_playerFlagBit0))
        script << "Player.isAi " << testFlags(g_playerFlagBit0) << std::endl;
    if (testFlags(g_playerFlagBit1))
        script << "Player.isNetwork " << testFlags(g_playerFlagBit1) << std::endl;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
void Player::setViewDistance(float)
/* RECON: different 33:12225 */ {
    const char* message = "Cannot change view distance on player. Set globally in BF2Render.";
    Debug(DEBUGTYPE_6, "Game/GameLogic/Player.cpp", 2394, "") << message;
}

float Player::getViewDistance() const
{
    return static_cast<float>(settings->intGet("GSViewDistance", 500));
}

 
 
void Player::doAddTouchItem(world::IPlayer* other)
/* RECON: different 33:57620 */ {
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(other);
}

 
 
static inline world::IObject* getWeakObject(const void* weak)
/* RECON: unverified */ {
    const WeakPtr<world::IObject>::Ctrl* const control =
        static_cast<const WeakPtr<world::IObject>::Ctrl*>(weak);
    return control ? control->target : 0;
}

 
bool Player::getAutoReload() const { return m_autoReload; }
void Player::setAutoReload(bool enabled) { m_autoReload = enabled; }
void Player::setKitTimeStamp(double time) { m_kitTimestamp = time; }
world::UpdateFreqencyType Player::getUpdateFrequencyType() const
{
    return static_cast<world::UpdateFreqencyType>(m_updateFrequencyType);
}
void Player::setUpdateFrequencyType(world::UpdateFreqencyType type) { m_updateFrequencyType = type; }

 
 
void Player::handleUpdate(float, unsigned int) {}

bool Player::getIsUnderwater() const { return false; }
#if !DEDICATED
 
bool Player::isPlayerInNightMap() const
/* RECON: unverified */ {
    if (g_bf2Render && g_bf2Render->getRenderer())
        return g_bf2Render->getRenderer()->isExpansionPack();
    return false;
}
#else
bool Player::isPlayerInNightMap() const { return false; }
#endif

 
 
io::PlayerInput Player::getPlayerInput() /* RECON: different 33:31143 */ { return m_playerInput; }

 
 
static inline float getInputValue(const io::PlayerInput& input, io::PlayerInputMap button)
/* RECON: unverified */ {
    return (input.mappingFlags & (1ULL << button)) ? input.inputs[button] : 0.0f;
}

static inline world::IObject* getWeakObjectTarget(const void* block)
/* RECON: unverified */ {
    world::IObject* target = 0;
    if (block)
        target = static_cast<const WeakPtr<world::IObject>::Ctrl*>(block)->target;
    return target;
}

void Player::getAutoInput(io::PlayerInput& input, bool remote) // [CHOSEN, not recovered] parameter names from existing reconstruction
/* RECON: different 33:30062 */ {
    if (!remote && m_autoReload) // [CHOSEN, not recovered] grouped local reload tests
    {
        const bool hasVehicle = getWeakObjectTarget(m_vehicleWeak) != 0; // [CHOSEN, not recovered] named result for weak pointer test
        if (hasVehicle) // [CHOSEN, not recovered] branch through named result
        {
            world::IObject* const vehicle = getWeakObjectTarget(m_vehicleWeak); // [CHOSEN, not recovered] helper for second weak pointer read
            world::IPlayerControlObject* const control = static_cast<world::IPlayerControlObject*>( // [CHOSEN, not recovered] local name and cast form
                vehicle->queryInterface(world::IID_IPlayerControlObject)); // [CHOSEN, not recovered] query through named vehicle
            if (control) // [CHOSEN, not recovered] nested control pointer check
            {
                for (int slot = 0; slot < 3; ++slot) // [CHOSEN, not recovered] index name and loop spelling
                {
                    world::IObject* const object = control->getActiveWeapon(slot); // [CHOSEN, not recovered] local weapon object name
                    if (object) // [CHOSEN, not recovered] nested object pointer check
                    {
                        world::IWeaponObject* const weapon = static_cast<world::IWeaponObject*>( // [CHOSEN, not recovered] local name and cast form
                            object->queryInterface(world::IID_IWeaponObject)); // [CHOSEN, not recovered] query through named object
                        if (weapon) // [CHOSEN, not recovered] separate weapon pointer test
                        {
                            if (weapon->shouldReload()) // [CHOSEN, not recovered] test first available weapon for reload
                            {
                                if (!input.isMapped(io::PIReload)) // [CHOSEN, not recovered] inline mapping check like releaseMappedInput
                                {
                                    while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "input is not mapped: " << static_cast<int>(io::PIReload); // [CHOSEN, not recovered] removed diagnostic, text guessed
                                    break; // [CHOSEN, not recovered] finish search on unmapped input
                                }
                                input.inputs[io::PIReload] = 1.0f; // [CHOSEN, not recovered] explicit store for inlined setInput
                            }
                            break; // [CHOSEN, not recovered] stop at first available weapon
                        }
                    }
                }
            }
        }
    }

    if (!remote && !gameLogic->isServer() && static_cast<ClientGameLogic*>(gameLogic)->getHasPendingExit()) // [CHOSEN, not recovered] combined local check and client downcast
    {
        input.setInput(io::PIFire, false);
        input.setInput(io::PIAltFire, false);
        input.setInput(io::PIFlareFire, false);
    }

    if (getVehicle() && (getInputValue(input, io::PIFire) != 0.0f || // [CHOSEN, not recovered] shared firing path and input helper
                         getInputValue(input, io::PIAltFire) != 0.0f || // [CHOSEN, not recovered] existing helper for mapped input
                         getInputValue(input, io::PIFlareFire) != 0.0f)) // [CHOSEN, not recovered] existing helper for mapped input
    {
        world::IPlayerControlObject* const control = static_cast<world::IPlayerControlObject*>( // [CHOSEN, not recovered] local name and cast form
            getVehicle()->queryInterface(world::IID_IPlayerControlObject));
        for (int slot = 0; slot < 3; ++slot) // [CHOSEN, not recovered] index name and loop spelling
        {
            world::IObject* const object = control->getActiveWeapon(slot); // [CHOSEN, not recovered] local weapon object name
            if (object) // [CHOSEN, not recovered] nested object pointer check
            {
                world::IWeaponObject* const weapon = static_cast<world::IWeaponObject*>( // [CHOSEN, not recovered] local name and cast form
                    object->queryInterface(world::IID_IWeaponObject)); // [CHOSEN, not recovered] query through named object
                if ((remote && weapon->needsReload()) || weapon->getHasHeat() || // [CHOSEN, not recovered] grouping of weapon state tests
                    weapon->isReloading() || (!remote && weapon->isWaitingForMissileConfirm())) // [CHOSEN, not recovered] retain repeated remote test and grouping
                {
                    const io::PlayerInputMap fire = weapon->getFireInput(); // [CHOSEN, not recovered] local fire input name
                    const io::PlayerInputMap& altFire = weapon->getAltFireInput(); // [CHOSEN, not recovered] reference inferred from early stack slot
                    if (fire != io::PINone && weapon->launchesProjectile(0)) // [CHOSEN, not recovered] named sentinel and combined test
                        input.setInput(fire, false); // [CHOSEN, not recovered] local fire input name
                    if (altFire != io::PINone && weapon->launchesProjectile(1)) // [CHOSEN, not recovered] named sentinel and combined test
                        input.setInput(altFire, false); // [CHOSEN, not recovered] local alternate fire input name
                }
            }
        }
    }
}

 
 
 
void Player::setPing(unsigned int ping)
{
    unsigned int clamped = 1023;                           
    if (clamped > ping)
        clamped = ping;
    m_ping = clamped;                                      
}

 
 
 
unsigned int Player::getPing() const
{
    return m_ping;                                         
}

 
 
world::PlayerScoreData* Player::getScoreData()
{
    return m_scoreData;                                    
}

 
bool Player::getIsCommander() const
{
    return m_isCommander;                                  
}

 
void Player::setIsInsideCP(bool inside)
{
    m_isInsideCP = inside;                                 
}

 
bool Player::getIsInsideCP()
{
    return m_isInsideCP;
}

 
 
void Player::setUAVIsReady(bool ready)
{
    m_uavIsReady = ready;                                  
}

void Player::setSatelliteIsReady(bool ready)
{
    m_satelliteIsReady = ready;                            
}

 
 
 
 
bool Player::getUAVIsReady() const
{
    return getIsCommander() && m_uavIsReady;
}

bool Player::getSatelliteIsReady() const
{
    return getIsCommander() && m_satelliteIsReady;
}

 
 
 
unsigned int Player::getMinimumBitSize() const
{
    return 48;
}

 
void* Player::getAIPlayerInput() const
{
    return m_aiPlayerInput;                                
}

 
 
void Player::setIsAIPlayer(bool ai)
/* RECON: different 33:60273 */ {
    if (!m_isAI)
    {
        if (ai)
        {
        if (m_actionBuffer)
            delete m_actionBuffer;                         
        m_actionBuffer = 0;

         
         
         
        io::PlayerInput* input = new io::PlayerInput;
        input->mappingFlags = 0;                           
        input->dword0 = 0;
        input->dword1 = 0;
        input->flag = 0;
        for (unsigned int i = 0; i < 64; ++i)
            input->inputs[i] = 0.0f;                       

        m_aiPlayerInput = input;
        }
    }
    else if (!ai)
    {
        m_actionBuffer = new ActionBuffer();           
        ::operator delete(m_aiPlayerInput);            
        m_aiPlayerInput = 0;
    }

    m_isAI = ai;                                           
}

 
 
void Player::updateCommanderStatus()
{
    if (!gameLogic->isServer())                            
        return;

    if (getIsCommander())
    {
        const char* const manager =
            reinterpret_cast<const char*>(world::CommanderToolsManager::m_instance);
        if (!manager)
            return;

        const world::CommanderToolState* const state =
            reinterpret_cast<const world::CommanderToolState*>(manager + 4) + (getTeam() - 1);
        if (!state)
            return;

        setUAVIsReady(state->getUAVIsReady());
        setSatelliteIsReady(state->getScanIsReady());
        m_fieldF8 = state->getSatelliteCount() > 0;
        m_fieldF9 = state->getArtilleryCount() > 0;
        m_fieldFA = state->getUAVCount() > 0;

        *reinterpret_cast<float*>(&m_fieldFC) = state->getSatelliteArmor();
        *reinterpret_cast<float*>(&m_field100) = state->getArtilleryArmor();
        *reinterpret_cast<float*>(&m_field104) = state->getUAVArmor();
    }
    else
    {
        setUAVIsReady(false);
        setSatelliteIsReady(false);
    }
}

 
 
 
void Player::emptyMineMap()
{
    if (m_closeMines.empty())                              
        return;

    m_closeMines.clear();                                  

    int src = getId();                                     

    if (!m_isAI && this == world::playerManager->getLocalHumanPlayer())
    {
         
         
        eventManager->postEvent(ECHud, 58, &src, 0.0f);    
    }
    else
    {
         
         
         
        PostRemoteEvent* event = new PostRemoteEvent(ECHud, 58, false, &src, 4, 0.0f);
        game->sendGameEventIfPlaying(static_cast<unsigned int>(src), event);    
    }
}

 
 
 
void Player::update(float deltaTime)
/* RECON: different 33:10793 */ {
     
    world::g_pPersistentExplosionEffectManager->handleObject(this);

#if !DEDICATED
     
     
    if (this == world::playerManager->getLocalHumanPlayer() && !getIsRemote())
    {
        if (m_voHelp)
            m_voHelp->update(deltaTime);
        world::g_pPersistentExplosionEffectManager->updateExplosionEffects(deltaTime);
    }
#else
     
    if (this == world::playerManager->getLocalHumanPlayer() && !getIsRemote())
        world::g_pPersistentExplosionEffectManager->updateExplosionEffects(deltaTime);
#endif

     
    if (!getIsAlive() && m_isInsideCP)
        setIsInsideCP(false);                              

     
    if (gameLogic->isServer())
    {
        if (getIsAlive())
        {
            updateAbility(deltaTime);                      
            m_closeMineCheckTimer -= deltaTime;
            if (m_closeMineCheckTimer <= 0.0f)
            {
                updateIsCloseToMine(deltaTime);
                m_closeMineCheckTimer = 0.2f;
            }
        }
        else
        {
            emptyMineMap();
        }

        updateCommanderStatus();
    }

#if !DEDICATED
     
     
    if (hudManager && this == world::playerManager->getLocalHumanPlayer())
    {
        hudManager->setSatelliteEnabled(m_fieldF8);
        hudManager->setArtilleryEnabled(m_fieldF9);
        hudManager->setUAVEnabled(m_fieldFA);
        float satelliteArmor, artilleryArmor, uavArmor;
        std::memcpy(&satelliteArmor, &m_fieldFC, sizeof(satelliteArmor));
        std::memcpy(&artilleryArmor, &m_field100, sizeof(artilleryArmor));
        std::memcpy(&uavArmor, &m_field104, sizeof(uavArmor));
        hudManager->setSatelliteAvailability(satelliteArmor);
        hudManager->setArtilleryAvailability(artilleryArmor);
        hudManager->setUAVAvailability(uavArmor);
    }
#endif

     
    if (m_checkVoip && this == world::playerManager->getLocalHumanPlayer())
    {
        if (gameLogic)
            m_voipEnabled = gameLogic->isVoipClientRunning();    
        m_checkVoip = false;
    }

     
     
    int maxSpamFlagCount = serverInfo->m_block.radioMaxSpamFlagCount;    
    int blockedDuration  = serverInfo->m_block.radioBlockedDuration;     

    if (getIsCommander())                                  
    {
        maxSpamFlagCount *= 2;
        blockedDuration  /= 2;
    }

     
     
     
     
     
     
     
#if !DEDICATED || defined(_WIN32)
    typedef double RadioSpamTime;
#else
    typedef float RadioSpamTime;
#endif
    if (m_radioSpamFlagCount >= maxSpamFlagCount &&
        static_cast<RadioSpamTime>(WorldPref::getWorldTime()) - static_cast<double>(m_radioSpamFilterFlagTimer)
            >= static_cast<RadioSpamTime>(blockedDuration))
    {
        m_radioSpamFlagCount        = 0;
        m_radioSpamBlockedFlagCount = 0;
        m_radioSpamFilterFlagTimer  = -1.0f;               
    }
    else if (m_radioSpamFlagCount < maxSpamFlagCount &&
             m_radioSpamFilterFlagTimer != static_cast<RadioSpamTime>(WorldPref::getWorldTime()) &&
             static_cast<RadioSpamTime>(WorldPref::getWorldTime()) - static_cast<double>(m_radioSpamFilterFlagTimer)
                 >= static_cast<RadioSpamTime>(serverInfo->m_block.radioSpamInterval))
    {
        m_radioSpamFlagCount        = 0;
        m_radioSpamBlockedFlagCount = 0;
        m_radioSpamFilterFlagTimer  = -1.0f;
    }

     
     
    if (m_verifyTeamSendCount <= 2 && m_verifyTeamPending)
    {
        m_verifyTeamPending = false;
        ++m_verifyTeamSendCount;

        world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();

        if (!gameLogic->isServer() && localPlayer && gameLogic && gameLogic->getGameStatus() == 1)
        {
            GameEvent* event = createVerifyPlayerTeamEvent(localPlayer, this);
            game->sendGameEvent(0xFFFFFFFFu, event);       
        }
    }
}

 
 
 
 
 
 
 
static inline world::IObject* weakObject(void* const& block)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return reinterpret_cast<const WeakPtr<world::IObject>&>(block).get();
}

static inline world::IPlayerControlObject* findPlayerControlObject(world::IObject* object)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    while (object)
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            static_cast<IBase*>(object->queryInterface(world::IID_IPlayerControlObject)));  // [CHOSEN, not recovered] cast through IBase not proven
        if (pco)
            return pco;
        object = object->getParent();
    }
    return 0;
}

void Player::updateAbility(float  )  // [CHOSEN, not recovered] position in file chosen by register state
{
    typedef world::object_detail::LayoutAccess L;

    if (!gameLogic->isServer())                                             
        return;

    IGameLogic* const logic = gameLogic;

    world::IObject* const vehicle = weakObject(m_vehicleWeak);
    world::IObject* const soldier = weakObject(m_defaultVehicleWeak);

    if (!vehicle || !soldier)
        return;
    if (soldier->getTemplate()->getClassID() != world::CID_SoldierTemplate)
        return;



    if (!findPlayerControlObject(vehicle)->getAutoUseAbility())
        return;


    if (!weakObject(m_vehicleWeak) || !weakObject(m_defaultVehicleWeak))
        return;
    if (weakObject(m_defaultVehicleWeak)->getTemplate()->getClassID() != world::CID_SoldierTemplate)
        return;

    world::Soldier* const kitOwner = static_cast<world::Soldier*>(weakObject(m_defaultVehicleWeak));

    if (kitOwner->getKitType() != 5
        && kitOwner->getKitType() != 4
        && kitOwner->getKitType() != 3)
        return;

    if (weakObject(m_vehicleWeak)->getTemplate()->getClassID() != world::CID_PlayerControlObjectTemplate
        && weakObject(m_vehicleWeak)->getTemplate()->getClassID() != world::CID_GrapplingHookRopeContainerTemplate
        && weakObject(m_vehicleWeak)->getTemplate()->getClassID() != world::CID_ZiplineContainerTemplate)
        return;

    std::vector<world::IObject*> objects;
    std::set<world::IObject*> served;

    const world::KitTemplate* const kitTemplate =
        static_cast<const world::KitTemplate*>(kitOwner->getKit()->getTemplate());


    world::PCOPredicator pcoPredicator;
    {
        const float radius = kitTemplate->m_abilityInVehicleRadius;
        world::objectManager->getObjectsFromGrid(weakObject(m_vehicleWeak)->getAbsolutePosition(),
                                                 radius, objects, &pcoPredicator);
    }

    std::list<world::IObject*> occupantBodies;
    for (std::vector<world::IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* const o = *it;
        if (o->getTemplate()->getClassID() == world::CID_PlayerControlObjectTemplate
            || o->getTemplate()->getClassID() == world::CID_GrapplingHookRopeContainerTemplate
            || o->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate)
        {
            world::IPlayerControlObject* const other = static_cast<world::IPlayerControlObject*>(
                static_cast<IBase*>(o->queryInterface(world::IID_IPlayerControlObject)));  // [CHOSEN, not recovered] cast through IBase not proven
            IPlayer* const occupant = other->getOccupingPlayer();
            if (occupant)
                occupantBodies.push_back(occupant->getDefaultVehicle());
        }
    }
    objects.erase(objects.begin(), objects.end());


    world::AbilityPredicator abilityPredicator(
        0x400u, 0, static_cast<unsigned int>(kitTemplate->m_abilityInVehicleMaterial), false);
    {
        const float radius = kitTemplate->m_abilityInVehicleRadius;
        world::objectManager->getObjectsFromGrid(weakObject(m_vehicleWeak)->getAbsolutePosition(),
                                                 radius, objects, &abilityPredicator);
    }

    for (std::list<world::IObject*>::iterator it = occupantBodies.begin();
         it != occupantBodies.end(); it++)
        objects.push_back(*it);

    for (std::vector<world::IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* target = 0;
        world::IObject* const o = *it;
        if (!o)
            continue;
        if (o->queryInterface(world::IID_IProjectileObject))
            continue;

        if (kitOwner->getKitType() == 5 || kitOwner->getKitType() == 3)
        {
            if (o->getTemplate()->getClassID() == world::CID_PlayerControlObjectTemplate
                || o->getTemplate()->getClassID() == world::CID_GrapplingHookRopeContainerTemplate
                || o->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate)
            {
                world::IPlayerControlObject* const other =
                    static_cast<world::IPlayerControlObject*>(
                        static_cast<IBase*>(o->queryInterface(world::IID_IPlayerControlObject)));  // [CHOSEN, not recovered] cast through IBase not proven

                if (other && kitOwner->getKitType() == 3  // [CHOSEN, not recovered] branch for kit type 3 unconfirmed
                    && world::getRootParent(o) != world::getRootParent(vehicle))
                {
                    if (other->getTeam() == getTeam() || other->getTeam() == 0)  // [CHOSEN, not recovered] team condition unconfirmed
                        target = o;
                }
            }
            else if (o->getTemplate()->getClassID() == world::CID_SoldierTemplate)
            {
                IPlayer* const occupant =
                    static_cast<world::Soldier*>(o)->getOccupingPlayer();
                if (occupant && occupant->getTeam() == getTeam())
                    target = o;
            }
        }
        else if (kitOwner->getKitType() == 4 && (L::flags(o) & 0x01000000u) != 0)
        {
            world::IPlayerControlObject* const other =
                static_cast<world::IPlayerControlObject*>(
                    static_cast<IBase*>(o->queryInterface(world::IID_IPlayerControlObject)));  // [CHOSEN, not recovered] cast through IBase not proven
            if (!other || other->getTeam() == getTeam() || other->getTeam() == 0)
                target = o;
        }

        if (!target)
            continue;
        world::IArmorGLComp* const armor =
            static_cast<world::IArmorGLComp*>(L::armorComponent(target));
        if (!armor)
            continue;

        if (kitOwner->getKitType() == 5 || kitOwner->getKitType() == 4)
        {
            const int armorMaterial = armor->getDefaultMaterial();
            const int material = kitTemplate->m_abilityInVehicleMaterial;
            const float strength = kitTemplate->m_abilityInVehicleStrength;
            if (logic->heal(target, strength, this, material, armorMaterial, 0, true, false))
                served.insert(target);
        }
        else if (kitOwner->getKitType() == 3)
        {
            const int armorMaterial = armor->getDefaultMaterial();
            const int material = kitTemplate->m_abilityInVehicleMaterial;
            const float strength = kitTemplate->m_abilityInVehicleStrength;
            if (logic->replenishAmmo(target, strength, this, material, armorMaterial, 0, true))
                served.insert(target);
        }
    }


    if (!served.empty())
    {
        for (std::set<world::IObject*>::iterator it = served.begin(); it != served.end(); ++it)
        {
            world::IObject* const target = *it;
            if (!target)
                continue;
            world::IArmorGLComp* const armor =
                static_cast<world::IArmorGLComp*>(L::armorComponent(target));
            if (kitOwner->getKitType() == 5 || kitOwner->getKitType() == 4)
            {
                const int armorMaterial = armor->getDefaultMaterial();
                const int material = kitTemplate->m_abilityInVehicleMaterial;
                logic->heal(target,
                            kitTemplate->m_abilityInVehicleStrength
                                / static_cast<float>(served.size()),
                            this, material, armorMaterial, 0, false, false);
            }
            else if (kitOwner->getKitType() == 3)
            {

                const int armorMaterial = armor->getDefaultMaterial();
                const int material = kitTemplate->m_abilityInVehicleMaterial;
                const float strength = kitTemplate->m_abilityInVehicleStrength;
                logic->replenishAmmo(target, strength, this, material, armorMaterial, 0, false);
            }
        }
    }
}


 
 
void Player::postMineEvent(unsigned int eventId)
/* RECON: unverified */ {
    int src = getId();

    if (!m_isAI && this == world::playerManager->getLocalHumanPlayer())
    {
        eventManager->postEvent(ECHud, eventId, &src, 0.0f);
    }
    else
    {

        PostRemoteEvent* event = new PostRemoteEvent(ECHud, eventId, false, &src, 4, 0.0f);
        game->sendGameEventIfPlaying(static_cast<unsigned int>(src), event);
    }
}



void Player::updateIsCloseToMine(float  )
/* RECON: different 33:18582 */ {
    if (!gameLogic->isServer())
        return;

    unsigned char* const vehicleBlock = static_cast<unsigned char*>(m_vehicleWeak);
    world::IObject* const vehicle =
        vehicleBlock ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(vehicleBlock)->target : 0;
    if (!vehicle)
        return;

    std::vector<world::IObject*> objects;
    world::ObjectFlagPredicator predicator(0x1000000u);

    const float vehicleRadius = vehicle->getPhysicBoundingRadius();
    const Vec3& position = vehicle->getAbsolutePosition();
    world::objectManager->getObjectsFromGrid(position, vehicleRadius + 100.0f,
                                             objects, &predicator);

    bool anyClose = false;
    for (std::vector<world::IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* const obj = *it;
        if (!obj)
            continue;


        world::IProjectileDetonationComp* const detonation =
            static_cast<world::IProjectileDetonationComp*>(obj->queryComponent(
                world::IID_IProjectileDetonationComp, world::IID_IProjectileDetonationComp));
        if (!detonation)
            continue;
        if (!detonation->getShowMineIndicationIcon())
            continue;

        const Vec3& minePosition = obj->getAbsolutePosition();
        Vec3 d;
        d.x = position.x - minePosition.x;
        d.y = position.y - minePosition.y;
        d.z = position.z - minePosition.z;
        const float distance = sqrtf(d.z * d.z + d.y * d.y + d.x * d.x);
        if (distance > detonation->getDetectionRadius() + vehicleRadius)
            continue;

        world::IProjectileObject* const projectile =
            static_cast<world::IProjectileObject*>(obj->queryInterface(world::IID_IProjectileObject));
        if (!projectile)
            continue;

        unsigned char* const defaultBlock = static_cast<unsigned char*>(m_defaultVehicleWeak);
        world::IObject* const soldier =
            defaultBlock ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(defaultBlock)->target : 0;
        if (!soldier)
            continue;


        if (static_cast<world::Soldier*>(soldier)->getKitType() != 4
            && static_cast<world::GenericProjectile*>(projectile)->getTeam() != getTeam())
            continue;

        anyClose = true;
        std::map<WeakPtr<world::IObject>, ItemStatus>::iterator found =
            m_closeMines.find(obj->getWeakPtr());
        if (found == m_closeMines.end())
            m_closeMines.insert(std::make_pair(obj->getWeakPtr(), ItemStatus()));
        else
            found->second.m_status = 1;
    }

    if (m_closeMines.empty() || !anyClose)
    {
        emptyMineMap();
        return;
    }

    std::map<WeakPtr<world::IObject>, ItemStatus>::iterator it = m_closeMines.begin();
    while (it != m_closeMines.end())
    {
        if (!it->first.get())
        {
            ++it;
            continue;
        }

        if (it->second.m_status == 0)
        {
            postMineEvent(57);
            it->second.m_status = 2;
            ++it;
        }
        else if (it->second.m_status == 1)
        {
            it->second.m_status = 2;
            ++it;
        }
        else if (it->second.m_status == 2)
        {

            postMineEvent(58);
            m_closeMines.erase(it++);
        }

    }
}

void Player::setDefaultVehicle(world::IObject* vehicle)
/* RECON: different 33:64286 */ {
    if (vehicle)
    {
        world::IObject* existing = 0;
        if (m_defaultVehicleWeak)
            existing = static_cast<WeakPtr<world::IObject>::Ctrl*>(m_defaultVehicleWeak)->target;
        if (existing)
            abort();
    }

    WeakPtr<world::IObject> handle = vehicle ? vehicle->getWeakPtr() : WeakPtr<world::IObject>();
    if (handle.m_ctrl)
        ++(*reinterpret_cast<int*>(handle.m_ctrl));

    if (m_defaultVehicleWeak)
    {
        int* old = reinterpret_cast<int*>(m_defaultVehicleWeak);
        if (--(*old) == 0)
            ::operator delete(m_defaultVehicleWeak);
    }
    m_defaultVehicleWeak = handle.m_ctrl;
}

 
 
 
 
bool Player::_setVehicle(world::IObject* vehicle, int seat) // [CHOSEN, not recovered] parameter names from existing reconstruction
{
    world::IObject* const oldVehicle = weakObject(m_vehicleWeak); // [CHOSEN, not recovered] existing helper and local name

    if (!vehicle) // [CHOSEN, not recovered] null branch first for temporary order
    {
        world::IObject* const freeCamera = weakObject(m_freeCameraWeak); // [CHOSEN, not recovered] existing helper and local name
        if (oldVehicle && oldVehicle->getTemplate()->getClassID() == world::CID_FreeCameraTemplate) // [CHOSEN, not recovered] combined test and local name
            return true; // [CHOSEN, not recovered] early return shares success exit

        if (oldVehicle == getDefaultVehicle()) // [CHOSEN, not recovered] local name for saved vehicle
            setDefaultVehicle(0); // [CHOSEN, not recovered] null pointer literal spelling

        *reinterpret_cast<WeakPtr<world::IObject>*>(&m_vehicleWeak) = WeakPtr<world::IObject>(); // [CHOSEN, not recovered] weak storage cast and empty temporary
        m_camera = 0; // [CHOSEN, not recovered] null pointer literal spelling

        if (freeCamera && !freeCamera->isObjectDestroyed()) // [CHOSEN, not recovered] combined test and local name
            game->enterVehicle(this, weakObject(m_freeCameraWeak), false); // [CHOSEN, not recovered] existing helper for repeated camera read
    }
    else // [CHOSEN, not recovered] separate assignment paths share return
    {
        world::IPlayerControlObject* const pco = playerControlObjectFrom(vehicle); // [CHOSEN, not recovered] existing helper for parent traversal
        BF_ASSERT(pco); // [CHOSEN, not recovered] removed diagnostic, text guessed

        m_inputId = seat; // [CHOSEN, not recovered] seat parameter name retained
        *reinterpret_cast<WeakPtr<world::IObject>*>(&m_vehicleWeak) = vehicle->getWeakPtr(); // [CHOSEN, not recovered] cast for weak pointer assignment
        weakObject(m_vehicleWeak)->handleMessage(static_cast<world::TemplateMessage>(2), this, false); // [CHOSEN, not recovered] existing helper and message cast spelling
        weakObject(m_vehicleWeak)->handleMessage(static_cast<world::TemplateMessage>(4), this, false); // [CHOSEN, not recovered] existing helper and message cast spelling

        m_camera = pco->getActiveCamera(); // [CHOSEN, not recovered] local control pointer name inferred
        if (m_camera) // [CHOSEN, not recovered] implicit camera pointer test
            m_camera->resetCameraView(true); // [CHOSEN, not recovered] boolean argument spelling inferred
    }

    return true; // [CHOSEN, not recovered] shared success return spelling
}


 
 
 



void Player::clearObjectList()
/* RECON: different 33:30721 */ {
    std::list<WeakPtr<world::IObject> >::iterator it(0);
    for (it = m_objectList.begin(); it != m_objectList.end(); it++)
    {
        world::IObject* object = it->get();
        if (!object)
            continue;                                                  

        io::INetworkable* networkable = object->getNetworkable();       
        io::INetworkableObject* netObject = static_cast<io::INetworkableObject*>(
            networkable->queryInterface(io::IID_INetworkableObject));
        if (netObject)
            netObject->setOwnerID(-1);                                  
    }

    m_objectList.clear();
}

 
 
 
void Player::buildObjectList(world::IObject* object, int seat)
{
    if (object->getNetworkable())                                       
    {
        io::INetworkableObject* netObject =
            object->getNetworkable()->m_networkableObject;              
        if (netObject)
            netObject->setOwnerID(m_playerId);                          

        m_objectList.push_back(object->getWeakPtr());                   
    }

    for (world::IObject* child = object->getChild();                    
         child;
         child = world::object_detail::LayoutAccess::sibling(child))    
    {
        if (child->getTemplate()->getClassID() != world::CID_SoldierTemplate)
        {
            if (child->queryInterface(world::IID_IPlayerControlObject))
                continue;                                               
            if (child->getTemplate()->getClassID() != world::CID_FlagTemplate)
                continue;                                               
        }
        buildObjectList(child, seat);
    }
}


 
 
 
void Player::setFov(float fov, float time)
{
    world::ICameraObject* camera = getCamera();                     
    if (!camera)
        return;

    if (fov == 0.0f)
        fov = camera->getActiveFOV();                               

    if (fov == m_endFov)                                            
        return;

    if (time == 0.0f)
    {
        if (fov == 0.0f)
            fov = camera->getActiveFOV();                           
        m_endFov = fov;
        m_fov    = fov;                                             
    }
    else
    {
        if (fov == 0.0f)
            fov = camera->getActiveFOV();                           
        const float current = m_fov;
        m_endFov  = fov;
        m_fovRate = fabsf(current - fov) / time;                    
    }
}

float Player::getFov() const
/* RECON: different 33:31569 */ {
    return m_fov;                                                   
}

float Player::getEndFov() const
{
    return m_endFov;                                                
}


 
void Player::setFiringState(bool firing)
/* RECON: different 33:32799 */ {
     
    if (firing && !m_field160[0])
        ++m_firePressCount;                           
    m_field160[0] = firing;                           
}

void Player::setAltFiringState(bool firing)          /* RECON: different 33:67612 */ { m_field160[1] = firing; }    
void Player::setFlareFiringState(bool firing)        /* RECON: different 33:63606 */ {
    m_field160[2] = firing;
}
void Player::setSprintState(bool sprinting)          /* RECON: different 33:13252 */ {
    m_field160[3] = sprinting;
}
bool Player::getSprintState() const                  { return m_field160[3]; }
void Player::setSprintStateLastTick(bool sprinting)  /* RECON: different 33:22165 */ { m_field160[4] = sprinting; } 
bool Player::getSprintStateLastTick() const          { return m_field160[4]; }

 
double Player::getKitTimeStamp() const               { return m_kitTimestamp; }     

 
 
void Player::setCurrentFiringButton(io::PlayerInputMap button)
{
    m_currentFiringButton = button;                                            
}

io::PlayerInputMap Player::getCurrentFiringButton() const
{
    return m_currentFiringButton;                                              
}

 
void Player::setHealRepairedAtTick(unsigned int tick, bool giving, bool repairing)
{
    m_healRepairedAtTick = tick;                              
    m_isGivingAbility    = giving;                            
    m_isRepairing        = repairing;                         
}
unsigned int Player::getHealRepairedAtTick() const   { return m_healRepairedAtTick; }    
void Player::setGaveAmmoAtTick(unsigned int tick, bool giving)
{
    m_gaveAmmoAtTick     = tick;                              
    m_isGivingReplenish  = giving;                            
}
unsigned int Player::getGaveAmmoAtTick() const       { return m_gaveAmmoAtTick; }        
void Player::setFailedExitAtTick(unsigned int tick)  { m_failedExitAtTick = tick; }      
unsigned int Player::getFailedExitAtTick() const     { return m_failedExitAtTick; }      
bool Player::getIsGivingAbility() const              { return m_isGivingAbility; }       
bool Player::getIsRepairing() const                  { return m_isRepairing; }           
bool Player::getIsGivingReplenish() const            { return m_isGivingReplenish; }     

 
void Player::setFlagHolder(bool holder)              { m_flagHolder = holder; }          
bool Player::getFlagHolder() const                   { return m_flagHolder; }            

 
 
 
 
 
bool Player::getFiringState() const
{
    return m_field160[0] != 0 || m_field204 != 0;             
}
bool Player::getAltFiringState() const                { return m_field160[1]; }
bool Player::getFlareFiringState() const              { return m_field160[2]; }

 
 
 
bool Player::getAndResetReloadState()
{
    const bool state = m_reloadState;                         
    m_reloadState = false;
    return state;
}

 
 
 
void   Player::setLastTimeCommander(double t)         { m_lastTimeCommander = t; }         
double Player::getLastTimeCommander() const           { return m_lastTimeCommander; }      
void   Player::setCommanderReapplyWaitTime(double t)  { m_commanderReapplyWaitTime = t; }  
double Player::getCommanderReapplyWaitTime() const    { return m_commanderReapplyWaitTime; }

 
 
float  Player::getTimeOutSideWorld() const            { return m_timeOutSideWorld; }       
double Player::getTimeConnected() const               { return m_timeConnected; }          

 
 
 
void Player::setHitIndicator(bool hit)
{
    if (hit)
        m_crossHairFadeValue = 1.0f;                          
    m_hitIndicator = hit;                                     
}

 
 
unsigned int Player::getSquadInviteMask() const       { return m_squadInviteMask; }        
 
 
void Player::setSquadInviteMask(unsigned int mask)    { m_squadInviteMask = mask; }        
bool Player::getIsInvitedToSquad(int squad) const
/* RECON: different 33:54628 */ {
    unsigned int mask = m_squadInviteMask;
    return ((1 << squad) & mask) != 0;
}

 
bool   Player::getIsMuted()                           { return m_isMuted; }                
double Player::getLastTalkTime()                      { return m_lastTalkTime; }           
double Player::getStopTalkingThreshold()              { return m_stopTalkingThreshold; }   

 
 
void Player::setIsTalking(bool talking)
/* RECON: different 33:56736 */ {
    m_lastTalkTime = talking ? g_system->getExactTime() : 0.0;
}

bool Player::getIsTalking()
/* RECON: different 33:18985 */ {
     
    double elapsed = g_system->getExactTime() - m_lastTalkTime;
    return elapsed <= m_stopTalkingThreshold;
}

void Player::setIsMuted(bool muted)
{
    m_isMuted = muted;                                                         
    if (muted)
        setIsTalking(false);                                                   
}

 
void Player::setVotingStatus(PlayerVotingStatus status)
{
    m_votingStatus = static_cast<int>(status);                
}
Player::PlayerVotingStatus Player::getVotingStatus()
{
    return static_cast<PlayerVotingStatus>(m_votingStatus);   
}
void Player::setParticipateInVoting(bool participate) { m_participateInVoting = participate; }  
bool Player::getParticipateInVoting()                 { return m_participateInVoting; }    
void Player::setTargetOfVote(bool target)             { m_targetOfVote = target; }         
bool Player::getTargetOfVote()                        { return m_targetOfVote; }           

 
bool Player::getIsGassed()
{
    return m_field2F4 > 0.0f;                                 
}

 
 
 
 
void Player::setRadioSpamFlagCount(int count)          { m_radioSpamFlagCount = count; }
int  Player::getRadioSpamFlagCount()                   { return m_radioSpamFlagCount; }
void Player::setRadioSpamBlockedFlagCount(int count)   { m_radioSpamBlockedFlagCount = count; }
int  Player::getRadioSpamBlockedFlagCount()            { return m_radioSpamBlockedFlagCount; }
void Player::setRadioSpamFilterFlagTimer(float timer)  { m_radioSpamFilterFlagTimer = timer; }
float Player::getRadioSpamFilterFlagTimer()            { return m_radioSpamFilterFlagTimer; }

 
 
void Player::resetSpamFilter()
{
    m_radioSpamBlockedFlagCount = 0;
    m_radioSpamFlagCount = 0;
    m_radioSpamFilterFlagTimer = -1.0f;
}

void Player::setReloadState()                        { m_reloadState = true; }         


 
 
 
 
void Player::pickup(std::string templateName) // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:25771 */ {
    if (!game->queryInterface(IID_IGameServer))
        return;
    if (getWeakObject(m_vehicleWeak)
        && getWeakObject(m_vehicleWeak)->getTemplate()->getClassID() == world::CID_SoldierTemplate)
    {
        int slot = -1;
        world::Soldier* soldier =
            static_cast<world::Soldier*>(getWeakObject(m_vehicleWeak));
        soldier->addItem(templateName, slot);
    }
}


std::string Player::moveTo(const Vec3& position) // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:52277 */ {
    if (!gameLogic->isServer())
        return "Cannot move player from client.";
    world::IObject* const root = world::getRootParent(getVehicle());
    if (!root)
        return "Player has no vehicle.";
    root->setAbsolutePosition(position);
    return "";
}

static inline void releaseMappedInput(io::PlayerInput& input, io::PlayerInputMap index) // [CHOSEN, not recovered] stands for setInput expanded inline
/* RECON: unverified */ {
    if (!input.isMapped(index)) // [CHOSEN, not recovered] stands for setInput expanded inline
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "input is not mapped: " << static_cast<int>(index); // [CHOSEN, not recovered] removed diagnostic, text guessed
        return; // [CHOSEN, not recovered] stands for setInput expanded inline
    }
    input.inputs[index] = 0.0f; // [CHOSEN, not recovered] stands for setInput expanded inline
}

void Player::handleInput(io::PlayerInput& input, float dt, unsigned int flags)
/* RECON: different 33:55540 */ {
    world::IObject* vehicle = getWeakObjectTarget(m_vehicleWeak); // [CHOSEN, not recovered] helper for weak pointer read guessed

    memcpy(&m_playerInput, &input, 0x111); // [CHOSEN, not recovered] assignment in original, header has padding members


    if (m_overheadCameraEnabled)
    {
        world::IObject* commanderCam = static_cast<world::IObject*>(
            static_cast<ISquadManager*>(squadManager)->getCommanderCam(getTeam()));
        if (commanderCam)
        {
            commanderCam->handlePlayerInput(this, input, dt, flags);

            for (unsigned int i = 0; i < 64; ++i)
                input.inputs[i] = 0.0f;
        }
    }

     
    if (m_freeCameraEnabled)                                                
    {
        world::IObject* freeCamera = getWeakObjectTarget(m_freeCameraWeak); // [CHOSEN, not recovered] helper for weak pointer read guessed

        if (static_cast<unsigned char>(inputPressed(input, io::PIMouseLook))) // [CHOSEN, not recovered] byte conversion guessed from byte test
        {

            if (vehicle)
                vehicle->handlePlayerInput(this, input, dt, flags);
            return;
        }

        if (freeCamera)
        {
            freeCamera->handlePlayerInput(this, input, dt, flags);
            if (static_cast<unsigned char>(inputPressed(input, io::PIWeaponSelect8))) // [CHOSEN, not recovered] byte conversion guessed from byte test
                gameLogic->killPlayer(this, true, false);                   
        }
        return;
    }

     
    if (!vehicle)
        return;

    if (vehicle != getWeakObjectTarget(m_defaultVehicleWeak)) // [CHOSEN, not recovered] helper for weak pointer read guessed
    {
        world::ICameraObject* camera = m_camera; // [CHOSEN, not recovered] named local for the camera guessed
        if (camera && camera->getToggleMouseLook() == true) // [CHOSEN, not recovered] comparison with true guessed
        {
            io::PlayerInput filtered;
            memcpy(&filtered, &input, 0x111); // [CHOSEN, not recovered] copy in original, header has padding members

            if (static_cast<unsigned char>(inputPressed(input, io::PIMouseLook))) // [CHOSEN, not recovered] byte conversion guessed from byte test
            {
                float released = 0.0f; // [CHOSEN, not recovered] named local for the shared zero
                releaseMappedInput(filtered, io::PIPitch); // [CHOSEN, not recovered] stands for setInput expanded inline
                filtered.setInput(io::PIRoll,  released);
                filtered.setInput(io::PIYaw,   released);
            }
            else
            {
                filtered.setInput(io::PIMouseLookX, 0.0f);
                filtered.setInput(io::PIMouseLookY, 0.0f);
            }
            vehicle->handlePlayerInput(this, filtered, dt, flags);
            return;
        }
    }

    vehicle->handlePlayerInput(this, input, dt, flags);
}


 
 
 
void Player::setIsGasMaskOn(bool enabled, bool force) // [CHOSEN, not recovered] placed after handleInput to keep matches
{
    if (force
        || !(m_playerGasMaskChangeTimer > 0.0f)
        || (this != world::playerManager->getLocalHumanPlayer() && !gameLogic->isServer()))
    {
        m_isGasMaskOn = enabled;
        m_playerGasMaskChangeTimer = enabled
            ? MAX_MASK_TIMEOUT_ON_TIME
            : MAX_MASK_TIMEOUT_OFF_TIME;

        if (this == world::playerManager->getLocalHumanPlayer()) 
        { 
            if (m_blurValue <= 0.0f) 
            { 
                if (m_isGasMaskOn) 
                { 
                    g_bfSound->playSound(std::string("S_HeavyBreathing")); 
                    m_byte330 = true; 
                } 
                else 
                { 
                    g_bfSound->stopSound(std::string("S_HeavyBreathing")); 
                    m_byte330 = false; 
                } 
            } 
            else if (m_isGasMaskOn) 
            { 
                if (!m_isInTearGas) 
                    g_bfSound->playSound(std::string("S_GasMaskTearGas")); 
                m_isInTearGas = true; 
                g_bfSound->stopSound(std::string("S_TearGas")); 
                m_byte32E = false; 
            } 
            else 
            { 
                g_bfSound->stopSound(std::string("S_GasMaskTearGas")); 
                m_isInTearGas = false; 
                if (!m_byte32E) 
                    g_bfSound->playSound(std::string("S_TearGas")); 
                m_byte32E = true; 
            } 
 
        } 
 
        unsigned char* const block = static_cast<unsigned char*>(m_defaultVehicleWeak);
        world::IObject* const defaultVehicle = block
            ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target
            : 0;
        if (defaultVehicle)
        {
            world::Soldier* const soldier = static_cast<world::Soldier*>(defaultVehicle);
            if (enabled)
            {
                const float factor = soldier->m_soldierTemplate->m_gasMaskSprintFactor; // [CHOSEN, not recovered] named local, fits register order
                soldier->setSprintStaminaDissipationFactor(factor); // [CHOSEN, not recovered] passes the chosen named local
            }
            else
                soldier->setSprintStaminaDissipationFactor(1.0f);
        }

        setGasMaskHudItem(enabled);
    }
}
void Player::handleGasClouds(float deltaTime)
{
    handleBlurryVision(deltaTime);

    if (hasGasCloudImmunity())
        return;

    geom::IParticleSystemManager* const particleSystemManager =
        geom::asParticleSystemManager(
            classManager->getSingleton(std::string("ParticleSystemManager")));
    if (!particleSystemManager)
        return;

    const geom::ParticleSystemInstanceList* const systems = particleSystemManager->getInstances();
    for (unsigned int i = 0; i < static_cast<unsigned int>(systems->size()); ++i)
    {
        geom::IParticleSystemInstance* const system = (*systems)[i];
        if (!system->getTemplate()->getGasCloudType())
            continue;

        unsigned char* const defaultBlock = static_cast<unsigned char*>(m_defaultVehicleWeak);
        world::IObject* const vehicle = defaultBlock
            ? reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(defaultBlock)->target
            : 0;
        if (!vehicle)
            return;

        const Vec3& cloud = system->getPosition();
        const Vec3& here = vehicle->getAbsolutePosition();
        const Vec3 delta(cloud.x - here.x, cloud.y - here.y, cloud.z - here.z);

        const float radius = system->getGasCloudRadius();

        if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < radius * radius * 5.0f)
            m_isNearGasCloud = true;

        if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < radius * radius)
        {
            if (system->getTemplate()->getGasCloudType() == 1)
            {
                geom::IParticleSystemTemplate* const forDamage = system->getTemplate();
                const float damage = forDamage->getGasCloudDamage();
                geom::IParticleSystemTemplate* const forHold = system->getTemplate();
                const float holdTime = forHold->getBlurryVisionHoldTime();
                geom::IParticleSystemTemplate* const forBlur = system->getTemplate();
                const float blurryTime = forBlur->getBlurryVisionTime();
                setBlurryVision(blurryTime, holdTime, damage);
            }
        }
    }
}

void Player::setSpawnGroup(int group)
{
    m_spawnGroup = group;                                             
}

 
 
 
 
void Player::setTeam(int team, bool keepVerifyPending)
/* RECON: different 33:64934 */ {
    if (m_team == team)                                               
        return;

     
    int payload[80];
    payload[0] = m_playerId;                                          
    payload[1] = team;
    eventManager->postEvent(ECGameLogic, 8, payload, 0.0f);           

    m_team = team;                                                    
    m_spawnGroup = 0;                                                 

    SingletonServer::m_iNametagManager->addTouchItem(this);           

    if (!keepVerifyPending)
    {
        m_verifyTeamPending = false;
        m_verifyTeamSendCount = 0;
    }
    else
    {
        m_verifyTeamPending = true;                                   
    }

     
    if (!m_isAI &&                                                    
        world::playerManager->getLocalHumanPlayer() == this)          
    {
         
        ClientVoteManager::getInstance()->requestStateUpdate(getId());    
    }
}

void Player::handleBlurryVision(float deltaTime) // [CHOSEN, not recovered] placed after setTeam to keep matches
{
    if (getIsGasMaskOn()
        && !m_isInTearGas
        && this == world::playerManager->getLocalHumanPlayer())
    {
        ISound* transition = static_cast<ISound*>(
            g_bfSound->getSound(std::string("S_GasMaskTearGasTransition")));
        if (transition && !transition->isPlaying() && !m_byte330)
        {
            g_bfSound->playSound(std::string("S_HeavyBreathing"));
            m_byte330 = true;
        }
    }

    world::IObject* defaultVehicle = getDefaultVehicle();

    if (m_gasDamage > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        m_gasDamage = ((float)((((m_gasDamage))-((deltaTime)))));
#else
        m_gasDamage -= deltaTime;
#endif

        if (this == world::playerManager->getLocalHumanPlayer()
            && defaultVehicle
            && defaultVehicle->getTemplate()->getClassID() == world::CID_SoldierTemplate
            && m_field2E4 > 0.0f)
        {
            gameLogic->giveDamage(defaultVehicle, deltaTime * m_field2E4,
                                  0, 0, 0, -1, 0, 0,
                                  defaultVehicle->getAbsolutePosition(),
                                  Vec3( 0.0f, 1.0f, 0.0f ), -1, false, true, false);


        }

        m_blurValue = 1.0f;
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
        const float remaining = active_object_arithmetic::decay(m_field2F4,deltaTime);
        if (((remaining)>((0))))
        {
            m_blurValue = active_object_arithmetic::blur(remaining,m_field2F8);
        }
#else
        m_field2F4 -= deltaTime;
        if (m_field2F4 > 0.0f)
        {
            m_blurValue = m_field2F4 / m_field2F8;
        }
#endif
        else
        {
            m_blurValue = 0.0f;
            m_field2F4 = 0.0f;
            m_gasDamage = 0.0f;

            if (this == world::playerManager->getLocalHumanPlayer())
            {
                if (m_byte32E)
                {
                    g_bfSound->stopSound(std::string("S_TearGas"));
                    m_byte32E = false;
                }

                if (m_isInTearGas)
                {
                    g_bfSound->stopSound(std::string("S_GasMaskTearGas"));
                    m_isInTearGas = false;
                    g_bfSound->playSound(std::string("S_GasMaskTearGasTransition"));
                }
            }
        }
    }

#if !DEDICATED
    if (g_bf2Render && postProductionFrameWork()
        && world::playerManager->getLocalHumanPlayer() == this)
        postSetGasMaskBlend(postProductionFrameWork(), m_blurValue);
#endif
}


 
world::IPlayer* getPlayer(world::IPlayer* player)
{
    return player;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:856 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:13634 dice::hfe::io::NetworkableBase::getBaseLine */
/* RECON: missing 33:27956 dice::hfe::io::INetworkable::setGhostActive */
/* RECON: missing 33:30546 dice::hfe::io::Input::setInput */
/* RECON: missing 33:34098 dice::hfe::io::NetworkableBase::getGhostStateMask */
/* RECON: missing 33:34241 dice::hfe::io::NetworkableBase::makeRoomForNextUpdate */
/* RECON: missing 33:45053 dice::hfe::io::INetworkable::addedToManager */
/* RECON: missing 33:46297 dice::hfe::io::INetworkable::getAverageUpdateDeltaTime */
