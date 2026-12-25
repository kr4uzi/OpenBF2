#line 1 "Game/Persistence/StatsManager.h"
 
#ifndef GAME_PERSISTENCE_STATSMANAGER_H
#define GAME_PERSISTENCE_STATSMANAGER_H
#include "IStatsManager.h"
namespace dice { namespace hfe {
class StatsManager : public IStatsManager
{
public:
    StatsManager();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool connect() ;
    void disconnect() ;
    bool newGame() ;
    bool endGame() ;
    bool isConnected() ;
    const std::string& getChallenge() ;
    statsgame_s* getGame() const ;
    bool think() ;
    bool sendSnapshot(const std::string&) ;
    bool sendFinal(const std::string&) ;
    bool authenticatePlayer(world::IPlayer*) ;
    virtual ~StatsManager() ;
    std::string getErrorString(int) const;
private:
    volatile int m_refCount;
    statsgame_s* m_game;
    std::string m_challenge;
};
} }
#endif
