/* RECON: partial 33:721 */ #line 1 "Game/MatchMaking/Server/GameSpyBackend.cpp"
#include <iostream>
#include "GameSpyBackend.h"

#include "ServerQueryCache.h"
#include "../../IGameLogic.h"                  
#include "../../Main/BF2Engine.h"
#include "../../GameLogic/ScoreSystem/ScoreManager.h"
#include "../../../Core/StringUtil.h"
#include "../../../Core/Debug.h"
#include "../../GameServer/ServerSettings.h"    

extern "C" {
#include "../../../External/GameSpy/qr2/qr2.h"                  
#include "../../../External/GameSpy/gcdkey/gcdkeys.h"          
#include "../../../External/GameSpy/common/gsAvailable.h"      
}

#if !defined(_WIN32)
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace dice {
namespace hfe {

extern BF2Engine* bf2Engine;
namespace world { extern IBase* scoreManager; }

namespace gamespy { const char* getSecretKey(); }    

const char* gamespy::getSecretKey()
/* RECON: different 33:53112 */ {
    static char key[7];
    if (key[0] == 0)
    {
        key[0] = 'h';
        key[1] = 'W';
        key[2] = '6';
        key[3] = 'm';
        key[4] = '9';
        key[5] = 'a';
        key[6] = 0;
    }
    return key;
}

 
static int serverKeyToCacheIndex(int keyid)
/* RECON: unverified */ {
    switch (keyid)
    {
    case 1: return 0;   case 3: return 1;   case 4: return 35;  case 5: return 3;
    case 6: return 4;   case 7: return 5;   case 8: return 6;   case 10: return 7;
    case 16: return 11; case 17: return 9;  case 19: return 13; case 51: return 15;
    case 52: return 14; case 53: return 16; case 54: return 2;  case 55: return 17;
    case 56: return 18; case 57: return 19; case 58: return 20; case 59: return 21;
    case 60: return 22; case 61: return 23; case 62: return 24; case 63: return 25;
    case 64: return 26; case 65: return 27; case 66: return 8;  case 67: return 28;
    case 68: return 29; case 69: return 30; case 70: return 31; case 71: return 32;
    case 72: return 33; case 73: return 34; case 74: return 36; case 76: return 38;
    case 77: return 39; case 78: return 40; case 79: return 41; case 80: return 42;
    case 81: return 43; case 82: return 44;
    default: return -1;
    }
}


void qr2_player_team_key_callback(int keyid, int index, qr2_buffer_t outbuf, void*  )
/* RECON: different 33:25875 */ {
    BF_ASSERT(serverQueryCache);
    if (keyid == 28)
    {
        if (gameLogic)
        {
            if (index == 0)
                qr2_buffer_addA(outbuf, gameLogic->getTeamName(1).c_str());
            else
                qr2_buffer_addA(outbuf, gameLogic->getTeamName(2).c_str());
        }
        else
            qr2_buffer_addA(outbuf, "");
        return;
    }
    if (keyid == 29)
    {
        if (static_cast<unsigned int>(index) <= 1)
            qr2_buffer_add_int(outbuf, static_cast<world::IScoreManager*>(world::scoreManager)
                ->getTeamScore(index + 1)->m_block[12]);
        else
            qr2_buffer_addA(outbuf, "0");
        return;
    }
    const char* value;
    ServerQueryCache* cache = serverQueryCache;
    switch (keyid)
    {
    case 21: value = cache->getPlayerKey(index, PQK_playerName); break;
    case 22: value = cache->getPlayerKey(index, PQK_totalScore); break;
    case 23: value = cache->getPlayerKey(index, PQK_someScore1); break;
    case 24: value = cache->getPlayerKey(index, PQK_ping); break;
    case 25: value = cache->getPlayerKey(index, PQK_team); break;
    case 26: value = cache->getPlayerKey(index, PQK_someScore2); break;
    case 27: value = cache->getPlayerKey(index, PQK_profileId); break;
    case 30: value = cache->getPlayerKey(index, PQK_isAIPlayer); break;
    default:
        BF_ASSERT(false); // [CHOSEN, not recovered] guessed assertion condition
        qr2_buffer_addA(outbuf, ""); // [CHOSEN, not recovered] guessed call in default case
        return;
    }
    if (value)
        qr2_buffer_addA(outbuf, value);
    else
        qr2_buffer_addA(outbuf, "");
}

void qr2_server_key_callback(int keyid, qr2_buffer_t outbuf, void*  ) // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:59242 */ {
    const char* value = 0;
    ServerQueryCache* cache = serverQueryCache;
    switch (keyid)
    {
    case 2: value = gamespy::g_gameName; break;
    case 1: value = cache->getServerKey(SQK_serverName); break;
    case 3: value = cache->getServerKey(SQK_buildNr); break;
    case 5: value = cache->getServerKey(SQK_currentMapId); break;
    case 7: value = cache->getServerKey(SQK_modName); break;
    case 6: value = cache->getServerKey(SQK_currentMapGameMode); break;
    case 8: value = cache->getServerKey(SQK_numberOfAllClients); break;
    case 10: value = cache->getServerKey(SQK_maxPlayers); break;
    case 11:
        value = (gameLogic->getGameStatus() == 3) ? "openwaiting" : "openplaying";
        break;
    case 19: value = cache->getServerKey(SQK_hasPassword); break;
    case 16: value = cache->getServerKey(SQK_timeLimit); break;
    case 17: value = cache->getServerKey(SQK_roundsPerMap); break;
    case 4: value = cache->getServerKey(SQK_serverPort); break;
    case 51: value = cache->getServerKey(SQK_hardcoded1); break;
    case 52: value = cache->getServerKey(SQK_isRanked); break;
    case 53: value = cache->getServerKey(SQK_hasPunkbuster); break;
    case 54: value = cache->getServerKey(SQK_os); break;
    case 55: value = cache->getServerKey(SQK_autoRecording); break;
    case 56: value = cache->getServerKey(SQK_demoIndexURL); break;
    case 57: value = cache->getServerKey(SQK_demoDownloadURL); break;
    case 58: value = cache->getServerKey(SQK_hasVoipServerInfo); break;
    case 59: value = cache->getServerKey(SQK_autoBalance); break;
    case 60: value = cache->getServerKey(SQK_friendlyFireEnabled); break;
    case 61: value = cache->getServerKey(SQK_punish); break;
    case 62: value = cache->getServerKey(SQK_startDelay); break;
    case 63: value = cache->getServerKey(SQK_spawnTime); break;
    case 64: value = cache->getServerKey(SQK_sponsorText); break;
    case 65: value = cache->getServerKey(SQK_sponsorLogoURL); break;
    case 76: value = cache->getServerKey(SQK_communityLogoURL); break;
    case 66: value = cache->getServerKey(SQK_scoreLimit); break;
    case 67: value = cache->getServerKey(SQK_ticketRatio); break;
    case 68: value = cache->getServerKey(SQK_teamRatioPercent); break;
    case 69: value = cache->getServerKey(SQK_teamName1); break;
    case 70: value = cache->getServerKey(SQK_teamName2); break;
    case 71: value = cache->getServerKey(SQK_hasBots); break;
    case 72: value = cache->getServerKey(SQK_useContentChecking); break;
    case 73: value = cache->getServerKey(SQK_currentMapSize); break;
    case 74: value = cache->getServerKey(SQK_useGlobalUnlocks); break;
    case 75:


        value = formatString("%f", bf2Engine->getAverageFPS()).c_str();
        break;
    case 77: value = cache->getServerKey(SQK_usesPlasma); break;
    case 78: value = cache->getServerKey(SQK_numReservedSlots); break;
    case 79: value = cache->getServerKey(SQK_coopBotRatio); break;
    case 80: value = cache->getServerKey(SQK_coopBotCount); break;
    case 81: value = cache->getServerKey(SQK_coopBotDifficulty); break;
    case 82: value = cache->getServerKey(SQK_noVehicles); break;
    default:
        BF_ASSERT(false);
        break;
    }
    if (value)
        qr2_buffer_addA(outbuf, value);
    else
        qr2_buffer_addA(outbuf, "");
}

int qr2_count_callback(qr2_key_type keytype, void*  )
{
    unsigned char scratch[336];
    ServerQueryCache* cache = serverQueryCache;
    switch (keytype)
    {
    case key_player:
        return cache->getNumPlayers();
    case key_team:
        return 2;
    default:
        return -1;
    }
}

void qr2_add_error_callback(qr2_error_t error, gsi_char* errmsg, void*  )
{
    BF_ASSERT(error != e_qrnoerror);
    if (error == e_qrconnerror)
    {
        Debug(DEBUGTYPE_8, "Game/MatchMaking/Server/GameSpyBackend.cpp", 196).getStream()
            << "GameSpy query failed: Please check your firewall configuration.";
    }
    else
    {
        Debug(DEBUGTYPE_8, "Game/MatchMaking/Server/GameSpyBackend.cpp", 201).getStream()
            << "dep: gamespy QR2 failed: add_error_cb: " << static_cast<int>(error)
            << ": " << (errmsg ? errmsg : "(unknown)");
    }
}

void qr2_key_list_callback(qr2_key_type keytype, qr2_keybuffer_t keybuffer, void*  ) // [CHOSEN, not recovered] position in file chosen by register state
{
    if (keytype == key_server)
    {
        qr2_keybuffer_add(keybuffer, 1);
        qr2_keybuffer_add(keybuffer, 2);
        qr2_keybuffer_add(keybuffer, 3);
        qr2_keybuffer_add(keybuffer, 5);
        qr2_keybuffer_add(keybuffer, 6);
        qr2_keybuffer_add(keybuffer, 7);
        qr2_keybuffer_add(keybuffer, 8);
        qr2_keybuffer_add(keybuffer, 10);
        qr2_keybuffer_add(keybuffer, 11);
        qr2_keybuffer_add(keybuffer, 19);
        qr2_keybuffer_add(keybuffer, 16);
        qr2_keybuffer_add(keybuffer, 17);
        qr2_keybuffer_add(keybuffer, 4);
        qr2_keybuffer_add(keybuffer, 51);
        qr2_keybuffer_add(keybuffer, 52);
        qr2_keybuffer_add(keybuffer, 53);
        qr2_keybuffer_add(keybuffer, 54);
        qr2_keybuffer_add(keybuffer, 55);
        qr2_keybuffer_add(keybuffer, 56);
        qr2_keybuffer_add(keybuffer, 57);
        qr2_keybuffer_add(keybuffer, 58);
        qr2_keybuffer_add(keybuffer, 59);
        qr2_keybuffer_add(keybuffer, 60);
        qr2_keybuffer_add(keybuffer, 61);
        qr2_keybuffer_add(keybuffer, 62);
        qr2_keybuffer_add(keybuffer, 63);
        qr2_keybuffer_add(keybuffer, 64);
        qr2_keybuffer_add(keybuffer, 65);
        qr2_keybuffer_add(keybuffer, 76);
        qr2_keybuffer_add(keybuffer, 66);
        qr2_keybuffer_add(keybuffer, 67);
        qr2_keybuffer_add(keybuffer, 68);
        qr2_keybuffer_add(keybuffer, 69);
        qr2_keybuffer_add(keybuffer, 70);
        qr2_keybuffer_add(keybuffer, 71);
        qr2_keybuffer_add(keybuffer, 72);
        qr2_keybuffer_add(keybuffer, 73);
        qr2_keybuffer_add(keybuffer, 74);
        qr2_keybuffer_add(keybuffer, 75);
        qr2_keybuffer_add(keybuffer, 77);
        qr2_keybuffer_add(keybuffer, 78);
        qr2_keybuffer_add(keybuffer, 79);
        qr2_keybuffer_add(keybuffer, 80);
        qr2_keybuffer_add(keybuffer, 81);
        qr2_keybuffer_add(keybuffer, 82);
    }
    if (keytype == key_player)
    {
        qr2_keybuffer_add(keybuffer, 21);
        qr2_keybuffer_add(keybuffer, 22);
        qr2_keybuffer_add(keybuffer, 24);
        qr2_keybuffer_add(keybuffer, 25);
        qr2_keybuffer_add(keybuffer, 26);
        qr2_keybuffer_add(keybuffer, 27);
        qr2_keybuffer_add(keybuffer, 23);
        qr2_keybuffer_add(keybuffer, 30);
    }
    if (keytype == key_team)
    {
        qr2_keybuffer_add(keybuffer, 28);
        qr2_keybuffer_add(keybuffer, 29);
    }
}

 
void GameSpyBackend::registerKeys()
/* RECON: different 33:32858 */ {
    static bool regged = false;
    if (regged)
        return;
    qr2_register_keyA(51, "bf2_dedicated");       qr2_register_keyA(52, "bf2_ranked");
    qr2_register_keyA(53, "bf2_anticheat");       qr2_register_keyA(54, "bf2_os");
    qr2_register_keyA(55, "bf2_autorec");         qr2_register_keyA(56, "bf2_d_idx");
    qr2_register_keyA(57, "bf2_d_dl");            qr2_register_keyA(58, "bf2_voip");
    qr2_register_keyA(59, "bf2_autobalanced");    qr2_register_keyA(60, "bf2_friendlyfire");
    qr2_register_keyA(61, "bf2_tkmode");          qr2_register_keyA(62, "bf2_startdelay");
    qr2_register_keyA(63, "bf2_spawntime");       qr2_register_keyA(64, "bf2_sponsortext");
    qr2_register_keyA(65, "bf2_sponsorlogo_url"); qr2_register_keyA(66, "bf2_scorelimit");
    qr2_register_keyA(67, "bf2_ticketratio");     qr2_register_keyA(68, "bf2_teamratio");
    qr2_register_keyA(79, "bf2_coopbotratio");    qr2_register_keyA(80, "bf2_coopbotcount");
    qr2_register_keyA(81, "bf2_coopbotdiff");     qr2_register_keyA(82, "bf2_novehicles");
    qr2_register_keyA(69, "bf2_team1");           qr2_register_keyA(70, "bf2_team2");
    qr2_register_keyA(71, "bf2_bots");            qr2_register_keyA(72, "bf2_pure");
    qr2_register_keyA(73, "bf2_mapsize");         qr2_register_keyA(74, "bf2_globalunlocks");
    qr2_register_keyA(75, "bf2_fps");             qr2_register_keyA(76, "bf2_communitylogo_url");
    qr2_register_keyA(77, "bf2_plasma");          qr2_register_keyA(78, "bf2_reservedslots");
    regged = true;
}

#if !defined(_WIN32)
 
 
 
 
 
 
 
 
 
 
namespace { int s_lanListener = -1; }    

static void openLanBroadcastListener(qr2_t qr2)
/* RECON: unverified */ {
    sockaddr_in bound;
    socklen_t boundLen = sizeof(bound);
    if (getsockname(qr2->hbsock, reinterpret_cast<sockaddr*>(&bound), &boundLen) != 0
        || bound.sin_addr.s_addr == htonl(INADDR_ANY))
        return;    

     
     
    int on = 1;
    setsockopt(qr2->hbsock, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0)
        return;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    sockaddr_in any;
    std::memset(&any, 0, sizeof(any));
    any.sin_family = AF_INET;
    any.sin_addr.s_addr = htonl(INADDR_ANY);
    any.sin_port = bound.sin_port;
    if (bind(s, reinterpret_cast<sockaddr*>(&any), sizeof(any)) != 0
        || fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK) != 0)
    {
        std::fprintf(stderr, "GameSpy: LAN broadcast listener on port %d failed (%s); "
                     "LAN clients will not list this server\n", ntohs(bound.sin_port), std::strerror(errno));
        close(s);
        return;
    }
    s_lanListener = s;
}

