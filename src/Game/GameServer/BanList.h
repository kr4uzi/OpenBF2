#line 1 "Game/GameServer/BanList.h"
 
 
 
 

#ifndef GAME_GAMESERVER_BANLIST_H      
#define GAME_GAMESERVER_BANLIST_H

#include <list>
#include "../../IO/Network/NetworkLayer/Socket/ISocket.h"    
#include <map>
#include <string>

namespace dice {
namespace hfe {

struct BanInfo
{
     
    int  expireTime;                                
    int  banType;                                   
};

class BanList
{
public:
    static BanList* getInstance();

    BanList();                                                             
    ~BanList();

    bool update(float dt);
    void endOfRound();
    bool addAddressToBanList(const std::string& address, const std::string& time);
    bool addKeyToBanList(const std::string& key, const std::string& time);
    bool removeKeyFromBanList(const std::string& key);
    bool removeAddressFromBanList(const std::string& address);
    void clearBanList();
    bool parseBanTime(const std::string& text, BanInfo& out);
    bool isNumeric(const std::string& text);                               
    bool getSimplifiedBanList(std::list<std::string>& out, bool verbose);
    bool isKeyBanned(const std::string& key) const;
     
     
     
    bool isAddressBanned(io::ISocket::Address* address);
    bool storeBanList();
    void banPlayer(int playerId);
    void banPlayer(int playerId, const std::string& time);
    void banPlayerKey(int playerId);
    void banPlayerKey(int playerId, const std::string& time);
     
    std::string consoleBanPlayer(const std::string& name);
    std::string consoleBanPlayer(const std::string& name, const std::string& time);
    std::string consoleBanPlayerKey(const std::string& name);
    std::string consoleBanPlayerKey(const std::string& name, const std::string& time);
    void consoleAddAddressToBanList(const std::string& address);
    void consoleAddAddressToBanList(const std::string& address, const std::string& time);
    void consoleAddKeyToBanList(const std::string& key);
    void consoleAddKeyToBanList(const std::string& key, const std::string& time);
    void consoleRemoveAddressFromBanList(const std::string& address);
    void consoleRemoveKeyFromBanList(const std::string& key);
    bool consoleClearBanList();
    std::string consoleListBannedAddresses();
    std::string consoleListBannedKeys();
    void alertOnBanned(int playerId, const std::string& time);
    void alertOnKicked(int playerId);

    typedef std::map<std::string, BanInfo> BanMap;

    BanMap            m_bannedKeys;                 
    BanMap            m_bannedAddresses;            
    BanMap::iterator  m_keyCursor;                  
    BanMap::iterator  m_addressCursor;              
    int               m_field20;                    
    float             m_field24;                    

    static BanList*   _instance;                    
};

}  
}  

#endif  
