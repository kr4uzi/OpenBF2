/* RECON: partial 33:2880 */ #line 1 "Game/Persistence/PlayerAwards.cpp"
 
#include <iostream>
#include "PlayerAwards.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../IGame.h"
#include "../IGameServer.h"
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../Python/PythonHost.h"
#include "../Python/PyRef.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
namespace dice { namespace hfe {
namespace python {
inline PyRef::~PyRef() /* RECON: unverified */ { Py_XDECREF(m_obj); }  // [CHOSEN, not recovered] local inline copy of the destructor

template<class A, class B, class C>
PyRef buildArgs(const A& a, const B& b, const C& c);
}
 
struct AscendingPrioritySort {
    bool operator()(const IPlayerAwards::Award& a, const IPlayerAwards::Award& b) const
    /* RECON: unverified */ { return a.priority > b.priority; }
};
struct AscendingDateSort {
    bool operator()(const IPlayerAwards::Award& a, const IPlayerAwards::Award& b) const
    /* RECON: unverified */ { return a.when > b.when; }
};
struct DescendingDateSort {
    bool operator()(const IPlayerAwards::Award& a, const IPlayerAwards::Award& b) const
    /* RECON: unverified */ { return a.when < b.when; }
};
PlayerAwards::PlayerAwards()
    : m_refCount(1), m_result(0), m_notifyPython(false), m_profileId(0) {}
PlayerAwards::~PlayerAwards() {}  
 
IBase* PlayerAwards::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    PlayerAwards* object = new PlayerAwards();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
void PlayerAwards::addRef() { ++m_refCount; }
int PlayerAwards::getRef() { return m_refCount; }
int PlayerAwards::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* PlayerAwards::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase) return const_cast<PlayerAwards*>(this);
    return iid == IID_IPlayerAwards ? const_cast<PlayerAwards*>(this) : 0;
}
 
bool PlayerAwards::getAwards(int profileId, AwardList* output, bool asynchronous, bool notifyPython)
/* RECON: different 33:57320 */ {
    if (!profileId) return false;
    m_notifyPython = notifyPython;
    m_profileId = profileId;
    if (output)
    {
        output->profileId = profileId;
        output->awards.clear();
        m_result = output;
    }
    else
        m_result = new AwardList;
    m_parser.clear();
    if (isUpdating()) cancel();
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getawardsinfo.aspx?pid=";
    url += formatString("%d", profileId);
    return get(url, asynchronous);
}
void PlayerAwards::tick() { if (isUpdating()) update(); }
 
 
void PlayerAwards::onGetComplete(const std::string& response)
/* RECON: different 33:30602 */ {
    HTTPRequest::onGetComplete(response);
    m_parser.parse(response, KeyParser::Stats, 0);
    for (unsigned int i = 0; i < m_parser.getNumKeyMaps(); ++i)
    {
        Award award;
        award.id = std::atoi(m_parser.getKeyMap(i)->findKey("award")->value.c_str());
        award.level = std::atoi(m_parser.getKeyMap(i)->findKey("level")->value.c_str());
        award.when = std::atol(m_parser.getKeyMap(i)->findKey("when")->value.c_str());
        award.first = std::atol(m_parser.getKeyMap(i)->findKey("first")->value.c_str());
        if (!m_notifyPython)
            getAwardInfoEx(award);
        m_result->awards.push_back(award);
    }
#ifdef _WIN32
     
    _time32(&m_result->timestamp);
#else
    m_result->timestamp = static_cast<int32_t>(std::time(0));
#endif
    if (m_notifyPython)
    {
        IGameServer* server = game
            ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
        if (server)
            server->setCurrentPersistenceObject(static_cast<IPlayerAwards*>(this));
        std::vector<std::vector<int> > awards;
        for (std::vector<Award>::const_iterator it = m_result->awards.begin();
             it != m_result->awards.end(); ++it)
        {
            std::vector<int> entry;
            entry.push_back(it->id);
            entry.push_back(it->level);
            awards.push_back(entry);
        }
        world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_profileId);
        python::PyRef args = python::buildArgs(1, player, awards);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(20), args.get());
        delete m_result;
        m_profileId = 0;
    }
    else
        m_profileId = 0;
}
 
