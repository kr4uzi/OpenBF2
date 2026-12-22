/* RECON: partial */ #line 1 "Game/Persistence/PlayerStatsManager.h"
 
 
#ifndef GAME_PERSISTENCE_PLAYERSTATSMANAGER_H
#define GAME_PERSISTENCE_PLAYERSTATSMANAGER_H
#include "../../Core/IBase.h"
#include <string>
#include <vector>
namespace dice { namespace hfe {
struct PlayerStatKey
{
    int type;
    std::string wireCode;
    std::string longName;
    std::string textValue;
    int numberValue;
    PlayerStatKey(const char* code, const char* name)
        : type(0), wireCode(code), longName(name), numberValue(0) /* RECON: unverified */ {}
    PlayerStatKey(const char* code, const char* name, const char* text)
        : type(1), wireCode(code), longName(name), textValue(text) /* RECON: unverified */ {}
    void set(const std::string&);
};
class IPlayerStatsManager : public IBase
{
public:
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() = 0;
    virtual bool isUpdating() = 0;
    virtual bool update() = 0;
    virtual void downloadCallback(const char*) = 0;
    virtual void downloadFailed() = 0;
    virtual PlayerStatKey* findKey(const std::string&) = 0;
     
    virtual std::vector<PlayerStatKey>& getKeys() = 0;
    virtual ~IPlayerStatsManager() /* RECON: unverified */ {}
};
class PlayerStatsManager : public IPlayerStatsManager
{
public:
    PlayerStatsManager();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool connect() ;
    void disconnect() ;
    bool isConnected() ;
    bool isUpdating() ;
    bool update() ;
    void downloadCallback(const char*) ;
    void downloadFailed() ;
    PlayerStatKey* findKey(const std::string&) ;
    std::vector<PlayerStatKey>& getKeys() ;
    ~PlayerStatsManager() ;
private:
    volatile int m_refCount;
    bool m_connected;
    bool m_updating;
    std::string m_profile;
    std::string m_query;
    std::vector<PlayerStatKey> m_keys;
};
} }
#endif
