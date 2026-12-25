/* RECON: partial 33:2945 */ #line 1 "Scene/Object/PlayerManager.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 
 
 
 

#if !defined(_MSC_VER)
#include "../../Platform/X87Compat.h"  
#endif

 
#if defined(_MSC_VER) && !defined(_M_IX86) && !DEDICATED && defined(BF2X87_CLIENT_FLOAT)
typedef float TeamBalanceReal;
#else
typedef long double TeamBalanceReal;
#endif
#include "PlayerManager.h"
#include "PlayerScoreData.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../../Core/Ids.h"      
#include "../../Core/StringUtil.h"           
#include "../../IO/File/File.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../Game/Objects/IPlayer.h"    
#include "../../Game/GameLogic/Player.h"   
#include "../../Game/Objects/Fx/PersistentExplosionEffectManager.h"    
#include "../../Game/SingletonServer.h"    
#include "../../Game/IGameLogic.h"         
#include "../../Game/IGame.h"
#include "../../Game/GameServer/ServerSettings.h"
#include "../../Game/Python/PythonHost.h"  
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {
namespace world {

extern CPersistentExplosionEffectManager* g_pPersistentExplosionEffectManager;

PlayerManager::PlayerManager()
    : m_refCount(1)
    , m_activePlayer(0)
    , m_players()
    , m_playersByScore()
    , m_playersByRank()
    , m_playerNames()                
    , m_playerClasses()
    , m_playersById()
    , m_inactivePlayers()
    , m_localHumanPlayer(0)
    , m_unknown4C(0)
/* RECON: different 33:17535 33:26350 */ {
     
    g_pPersistentExplosionEffectManager = new CPersistentExplosionEffectManager();
}

 
 
 
PlayerManager::~PlayerManager()
/* RECON: different 33:31797 33:36729 33:46246 */ {
    m_players.clear();
    m_playerNames.clear();

    delete g_pPersistentExplosionEffectManager;            
    g_pPersistentExplosionEffectManager = 0;
}

 

 
 
const std::list<IPlayer*>& PlayerManager::getPlayersInSquad(int team, int squad)
/* RECON: different 33:21725 */ {
    m_playersByScore.resize(0);
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team
            && player->getSquadId() == squad
            && !player->getIsCommander())
        {
            m_playersByScore.insert(m_playersByScore.end(), player);
        }
    }
    return m_playersByScore;
}

 
const std::list<IPlayer*>& PlayerManager::getTeamSquadLeaders(int team)
/* RECON: different 33:12128 */ {
    m_playersByScore.resize(0);
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getIsSquadLeader() && player->getTeam() == team)
            m_playersByScore.insert(m_playersByScore.end(), player);
    }
    return m_playersByScore;
}

 

 
 
int PlayerManager::getNrOfPlayersInSquad(int team, int squad)
/* RECON: different 33:22847 */ {
    int count = 0;
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team && player->getSquadId() == squad)
            ++count;
    }
    return count;
}

 
 
