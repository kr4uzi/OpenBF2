/* RECON: partial */ #line 1 "Game/Persistence/IStatsManager.h"
 
 
 

#ifndef GAME_PERSISTENCE_ISTATSMANAGER_H      
#define GAME_PERSISTENCE_ISTATSMANAGER_H

#include <string>

#include "../../Core/IBase.h"

struct statsgame_s;

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

class IStatsManager : public IBase
{
public:
    virtual bool connect() = 0;                                   
    virtual void disconnect() = 0;                                
    virtual bool newGame() = 0;                                   
    virtual bool endGame() = 0;                                   
    virtual bool isConnected() = 0;                               
    virtual const std::string& getChallenge() = 0;                
    virtual statsgame_s* getGame() const = 0;                      
    virtual bool think() = 0;                                     
    virtual bool sendSnapshot(const std::string& snapshot) = 0;   
    virtual bool sendFinal(const std::string& snapshot) = 0;      
    virtual bool authenticatePlayer(world::IPlayer* player) = 0;  
    virtual ~IStatsManager() /* RECON: unverified */ {}                                   
};

}  
}  

#endif  
