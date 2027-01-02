/* RECON: partial 33:2902 */ #line 1 "Game/Persistence/PlayerUnlockInfo.cpp"
 
#include "PlayerUnlockInfo.h"
#include "../../Core/Ids.h"
#include "../../Core/Debug.h"
#include <cstdlib>
namespace dice { namespace hfe {
PlayerUnlockInfo::PlayerUnlockInfo() : m_refCount(1) {}
PlayerUnlockInfo::~PlayerUnlockInfo() {}
void PlayerUnlockInfo::addRef() { ++m_refCount; }
int PlayerUnlockInfo::getRef() { return m_refCount; }
int PlayerUnlockInfo::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* PlayerUnlockInfo::queryInterface(unsigned int iid) const
{
    return iid == IID_IBase ? const_cast<PlayerUnlockInfo*>(this) : (iid == IID_IPlayerUnlockInfo ? const_cast<PlayerUnlockInfo*>(this) : 0);
}
bool PlayerUnlockInfo::init()
{
    if (isUpdating()) cancel();
#if defined(_WIN32)

    std::vector<Item>().swap(m_items);
#else
    m_items.erase(m_items.begin(), m_items.end());
#endif
    m_parser.clear();
    std::string url = getGameSpyUrl() + "getbackendinfo.aspx";
    if (!get(url, false))
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Could not request " << url; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return false;
    }
    return true;
}
static int stub_8(int*) /* RECON: stub 33:52826 */ { int a[40]; a[0] = 0; a[1] = 0; stub_8(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_8(a); } return x+y+z; } bool PlayerUnlockInfo::getItemsByKit(unsigned int kit, std::vector<Item>& items)
{
    for (unsigned int i = 0; i < m_items.size(); ++i)
        if (m_items[i].kit == kit) items.push_back(m_items[i]);
    return true;
}
bool PlayerUnlockInfo::getItemById(unsigned int id, Item& item)
{
    for (unsigned int i = 0; i < m_items.size(); ++i)
        if (m_items[i].id == id) { item = m_items[i]; return true; }
    return false;
}
bool PlayerUnlockInfo::getItems(std::vector<Item>& items)
{
    for (unsigned int i = 0; i < m_items.size(); ++i) items.push_back(m_items[i]);
    return true;
}
void PlayerUnlockInfo::onGetComplete(const std::string& response)
{
    HTTPRequest::onGetComplete(response);
    const std::string text(response);
    int metadata[2];
    metadata[1] = 0;
    metadata[0] = 0;
    m_parser.parse(text, KeyParser::Search, metadata);
    setVersion(static_cast<float>(metadata[0]));
    setRanked(metadata[1] != 0);
    if (m_parser.getNumKeyMaps())
    {
        m_parser.getKeyMap(0);  
        for (unsigned int i = 0; i < m_parser.getNumKeyMaps(); ++i)
        {
            KeyMap* map = m_parser.getKeyMap(i);
            Item item;
            for (unsigned int j = 0; j < map->getNumKeys(); ++j)
            {
                if (j == 0)
                    item.id = std::atoi(map->getKey(0)->value.c_str());
                else if (j == 1)
                    item.kit = std::atoi(map->getKey(1)->value.c_str());
                else if (j == 2)
                    item.name = map->getKey(2)->value;
                else if (j == 3)
                    item.description = map->getKey(3)->value;
            }
            m_items.push_back(item);
        }
    }
}
void PlayerUnlockInfo::onGetFailure(const std::string& error) { HTTPRequest::onGetFailure(error); }
void PlayerUnlockInfo::onPostComplete(const std::string& response) { HTTPRequest::onPostComplete(response); }
void PlayerUnlockInfo::onPostFailure(const std::string& error) { HTTPRequest::onPostFailure(error); }
float PlayerUnlockInfo::getVersion() { return m_version; }
void PlayerUnlockInfo::setVersion(float value) { m_version = value; }
bool PlayerUnlockInfo::getRanked() { return m_ranked; }
void PlayerUnlockInfo::setRanked(bool value) { m_ranked = value; }
IBase* PlayerUnlockInfo::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    PlayerUnlockInfo* object = new PlayerUnlockInfo();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
} }
