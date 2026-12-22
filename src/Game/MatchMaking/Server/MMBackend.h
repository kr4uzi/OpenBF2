#line 1 "Game/MatchMaking/Server/MMBackend.h"
 
 

#ifndef GAME_MATCHMAKING_SERVER_MMBACKEND_H      
#define GAME_MATCHMAKING_SERVER_MMBACKEND_H

namespace dice {
namespace hfe {

class GameSpyCDKeyAuthenticator;

class MMBackend
{
public:
    virtual ~MMBackend() {}
     
     
    virtual bool isInitialized() const = 0;                     
    virtual const char* getName() const = 0;
    virtual void shutdown() = 0;                                
    virtual void update() = 0;                                  
    virtual GameSpyCDKeyAuthenticator* getAuthenticator() = 0;  
};

}  
}  

#endif  
