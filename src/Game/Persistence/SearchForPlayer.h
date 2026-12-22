/* RECON: partial */ #line 1 "Game/Persistence/SearchForPlayer.h"
 
 
#ifndef GAME_PERSISTENCE_SEARCHFORPLAYER_H
#define GAME_PERSISTENCE_SEARCHFORPLAYER_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
#include <vector>
namespace dice { namespace hfe {
std::string encodeString(const std::string&);
class ISearchForPlayer : public IBase
{
public:
    struct Player { int profileId; std::string nick; int score; };  
    virtual bool search(const std::string&, bool, bool) = 0;
    virtual void tick() = 0;
    virtual bool getPlayers(std::vector<Player>&) = 0;
protected:
    ~ISearchForPlayer() /* RECON: unverified */ {}
};
class SearchForPlayer : public ISearchForPlayer, public HTTPRequest
{
public:
    SearchForPlayer();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool search(const std::string&, bool, bool) ;
    void tick() ;
    bool getPlayers(std::vector<Player>&) ;
    ~SearchForPlayer() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
private:
    volatile int m_refCount;
    KeyParser m_parser;
};
} }
#endif
