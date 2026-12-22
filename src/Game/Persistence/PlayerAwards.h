/* RECON: partial */ #line 1 "Game/Persistence/PlayerAwards.h"
 
 
#ifndef GAME_PERSISTENCE_PLAYERAWARDS_H
#define GAME_PERSISTENCE_PLAYERAWARDS_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace dice { namespace hfe {
class IPlayerAwards : public IBase
{
public:
     
     
    struct Award
    {
        int type, priority;
        std::string name, description;
        int id, level;
        long when, first;  
        std::string mod;
    };
    struct AwardList
    {
        long timestamp;
        int profileId;
        std::vector<Award> awards;
    };
    virtual bool getAwards(int, AwardList*, bool, bool) = 0;
    virtual void tick() = 0;
    virtual void getAwardInfoEx(Award&) = 0;
    virtual AwardList sortList(const AwardList&) = 0;
    virtual AwardList sortListDate(const AwardList&, bool) = 0;
    virtual void getAllAwards(AwardList&) = 0;
    virtual void addAward(int, int, int, int, std::string) = 0;
    virtual bool matchModAward(int, std::string) = 0;
protected:
    ~IPlayerAwards() /* RECON: unverified */ {}
};
class PlayerAwards : public IPlayerAwards, public HTTPRequest
{
public:
    PlayerAwards();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool getAwards(int, AwardList*, bool, bool) ;
    void tick() ;
    void getAwardInfoEx(Award&) ;
    AwardList sortList(const AwardList&) ;
    AwardList sortListDate(const AwardList&, bool) ;
    void getAllAwards(AwardList&) ;
    void addAward(int, int, int, int, std::string) ;
    bool matchModAward(int, std::string) ;
    ~PlayerAwards() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
private:
    volatile int m_refCount;                     
    KeyParser m_parser;                 
    AwardList* m_result;                
    std::map<uint64_t, Award> m_awards;  
    bool m_notifyPython;                
    int m_profileId;                    
};
uint64_t getId(const IPlayerAwards::Award&);
} }
#endif