static void pollLanBroadcastListener(qr2_t qr2)
/* RECON: unverified */ {
    if (s_lanListener < 0)
        return;
    char data[256];    
    for (;;)
    {
        sockaddr_in from;
        socklen_t fromLen = sizeof(from);
        ssize_t n = recvfrom(s_lanListener, data, sizeof(data) - 1, 0,
                             reinterpret_cast<sockaddr*>(&from), &fromLen);
        if (n < 0)
            break;    
        data[n] = '\0';
        qr2_parse_queryA(qr2, data, static_cast<int>(n), reinterpret_cast<sockaddr*>(&from));
    }
}

static void closeLanBroadcastListener()
/* RECON: unverified */ {
    if (s_lanListener >= 0)
        close(s_lanListener);
    s_lanListener = -1;
}
#endif

 
MMBackend::~MMBackend()
{
}

GameSpyBackend::GameSpyBackend(MatchMakingServer::Server* mmServer)
    : m_isInitialized(0)
    , m_matchmakingSv(mmServer)
    , m_qr2(0)
    , m_gameSpyPort(serverSettings->m_gameSpyPort)
    , m_gameSpyIP(serverSettings->m_interfaceIP)
    , m_allowNATNegotiation(serverSettings->m_allowNATNegotiation)
    , m_cdkAuth(mmServer->internetServer)