const std::list<IPlayer*>& PlayerManager::getInvitedPlayers(int team, int squad)
/* RECON: different 33:61980 */ {
    m_playersByScore.resize(0);
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team
            && player->getSquadId() != squad
            && player->getIsInvitedToSquad(squad))
        {
            m_playersByScore.insert(m_playersByScore.end(), player);
        }
    }
    return m_playersByScore;
}

 

 

 
 
 
static int stub_6(int*) /* RECON: stub 33:61980 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
int PlayerManager::getNrOfActiveSquads(int team)
{
    int count = 0;
    for (int squad = 1; squad <= 9; ++squad)
    {
        if (getNrOfPlayersInSquad(team, squad) >= 1)
            ++count;
    }
    return count;
}

 
 
 
const std::list<IPlayer*>& PlayerManager::getPlayersInSquadSortedByScore(int team, int squad)
{
    return sortByScore(getPlayersInSquad(team, squad));
}

const std::list<IPlayer*>& PlayerManager::getPlayersInSquadSortedByRank(int team, int squad)
{
    return sortByRank(getPlayersInSquad(team, squad));
}

 
 
const std::list<IPlayer*>& PlayerManager::sortByRank(std::list<IPlayer*> players)
/* RECON: different 33:62700 */ {
    m_playersByRank.resize(0);

    while (players.size() != m_playersByRank.size())
    {
        unsigned int bestRank = 0;
        int bestScore = -999999;
        int bestField08 = -999999;
        int bestField10 = 999999;
        double bestTimeConnected = 999999.0;
        IPlayer* bestPlayer = 0;

        for (std::list<IPlayer*>::iterator it = players.begin(); it != players.end(); ++it)
        {
            IPlayer* player = *it;
            bool alreadySorted = false;
            for (std::list<IPlayer*>::iterator sorted = m_playersByRank.begin();
                 sorted != m_playersByRank.end();
                 ++sorted)
            {
                if (*sorted == player)
                    alreadySorted = true;
            }

            if (alreadySorted)
                continue;

            bool choose = false;
            if (static_cast<unsigned int>(player->getScoreData()->m_rank) > bestRank)
            {
                choose = true;
            }
            else if (static_cast<unsigned int>(player->getScoreData()->m_rank) == bestRank)
            {
                if (player->getScoreData()->m_score > bestScore)
                {
                    choose = true;
                }
                else if (player->getScoreData()->m_score == bestScore)
                {
                    if (player->getScoreData()->m_field08 < bestField08)
                    {
                        choose = true;
                    }
                    else if (player->getScoreData()->m_field08 == bestField08)
                    {
                        if (player->getScoreData()->m_field10 < bestField10)
                        {
                            choose = true;
                        }
                        else if (player->getScoreData()->m_field10 == bestField10
                                 && player->getTimeConnected() > bestTimeConnected)
                        {
                            choose = true;
                        }
                    }
                }
            }

            if (choose)
            {
                bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                bestScore = player->getScoreData()->m_score;
                bestField08 = player->getScoreData()->m_field08;
                bestField10 = player->getScoreData()->m_field10;
                bestTimeConnected = player->getTimeConnected();
                bestPlayer = player;
            }
        }

        if (!bestPlayer)
            break;

        m_playersByRank.insert(m_playersByRank.end(), bestPlayer);
    }

    return m_playersByRank;
}

 
const std::list<IPlayer*>& PlayerManager::sortByScore(std::list<IPlayer*> players)
/* RECON: different 33:60934 */ {
    m_playersByRank.resize(0);

    while (players.size() != m_playersByRank.size())
    {
        int bestScore = -999999;
        int bestField08 = -999999;
        int bestField10 = 999999;
        double bestTimeConnected = 999999.0;
        IPlayer* bestPlayer = 0;

        for (std::list<IPlayer*>::iterator it = players.begin(); it != players.end(); ++it)
        {
            IPlayer* player = *it;
            bool alreadySorted = false;
            for (std::list<IPlayer*>::iterator sorted = m_playersByRank.begin();
                 sorted != m_playersByRank.end();
                 ++sorted)
            {
                if (*sorted == player)
                    alreadySorted = true;
            }

            if (alreadySorted)
                continue;

            bool choose = false;
            if (player->getScoreData()->m_score > bestScore)
            {
                choose = true;
            }
            else if (player->getScoreData()->m_score == bestScore)
            {
                if (player->getScoreData()->m_field08 > bestField08)
                {
                    choose = true;
                }
                else if (player->getScoreData()->m_field08 == bestField08)
                {
                    if (player->getScoreData()->m_field10 < bestField10)
                    {
                        choose = true;
                    }
                    else if (player->getScoreData()->m_field10 == bestField10
                             && player->getTimeConnected() > bestTimeConnected)
                    {
                        choose = true;
                    }
                }
            }

            if (choose)
            {
                bestScore = player->getScoreData()->m_score;
                bestField08 = player->getScoreData()->m_field08;
                bestField10 = player->getScoreData()->m_field10;
                bestTimeConnected = player->getTimeConnected();
                bestPlayer = player;
            }
        }

        if (!bestPlayer)
            break;

        m_playersByRank.insert(m_playersByRank.end(), bestPlayer);
    }

    return m_playersByRank;
}

