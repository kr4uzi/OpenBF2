/* RECON: partial 33:2862 */ #line 1 "Game/Persistence/GSServerSideNameValidation.cpp"
 
#include <iostream>
#include "GSServerSideNameValidation.h"
#include "../../Core/Ids.h"
#include "../../Core/System.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../Objects/IPlayer.h"
#include "../Python/PythonHost.h"
#include "../Python/PyRef.h"
#include <cstdlib>
#include <sstream>
namespace dice { namespace hfe {
int GSServerSideNameValidation::outstandingRequests = 0;
GSServerSideNameValidation::GSServerSideNameValidation() : m_refCount(1) {}
GSServerSideNameValidation::~GSServerSideNameValidation() {}
bool GSServerSideNameValidation::validateSoldierName(const std::string& nick,
    const std::string& clanTag, int profileId, const std::string& auth,
    int connectionId, GameServer* server)
/* RECON: different 33:46686 */ {
    if (nick == "" || !profileId)
    {
        cancel();
        return false;
    }
    if (auth == "" || connectionId < 0 || !server || outstandingRequests >= 200)
    {
        cancel();
        return false;
    }
    if (isUpdating()) cancel();
    m_parser.clear();
    m_connectionId = connectionId;
    m_playerId = profileId;
    m_gsAuth = auth;
    m_soldierNick = nick;
    m_clanTag = clanTag;
    m_scratch = "";
    char text[48]; // [CHOSEN, not recovered] unused buffer for stack size
    if (false) std::cout << getGameSpyUrl(); // [CHOSEN, not recovered] invented dead statement
    std::stringstream url;
    if (false) // [CHOSEN, not recovered] invented dead block for stack size
    {
        std::stringstream debug;
        char line[16]; // [CHOSEN, not recovered] unused buffer for stack size
        debug << "validateSoldierName " << nick << " " << profileId;
        std::string message = debug.str();
    }
    url << getGameSpyUrl();
    url << "VerifyPlayer.aspx";
    url << "?auth=";
    url << auth;
    url << "&SoldierNick=";
    url << nick;
    url << "&pid=" << profileId;
    m_requestTime = g_system->getWallClockTime();
    if (!get(url.rdbuf()->str(), true)) return false;
    ++outstandingRequests;
    return true;
}
void GSServerSideNameValidation::onGetComplete(const std::string& response)
/* RECON: different 33:60188 */ {
    HTTPRequest::onGetComplete(response);
    --outstandingRequests;
    std::string metadata[4];  
    if (!m_parser.parse(response, KeyParser::Validation, metadata)) return;
    world::IPlayer* player = world::playerManager->getPlayerFromProfileId(m_playerId);
    if (!player) player = world::playerManager->getPlayerFromProfileId(std::atoi(metadata[0].c_str()));
    if (!player) return;
    if (metadata[3] != "Ok" && metadata[3] != "InvalidAuthProfileID")
    {
        if (metadata[3] == "InvalidReportedNick") player->setName(metadata[1]);
        else if (metadata[3] == "InvalidReportedProfileID")
        {
            player->setProfileId(std::atoi(metadata[0].c_str()));
            player->setName(metadata[1]);
        }
        else return;
    }
    python::PyRef args = python::buildArgs(metadata[1], m_soldierNick,
        std::atoi(metadata[0].c_str()), std::atoi(metadata[2].c_str()), player);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(40), args.get());
}
void GSServerSideNameValidation::onGetFailure(const std::string& error)
{
    HTTPRequest::onGetFailure(error);
    --outstandingRequests;
    if (outstandingRequests < 0) outstandingRequests = 0;
}
int GSServerSideNameValidation::getNumKeyMaps() { return m_parser.getNumKeyMaps(); }
int GSServerSideNameValidation::getNumKeys()
{
    if (!getNumKeyMaps()) return 0;
    return getKeyMap(0)->getNumKeys();
}
KeyMap* GSServerSideNameValidation::getKeyMap(unsigned int index) { return m_parser.getKeyMap(index); }
std::string GSServerSideNameValidation::getKeyValue(unsigned int index, const std::string& name)
{
    KeyMap* map = getKeyMap(index);
    if (!map) return "";
    KeyMap::Key* key = map->findKey(name);
    if (!key) return "";
    return map->findKey(name)->value;
}
bool GSServerSideNameValidation::getKey(unsigned int mapIndex, int keyIndex,
    std::string& key, std::string& value)
{
    KeyMap* map = getKeyMap(mapIndex);
    if (!map) return false;
    KeyMap::Key* entry = map->getKey(static_cast<unsigned int>(keyIndex));
    if (!entry) return false;
    key = entry->key;
    value = entry->value;
    return true;
}
void GSServerSideNameValidation::addRef() { ++m_refCount; }
int GSServerSideNameValidation::getRef() { return m_refCount; }
 
 
int GSServerSideNameValidation::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* GSServerSideNameValidation::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase) return const_cast<GSServerSideNameValidation*>(this);
    return iid == IID_IGSServerSideNameValidation
        ? const_cast<GSServerSideNameValidation*>(this) : 0;
}
} }
/* RECON: missing 33:33236 dice::hfe::python::buildArgs */