/* RECON: unverified */ {
     
     
    GSIStartAvailableCheckA(gamespy::g_gameName);
    GSIACResult avail;
    while ((avail = GSIAvailableCheckThink()) == GSIACWaiting)
        msleep(100);
    if (avail != GSIACAvailable)
        return;

    const char* ip = m_gameSpyIP.length() ? m_gameSpyIP.c_str() : 0;
    qr2_error_t err = qr2_initA(reinterpret_cast<qr2_t*>(&m_qr2), ip, m_gameSpyPort,
                                gamespy::g_gameName, gamespy::getSecretKey(),
                                m_matchmakingSv->internetServer, m_allowNATNegotiation,
                                &qr2_server_key_callback,
                                &qr2_player_team_key_callback, &qr2_player_team_key_callback,
                                &qr2_key_list_callback, &qr2_count_callback, &qr2_add_error_callback,
                                this);
    if (err)
        return;
    registerKeys();
    if (gcd_init_qr2(reinterpret_cast<qr2_t>(m_qr2), gamespy::g_gameID))
        return;
    if (gcd_init_qr2(reinterpret_cast<qr2_t>(m_qr2), gamespy::g_XPackGameID))
        return;
    m_isInitialized = 1;
#if !defined(_WIN32)
    openLanBroadcastListener(reinterpret_cast<qr2_t>(m_qr2));
#endif
}

 
GameSpyBackend::~GameSpyBackend()
{
    if (m_isInitialized)
        shutdown();
     
}

void GameSpyBackend::shutdown()
{
    gcd_shutdown();
    qr2_shutdown(reinterpret_cast<qr2_t>(m_qr2));
    m_isInitialized = 0;
}

bool GameSpyBackend::isInitialized() const
{
    return m_isInitialized;
}

 
const char* GameSpyBackend::getName() const { return "gs_qr2"; }

GameSpyCDKeyAuthenticator* GameSpyBackend::getAuthenticator()
{
    return &m_cdkAuth;
}

void GameSpyBackend::update()    
{
    if (m_isInitialized && m_qr2)
    {
        qr2_think(reinterpret_cast<qr2_t>(m_qr2));
    }
}

}  
}  
