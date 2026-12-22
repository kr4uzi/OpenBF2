/* RECON: partial 33:2889 */ #line 1 "Game/Persistence/PlayerStats.cpp"
 
 
 

#include "PlayerStats.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../IGame.h"
#include "../IGameServer.h"
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../Python/PythonHost.h"
#include "../Python/PyRef.h"
#include <cassert>

namespace dice { namespace hfe {
PlayerStats::PlayerStats() : m_refCount(1), m_profileId(0) {}
PlayerStats::~PlayerStats() /* RECON: different 33:12166 33:15318 33:64273 */ {}
 
IBase* PlayerStats::create(unsigned int iid, IBase* outer)
/* RECON: different 33:12588 */ {
    if (outer) return 0;
    PlayerStats* object = new PlayerStats();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
void PlayerStats::addRef() { ++m_refCount; }
int PlayerStats::getRef() { return m_refCount; }
int PlayerStats::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining)
        delete this;
    return remaining;
}
void* PlayerStats::queryInterface(unsigned int iid) const
/* RECON: different 33:28159 */ {
    return iid == IID_IBase || iid == IID_IPlayerStats
        ? const_cast<PlayerStats*>(this) : 0;
}

bool PlayerStats::getStats(int profileId, const std::string& query,
                           bool asynchronous, bool notifyPython)
/* RECON: different 33:47204 */ {
    if (!profileId)
        return false;
    m_profileId = profileId;
    m_notifyPython = notifyPython;
    if (isUpdating())
        cancel();
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getplayerinfo.aspx?pid=";
    url += formatString("%d", profileId);
    url += query;
    if (!get(url, asynchronous))
    {
#ifndef _WIN32
         
        assert(false);
#endif
        return false;
    }
    return true;
}
 
void PlayerStats::tick() { if (isUpdating()) update(); }
int PlayerStats::getNumKeyMaps() { return m_parser.getNumKeyMaps(); }
int PlayerStats::getNumKeys()
{
    if (!getNumKeyMaps())
        return 0;
    return getKeyMap(0)->getNumKeys();
}
KeyMap* PlayerStats::getKeyMap(unsigned int index) { return m_parser.getKeyMap(index); }
 
bool PlayerStats::getKey(unsigned int mapIndex, int keyIndex,
                         std::string& key, std::string& value)
{
    KeyMap* map = getKeyMap(mapIndex);
    if (!map)
        return false;
    KeyMap::Key* entry = map->getKey(static_cast<unsigned int>(keyIndex));
    if (!entry)
        return false;
    key = entry->key;
    value = entry->value;
    return true;
}
 
std::string PlayerStats::getKeyValue(unsigned int mapIndex, const std::string& name)
/* RECON: different 33:59859 */ {
    KeyMap* map = getKeyMap(mapIndex);
    if (map && map->findKey(name))
        return map->findKey(name)->value;  
    return "";
}
 
void PlayerStats::onGetComplete(const std::string& response)
/* RECON: different 33:67402 */ {
    HTTPRequest::onGetComplete(response);
    m_parser.parse(response, KeyParser::Stats, 0);
    if (m_notifyPython)
    {
        IGameServer* server = game
            ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
        if (server)
            server->setCurrentPersistenceObject(static_cast<IPlayerStats*>(this));
        world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_profileId);
        python::PyRef args = python::buildArgs(1, player, response);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(19), args.get());
    }
    m_profileId = 0;
}
 
void PlayerStats::onGetFailure(const std::string& error)
/* RECON: different 33:31074 */ {
    HTTPRequest::onGetFailure(error);
    if (m_notifyPython)
    {
        world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_profileId);
        python::PyRef args = python::buildArgs(0, player, error);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(19), args.get());
    }
}
void PlayerStats::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
void PlayerStats::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }
} }
