/* RECON: partial */ #line 1 "Game/Persistence/PlayerUnlocks.h"
 
 
#ifndef GAME_PERSISTENCE_PLAYERUNLOCKS_H
#define GAME_PERSISTENCE_PLAYERUNLOCKS_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
#include <vector>
namespace dice { namespace hfe {
namespace world { class IPlayer; }
class IPlayerUnlocks : public IBase
{
public:
     
     
    struct Item { int id; int status; };
    struct UnlockCache
    {
        int field0, field4;
        int available, selected;  
        std::vector<Item> items;
    };
    virtual bool getUnlocks(int, bool, std::vector<int>&) = 0;
    virtual bool setUnlocks(int, int) = 0;
    virtual bool getUnlocks(int, UnlockCache&) = 0;
protected:
    ~IPlayerUnlocks() /* RECON: unverified */ {}
};
class PlayerUnlocks : public IPlayerUnlocks, public HTTPRequest
{
public:
    PlayerUnlocks();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool getUnlocks(int, bool, std::vector<int>&) ;
    bool setUnlocks(int, int) ;
    bool getUnlocks(int, UnlockCache&) ;
    ~PlayerUnlocks() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
    void setPlayerUnlocks(world::IPlayer*, std::vector<int>*);
private:
    volatile int m_refCount;                  
    std::vector<int>* m_unlocks;     
    UnlockCache* m_cache;            
    KeyParser m_parser;             
    bool m_asynchronous;            
    int m_profileId;                
    bool m_cacheMode;               
};
} }
#endif