void PlayerAwards::onGetFailure(const std::string& error)
{
    HTTPRequest::onGetFailure(error);
    if (m_notifyPython)
    {
        python::PyRef args = python::buildArgs<int, world::IPlayer*, std::string>(
            0, world::playerManager->getPlayerFromProfileId(m_profileId), error);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(20), args.get());
    }
}
void PlayerAwards::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
void PlayerAwards::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }

 
static uint64_t getId(const IPlayerAwards::Award& award)
/* RECON: different 33:2884 */ {
    if (award.type != 1)
        return static_cast<uint32_t>(award.id);
    return (static_cast<uint64_t>(static_cast<uint32_t>(award.level)) << 32)
        | static_cast<uint32_t>(award.id);
}
void PlayerAwards::getAwardInfoEx(Award& award)
/* RECON: different 33:34190 */ {
    if (award.id > 3000000)
        award.type = 2;
    else if (award.id > 2000000)
        award.type = 0;
    else
        award.type = 1;

    uint64_t key = getId(award);
    std::map<uint64_t, Award>::const_iterator found = m_awards.find(key);
    if (found == m_awards.end())
        return;

    const Award& info = found->second;
    award.priority = info.priority;
    award.name = info.name;
    award.description = info.description;
}


IPlayerAwards::AwardList PlayerAwards::sortList(const AwardList& source)
{
    AwardList result;
    result.timestamp = source.timestamp;
    result.profileId = source.profileId;
    result.awards = source.awards;
    std::sort(result.awards.begin(), result.awards.end(), AscendingPrioritySort());
    return result;
}
IPlayerAwards::AwardList PlayerAwards::sortListDate(const AwardList& source, bool ascending)
{
    AwardList result;
    result.timestamp = source.timestamp;
    result.profileId = source.profileId;
    result.awards = source.awards;
    if (ascending)
        std::sort(result.awards.begin(), result.awards.end(), AscendingDateSort());
    else
        std::sort(result.awards.begin(), result.awards.end(), DescendingDateSort());
    return result;
}
void PlayerAwards::getAllAwards(AwardList& result)
{
    result.awards.clear();
    std::map<uint64_t, Award>::const_iterator it;
    for (it = m_awards.begin(); it != m_awards.end(); ++it)
        result.awards.push_back(it->second);
}


void PlayerAwards::addAward(int, int id, int level, int priority, std::string mod)
/* RECON: different 33:36978 */ {
    Award award;
    if (id > 3000000)
        award.type = 2;
    else if (id > 2000000)
        award.type = 0;
    else
        award.type = 1;
    award.id = id;
    award.level = level;
    award.priority = priority;
    award.mod = mod;
    std::string name, description;
    switch (award.type)
    {
    case 0:
        name = formatString("AWARD_NAME_%d", award.id);
        description = formatString("AWARD_DESCRIPTION_%d", award.id);
        break;
    case 1:
        name = formatString("AWARD_NAME_%d_%d", award.id, award.level);
        description = formatString("AWARD_DESCRIPTION_%d_%d", award.id, award.level);
        break;
    case 2:
        name = formatString("AWARD_NAME_%d", award.id);
        description = formatString("AWARD_DESCRIPTION_%d", award.id);
        break;
    }
    award.name = name;
    award.description = description;
    uint64_t key = getId(award);
    m_awards[key] = award;
}
bool PlayerAwards::matchModAward(int id, std::string mod)
{
    std::map<uint64_t, Award>::const_iterator it;
    for (it = m_awards.begin(); it != m_awards.end(); ++it)
        if (id == it->second.id && compareIgnoreCase(it->second.mod.c_str(), mod.c_str()) == 0)
            return true;
    return false;
}
} }
static int stub_end(int*) /* RECON: stub 33:2887 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