static int stub_11(int*) /* RECON: stub 33:60934 */ { int a[40]; a[0] = 0; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; }  
const std::list<IPlayer*>& PlayerManager::getPlayers()
{
    return m_players;
}

 
const std::list<IPlayer*>& PlayerManager::getPlayersSortedByScore()
{
    return sortByScore(m_players);
}

 
const std::list<IPlayer*>& PlayerManager::getPlayersSortedByRank()
{
    return sortByRank(m_players);
}

 
const std::list<IPlayer*>& PlayerManager::getPlayers(int team)
/* RECON: different 33:15260 */ {
    m_playersByScore.resize(0);
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        if ((*it)->getTeam() == team)
            m_playersByScore.insert(m_playersByScore.end(), *it);
    }
    return m_playersByScore;
}

 
 
 
 
const std::list<IPlayer*>& PlayerManager::getPlayersSortedByScore(int team)
{
    return sortByScore(getPlayers(team));
}

 
 
const std::list<IPlayer*>& PlayerManager::getPlayersSortedByRank(int team)
{
    return sortByRank(getPlayers(team));
}

 
 
 
IPlayer* PlayerManager::getLocalHumanPlayer()
{
    return m_localHumanPlayer;
}

int PlayerManager::getNrOfPlayerInSquads(int team)
/* RECON: different 33:55955 */ {
    int count = 0;
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team && player->getSquadId() != 0)
            ++count;
    }
    return count;
}

void PlayerManager::addRef()
{
    ++m_refCount;
}

int PlayerManager::getRef()
{
    return m_refCount;
}

 
 
int PlayerManager::release()
{
     
    int remaining = m_refCount; --remaining; m_refCount = remaining;  

    if (remaining == 0)
        delete this;                     

    return remaining;                   
}

void* PlayerManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<PlayerManager*>(this);

    if (iid == IID_IPlayerManager)                               
        return const_cast<PlayerManager*>(this);

    return 0;
}

 
IPlayer* PlayerManager::getActivePlayer() const
{
    return m_activePlayer;
}

 
 
void PlayerManager::setActivePlayer(IPlayer* player)
{
    m_activePlayer = player;
}

 
 
 
class CPersistentExplosionEffectManager;
extern CPersistentExplosionEffectManager* g_pPersistentExplosionEffectManager;

 
void PlayerManager::addPlayer(IPlayer* player)
/* RECON: different 33:54980 */ {
     
    SingletonServer::m_iNametagManager->addTouchItem(player);

    m_players.insert(m_players.end(), player);
    m_playersById.insert(std::make_pair(player->getId(), player));

     
     
    const std::string& name = player->getName();
    const unsigned int bucket = m_playerNames.bucketOf(name);
    if (!m_playerNames.exists(name, bucket))
        m_playerNames.insert(name, player, bucket);

    setActivePlayer(player);                                     
}

 
 
