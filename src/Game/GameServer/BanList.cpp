/* RECON: partial 33:679 */ #line 1 "Game/GameServer/BanList.cpp"
#include <iostream>
#include "BanList.h"
#include "../IGameServer.h"                        
#include "../GameEvents/KickBanEvent.h"            
#include "../MatchMaking/Server/MatchMakingServer.h"  
#include "../Python/PythonHost.h"                  
#include "../Python/PyRef.h"                       
#include "../../IO/Network/NetworkLayer/Socket/UDPSocket.h"    
#include "../../IO/File/FileManager.h"             
#include "../../Scene/Object/PlayerManager.h"       
#include "../Objects/IPlayer.h"                     
#include <cctype>                                   
#include <cstdio>                                   
#include <cstdlib>                                  
#include <cstring>                                  
#include <sstream>                                  

#include <ctime>                                    

#include "../IGame.h"                               
#include "../../Core/Ids.h"                         
#include "../../IO/Console/Console.h"               

namespace dice {
namespace hfe {

 
 
namespace {
std::string banListFile("settings/banlist.con");

 
 
void runBanListFile()
/* RECON: unverified */ {
    io::mainConsole->run(banListFile, "", "", "", "", "", "", "", "", io::Console::ignoredString_);
}

 
 
extern "C" char* gcd_getkeyhash(int gameid, int localid);
}  

BanList* BanList::_instance = 0;                    

 
BanList* BanList::getInstance()
/* RECON: different 33:57489 */ {
    void* server = 0;
    if (game)
        server = game->queryInterface(IID_IGameServer);
    if (!server)
        return 0;
    if (!_instance)
    {
        _instance = new BanList();
        runBanListFile();
    }
    return _instance;
}

 
 
BanList::BanList()
    : m_field20(0)                                  
    , m_field24(0.0f)                               
{
    m_addressCursor = m_bannedAddresses.end();      
    m_keyCursor     = m_bannedKeys.end();           
}

 
BanList::~BanList()
{
}

 
 
bool BanList::update(float)
/* RECON: different 33:11502 */ {
    const int now = (int)time(0);
    if (!m_bannedAddresses.empty())
    {
        if (m_addressCursor == m_bannedAddresses.end())
            m_addressCursor = m_bannedAddresses.begin();
        for (int visited = 0; ; )
        {
            if (m_addressCursor == m_bannedAddresses.end())
                m_addressCursor = m_bannedAddresses.begin();
            const BanInfo& ban = m_addressCursor->second;
            if (ban.banType == 0 && ban.expireTime != 0 && ban.expireTime <= now)
            {
                BanMap::iterator next = m_addressCursor;
                ++next;
                m_bannedAddresses.erase(m_addressCursor);
                m_addressCursor = next;
            }
            else
                ++m_addressCursor;
            if (++visited > 9 || m_bannedAddresses.empty())
                break;
        }
    }
    if (!m_bannedKeys.empty())
    {
        if (m_keyCursor == m_bannedKeys.end())
            m_keyCursor = m_bannedKeys.begin();
        for (int visited = 0; ; )
        {
            if (m_keyCursor == m_bannedKeys.end())
                m_keyCursor = m_bannedKeys.begin();
            const BanInfo& ban = m_keyCursor->second;
            if (ban.banType == 0 && ban.expireTime != 0 && ban.expireTime <= now)
            {
                BanMap::iterator next = m_keyCursor;
                ++next;
                m_bannedKeys.erase(m_keyCursor);
                m_keyCursor = next;
            }
            else
                ++m_keyCursor;
            if (++visited > 9 || m_bannedKeys.empty())
                break;
        }
    }
    return true;
}

 
void BanList::endOfRound()
/* RECON: different 33:34722 */ {
    clearBanList();
    runBanListFile();
}

 
 
bool BanList::addAddressToBanList(const std::string& address, const std::string& timeText)
/* RECON: different 33:39375 */ {
    io::ISocket::Address resolved;
    std::memset(resolved.sockaddr, 0, sizeof(resolved.sockaddr));
    resolved.length = 16;

    BanInfo parsed;
    if (io::UDPSocket::nameToAddress(address, &resolved, 0) || !parseBanTime(timeText, parsed))
        return false;

    m_bannedAddresses[address] = parsed;
    m_addressCursor = m_bannedAddresses.begin();
    return true;
}
static int stub_7(int*) /* RECON: stub 33:39375 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }
bool BanList::addKeyToBanList(const std::string& key, const std::string& timeText)
{
    BanInfo parsed;
    if (!parseBanTime(timeText, parsed))
        return false;

    m_bannedKeys[key] = parsed;
    m_keyCursor = m_bannedKeys.begin();
    return true;
}

 
bool BanList::removeKeyFromBanList(const std::string& key)
{
    BanMap::iterator it = m_bannedKeys.begin();
    const BanMap::iterator end = m_bannedKeys.end();
    for (; it != end; ++it)
    {
        if (it->first == key)
        {
            m_bannedKeys.erase(it);
            m_keyCursor = m_bannedKeys.begin();
            return true;
        }
    }
    return false;
}

 
 
 
bool BanList::removeAddressFromBanList(const std::string& address)
{
    BanMap::iterator it = m_bannedAddresses.begin();
    const BanMap::iterator end = m_bannedAddresses.end();
    for (; it != end; ++it)
    {
        if (it->first == address)
        {
            m_bannedAddresses.erase(it);
            m_addressCursor = m_bannedAddresses.begin();
            return true;
        }
    }
    return false;
}

 
 
void BanList::clearBanList()
{
    m_bannedAddresses.clear();
    m_bannedKeys.clear();
    m_addressCursor = m_bannedAddresses.end();
    m_keyCursor     = m_bannedKeys.end();
}

 
 
 
bool BanList::parseBanTime(const std::string& text, BanInfo& out)
/* RECON: different 33:51595 */ {
    const int now = static_cast<int>(std::time(0));
    std::string lowered(text);
    for (std::string::iterator it = lowered.begin(); it != lowered.end(); ++it)
        *it = static_cast<char>(std::tolower(*it));

    if (lowered.empty() || lowered == "perm")
    {
        out.expireTime = 0;
        out.banType = 1;
        return true;
    }

    if (lowered == "round")
    {
        out.expireTime = std::atoi(text.c_str());
        out.banType = 2;
        return true;
    }

    if (!isNumeric(text))
        return false;

    if (!text.empty() && text[0] == ':')
        out.expireTime = std::atoi(text.substr(1).c_str());
    else
        out.expireTime = now + std::atoi(text.c_str());
    out.banType = 0;
    return true;
}

bool BanList::isNumeric(const std::string& text)
{
    return text.find('-') == std::string::npos;
}

 
 
 
 
bool BanList::getSimplifiedBanList(std::list<std::string>& out, bool verbose)
/* RECON: different 33:45351 */ {
    out.clear();
    std::time_t currentTime;
    const int now = static_cast<int>(std::time(&currentTime));
    char buffer[64];
    std::string addressPrefix;
    std::string timeSeparator;
    std::string keyPrefix;

    if (verbose)
    {
        addressPrefix = "IP: ";
        keyPrefix = "Key: ";
        timeSeparator = " Time Left: ";
    }
    else
    {
        keyPrefix = "key:";
        timeSeparator = " :";
    }

    {
        BanMap::iterator it(0);
        std::string entry;
        for (it = m_bannedAddresses.begin(); it != m_bannedAddresses.end(); ++it)
        {
            switch (it->second.banType)
            {
            case 0:
                if (verbose)
                    std::sprintf(buffer, "%d", it->second.expireTime - now);
                else
                    std::sprintf(buffer, "%d", it->second.expireTime);
                entry = addressPrefix + it->first + timeSeparator + buffer;
                out.push_back(entry);
                break;

            case 1:
                entry = addressPrefix + it->first + " Perm";
                out.push_back(entry);
                break;

            case 2:
                if (verbose)
                {
                    entry = addressPrefix + it->first + " Round";
                    out.push_back(entry);
                }
                break;
            }
        }
    }

    {
        std::string entry;
        BanMap::iterator it(0);
        for (it = m_bannedKeys.begin(); it != m_bannedKeys.end(); ++it)
        {
            switch (it->second.banType)
            {
            case 0:
                if (verbose)
                    std::sprintf(buffer, "%d", it->second.expireTime - now);
                else
                    std::sprintf(buffer, "%d", it->second.expireTime);
                entry = keyPrefix + it->first + timeSeparator + buffer;
                out.push_back(entry);
                break;

            case 1:
                entry = keyPrefix + it->first + " Perm";
                out.push_back(entry);
                break;

            case 2:
                if (verbose)
                {
                    entry = keyPrefix + it->first + " Round";
                    out.push_back(entry);
                }
                break;
            }
        }
    }

    return true;
}

bool BanList::isKeyBanned(const std::string& key) const
{
    return m_bannedKeys.find(key) != m_bannedKeys.end();
}

 
 
 
 
bool BanList::isAddressBanned(io::ISocket::Address* address)
{
    BanMap::iterator it(0);
    for (it = m_bannedAddresses.begin(); it != m_bannedAddresses.end(); ++it)
    {
        io::ISocket::Address resolved;
        std::memset(&resolved, 0, sizeof(resolved));
        resolved.length = 16;

        if (!io::UDPSocket::nameToAddress(it->first, &resolved, 0))       
        {
            if (io::UDPSocket::equalAddress(address, &resolved))
                return true;
        }
    }
    return false;
}

bool BanList::storeBanList()
/* RECON: different 33:51286 */ {
    io::IStream* file = io::fileManager->open(
        banListFile, static_cast<io::FileMode>(0), io::FILEACCESS_2, 0);
    if (!file)
        return false;

    std::stringstream text;
    std::list<std::string> bans;
    getSimplifiedBanList(bans, false);
    for (std::list<std::string>::const_iterator it = bans.begin(); it != bans.end(); ++it)
    {
        if (it->find("key:") != 0)
            text << "admin.addAddressToBanList " << *it << std::endl;
        else
            text << "admin.addKeyToBanList " << it->substr(4) << std::endl;
    }

    const std::string contents = text.str();
    const unsigned int written = file->write(contents.c_str(), static_cast<unsigned int>(contents.size()));
    file->flushWrite();
    file->release();
    return written == contents.size();
}

void BanList::banPlayer(int playerId)
{
    banPlayer(playerId, std::string(""));
}

void BanList::banPlayer(int playerId, const std::string& time)
{
    IGameServer* const server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (player && player->getIsConnected() && player->getId() != 255)
    {
        std::string address;
        if (server->getPlayerConnectionIp(player, address))
            addAddressToBanList(address, time);

        alertOnBanned(playerId, time);
        server->kickPlayer(playerId, static_cast<io::PResult>(21), std::string(""));
        char buffer[256];
        if (false)
            std::sprintf(buffer, "Player %d banned: %s (%d)", playerId, time.c_str(), 21);
    }
}

void BanList::banPlayerKey(int playerId)
{
    banPlayerKey(playerId, std::string(""));
}

void BanList::banPlayerKey(int playerId, const std::string& time)
{
    if (playerId == 255)
        return;

    IGameServer* server = 0;
    if (game)
        server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (player && player->getIsConnected())
    {
        const std::string key(gcd_getkeyhash(gamespy::g_gameID, playerId));
        addKeyToBanList(key, time);
        alertOnBanned(playerId, time);
        server->kickPlayer(playerId, static_cast<io::PResult>(21), std::string(""));
        char buffer[256];
        if (false)
            std::sprintf(buffer, "Player %d key banned: %s (%d)", playerId, time.c_str(), 21);
    }
}

std::string BanList::consoleBanPlayer(const std::string& name)
{
    return consoleBanPlayer(name, std::string(""));
}

std::string BanList::consoleBanPlayer(const std::string& name, const std::string& time)
{
    world::IPlayer* const player = world::playerManager->getPlayerFromIdString(name);
    if (!player)
        return std::string("Player not found.");

    banPlayer(player->getId(), time);
    storeBanList();
    return std::string("");
}

 
std::string BanList::consoleBanPlayerKey(const std::string& name)
{
    return consoleBanPlayerKey(name, std::string(""));
}

std::string BanList::consoleBanPlayerKey(const std::string& name, const std::string& time)
{
    world::IPlayer* const player = world::playerManager->getPlayerFromIdString(name);
    if (!player)
        return std::string("Player not found.");

    banPlayerKey(player->getId(), time);
    storeBanList();
    return std::string("");
}

void BanList::consoleAddAddressToBanList(const std::string& address)
{
    consoleAddAddressToBanList(address, std::string(""));
}

void BanList::consoleAddAddressToBanList(const std::string& address, const std::string& time)
{
    char buffer[336];
    addAddressToBanList(address, time);
    storeBanList();
}

void BanList::consoleAddKeyToBanList(const std::string& key)
{
    consoleAddKeyToBanList(key, std::string(""));
}

void BanList::consoleAddKeyToBanList(const std::string& key, const std::string& time)
{
    char buffer[336];
    addKeyToBanList(key, time);
    storeBanList();
}

 
 
void BanList::consoleRemoveAddressFromBanList(const std::string& address)
{
    removeAddressFromBanList(address);
    storeBanList();
}

 
 
 
 
void BanList::consoleRemoveKeyFromBanList(const std::string& key)
{
    removeKeyFromBanList(key);
    storeBanList();
}

void BanList::consoleClearBanList()
{
    clearBanList();
    storeBanList();
}

 
 
std::string BanList::consoleListBannedAddresses()
{
    std::string result;
    std::list<std::string> bans;
    getSimplifiedBanList(bans, true);
    for (std::list<std::string>::iterator it = bans.begin(); it != bans.end(); ++it)
    {
        if (it->find("Key:") != 0)
        {
            result += *it;
            result += "\n";
        }
    }
    return result;
}

std::string BanList::consoleListBannedKeys()
{
    std::string result;
    std::list<std::string> bans;
    getSimplifiedBanList(bans, true);
    for (std::list<std::string>::iterator it = bans.begin(); it != bans.end(); ++it)
    {
        if (it->find("Key: ") == 0)
        {
            result += *it;
            result += "\n";
        }
    }
    return result;
}

 
 
void BanList::alertOnBanned(int playerId, const std::string& time)
/* RECON: different 33:42998 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return;

    BanInfo info;
    if (!parseBanTime(time, info))
        return;

    game->sendGameEventToAllConnected(new KickBanEvent(playerId, true, 0));
    python::PyRef args = python::buildArgs(player, info.expireTime, info.banType);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(16), args.get());
}

 
 
 
 
void BanList::alertOnKicked(int playerId)
/* RECON: different 33:19718 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return;

    game->sendGameEventToAllConnected(new KickBanEvent(playerId, false, 0));
    python::PyRef args = python::buildArgs(player);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(17), args.get());
}

}  
}  
/* RECON: missing 33:11049 dice::hfe::python::buildArgs */
/* RECON: missing 33:46308 dice::hfe::python::buildArgs */
