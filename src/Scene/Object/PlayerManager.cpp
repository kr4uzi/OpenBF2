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
#include <strings.h>

#include "../../Core/Debug.h"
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

template <>
bool Hash<std::string, world::IPlayer*, StringHashNoCaseHashFunc>::exists(
    const std::string& name, unsigned int bucket) const;

// The table keeps the address of the hash functor it was constructed with.
template <>
inline Hash<std::string, world::IPlayer*, StringHashNoCaseHashFunc>::Hash(unsigned int maxSize)
/* RECON: unverified */ {
    const StringHashNoCaseHashFunc& hashFunc = StringHashNoCaseHashFunc();

    m_maxSize = maxSize;
    m_hashFunc = &hashFunc;

    m_buckets = new Node*[m_maxSize];
    for (unsigned int i = 0; i < m_maxSize; ++i)
        m_buckets[i] = 0;
}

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
{
    BF_ASSERT(!g_pPersistentExplosionEffectManager);
    g_pPersistentExplosionEffectManager = new CPersistentExplosionEffectManager();
}

 
 
 
PlayerManager::~PlayerManager()
{
    m_players.clear();
    m_playerNames.clear();
    m_playersById.clear();

    delete g_pPersistentExplosionEffectManager;            
    g_pPersistentExplosionEffectManager = 0;
}

 

 
 
