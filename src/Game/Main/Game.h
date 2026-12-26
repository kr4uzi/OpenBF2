/* RECON: partial */ #line 1 "Game/Main/Game.h"
 
 
 

#ifndef GAME_MAIN_GAME_H      
#define GAME_MAIN_GAME_H

#include "../IGame.h"
#include "../MapInfo.h"
#include "../../IO/Input/PlayerInput.h"

#include <iosfwd>
#include <list>
#include <string>

namespace dice {
namespace hfe {

 
std::istream& operator>>(std::istream& stream, TargetChannel& channel);
std::ostream& operator<<(std::ostream& stream, TargetChannel channel);

class Game : public IGame
{
public:
    Game();
    virtual ~Game();

    virtual bool load();
    virtual bool loadPath(const std::string&);

    virtual TargetChannel getCurrentChannel();
    virtual void setCurrentChannel(TargetChannel);
    virtual int getCurrentFlags();
    virtual void setCurrentFlags(int);
    virtual ChannelMessageType getCurrentType();
    virtual void setCurrentType(ChannelMessageType);
    virtual MapInfo getMapInfo() const { return m_mapInfo; }

    virtual bool localRadioMessage(TargetChannel, const std::string&);
    virtual bool localGameInfoMessage(TargetChannel, const std::string&);
    virtual void addPlayerInput(const io::PlayerInput&);
    virtual int getCurrentInputIndex();

    virtual world::IObject*
        getObjectFromNetworkableId(const unsigned short&) const;
    virtual void createAndDestroyObject(const world::IObjectTemplate*);
    virtual bool destroyObject(world::IObject*);

    virtual void joinSquad(int);
    virtual void leaveSquad(int);
    virtual std::string listSquadMembers(int, int);
    virtual std::string listSquads(int);
    virtual void changeSquadName(const std::string&, bool);
    virtual void makeMeCommander();
    virtual void popNextCommanderApplicant(int);
    virtual std::string getSpottedMessage(unsigned short);
    virtual void sendSpottedMessage(world::IPlayer*, unsigned short, Vec2,
                                    world::VehicleType);
    virtual void callForSpecialist(world::IPlayer*, HudNodeTypes);

    virtual const std::string& getCurrentMapName() const;
    virtual const std::string& getCurrentMapGameMode() const;
    virtual const std::string& getCurrentMapLevelPath() const;
    virtual int getCurrentMapMaxPlayers() const;
    virtual int getCurrentMapSize() const;
    virtual void setCurrentMapSize(unsigned int);
    virtual void failedExitVehicle(int);
    virtual bool getAbortLoadLevel() const;

     
    virtual void destroyPlayer(world::IPlayer*) = 0;                 

     
     
     
    void playbackRadioMessage(TargetChannel, ChannelMessageType, int, int, int);
    void outputChatString(TargetChannel, ChannelMessageType, int, int,
                          const std::string&);
    void outputChatString(TargetChannel, ChannelMessageType, int, int,
                          const std::wstring&);
    void outputChatString(ChannelMessageType, const std::string&,
                          world::IPlayer*, int);
    void outputChatString(ChannelMessageType, const std::wstring&,
                          world::IPlayer*, int);
    bool playerControlsLaserGuidedWeapon(world::IPlayer*);
    void internal_exitPco(world::IObject*);
    void internal_exitPlayerPco(world::IObject*);

     
     
    bool registerGameEvents();

    void registerStaticNetworkables();
    void unregisterStaticNetworkables();
    double getDeltaTime();
    void updateTriggerManager(float);
    void updateTriggerableManager(float);
    void updateWorldCollision(float);
    void destroyAllPlayers();

protected:
    MapInfo m_mapInfo;
     
    unsigned int m_currentMapSize;
    std::list<io::PlayerInput> m_playerInputs;
    double m_lastDeltaTimeMark;
    TargetChannel m_currentChannel;
    ChannelMessageType m_currentType;
    int m_currentFlags;
    bool m_abortLoadingLevel;
     
    int m_failedExitVehicleSoundId;
};

 
std::string getBF2Version();

 
 
#if DEDICATED
inline bool isDedicated() /* RECON: unverified */ { return true; }
inline bool isLightmapRenderingNode() /* RECON: unverified */ { return false; }
#else
bool isDedicated();                          
void setDedicated(bool dedicated);           
 
 
bool isLightmapRenderingNode();              
void setLightmapRenderingNode(bool node);    
#endif

}  
}  

#endif  