void PlayerManager::removePlayer(IPlayer* player)
/* RECON: different 33:40933 */ {
    SingletonServer::m_iNametagManager->removeItem(0, player);        
    m_playerNames.remove(player->getName());
    m_players.remove(player);

    const int id = player->getId();
    std::map<int, IPlayer*>::iterator byId = m_playersById.find(id);
    if (byId != m_playersById.end())
        m_playersById.erase(byId);

    setActivePlayer(0);

    if (m_localHumanPlayer == player)
        m_localHumanPlayer = 0;
    if (m_players.empty())
        m_localHumanPlayer = 0;

    if (gameLogic->isServer())
        python::pythonHost()->removePlayer(player);
}

 
 
 
void PlayerManager::removePlayerId(int id)
/* RECON: different 33:68166 */ {
    std::map<int, IPlayer*>::iterator byId;
    byId = m_playersById.find(id);
    if (byId == m_playersById.end())
        return;
    m_playersById.erase(byId);
}

 
 
 
IPlayer* PlayerManager::setLocalHumanPlayer(int id)
{
    m_localHumanPlayer = getPlayerFromId(id);         
    if (m_localHumanPlayer)
        m_localHumanPlayer->updateClientSettings();
    return m_localHumanPlayer;
}

 
 
 
IPlayer* PlayerManager::getPlayerFromName(const std::string& name)
/* RECON: different 33:65721 */ {
    IPlayer* found = 0;
    m_playerNames.get(name, found);
    return found;
}

 
 
IPlayer* PlayerManager::getPlayerFromId(int id)
{
    std::map<int, IPlayer*>::iterator it;
    it = m_playersById.find(id);
    if (it == m_playersById.end())
        return 0;
    return it->second;
}

 
 
 
IPlayer* PlayerManager::createPlayer(unsigned int classId, const std::string& name, int playerId)
/* RECON: different 33:60483 */ {
    (void)classId;       

    if (playerId < 0)
    {
         
        int free = 0;
        while (getPlayerFromId(free))
            ++free;
    }
    else if (getPlayerFromId(playerId))
    {
        return 0;                                    
    }

    const unsigned int bucket = m_playerNames.bucketOf(name);
    if (m_playerNames.exists(name, bucket))
    {
        setActivePlayer(0);
        return 0;                                    
    }

     
    Player* player = new Player(playerId, world::g_pPersistentExplosionEffectManager);
    if (!player)
    {
        setActivePlayer(0);
        return 0;
    }

    player->setName(name);
    addPlayer(player);
    return player;
}

 
 
 
IPlayer* PlayerManager::createPlayer(const std::string& className, const std::string& name, int id)
{
    std::map<unsigned int, std::string>::const_iterator it;
    for (it = m_playerClasses.begin(); it != m_playerClasses.end(); ++it)
    {
        if (compareIgnoreCase(className.c_str(), it->second.c_str(),
                              static_cast<int>(className.size())) == 0)
            return createPlayer(it->first, name, id);
    }
    return 0;
}

 
 
bool PlayerManager::saveAllPlayers(const std::string& fileName)
/* RECON: different 33:30455 */ {
    io::File file;
    if (!file.open(fileName, static_cast<io::IFileSystem::FileMode>(0),
                    static_cast<io::IFileSystem::FileAccess>(2), 0))
        return false;

    std::list<IPlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
    {
        io::IConsoleSaveable* saveable = static_cast<io::IConsoleSaveable*>(
            (*it)->queryInterface(io::IID_IConsoleSaveable));
        if (saveable)
        {
            if (!saveable->makeScript(file.getStream()))
                return false;
        }
    }
    return true;
}

 
 
 
 
bool PlayerManager::deactivatePlayer(int id)
/* RECON: different 33:51128 */ {
    IPlayer* player = getPlayerFromId(id);
    if (!player)
        return false;

    std::list<IPlayer*>::iterator inList =
        std::find(m_players.begin(), m_players.end(), player);
    if (inList == m_players.end())
        return false;

    m_players.erase(inList);
    std::map<int, IPlayer*>::iterator byId = m_playersById.find(id);
    if (byId == m_playersById.end())
        return false;

    m_playersById.erase(byId);
    if (m_localHumanPlayer == player)
        m_localHumanPlayer = 0;
    return m_inactivePlayers.insert(std::make_pair(id, player)).second;
}

 
 