const std::list<IPlayer*>& PlayerManager::getPlayersInSquad(int team, int squad)
/* RECON: different 33:21725 */ {
    {
        char debugText[336];
    }
    m_playersByScore.resize(0);
    std::list<IPlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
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
    {
        char debugText[320];
    }
    m_playersByScore.resize(0);
    std::list<IPlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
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
    {
        char debugText[320];
    }
    m_playersByScore.resize(0);
    for (std::list<IPlayer*>::const_iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team
            && player->getSquadId() != squad
            && player->getIsInvitedToSquad(squad))
        {
            m_playersByScore.push_back(player);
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

 
 
const std::list<IPlayer*>& PlayerManager::sortByRank(const std::list<IPlayer*> players)
{
    m_playersByRank.resize(0);

    while (players.size() != m_playersByRank.size())
    {
        std::list<IPlayer*>::const_iterator it;
        int bestScore = -999999;
        int bestField08 = -999999;
        int bestField10 = 999999;
        unsigned int bestRank = 0;
        double bestTimeConnected = 999999.0;
        IPlayer* bestPlayer = 0;

        for (it = players.begin(); it != players.end(); ++it)
        {
            IPlayer* player = *it;
            bool alreadySorted = false;
            std::list<IPlayer*>::iterator sorted;
            for (sorted = m_playersByRank.begin();
                 sorted != m_playersByRank.end();
                 ++sorted)
            {
                if (*sorted == player)
                    alreadySorted = true;
            }

            if (alreadySorted)
                continue;

            if (static_cast<unsigned int>(player->getScoreData()->m_rank) > bestRank)
            {
                bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                bestScore = player->getScoreData()->m_score;
                bestField08 = player->getScoreData()->m_field08;
                bestField10 = player->getScoreData()->m_field10;
                bestTimeConnected = player->getTimeConnected();
                bestPlayer = player;
            }
            else if (static_cast<unsigned int>(player->getScoreData()->m_rank) == bestRank)
            {
                if (player->getScoreData()->m_score > bestScore)
                {
                    bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                    bestScore = player->getScoreData()->m_score;
                    bestField08 = player->getScoreData()->m_field08;
                    bestField10 = player->getScoreData()->m_field10;
                    bestTimeConnected = player->getTimeConnected();
                    bestPlayer = player;
                }
                else if (player->getScoreData()->m_score == bestScore)
                {
                    if (player->getScoreData()->m_field08 < bestField08)
                    {
                        bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                        bestScore = player->getScoreData()->m_score;
                        bestField08 = player->getScoreData()->m_field08;
                        bestField10 = player->getScoreData()->m_field10;
                        bestTimeConnected = player->getTimeConnected();
                        bestPlayer = player;
                    }
                    else if (player->getScoreData()->m_field08 == bestField08)
                    {
                        if (player->getScoreData()->m_field10 < bestField10)
                        {
                            bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                            bestScore = player->getScoreData()->m_score;
                            bestField08 = player->getScoreData()->m_field08;
                            bestField10 = player->getScoreData()->m_field10;
                            bestTimeConnected = player->getTimeConnected();
                            bestPlayer = player;
                        }
                        else if (player->getScoreData()->m_field10 == bestField10
                                 && player->getTimeConnected() > bestTimeConnected)
                        {
                            bestRank = static_cast<unsigned int>(player->getScoreData()->m_rank);
                            bestScore = player->getScoreData()->m_score;
                            bestField08 = player->getScoreData()->m_field08;
                            bestField10 = player->getScoreData()->m_field10;
                            bestTimeConnected = player->getTimeConnected();
                            bestPlayer = player;
                        }
                    }
                }
            }
        }

        if (!bestPlayer)
            break;

        m_playersByRank.insert(m_playersByRank.end(), bestPlayer);
    }

    BF_ASSERT(m_playersByRank.size() == players.size()); // [CHOSEN, not recovered] guessed assertion condition
    return m_playersByRank;
}


const std::list<IPlayer*>& PlayerManager::sortByScore(const std::list<IPlayer*> players)
{
    m_playersByRank.resize(0);

    while (players.size() != m_playersByRank.size())
    {
        std::list<IPlayer*>::const_iterator it;
        int bestScore = -999999;
        int bestField08 = -999999;
        int bestField10 = 999999;
        double bestTimeConnected = 999999.0;
        IPlayer* bestPlayer = 0;

        for (it = players.begin(); it != players.end(); ++it)
        {
            IPlayer* player = *it;
            bool alreadySorted = false;
            std::list<IPlayer*>::iterator sorted;
            for (sorted = m_playersByRank.begin();
                 sorted != m_playersByRank.end();
                 ++sorted)
            {
                if (*sorted == player)
                    alreadySorted = true;
            }

            if (alreadySorted)
                continue;

            if (player->getScoreData()->m_score > bestScore)
            {
                bestScore = player->getScoreData()->m_score;
                bestField08 = player->getScoreData()->m_field08;
                bestField10 = player->getScoreData()->m_field10;
                bestTimeConnected = player->getTimeConnected();
                bestPlayer = player;
            }
            else if (player->getScoreData()->m_score == bestScore)
            {
                if (player->getScoreData()->m_field08 > bestField08)
                {
                    bestScore = player->getScoreData()->m_score;
                    bestField08 = player->getScoreData()->m_field08;
                    bestField10 = player->getScoreData()->m_field10;
                    bestTimeConnected = player->getTimeConnected();
                    bestPlayer = player;
                }
                else if (player->getScoreData()->m_field08 == bestField08)
                {
                    if (player->getScoreData()->m_field10 < bestField10)
                    {
                        bestScore = player->getScoreData()->m_score;
                        bestField08 = player->getScoreData()->m_field08;
                        bestField10 = player->getScoreData()->m_field10;
                        bestTimeConnected = player->getTimeConnected();
                        bestPlayer = player;
                    }
                    else if (player->getScoreData()->m_field10 == bestField10
                             && player->getTimeConnected() > bestTimeConnected)
                    {
                        bestScore = player->getScoreData()->m_score;
                        bestField08 = player->getScoreData()->m_field08;
                        bestField10 = player->getScoreData()->m_field10;
                        bestTimeConnected = player->getTimeConnected();
                        bestPlayer = player;
                    }
                }
            }
        }

        if (!bestPlayer)
            break;

        m_playersByRank.insert(m_playersByRank.end(), bestPlayer);
    }

    BF_ASSERT(m_playersByRank.size() == players.size());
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
    {
        char debugText[320];
    }
    m_playersByScore.resize(0);
    std::list<IPlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
    {
        IPlayer* player = *it;
        if (player->getTeam() == team)
            m_playersByScore.insert(m_playersByScore.end(), player);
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

namespace {
struct PlayerNameNode
{
    PlayerNameNode(const std::string& k, IPlayer* v, PlayerNameNode* n)
        : next(n), key(k), value(v) /* RECON: unverified */ {}
    PlayerNameNode* next;
    std::string key;
    IPlayer* value;
};

struct PlayerNameTable
{
    PlayerNameNode** buckets;
    unsigned int size;
};
}

 
void PlayerManager::addPlayer(IPlayer* player)
/* RECON: different 33:54980 */ {
     
    SingletonServer::m_iNametagManager->addTouchItem(player);

    m_players.push_back(player);
    m_playersById.insert(std::pair<int, IPlayer*>(player->getId(), player));

     
     
    const std::string& name = player->getName();
    PlayerNameTable* table = reinterpret_cast<PlayerNameTable*>(&m_playerNames);
    unsigned int bucket = calcStringHashValueNoCase(name) % table->size;
    PlayerNameNode* node;
    for (node = table->buckets[bucket]; node; node = node->next)
    {
        if (strcasecmp(node->key.c_str(), name.c_str()) == 0)
            break;
    }
    if (!node)
        table->buckets[bucket] = new PlayerNameNode(name, player, table->buckets[bucket]);

    setActivePlayer(player);                                     
}

 
 
void PlayerManager::removePlayer(IPlayer* player)
{
    typedef Hash<std::string, IPlayer*, StringHashNoCaseHashFunc> PlayerNames;

    {
        char debugText[336];
    }
    BF_ASSERT(player);
    SingletonServer::m_iNametagManager->removeItem(0, player);
    std::map<int, IPlayer*>::iterator byId;

    PlayerNames& names = m_playerNames;
    const std::string& name = player->getName();
    const unsigned int bucket = names.bucketOf(name);
    PlayerNames::Node* node = names.m_buckets[bucket];
    PlayerNames::Node* prev = 0;
    for (; node; node = node->next)
    {
        if (strcasecmp(node->key.c_str(), name.c_str()) == 0)
        {
            if (prev)
                prev->next = node->next;
            else
                names.m_buckets[bucket] = node->next;
            delete node;
            break;
        }
        prev = node;
    }

    m_players.remove(player);

    byId = m_playersById.find(player->getId());
    if (byId != m_playersById.end())
        m_playersById.erase(byId);

    setActivePlayer(0);

    if (player == m_localHumanPlayer)
        m_localHumanPlayer = 0;
    if (m_players.size() == 0)
        m_localHumanPlayer = 0;

    if (gameLogic->isServer())
        python::pythonHost()->removePlayer(player);
}

 
 
 
void PlayerManager::removePlayerId(int id)
{
    std::map<int, IPlayer*>::iterator byId = m_playersById.find(id);
    if (byId != m_playersById.end())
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
    {
        char debugText[320];
    }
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
        if (saveable && !saveable->makeScript(file.getStream()))
            return false;
    }
    return true;
}

 
 
 
 
bool PlayerManager::deactivatePlayer(int id)
{
    std::list<IPlayer*>::iterator inList;
    std::map<int, IPlayer*>::iterator byId;

    IPlayer* player = getPlayerFromId(id);
    if (!player)
        return false;

    inList = std::find(m_players.begin(), m_players.end(), player);
    if (inList == m_players.end())
        return false;

    m_players.erase(inList);
    byId = m_playersById.find(id);
    if (byId == m_playersById.end())
        return false;

    m_playersById.erase(byId);
    if (m_localHumanPlayer == player)
        m_localHumanPlayer = 0;
    return m_inactivePlayers.insert(std::make_pair(id, player)).second;
}

 
 
bool PlayerManager::reactivatePlayer(int id)
/* RECON: different 33:23149 */ {
    std::map<int, IPlayer*>::iterator inactive;
    inactive = m_inactivePlayers.find(id);
    if (inactive == m_inactivePlayers.end())
        return false;

    m_players.insert(m_players.end(), inactive->second);
    m_playersById.insert(std::make_pair(inactive->second->getId(), (*inactive).second));
    m_inactivePlayers.erase(id);

     
     
     
    if (!inactive->second->getIsRemote() && !inactive->second->getIsAIPlayer())
        m_localHumanPlayer = inactive->second;
    return true;
}

 
int PlayerManager::getTeamToAddPlayer(float team1Weight, float team2Weight) // [CHOSEN, not recovered] placement inferred from scratch registers
/* RECON: different 33:61103 */ {
    int team1Count = 0;
    int team2Count = 0;
    int team1BotCount = 0;
    for (std::list<IPlayer*>::const_iterator it = m_players.begin(); it != m_players.end(); ++it) { // [CHOSEN, not recovered] const iterator like other player counts
        IPlayer* player = *it; // [CHOSEN, not recovered] name for reused player pointer
        if (player->getTeam() == 1) {
            ++team1Count; // [CHOSEN, not recovered] prefix form of counter update
            if (player->getIsAIPlayer())
                ++team1BotCount; // [CHOSEN, not recovered] prefix form of counter update
        } else if (player->getTeam() == 2) {
            ++team2Count; // [CHOSEN, not recovered] prefix form of counter update
            player->getIsAIPlayer();
        }
    }

    float fraction1 = static_cast<float>(team1Count) / (team1Count + team2Count); // [CHOSEN, not recovered] float quotient with explicit numerator cast
    float fraction2 = static_cast<float>(team2Count) / (team1Count + team2Count); // [CHOSEN, not recovered] float quotient with explicit numerator cast
    const float weightSum = team1Weight + team2Weight; // [CHOSEN, not recovered] named sum shared by both weights
    float difference1 = fraction1 - team1Weight / weightSum; // [CHOSEN, not recovered] separate difference for each team
    float difference2 = fraction2 - team2Weight / weightSum; // [CHOSEN, not recovered] separate difference for each team

    std::string gameMode;
    if (game)
        gameMode = game->getCurrentMapGameMode();
    if (compareIgnoreCase(gameMode, std::string("gpm_coop")) == 0) { // [CHOSEN, not recovered] explicit temporary for string comparison
        if (serverSettings) { // [CHOSEN, not recovered] nested guard for settings access
            const float desiredBotRatio = serverSettings->getCoopBotRatio(); // [CHOSEN, not recovered] local for ratio across call
            const int configuredBotCount = serverSettings->getCoopBotCount(); // [CHOSEN, not recovered] local name for returned count
            const float actualBotRatio = static_cast<float>(team1BotCount) / // [CHOSEN, not recovered] float cast before percentage calculation
                configuredBotCount * 100.0f; // [CHOSEN, not recovered] percentage scale inferred from ratio

            if (!(actualBotRatio >= desiredBotRatio)) // [CHOSEN, not recovered] negated comparison preserves unordered case
                return 1;
            return 2;
        }
    }

    if (difference1 > difference2) // [CHOSEN, not recovered] separate tests for both directions
        return 2;
    if (difference2 > difference1) // [CHOSEN, not recovered] separate tests for both directions
        return 1;

    ++team1Count; // [CHOSEN, not recovered] prefix form of counter update
    float total = static_cast<float>(team1Count + team2Count); // [CHOSEN, not recovered] common denominator for player fractions
    fraction1 = team1Count / total; // [CHOSEN, not recovered] implicit float conversion of count
    fraction2 = team2Count / total; // [CHOSEN, not recovered] implicit float conversion of count
    total = team1Weight + team2Weight; // [CHOSEN, not recovered] reuse denominator for weight fractions
    difference1 = fraction1 - team1Weight / total; // [CHOSEN, not recovered] reuse each team difference
    difference2 = fraction2 - team2Weight / total; // [CHOSEN, not recovered] reuse each team difference
    const float placement1 = ::fabs(difference1 - difference2); // [CHOSEN, not recovered] global fabs with float result

    --team1Count; // [CHOSEN, not recovered] prefix form of counter update
    ++team2Count; // [CHOSEN, not recovered] prefix form of counter update
    total = static_cast<float>(team1Count + team2Count); // [CHOSEN, not recovered] common denominator for player fractions
    fraction1 = team1Count / total; // [CHOSEN, not recovered] implicit float conversion of count
    fraction2 = team2Count / total; // [CHOSEN, not recovered] implicit float conversion of count
    total = team1Weight + team2Weight; // [CHOSEN, not recovered] reuse denominator for weight fractions
    difference1 = fraction1 - team1Weight / total; // [CHOSEN, not recovered] reuse each team difference
    difference2 = fraction2 - team2Weight / total; // [CHOSEN, not recovered] reuse each team difference
    const float placement2 = ::fabs(difference1 - difference2); // [CHOSEN, not recovered] global fabs with float result
    if (placement1 > placement2) // [CHOSEN, not recovered] separate tests for both directions
        return 2;
    if (placement2 > placement1) // [CHOSEN, not recovered] separate tests for both directions
        return 1;
    return (bf2crt::rand() & 1) + 1; // [CHOSEN, not recovered] existing wrapper for library rand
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
{
    std::map<int, IPlayer*>::iterator it;
    it = m_playersById.find(id);
    if (it != m_playersById.end())
    {
        ++it;
        if (it == m_playersById.end())
        {
            if (!m_playersById.empty())
                return m_playersById.begin()->second;
        }
        else
            return it->second;
    }
    return 0;
}

 
int PlayerManager::getNrOfPlayerInTeam(int team)
/* RECON: different 33:59007 */ {
    int count = 0;
    std::list<IPlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it) {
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
{
    m_playerClasses[classId] = className;
}

 

 
void PlayerManager::getPlayerClasses(std::list<std::pair<unsigned int, std::string> >& out) const
{
    std::map<unsigned int, std::string>::const_iterator it;
    for (it = m_playerClasses.begin(); it != m_playerClasses.end(); ++it)
    {
        out.push_back(std::pair<unsigned int, std::string>(it->first, it->second));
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
{
    int count = 0;
    std::list<IPlayer*>::const_iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
    {
        if (!(*it)->getIsAIPlayer())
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
/* RECON: missing 33:15784 dice::hfe::Hash::remove */
/* RECON: missing 33:35026 dice::hfe::Hash::exists */
/* RECON: missing 33:64141 dice::hfe::calcStringHashValueNoCase */
