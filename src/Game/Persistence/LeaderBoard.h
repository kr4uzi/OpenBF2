/* RECON: partial */ #line 1 "Game/Persistence/LeaderBoard.h"
 
#ifndef GAME_PERSISTENCE_LEADERBOARD_H
#define GAME_PERSISTENCE_LEADERBOARD_H
#include "../../Core/IBase.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
namespace dice { namespace hfe {
class ILeaderBoard : public IBase
{
public:
    virtual bool getLeaderBoard(const std::string&, bool) = 0;
    virtual bool getLeaderBoardPlayer(int, const std::string&, bool) = 0;
    virtual int getUpdated() = 0;
    virtual int getNumPlayers() = 0;
protected:
    ~ILeaderBoard() /* RECON: unverified */ {}
};
class LeaderBoard : public ILeaderBoard, public HTTPRequest
{
public:
    LeaderBoard();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool getLeaderBoard(const std::string&, bool) ;
    bool getLeaderBoardPlayer(int, const std::string&, bool) ;
    int getUpdated() ;
    int getNumPlayers() ;
    ~LeaderBoard() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
    int getNumKeyMaps();
    KeyMap* getKeyMap(unsigned int);
private:
    volatile int m_refCount;
    KeyParser m_parser;
    int m_updated;
    int m_numPlayers;
};
} }
#endif
