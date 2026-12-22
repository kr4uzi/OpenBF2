/* RECON: partial */ #line 1 "Game/Persistence/IPlayerStats.h"
 
 
 

#ifndef GAME_PERSISTENCE_IPLAYERSTATS_H
#define GAME_PERSISTENCE_IPLAYERSTATS_H

#include <string>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {

class IPlayerStats : public IBase
{
public:
    virtual bool getStats(int profileId, const std::string& query,
                          bool asynchronous, bool notifyPython) = 0;         
    virtual void tick() = 0;                                                 
    virtual int getNumKeyMaps() = 0;                                        
    virtual int getNumKeys() = 0;                                           
    virtual bool getKey(unsigned int mapIndex, int keyIndex,
                        std::string& key, std::string& value) = 0;           
    virtual std::string getKeyValue(unsigned int mapIndex,
                                    const std::string& key) = 0;             

protected:
    ~IPlayerStats() /* RECON: unverified */ {}
};

}  
}  

#endif  
