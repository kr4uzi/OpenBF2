/* RECON: partial 33:2862 */ #line 1 "Game/Persistence/GSServerSideNameValidation.cpp"
 
 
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
GSServerSideNameValidation::~GSServerSideNameValidation() /* RECON: different 33:16718 33:51694 33:66472 */ {}
void GSServerSideNameValidation::addRef() { ++m_refCount; }
int GSServerSideNameValidation::getRef() { return m_refCount; }
int GSServerSideNameValidation::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* GSServerSideNameValidation::queryInterface(unsigned int iid) const
/* RECON: different 33:34558 */ {
    return iid == IID_IBase || iid == IID_IGSServerSideNameValidation
        ? const_cast<GSServerSideNameValidation*>(this) : 0;
}
bool GSServerSideNameValidation::validateSoldierName(const std::string& nick,
    const std::string& clanTag, int profileId, const std::string& auth,
    int connectionId, GameServer* server)
/* RECON: different 33:46686 */ {
    if (nick.empty() || !profileId || auth.empty() || connectionId < 0 || !server
        || outstandingRequests >= 200)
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
    std::stringstream url;
    url << getGameSpyUrl() << "VerifyPlayer.aspx" << "?auth=" << auth
        << "&SoldierNick=" << nick << "&pid=" << profileId;
    m_requestTime = g_system->getWallClockTime();
    if (!get(url.str(), true)) return false;
    ++outstandingRequests;
    return true;
}
int GSServerSideNameValidation::getNumKeyMaps() { return m_parser.getNumKeyMaps(); }
int GSServerSideNameValidation::getNumKeys()
/* RECON: different 33:62146 */ {
    if (!getNumKeyMaps()) return 0;
    return getKeyMap(0)->getNumKeys();
}
KeyMap* GSServerSideNameValidation::getKeyMap(unsigned int index) { return m_parser.getKeyMap(index); }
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
std::string GSServerSideNameValidation::getKeyValue(unsigned int index, const std::string& name)
/* RECON: different 33:66096 */ {
    KeyMap* map = getKeyMap(index);
    if (map && map->findKey(name)) return map->findKey(name)->value;
    return "";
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
/* RECON: unverified 33:20117 */ {
    HTTPRequest::onGetFailure(error);
    --outstandingRequests;
    if (outstandingRequests < 0) outstandingRequests = 0;
}
} }
/* RECON: missing 33:33236 dice::hfe::python::buildArgs */