bool PlayerManager::reactivatePlayer(int id)
/* RECON: different 33:23149 */ {
    std::map<int, IPlayer*>::iterator inactive = m_inactivePlayers.find(id);
    if (inactive == m_inactivePlayers.end())
        return false;

    m_players.insert(m_players.end(), inactive->second);
    const int activeId = inactive->second->getId();
    m_playersById.insert(std::make_pair(activeId, inactive->second));
    m_inactivePlayers.erase(id);

     
     
     
    if (!inactive->second->getIsRemote() && !inactive->second->getIsAIPlayer())
        m_localHumanPlayer = inactive->second;
    return true;
}

 
bool PlayerManager::renamePlayer(IPlayer* player, std::string name)
/* RECON: different 33:22095 */ {
    if (getPlayerFromName(name))
        return false;                                

    if (!getPlayerFromName(player->getName()))
        return false;                                

    m_playerNames.remove(player->getName());         
    player->setName(name);                           

    const unsigned int bucket = m_playerNames.bucketOf(name);
    if (!m_playerNames.exists(name, bucket))
        m_playerNames.insert(name, player, bucket);

     
    SingletonServer::m_iNametagManager->addTouchItem(player);
    return true;
}

namespace {
 
bool isUint(const std::string& id)
/* RECON: unverified */ {
    const int length = static_cast<int>(id.size());
    for (int i = 0; i < length; ++i)
        if (id[i] < '0' || id[i] > '9')
            return false;
    return true;
}
}

 
IPlayer* PlayerManager::getNextPlayerFromId(int id)
/* RECON: different 33:40077 */ {
    std::map<int, IPlayer*>::iterator it = m_playersById.find(id);
    if (it == m_playersById.end())
        return 0;
    ++it;
    if (it != m_playersById.end())
        return it->second;
    if (!m_playersById.empty())
        return m_playersById.begin()->second;
    return 0;
}

 
int PlayerManager::getNrOfPlayerInTeam(int team)
/* RECON: different 33:59007 */ {
    int count = 0;
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it) {
        if ((*it)->getTeam() == team)
            ++count;
    }
    return count;
}

 
IPlayer* PlayerManager::getPlayerFromIdString(const std::string& id)
/* RECON: different 33:64786 */ {
    IPlayer* player = getPlayerFromName(id);
    if (player)
        return player;
    return isUint(id) ? getPlayerFromId(std::atoi(id.c_str())) : 0;
}

 
 
 
 
 
int PlayerManager::getTeamToAddPlayer(float team1Weight, float team2Weight)
/* RECON: different 33:61103 */ {
    int team1Count = 0;
    int team2Count = 0;
    int team1BotCount = 0;
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it) {
        IPlayer* player = *it;
        if (player->getTeam() == 1) {
            ++team1Count;
            if (player->getIsAIPlayer())
                ++team1BotCount;
        } else if (player->getTeam() == 2) {
            ++team2Count;
            player->getIsAIPlayer();  
        }
    }

#if defined(_WIN32)
    const int total = team1Count + team2Count;
    const TeamBalanceReal reciprocalWeightSum = TeamBalanceReal(1.0f) /
        (static_cast<TeamBalanceReal>(team1Weight) + team2Weight);
    const float target1 = static_cast<float>(team1Weight * reciprocalWeightSum);
    const float error1 = static_cast<float>(static_cast<TeamBalanceReal>(team1Count) / total - target1);
    const float team2AsFloat = static_cast<float>(team2Count);
    const float target2 = static_cast<float>(team2Weight * reciprocalWeightSum);
    const float error2 = static_cast<float>(static_cast<TeamBalanceReal>(team2AsFloat) / total - target2);
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
    const float team1AsFloat = static_cast<float>(team1Count);
    const float totalAsFloat = static_cast<float>(team1Count + team2Count);
    const float team2AsFloat = static_cast<float>(team2Count);
    const float fraction1 = static_cast<float>(team1AsFloat) / totalAsFloat;
    const float fraction2 = ((float)(static_cast<float>(team2AsFloat) / totalAsFloat));  
    const float extendedWeightSum = static_cast<float>(team1Weight) + team2Weight;
    const float extendedError1 = fraction1 - team1Weight / extendedWeightSum;
    const float extendedError2 = fraction2 - team2Weight / extendedWeightSum;
    const float weightSum = ((float)(extendedWeightSum));  
    const float error1 = ((float)(extendedError1));  
    const float error2 = ((float)(extendedError2));  
