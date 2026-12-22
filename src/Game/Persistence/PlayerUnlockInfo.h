/* RECON: partial */ #line 1 "Game/Persistence/PlayerUnlockInfo.h"
 
#ifndef GAME_PERSISTENCE_PLAYERUNLOCKINFO_H
#define GAME_PERSISTENCE_PLAYERUNLOCKINFO_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
#include <vector>
namespace dice { namespace hfe {
class IPlayerUnlockInfo : public IBase
{
public:
    struct Item { unsigned int id, kit; std::string name, description; };  
    virtual bool init() = 0;
    virtual bool getItemsByKit(unsigned int, std::vector<Item>&) = 0;
    virtual bool getItemById(unsigned int, Item&) = 0;
    virtual bool getItems(std::vector<Item>&) = 0;
    virtual float getVersion() = 0;
    virtual void setVersion(float) = 0;
    virtual bool getRanked() = 0;
    virtual void setRanked(bool) = 0;
protected:
    ~IPlayerUnlockInfo() /* RECON: unverified */ {}
};
class PlayerUnlockInfo : public IPlayerUnlockInfo, public HTTPRequest
{
public:
    PlayerUnlockInfo();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool init() ;
    bool getItemsByKit(unsigned int, std::vector<Item>&) ;
    bool getItemById(unsigned int, Item&) ;
    bool getItems(std::vector<Item>&) ;
    float getVersion() ;
    void setVersion(float) ;
    bool getRanked() ;
    void setRanked(bool) ;
    ~PlayerUnlockInfo() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
private:
    volatile int m_refCount;
    KeyParser m_parser;
    std::vector<Item> m_items;
    float m_version;
    bool m_ranked;
};
} }
#endif
