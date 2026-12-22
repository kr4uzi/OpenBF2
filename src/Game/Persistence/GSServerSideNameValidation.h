/* RECON: partial */ #line 1 "Game/Persistence/GSServerSideNameValidation.h"
 
 
 
#ifndef GAME_PERSISTENCE_GSSERVERSIDENAMEVALIDATION_H
#define GAME_PERSISTENCE_GSSERVERSIDENAMEVALIDATION_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
namespace dice { namespace hfe {
class GameServer;
class IGSServerSideNameValidation : public IBase
{
public:
    virtual bool validateSoldierName(const std::string&, const std::string&, int,
                                    const std::string&, int, GameServer*) = 0;
    virtual int getNumKeyMaps() = 0;
    virtual int getNumKeys() = 0;
    virtual bool getKey(unsigned int, int, std::string&, std::string&) = 0;
    virtual std::string getKeyValue(unsigned int, const std::string&) = 0;
protected:
    ~IGSServerSideNameValidation() /* RECON: unverified */ {}
};
class GSServerSideNameValidation : public IGSServerSideNameValidation, public HTTPRequest
{
public:
    GSServerSideNameValidation();
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool validateSoldierName(const std::string&, const std::string&, int,
                            const std::string&, int, GameServer*) ;
    int getNumKeyMaps() ;
    int getNumKeys() ;
    bool getKey(unsigned int, int, std::string&, std::string&) ;
    std::string getKeyValue(unsigned int, const std::string&) ;
    ~GSServerSideNameValidation() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    KeyMap* getKeyMap(unsigned int);
    static int outstandingRequests;
private:
    volatile int m_refCount;
    KeyParser m_parser;
    int m_connectionId;
    std::string m_soldierNick;
    std::string m_clanTag;
    std::string m_scratch;
    int m_playerId;
    std::string m_gsAuth;
    double m_requestTime;  
};
} }
#endif