#else
    const float team1AsFloat = static_cast<float>(team1Count);
    const float totalAsFloat = static_cast<float>(team1Count + team2Count);
    const float team2AsFloat = static_cast<float>(team2Count);
    const long double fraction1 = static_cast<long double>(team1AsFloat) / totalAsFloat;
    const float fraction2 = static_cast<float>(static_cast<long double>(team2AsFloat) / totalAsFloat);
    const long double extendedWeightSum = static_cast<long double>(team1Weight) + team2Weight;
    const long double extendedError1 = fraction1 - team1Weight / extendedWeightSum;
    const long double extendedError2 = fraction2 - team2Weight / extendedWeightSum;
    const float weightSum = static_cast<float>(extendedWeightSum);
    const float error1 = static_cast<float>(extendedError1);
    const float error2 = static_cast<float>(extendedError2);
#endif
#endif

    std::string gameMode;
    if (game)
        gameMode = game->getCurrentMapGameMode();
    if (compareIgnoreCase(gameMode, std::string("gpm_coop")) == 0 && serverSettings) {
        const float desiredBotRatio = serverSettings->getCoopBotRatio();
#if defined(_WIN32)
        const float team1BotsAsFloat = static_cast<float>(team1BotCount);
        const int configuredBotCount = serverSettings->getCoopBotCount();
        const TeamBalanceReal actualBotRatio = static_cast<TeamBalanceReal>(team1BotsAsFloat) /
            configuredBotCount * TeamBalanceReal(100.0f);
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
        const int configuredBotCount = serverSettings->getCoopBotCount();
        const float team1BotsAsFloat = static_cast<float>(team1BotCount);
        const float configuredBotsAsFloat = static_cast<float>(configuredBotCount);
        const float actualBotRatio = static_cast<float>(team1BotsAsFloat) /
            configuredBotsAsFloat * float(100.0f);
#else
        const int configuredBotCount = serverSettings->getCoopBotCount();
        const float team1BotsAsFloat = static_cast<float>(team1BotCount);
        const float configuredBotsAsFloat = static_cast<float>(configuredBotCount);
        const long double actualBotRatio = static_cast<long double>(team1BotsAsFloat) /
            configuredBotsAsFloat * 100.0L;
#endif
#endif
         
        if (!(actualBotRatio >= desiredBotRatio))
            return 1;
        return 2;
    }

    if (error1 > error2)
        return 2;
    if (error2 > error1)
        return 1;

#if defined(_WIN32)
    const int firstTotal = team2Count + (team1Count + 1);
    const int secondTotal = (team2Count + 1) + team1Count;
    const TeamBalanceReal placement1 = std::fabs(
        (static_cast<TeamBalanceReal>(team1Count + 1) / firstTotal - target1) -
        (static_cast<TeamBalanceReal>(team2AsFloat) / firstTotal - target2));
    const TeamBalanceReal placement2 = std::fabs(
        (static_cast<TeamBalanceReal>(team1Count) / secondTotal - target1) -
        (static_cast<TeamBalanceReal>(team2Count + 1) / secondTotal - target2));
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
    const float target1 = static_cast<float>(team1Weight) / weightSum;
    const float target2 = static_cast<float>(team2Weight) / weightSum;
    const float firstTotal = static_cast<float>(team2Count + (team1Count + 1));
    const float secondTotal = static_cast<float>((team2Count + 1) + team1Count);
    const float placement1 = ((float)(fabsf((static_cast<float>(static_cast<float>(team1Count + 1)) / firstTotal - target1) -
        (static_cast<float>(team2AsFloat) / firstTotal - target2))));
    const float placement2 = ((float)(fabsf((static_cast<float>(team1AsFloat) / secondTotal - target1) -
        (static_cast<float>(static_cast<float>(team2Count + 1)) / secondTotal - target2))));
