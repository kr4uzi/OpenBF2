/* RECON: partial 33:2916 */ #line 1 "Game/Persistence/SearchForPlayer.cpp"


#include "SearchForPlayer.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../../Core/Debug.h" // [CHOSEN, not recovered] header for the removed diagnostic
#include <cassert>
#include <cstdlib>
#include <cstddef>
namespace dice { namespace hfe {
void SearchForPlayer::onGetComplete(const std::string& response) // [CHOSEN, not recovered] callback moved only for register state
{
    HTTPRequest::onGetComplete(response);
    m_parser.parse(response, KeyParser::Stats, NULL);
}
SearchForPlayer::SearchForPlayer() : m_refCount(1) {}
SearchForPlayer::~SearchForPlayer() {}
static std::string encodeString(const std::string& text)
/* RECON: different 33:2917 */ {
    std::string result;
    for (unsigned int i = 0; i < text.size(); ++i)
    {
        char c = text[i];
        if (!((text[i] >= '0' && text[i] <= 'Z') || (text[i] >= 'a' && text[i] <= 'z')))
        {
            result += "%";
            result += formatString("%X", text[i]);
        }
        else result += c;
    }
    return result;
}
bool SearchForPlayer::getPlayers(std::vector<Player>& players) // [CHOSEN, not recovered] function placed here for register state
{
    for (unsigned int i = 0; i < m_parser.getNumKeyMaps(); ++i)
    {
        KeyMap* map = m_parser.getKeyMap(i);
        BF_ASSERT(map); // [CHOSEN, not recovered] removed diagnostic, text guessed
        Player player;
        player.profileId = std::atoi(map->findKey("pid")->value.c_str());
        player.score = std::atoi(map->findKey("score")->value.c_str());
        player.nick = map->findKey("nick")->value;
        players.push_back(player);
    }
    return true;
}
void SearchForPlayer::addRef() { ++m_refCount; }
int SearchForPlayer::getRef() { return m_refCount; }
int SearchForPlayer::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* SearchForPlayer::queryInterface(unsigned int iid) const
{
    return iid == IID_IBase ? const_cast<SearchForPlayer*>(this) : (iid == IID_ISearchForPlayer ? const_cast<SearchForPlayer*>(this) : 0);
}

bool SearchForPlayer::search(const std::string& nick, bool exact, bool asynchronous)
/* RECON: different 33:66093 */ {
    if (isUpdating()) cancel();
    m_parser.clear();
    std::string url = getGameSpyUrl() + "searchforplayers.aspx?nick=";
    url += encodeString(nick);
    if (exact)
        url += "&where=x";
    else
        url += "&where=a";
    url += "&sort=a";
    if (!get(url, asynchronous))
    {
#ifndef _WIN32
        assert(false);
#endif
        return false;
    }
    return true;
}
IBase* SearchForPlayer::create(unsigned int iid, IBase* outer) // [CHOSEN, not recovered] function moved only for register state
{
    if (outer) return 0;
    SearchForPlayer* object = new SearchForPlayer();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
void SearchForPlayer::onGetFailure(const std::string& error) { HTTPRequest::onGetFailure(error); }
void SearchForPlayer::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
void SearchForPlayer::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }
void SearchForPlayer::tick() { if (isUpdating()) update(); }
} }
static int stub_end(int*) /* RECON: stub 33:2917 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
