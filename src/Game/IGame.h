/* RECON: partial */ #line 1 "Game/IGame.h"
 
 
 
 

#ifndef GAME_IGAME_H             
#define GAME_IGAME_H

#include "../Core/IBase.h"
#include <string>

 
 
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

 
 

#ifndef ENUMDEF_TargetChannel
#define ENUMDEF_TargetChannel
enum TargetChannel
{
    TCGlobal                = 0,
    TCTeam                  = 1,
    TCCommander             = 2,
    TCSquad                 = 3,
    TCSquadLeader           = 4,
    TCSquadId               = 5,
    TCLocalTeamMedic        = 6,
    TCLocalGroundVehicle    = 7,
    TCLocalAirVehicle       = 8,
    TCLocal                 = 9,
    TCLocalTeam             = 10,
    TCVehicle               = 11,
    TCServerMessage         = 12,    
    TCServerTeamMessage     = 13,    
    TCPlayer                = 14,
    TCLocalRevive           = 15,
    TCAutoLocalRevive       = 16,
    TCTeamAndLocalEnemies   = 17,
    TCSquadAndLocalEnemies  = 18,
    TCInvalid               = 19
};
#endif


#ifndef ENUMDEF_ChannelMessageType
#define ENUMDEF_ChannelMessageType
enum ChannelMessageType { ChannelMessageType_UNRECOVERED = 0 };
#endif
    
                                                                         

#ifndef ENUMDEF_HudNodeTypes
#define ENUMDEF_HudNodeTypes
enum HudNodeTypes        { HudNodeTypes_UNRECOVERED = 0 };
#endif

class MapInfo;
class StatsMonitor;
class GameEvent;
class DemoRecorder;
namespace io { class PlayerInput; class BasicNetworkStats; }    
namespace world {
class IPlayer;
class IObject;
class IObjectTemplate;
 
 
struct MissileLockMessage
{
    unsigned int field00;
    int          field04;
    unsigned int field08;
    unsigned int field0C;
};

#ifndef ENUMDEF_VehicleType
#define ENUMDEF_VehicleType
enum VehicleType { VehicleType_UNRECOVERED = 0 };
#endif
    
}

class IGame : public IBase
{
public:
    virtual void  addRef() = 0;                                      
    virtual int   getRef() = 0;                                      
    virtual int   release() = 0;                                     
    virtual void* queryInterface(unsigned int) const = 0;            

    virtual ~IGame() = 0;                                            

    virtual bool  init() = 0;                                        
    virtual void  shutdown() = 0;                                    
    virtual bool  load() = 0;                                        
    virtual bool  loadPath(const std::string&) = 0;                  
    virtual bool  unload() = 0;                                      
    virtual StatsMonitor* getStatsMonitor() const = 0;               
    virtual bool  update(int steps, float dt) = 0;                   
                                                                     
    virtual bool  say(const std::string&) = 0;                       

    virtual TargetChannel      getCurrentChannel() = 0;              
    virtual void               setCurrentChannel(TargetChannel) = 0; 
    virtual int                getCurrentFlags() = 0;                
    virtual void               setCurrentFlags(int) = 0;             
    virtual ChannelMessageType getCurrentType() = 0;                 
    virtual void               setCurrentType(ChannelMessageType) = 0;  
    virtual MapInfo            getMapInfo() const = 0;               

     
    virtual bool radioMessage(TargetChannel, const std::string&, world::IPlayer*,
                              unsigned int, bool, bool) = 0;                                   
    virtual bool radioMessageFromPlayer(TargetChannel, const std::string&, unsigned int,
                                        unsigned int, bool, bool) = 0;                         
    virtual bool localRadioMessage(TargetChannel, const std::string&) = 0;                      
    virtual bool gameInfoMessage(TargetChannel, const std::string&, unsigned int,
                                 unsigned int, bool) = 0;                                      
    virtual bool localGameInfoMessage(TargetChannel, const std::string&) = 0;                   

    virtual void addPlayerInput(const io::PlayerInput&) = 0;         
    virtual int  getCurrentInputIndex() = 0;                         
    virtual void confirmGhost(int, unsigned int) = 0;                
    virtual void confirmReset(int) = 0;                              
     
    virtual world::IObject* createObjectOnAllClients(const world::IObjectTemplate*, Vec3, Vec3,
                                          bool, int, int) = 0;                                 
    virtual world::IObject* getObjectFromNetworkableId(const unsigned short&) const = 0;       
    virtual void createAndDestroyObject(const world::IObjectTemplate*) = 0;                    

    virtual void sendGameEventToAllPlaying(GameEvent*) = 0;          
    virtual void sendGameEventIfPlaying(unsigned int, GameEvent*) = 0;   
    virtual void sendGameEventToAll(GameEvent*) = 0;                 
    virtual void sendGameEvent(unsigned int, GameEvent*) = 0;        
    virtual void sendGameEventToAllConnected(GameEvent*) = 0;        
    virtual void sendGameEventIfConnected(unsigned int, GameEvent*) = 0;   
    virtual void sendMissileMessageToOccupyingPlayers(world::IObject*,
                                                      world::MissileLockMessage) = 0;          

    virtual bool destroyObject(world::IObject*) = 0;                 
    virtual bool enterVehicle(world::IPlayer*, world::IObject*, bool) = 0;   
    virtual bool exitVehicle(world::IPlayer*, bool, bool) = 0;       
    virtual std::string listPlayers() const = 0;                     

    virtual void joinSquad(int) = 0;                                 
    virtual void leaveSquad(int) = 0;                                
    virtual std::string listSquadMembers(int, int) = 0;              
    virtual std::string listSquads(int) = 0;                         
    virtual void changeSquadName(const std::string&, bool) = 0;      
    virtual void makeMeCommander() = 0;                              
    virtual void popNextCommanderApplicant(int) = 0;                 

    virtual std::string getSpottedMessage(unsigned short) = 0;       
    virtual void sendSpottedMessage(world::IPlayer*, unsigned short, Vec2,
                                    world::VehicleType) = 0;                                   
    virtual void callForSpecialist(world::IPlayer*, HudNodeTypes) = 0;   

     
     
    virtual void recordDemo(DemoRecorder*) = 0;                      
    virtual void stopRecording() = 0;                                
    virtual bool isPlayingDemo() = 0;                                
    virtual void setSimulationRate(int) = 0;                         
    virtual int  getSimulationRate() = 0;                            
                                                                     
    virtual void debugShowActiveGhosts(int) = 0;                     

    virtual const std::string& getCurrentMapName() const = 0;        
    virtual const std::string& getCurrentMapGameMode() const = 0;    
    virtual const std::string& getCurrentMapLevelPath() const = 0;   
    virtual int  getCurrentMapMaxPlayers() const = 0;                
    virtual int  getCurrentMapSize() const = 0;                      
    virtual void setCurrentMapSize(unsigned int) = 0;                

     
    virtual const io::BasicNetworkStats* getNetworkStats() const = 0;  
    virtual void sendUDPPacket(const char*, unsigned short, void*, int) = 0;   
    virtual void addTextToChatWindow(const char*) = 0;               
    virtual void failedExitVehicle(int) = 0;                         
    virtual bool isPunkBusterEnabled() const = 0;                    
    virtual bool getAbortLoadLevel() const = 0;                      
                                                                     

};

 
 
inline IGame::~IGame() /* RECON: unverified */ {}

 
 
extern IGame* game;

}  
}  

#endif  
