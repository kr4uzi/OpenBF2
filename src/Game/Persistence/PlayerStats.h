#line 1 "Game/Persistence/PlayerStats.h"
 
#ifndef GAME_PERSISTENCE_PLAYERSTATS_H
#define GAME_PERSISTENCE_PLAYERSTATS_H
#include "IPlayerStats.h"
#include "HTTPRequest.h"
#include "KeyParser.h"
namespace dice { namespace hfe {
class PlayerStats : public IPlayerStats, public HTTPRequest
{
public:
    PlayerStats();
    static IBase* create(unsigned int, IBase*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    bool getStats(int, const std::string&, bool, bool) ;
    void tick() ;
    int getNumKeyMaps() ;
    int getNumKeys() ;
    bool getKey(unsigned int, int, std::string&, std::string&) ;
    std::string getKeyValue(unsigned int, const std::string&) ;
    ~PlayerStats() ;
    void onGetComplete(const std::string&) ;
    void onGetFailure(const std::string&) ;
    void onPostComplete(const std::string&) ;
    void onPostFailure(const std::string&) ;
    KeyMap* getKeyMap(unsigned int);
private:
    volatile int m_refCount;                               
    KeyParser m_parser;                          
    bool m_notifyPython;                         
    int m_profileId;                             
};
} }
#endif
