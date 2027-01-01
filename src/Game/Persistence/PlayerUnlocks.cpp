/* RECON: partial 33:2904 */ #line 1 "Game/Persistence/PlayerUnlocks.cpp"
 
#include <iostream>
#include "PlayerUnlocks.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../GameLogic/ServerGameLogic.h"
#include "../IGameLogic.h"
#include "../Python/PythonHost.h"
#include "../Python/PyRef.h"
#include <cstdlib>
#include <map>
#include <set>
namespace dice { namespace hfe {
namespace python {
template <class A, class B, class C>
PyRef buildArgs(const A& a, const B& b, const C& c);
}
namespace {
 
int getStatus(std::string status)
/* RECON: unverified */ {
    if (status == "n") return 0;
    if (status == "s") return 1;
    return 2;
}
}
 
int unlockItems[14] = {11,22,33,44,55,66,77,88,99,111,222,333,444,555};
int unlockKits[14] = {0,1,2,3,4,5,6,1,2,3,4,5,0,6};

PlayerUnlocks::PlayerUnlocks()
    : m_refCount(1), m_unlocks(0), m_cache(0),
      m_asynchronous(false), m_profileId(0), m_cacheMode(false) {}
PlayerUnlocks::~PlayerUnlocks() {}
 
void PlayerUnlocks::addRef() { ++m_refCount; }
int PlayerUnlocks::getRef() { return m_refCount; }
int PlayerUnlocks::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* PlayerUnlocks::queryInterface(unsigned int iid) const
{
    return iid == IID_IBase ? (void*)this :
        iid == IID_IPlayerUnlocks ? (void*)this : 0;
}
static int stub_7(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; } IBase* PlayerUnlocks::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    PlayerUnlocks* object = new PlayerUnlocks();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}

bool PlayerUnlocks::getUnlocks(int profileId, bool asynchronous, std::vector<int>& unlocks)
/* RECON: different 33:60087 */ {
    if (!profileId)
    {
#ifndef _WIN32
         
        if (asynchronous) delete this;
#endif
        return false;
    }
    m_cacheMode = false;
    m_asynchronous = asynchronous;
    m_profileId = profileId;
    m_unlocks = asynchronous ? new std::vector<int> : &unlocks;
    m_unlocks->clear();
    if (isUpdating()) cancel();
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getunlocksinfo.aspx?pid=";
    url += formatString("%d", profileId);
    return get(url, asynchronous);
}
 
void PlayerUnlocks::onGetComplete(const std::string& response)
/* RECON: different 33:48252 */ {
    HTTPRequest::onGetComplete(response);
    int metadata[2];
    m_parser.parse(response, KeyParser::Unlocks, metadata);
    if (m_parser.getNumKeyMaps())
    {
        if (m_cacheMode)
        {
            for (unsigned int i = 0; i < m_parser.getNumKeyMaps(); ++i)
            {
                KeyMap* map = m_parser.getKeyMap(i);
                Item item;
                item.id = std::atoi(map->getKey(0)->value.c_str());
                item.status = getStatus(map->getKey(1)->value);
                m_cache->items.push_back(item);
            }
            m_cache->available = metadata[0];
            m_cache->selected = metadata[1];
        }
        else
        {
            for (unsigned int i = 0; i < m_parser.getNumKeyMaps(); ++i)
            {
                KeyMap* map = m_parser.getKeyMap(i);
                const int id = std::atoi(map->getKey(0)->value.c_str());
                const int status = getStatus(map->getKey(1)->value);
                if (status == 1)
                    m_unlocks->push_back(id);
            }
        }
    }
    if (m_asynchronous && !m_cacheMode)
    {
        world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_profileId);
        python::PyRef args = python::buildArgs(1, player, *m_unlocks);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(18), args.get());
         
        player = world::playerManager->getPlayerFromProfileId(m_profileId);
        setPlayerUnlocks(player, m_unlocks);
        m_profileId = 0;
        if (m_asynchronous)
            delete m_unlocks;
    }
}

void PlayerUnlocks::setPlayerUnlocks(world::IPlayer* player, std::vector<int>* unlocks)
/* RECON: different 33:24974 */ {
    if (!player) return;
    std::map<int, int> kits[2];
    std::set<int> selected;
    for (std::vector<int>::const_iterator it = unlocks->begin(); it != unlocks->end(); ++it)
        selected.insert(*it);
    int i;
    for (i = 0; i < 14; ++i)
    {
        kits[0][unlockKits[i]] = 0;
        kits[1][unlockKits[i]] = 0;
    }
    for (i = 0; i < 14; ++i)
    {
        if (selected.find(unlockItems[i]) != selected.end())
        {
            ++kits[0][unlockKits[i]];
            ++kits[1][unlockKits[i]];
        }
    }
    static_cast<ServerGameLogic*>(gameLogic)->setUnlocks(player, kits);
}
 
namespace python {
inline PyRef::~PyRef() { Py_XDECREF(m_obj); }
}

void PlayerUnlocks::onGetFailure(const std::string& error)
/* RECON: different 33:55205 */ {
    HTTPRequest::onGetFailure(error);
    world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_profileId);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(18),
        python::buildArgs<int, world::IPlayer*, std::string>(0, player, error).get());
    if (m_asynchronous)
        delete m_unlocks;
}
 
void PlayerUnlocks::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
void PlayerUnlocks::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }
bool PlayerUnlocks::getUnlocks(int profileId, UnlockCache& cache)
/* RECON: different 33:26262 */ {
    m_asynchronous = false;
    m_cache = &cache;
    cache.items.clear();
    if (isUpdating()) cancel();
    m_cacheMode = true;
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getunlocksinfo.aspx?pid=";
    url += formatString("%d", profileId);
    char buffer[260];  // [CHOSEN, not recovered] unused buffer for stack size
    if (!get(url, false))
        return false;
    return true;
}
 
bool PlayerUnlocks::setUnlocks(int profileId, int unlock)
/* RECON: different 33:34622 */ {
    if (isUpdating()) cancel();
    m_parser.clear();
    std::string url = getGameSpyUrl() + "selectunlock.aspx?pid=";
    url += formatString("%d", profileId);
    url += formatString("&id=%d", unlock);
    return post(url, "", false);
}
} }
