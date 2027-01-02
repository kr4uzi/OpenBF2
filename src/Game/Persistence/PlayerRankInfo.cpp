/* RECON: partial 33:2888 */ #line 1 "Game/Persistence/PlayerRankInfo.cpp"
 
#include "PlayerRankInfo.h" // [CHOSEN, not recovered] existing class header retained
#include "SimpleTokenizer.h"
#include "../../Core/Debug.h" // [CHOSEN, not recovered] header for inferred diagnostic
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h" // [CHOSEN, not recovered] existing formatString header retained
#include <cstdio> // [CHOSEN, not recovered] only for the invented dead block
#include <cstdlib> // [CHOSEN, not recovered] existing atoi header retained
#include <ctime> // [CHOSEN, not recovered] existing time header retained
namespace dice { namespace hfe {
PlayerRankInfo::PlayerRankInfo() : m_refCount(1) {}
PlayerRankInfo::~PlayerRankInfo() {}
void PlayerRankInfo::onGetComplete(const std::string& response) // [CHOSEN, not recovered] parameter name and function position inferred
{
    HTTPRequest::onGetComplete(response);
    if (m_notification) return;

    SimpleTokenizer tokens(response, "\t\n"); // [CHOSEN, not recovered] tokenizer name from existing reconstruction
    std::string token; // [CHOSEN, not recovered] token name from existing reconstruction
    tokens.next(token);
    if (token != "O")
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Invalid rank response " << response; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return;
    }

