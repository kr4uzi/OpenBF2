/* RECON: partial */ #line 1 "Game/Persistence/PlayerRankInfo.h"
 
#ifndef GAME_PERSISTENCE_PLAYERRANKINFO_H
#define GAME_PERSISTENCE_PLAYERRANKINFO_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
#include <cstdint>
namespace dice { namespace hfe {
class IPlayerRankInfo : public IBase
{
public:
    struct RankInfo { int32_t timestamp; int profileId, rank, change, decrease; };
    virtual bool getRankInfo(int, RankInfo&) = 0;
    virtual bool clearRankNotification(int) = 0;
    virtual int getNumKeyMaps() = 0;
    virtual int getNumKeys() = 0;
    virtual std::string getKeyValue(unsigned int, const std::string&) = 0;
    virtual bool getKey(unsigned int, int, std::string&, std::string&) = 0;
protected:
    ~IPlayerRankInfo() /* RECON: unverified */ {}
};
class PlayerRankInfo : public IPlayerRankInfo, public HTTPRequest
{
public:
    PlayerRankInfo();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool getRankInfo(int, RankInfo&) ;
    bool clearRankNotification(int) ;
    int getNumKeyMaps() ;
    int getNumKeys() ;
    std::string getKeyValue(unsigned int, const std::string&) ;
    bool getKey(unsigned int, int, std::string&, std::string&) ;
    ~PlayerRankInfo() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
    KeyMap* getKeyMap(unsigned int);
private:
    volatile int m_refCount;
    KeyParser m_parser;
    bool m_notification;
};
} }
#endif