#else
    const long double target1 = static_cast<long double>(team1Weight) / weightSum;
    const long double target2 = static_cast<long double>(team2Weight) / weightSum;
    const float firstTotal = static_cast<float>(team2Count + (team1Count + 1));
    const float secondTotal = static_cast<float>((team2Count + 1) + team1Count);
    const float placement1 = static_cast<float>(std::fabs(
        (static_cast<long double>(static_cast<float>(team1Count + 1)) / firstTotal - target1) -
        (static_cast<long double>(team2AsFloat) / firstTotal - target2)));
    const float placement2 = static_cast<float>(std::fabs(
        (static_cast<long double>(team1AsFloat) / secondTotal - target1) -
        (static_cast<long double>(static_cast<float>(team2Count + 1)) / secondTotal - target2)));
#endif
#endif
    if (placement1 > placement2)
        return 2;
    if (placement2 > placement1)
        return 1;
    return (bf2crt::rand() & 1) + 1;
}

 
IPlayer* PlayerManager::setLocalHumanPlayer(IPlayer* player)
{
    if (player)
        player->updateClientSettings();

    m_localHumanPlayer = player;
    return player;
}

 
 
void PlayerManager::updatePlayers(float deltaTime)
{
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
        static_cast<Player*>(getPlayer(*it))->update(deltaTime);
}

 

 
 
 
void PlayerManager::registerPlayerClass(unsigned int classId, const std::string& className)
/* RECON: different 33:31840 */ {
    std::map<unsigned int, std::string>::iterator it = m_playerClasses.lower_bound(classId);

    if (it == m_playerClasses.end() || classId < it->first)
        it = m_playerClasses.insert(it, std::make_pair(classId, std::string()));

    it->second.assign(className);
}

 

 
void PlayerManager::getPlayerClasses(std::list<std::pair<unsigned int, std::string> >& out) const
/* RECON: different 33:45722 */ {
    for (std::map<unsigned int, std::string>::const_iterator it = m_playerClasses.begin();
         it != m_playerClasses.end();
         ++it)
    {
        out.insert(out.end(), std::make_pair(it->first, it->second));
    }
}

 

 
 

 
 
 
const std::string& PlayerManager::getClassNameFromPlayerClassID(unsigned int classId) const
/* RECON: different 33:34491 */ {
    static const std::string noClass("UnknownPlayerClass");

    std::map<unsigned int, std::string>::const_iterator it = m_playerClasses.find(classId);

    if (it != m_playerClasses.end())
        return it->second;

    return noClass;
}

 
 
int PlayerManager::getNumberOfHumanPlayers() const
/* RECON: different 33:18604 */ {
    int count = 0;
    for (std::list<IPlayer*>::const_iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (!player->getIsAIPlayer())                                                 
            ++count;
    }
    return count;
}


 
 
int PlayerManager::getNumberOfAliveHumanPlayers() const
{
    int count = 0;
    for (std::list<IPlayer*>::const_iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getIsConnected() && !player->getIsAIPlayer())                     
            ++count;
    }
    return count;
}

 
 
IPlayer* PlayerManager::getPlayerFromProfileId(int profileId)
{
    for (std::list<IPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getProfileId() == profileId)                                      
            return player;
    }
    return 0;
}

 
 
 
 
int PlayerManager::getNumberOfPlayers() const
{
    return static_cast<int>(m_players.size());
}

 
 
 
 
IBase* PlayerManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    PlayerManager* self = new PlayerManager();           
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

}  
}  
}  
/* RECON: missing 33:35026 dice::hfe::Hash */
/* RECON: missing 33:64141 dice::hfe::calcStringHashValueNoCase */