    bool hasData = false; // [CHOSEN, not recovered] flag name from existing reconstruction
    while (tokens.next(token)) // [CHOSEN, not recovered] outer loop scope inferred from cleanup
    {
        if (token == "H")
        {
            KeyMap map; // [CHOSEN, not recovered] map name from existing reconstruction
            m_parser.addKeyMap(map);
            while (tokens.next(token)) // [CHOSEN, not recovered] header loop exit inferred from cleanup
            {
                if (token == "D")
                {
                    hasData = true;
                    unsigned int index = 0; // [CHOSEN, not recovered] index name from existing reconstruction
                    while (tokens.next(token)) // [CHOSEN, not recovered] data loop exit inferred from cleanup
                    {
                        if (token == "D")
                        {
                            KeyMap next; // [CHOSEN, not recovered] new map name from existing reconstruction
                            KeyMap* first = getKeyMap(0); // [CHOSEN, not recovered] first map name from existing reconstruction
                            for (unsigned int i = 0; i < first->getNumKeys(); ++i) // [CHOSEN, not recovered] loop variable name from existing reconstruction
                            {
                                KeyMap::Key key; // [CHOSEN, not recovered] key name from existing reconstruction
                                key.key = first->getKey(i)->key;
                                key.value = ""; // [CHOSEN, not recovered] empty string inferred from strlen
                                next.addKey(key);
                            }
                            m_parser.addKeyMap(next);
                            index = 0;
                        }
                        else if (token == "$")
                            return; // [CHOSEN, not recovered] exit inferred from map cleanup
                        else
                        {
                            KeyMap::Key* key = m_parser.getKeyMap(m_parser.getNumKeyMaps() - 1)->getKey(index); // [CHOSEN, not recovered] key pointer name from existing reconstruction
                            BF_ASSERT(key); // [CHOSEN, not recovered] removed diagnostic, text guessed
                            if (key)
                            {
                                ++index;
                                key->value = token;
                            }
                        }
                    }
                }
                else if (token == "$")
                {
                    if (!hasData) m_parser.clear();
                    return; // [CHOSEN, not recovered] exit inferred from parser cleanup
                }
                else
                {
                    KeyMap::Key key; // [CHOSEN, not recovered] key name from existing reconstruction
                    key.key = token.c_str();
                    key.value = ""; // [CHOSEN, not recovered] empty string inferred from strlen
                    m_parser.getKeyMap(m_parser.getNumKeyMaps() - 1)->addKey(key);
                }
            }
            return; // [CHOSEN, not recovered] single map cleanup suggests return
        }
        else if (token == "$")
            return; // [CHOSEN, not recovered] exit inferred from token cleanup
    }
}
 
IBase* PlayerRankInfo::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    PlayerRankInfo* object = new PlayerRankInfo();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
void PlayerRankInfo::addRef() { ++m_refCount; }
int PlayerRankInfo::getRef() { return m_refCount; }
int PlayerRankInfo::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* PlayerRankInfo::queryInterface(unsigned int iid) const
{
    void* result = const_cast<PlayerRankInfo*>(this);
    if (iid == IID_IBase) return result;
    return iid == IID_IPlayerRankInfo ? result : 0;
}
bool PlayerRankInfo::getRankInfo(int profileId, RankInfo& info) // [CHOSEN, not recovered] parameter names and position retained
/* RECON: different 33:34146 */ {
    if (!profileId) return false; // [CHOSEN, not recovered] zero test spelling retained
    if (isUpdating()) cancel();
    m_notification = false;
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getrankinfo.aspx?pid="; // [CHOSEN, not recovered] URL name and construction syntax retained
    url += formatString("%d", profileId); // [CHOSEN, not recovered] append operator spelling retained
    if (!get(url, false) || !getNumKeyMaps()) // [CHOSEN, not recovered] shared failure branch inferred from cleanup
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Failed to get rank info " << url; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return false;
    }
#ifdef _WIN32 // [CHOSEN, not recovered] platform split retained from reconstruction
    info.timestamp = static_cast<int32_t>(_time32(0)); // [CHOSEN, not recovered] Windows timestamp assignment retained unverified
#else
    std::time(reinterpret_cast<std::time_t*>(&info.timestamp)); // [CHOSEN, not recovered] cast adapts existing 32-bit field
#endif
    info.profileId = profileId;
    info.rank = std::atoi(getKeyValue(0, "rank").c_str()); // [CHOSEN, not recovered] namespace and conversion syntax retained
    info.change = std::atoi(getKeyValue(0, "chng").c_str()); // [CHOSEN, not recovered] namespace and conversion syntax retained
    info.decrease = std::atoi(getKeyValue(0, "decr").c_str()); // [CHOSEN, not recovered] namespace and conversion syntax retained
    return true;
}
bool PlayerRankInfo::clearRankNotification(int profileId)
{
    if (!profileId) return false;
    if (isUpdating()) cancel();
    m_notification = true;
    std::string url = getGameSpyUrl() + "ranknotification.aspx?pid=";
    url += formatString("%d", profileId);
    char buffer[256];
    while (false) // [CHOSEN, not recovered] invented dead block for stack size
    {
        std::sprintf(buffer, "%d %d %d", profileId, profileId, profileId);
        std::string a(buffer);
        std::string b(buffer);
        std::string c(buffer);
    }
    if (!get(url, false)) return false;
    return true;
}
int PlayerRankInfo::getNumKeyMaps() { return m_parser.getNumKeyMaps(); }
int PlayerRankInfo::getNumKeys()
{
    if (!getNumKeyMaps()) return 0;
    return getKeyMap(0)->getNumKeys();
}
KeyMap* PlayerRankInfo::getKeyMap(unsigned int index) { return m_parser.getKeyMap(index); }
 
std::string PlayerRankInfo::getKeyValue(unsigned int index, const std::string& name)
{
    KeyMap* map = getKeyMap(index);
    if (!map) return "";
    if (map->findKey(name)) return map->findKey(name)->value;
    return "";
}
 
bool PlayerRankInfo::getKey(unsigned int index, int keyIndex, std::string& key, std::string& value)
{
    KeyMap* map = getKeyMap(index);
    if (!map) return false;
    KeyMap::Key* entry = map->getKey(static_cast<unsigned int>(keyIndex));
    if (!entry) return false;
    key = entry->key;
    value = entry->value;
    return true;
}
void PlayerRankInfo::onGetFailure(const std::string& error) { HTTPRequest::onGetFailure(error); }
 
void PlayerRankInfo::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
 
void PlayerRankInfo::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }
} }
