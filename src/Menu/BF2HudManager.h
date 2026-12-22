#line 1 "Menu/BF2HudManager.h"
 
 
#ifndef MENU_BF2HUDMANAGER_H
#define MENU_BF2HUDMANAGER_H

#include "../Core/BuildConfig.h"
#if !DEDICATED
#include "../IO/IInputFilter.h"
#include "../Game/IEventListener.h"
#include "../Game/IGame.h"  
#include "../Game/GameEvents/RequestEvent.h"  
#include "../Game/GameLogic/SquadManager/SquadOrder.h"  
#include "../Math/Vec3.h"
#include <cstdint>
#include <list>
#include <string>
#include <vector>

namespace dice { namespace meme { class Data; class BfEditData; class BfListBoxData; class BfOccupiedVehicleData; class Bf2MenuMapNode; class Bf2PictureNode; } }
namespace dice { namespace hfe {
struct SquadOrder;
class ISound;
namespace menu { class Ref2System; }
namespace world { class IPlayer; class ICameraObject; class ISoldier; class Kit; }
namespace hud {

 
 
 
 
std::wstring convertHudEventText(const std::string& text);
class HudBlinkManager;
class HudInformationAdapter;
class Bf2HudBuilder;
class HudLoadingScreen;
class HudAwardCatalogue;  
typedef HudAwardCatalogue HudInitOwner;
class HudRadio;
class HudChat;
 
 
class HudQuestionManager;  
class HudScoreboard;
class HudVoip;
class HudVoteMap;
class HudKitSelection;    
class HudAmmo;
class HudVehicleInformation;
typedef meme::Bf2MenuMapNode HudMap;  
class HudSquad;
class HudCommander;
class HudMessages;

 
struct HudPendingRequest { int squad, type; float remaining; };

class BF2HudManager : public io::IInputFilter, public IEventListener
{
public:
    BF2HudManager();                                   
    ~BF2HudManager() ;                         
    bool filterGameInput(io::GameInput&) ;      
    bool filterPlayerInput(io::PlayerInput&) ;  
    virtual bool init();                              
     
     
    virtual bool onLevelLoaded();                      
    virtual bool onLevelUnloaded();                    
    virtual bool refresh();                           
    virtual void paint();                             
    virtual void setPaint(bool enabled);               
    virtual void setUpdate(bool enabled);              
    virtual bool update(float dt, world::IPlayer*, Vec3 lookDirection);  
    virtual menu::Ref2System* getSystem();              
    virtual bool hasActiveMenu();                      
    virtual void getString(meme::Data*, std::string& out);  
    virtual std::wstring getLocalizedString(std::string key);  
     
    virtual std::wstring replaceWideToken(std::wstring text, std::string token,
                                         std::wstring replacement);  
    virtual std::wstring replaceWideTokenFromString(std::wstring text, std::string token,
                                                   std::string replacement);  
    virtual std::wstring replaceWideTokenFromInt(std::wstring text, std::string token,
                                                int replacement);  
    virtual std::wstring replaceStringTokenFromInt(std::string text, std::string token,
                                                  int replacement);  
    virtual std::wstring replaceStringToken(std::string text, std::string token,
                                            std::string replacement);  
    virtual std::string toNarrowString(const std::wstring& text);  
    virtual std::wstring toWideString(const std::string& text);    
    virtual std::wstring replaceWideInputKeys(std::wstring text);  
    virtual std::string replaceInputKeys(std::string text);        
     
    virtual intptr_t getPlayerVehicleIcon(world::IPlayer*, bool typeIcon);
    virtual intptr_t getPlayerKitIcon(world::IPlayer*, bool mapIcon, bool spotted);
    virtual intptr_t getPlayerRankIcon(world::IPlayer*);  
    virtual intptr_t getVehicleTypeIcon(int type);  
    virtual world::ICameraObject* getCameraObject(int team);
    virtual int getPlayerVehicleType(world::IPlayer*);
    virtual void showRankUpIcon(std::string path, float seconds);
    virtual void showMedalIcon(std::string path, float seconds);  
    virtual void showWideHelp(std::wstring text, float seconds);
    virtual void showHelp(std::string text, float seconds);
     
     
    virtual void selectBoolColor(bool value, bool comparison,
        float& r, float& g, float& b, float& a,
        float unequalR, float unequalG, float unequalB, float unequalA,
        float equalR, float equalG, float equalB, float equalA);
    virtual void selectFloatColor(float value, float comparison,
        float& r, float& g, float& b, float& a,
        float otherR, float otherG, float otherB, float otherA,
        float lessR, float lessG, float lessB, float lessA);  
    virtual world::Kit* getPlayerKit(world::IPlayer*);
    virtual world::ISoldier* getPlayerSoldier(world::IPlayer*);
    virtual bool isPlayerOnFoot(world::IPlayer*);
    virtual int getLocalPlayerTeam();                  
    virtual void ignorePlayer(int id);                 
    virtual void unignorePlayer(int id);               
    virtual bool isPlayerIgnored(int id);              
    virtual std::string listIgnoredPlayers();          
    virtual void toggleSayAll(bool alternateInput);    
    virtual void toggleSayTeam(bool alternateInput);   
    virtual void toggleSaySquad(bool alternateInput);  
    virtual bool closeChat();                         
    virtual void outputChatMessage(std::string text);  
    virtual bool isChatActive();                      
    virtual bool isSayAllActive();                    
    virtual bool isSayTeamActive();                   
    virtual bool isSaySquadActive();                  
     
    virtual bool processChatInput(io::GameInput&, int ignoredCharacter, meme::BfEditData*);  
    virtual void sendSayAllText(std::string text);      
    virtual bool sendSayAll();                        
    virtual void sendSayTeamText(std::string text);     
    virtual bool sendSayTeam();                       
    virtual void sendSaySquadText(std::string text);    
    virtual bool sendSaySquad();                      
    virtual bool getChatFlag089();                    
    virtual void tickChatHook(float dt);              
    virtual void enableVOHelpMessage(int id);          
    virtual void disableVOHelpMessage(int id);         
    virtual void showDisconnectMessage(std::wstring text);  
    virtual void clearDisconnectMessage();
    virtual void showConnectionMessage(std::wstring text);
    virtual void clearConnectionMessage();            
    virtual void clearDeathMessage();
    virtual void setMenuLoading(bool loading);
    virtual bool isMenuLoading();
    virtual void addGlobalChat(std::wstring text, world::IPlayer*, int team);  
    virtual void addTeamChat(std::wstring text, world::IPlayer*, int team);
    virtual void addSquadChat(std::wstring text, world::IPlayer*, int team);
    virtual void addRadioChat(std::wstring text, world::IPlayer*, int team, int alternateCategory);
    virtual void addCommanderChat(std::wstring text, world::IPlayer*, int team);  
    virtual void addServerChat(std::wstring text, int team);
    virtual void addServerTeamChat(std::wstring text, int team);
    virtual void sendKitMessage();
    virtual void sendSpottedMessage(bool announce, world::VehicleType type);  
    virtual void refreshChatCategory(int category);
    virtual void setSpottedObjectId(unsigned short id);
    virtual void setSpottedPosition(Vec3 position);    
    virtual bool findSpottedTarget(world::IObject*& object, Vec3& position, float distance, bool vehiclePosition);  
    virtual bool isWithinAimThreshold(world::IObject*, float threshold);
    virtual void setAimThreshold(float threshold);    
    virtual void callForMedic();
    virtual void callForRevive();                     
    virtual void callForAmmo();
    virtual void callForRepair();
    virtual bool isPointerEnabled();
    virtual void enablePointer(intptr_t texture, int mode);  
    virtual void disablePointer();
    virtual bool setPointerSize(int width, int height);
    virtual bool setMouseTextureEmpty(std::string);
    virtual bool setMouseTextureFull(std::string);    
    virtual bool setMouseTextureArtillery(std::string);
    virtual bool setMouseTextureUAV(std::string);
    virtual bool setMouseTextureSupply(std::string);
    virtual bool setMouseTextureCancel(std::string);  
    virtual bool setCommMouseSensitivity(int value);
    virtual bool setPointerMouseSensitivity(int value);
    virtual bool setCommPos(int x, int y);
    virtual bool setCommSize(int width, int height);  
    virtual bool setCommMousePos(int x, int y);        
    virtual bool setSpottedMenuPos(int x, int y);      
    virtual bool setSpottedMenuSize(int width, int height);  
    virtual bool setSpottedMousePos(int x, int y);     
    virtual void setMaximumNrOfCPs(int value);         
    virtual int getMaximumNrOfCPs();                  
    virtual void handleGameInput(float dt, io::GameInput&);  
    virtual void setDone(bool done);                  
    virtual bool getPaint();                          
    virtual bool getUpdate();                         
    virtual meme::BfEditData* getEditData(int selector);  
    virtual meme::BfListBoxData* getListData(int selector);  
     
     
    virtual meme::Data* getStringData(int selector);   
    virtual meme::BfOccupiedVehicleData* getOccupiedVehicleData(int selector);  
    virtual void toggleMode(int first, int second);    
     
    void toggleHudMode(int mode);
    bool isSquadMode();
    virtual void setMode(int mode, bool savePrevious);  
    virtual int getMode();                            
    virtual int getPreviousMode();                    
    virtual bool unknown1E8();                        
    virtual bool isCommanderShown();                  
    virtual bool wasCommanderMode();                  
    virtual bool isCommanderMode(int mode);            
    virtual bool isScoreboardMode();                   
    virtual bool isOrderMode();                        
    virtual bool activateRadio(HudRadio*);
    virtual void openRadio(bool alternate);
    virtual void openSquadRadio(bool alternate);
    virtual bool updateRadioMode();                   
    virtual void resetRadio(HudRadio*);
    virtual void setSpottedMenuActive();
    virtual HudQuestionManager* getQuestionManager();
    virtual Bf2HudBuilder* getBuilder();               
    virtual HudScoreboard* getScoreboard();
    virtual HudVoip* getVoip();
    virtual HudVoteMap* getVoteMap();
    virtual HudRadio* getSquadRadio();                 
    virtual HudRadio* getVehicleRadio();
    virtual HudRadio* getInfantryRadio();              
    virtual HudRadio* getSquadLeaderRadio();           
    virtual HudRadio* getCommanderRadio();             
    virtual HudKitSelection* getKitSelection();        
    virtual HudInformationAdapter* getInformationAdapter();
     
     
     
     
    virtual HudAmmo* getAmmo();                    
    virtual HudVehicleInformation* getVehicleInformation();  
    virtual HudMap* getMap();                      
    virtual HudSquad* getSquad();                  
    virtual HudCommander* getCommander();          
    virtual HudMessages* getMessages();            
    virtual bool getFlag229();                     
    virtual bool getFlag22A();                     
    virtual void setFlagE7(bool);                  
    virtual bool isSquadRenameActive();            
    virtual void setSquadRenameActive(bool);       
    virtual bool isSquadCreateActive();            
    virtual void setSquadCreateActive(bool);       
    virtual std::string getSquadText();            
    virtual void setFlagE6(bool);                  
    virtual void setSquadEditText(std::string);    
    virtual std::string getSquadEditText();        
    virtual void submitSquadCreate();             
    virtual void prepareSquadCreate(bool);        
    virtual void createSquad(std::string);        
    virtual void submitSquadRename();             
    virtual void prepareSquadRename(bool);        
    virtual void leaveSquad();                    
    virtual int findEmptySquad(int team);         
    virtual void sendRequestForOrder();           
    virtual void sendRequestEvent(int team, int squad, RequestEvent::RequestTypes);
                                                  
    virtual void commanderApply();               
    virtual void commanderResign();               
    virtual void commanderMutiny();               
    virtual void artillery();                     
    virtual bool launchArtillery(bool silent);    
    virtual bool satellite(bool silent);          
    virtual bool supplies(bool silent);           
    virtual bool uav(bool silent);                
    virtual bool vehicleDrop(bool silent);        
    virtual bool isVehicleDropPositionValid(const Vec3& position);  
    virtual void toggleArtilleryState();           
    virtual void toggleUAVState();                 
    virtual void toggleSupplyState();              
    virtual void toggleVehicleDropState();         
    virtual void accept(bool accepted);           
    virtual bool setCommanderCameraPosition(Vec2 position);  
    virtual bool zoomCommander();                 
    virtual Vec2 getCommanderPosition(bool relative);  
    virtual Vec3 screenToWorld(Vec2 position);     
    virtual Vec3 worldToScreen(Vec3 position);     
    virtual void setSatelliteEnabled(bool);        
    virtual bool getSatelliteEnabled();            
    virtual void setUAVEnabled(bool);              
    virtual bool getUAVEnabled();                  
    virtual void setArtilleryEnabled(bool);         
    virtual bool getArtilleryEnabled();             
    virtual void setSatelliteAvailability(float);  
    virtual float getSatelliteAvailability();      
    virtual void setArtilleryAvailability(float);  
    virtual float getArtilleryAvailability();      
    virtual void setUAVAvailability(float);        
    virtual float getUAVAvailability();            
    virtual void setVehicleDropAvailability(float);  
    virtual float getVehicleDropAvailability();   
    virtual void updateOrderPositionColor(const Vec3& position);  
    virtual void sendOrder(int type, bool);        
    virtual void sendRequest(int type, bool);      
    virtual void setSquadOrder(const SquadOrder&);  
    virtual void toggleSquadCommander();           
    virtual bool isPlayerAlive(world::IPlayer*);   
    virtual void onManDown();                     
    virtual void onSpawn();                       
    virtual float getCommanderCameraHeight();     
    virtual void queueConsoleCommand(const std::string&);  
    virtual void executeQueuedConsoleCommands();  
    virtual void playRoundResultSound();          
    virtual void showRoundResult();               
    virtual void addTextureAtlas(const std::string&);  
    virtual void addFavouriteServer(bool);        
    virtual const std::list<std::string>& getAtlasList();  
    void handleEvent(EventCategory, unsigned int, EventNode*, void*) ;
     
    void selectSquadCreateName();

private:
    friend struct BF2HudOrdersFixture;
    bool registerHudEvents();                         
    bool registerHudFunctions();                      
    bool registerHudData();                           
    void cacheMouseInput(bool button);                
    void respondToRequest(bool accepted, int squad, int orderType, int requestType);  
    void sendSquadReply(int squad, std::string message, bool announce);  
    void configureMap(const std::string& mapName);     
    void resetHudState();
     
    void handleHudEvent(unsigned int, EventNode*, void*);
    void applyModeTransition();  
    void announceSquadOrder(SquadOrder*, int squad);  
    void announceSquadRequest(int squad, int type);  
     
     
    bool isRequestAvailable(int type);                
    std::wstring getRequestName(int type);            
    void deferSquadRequest(int squad, int type);      
    void handleGameEvent(unsigned int, EventNode*, void*);  
    void handleGameLogicEvent(unsigned int, EventNode*, void*);
    void updateMapPosition(world::IPlayer*, Vec3);     
    void updateModeWidgets(float);
    void updateNotifications(float);
    void updateDemoHelp(float);
    bool updatePendingRequests(float);
    bool isVehicleDropPositionBlocked(const Vec3&);    

     
     
     
    uint32_t m_field008, m_field00c;                
    std::wstring m_field010;
    uint32_t m_field02c[3];                        
    std::wstring m_field038;
    uint32_t m_field054[3];                        
    std::wstring m_field060;
    uint32_t m_field07c;                           
    unsigned char m_field080;
    bool m_field081;                                   
    unsigned char m_field082[2];                       
    int m_field084;
    bool m_field088;
    bool m_field089;                                   
    std::string m_field08c;
    meme::Data* m_field0a8[2];                         
    bool m_field0b0, m_field0b1, m_field0b2;
    meme::BfEditData* m_field0b4[2];                    
    bool m_field0bc, m_field0bd, m_field0be, m_field0bf;
    std::string m_field0c0;
    meme::Data* m_field0dc;                            
    meme::BfEditData* m_field0e0;                       
    bool m_field0e4, m_field0e5, m_field0e6, m_field0e7;
    std::list<int> m_field0e8;                          
    menu::Ref2System* ref2System;
    HudMap* hudMap;
    Bf2HudBuilder* m_field0fc;  
    HudQuestionManager* m_field100;
    HudInformationAdapter* m_field104;
    HudRadio* m_field108;
    HudRadio* m_field10c;
    HudRadio* m_field110;
    HudRadio* m_field114;
    HudRadio* m_field118;
    HudKitSelection* m_field11c;
    HudScoreboard* m_field120;
    HudVoip* m_field124;
    HudVoteMap* m_field128;
    HudAmmo* hudAmmo;
    HudVehicleInformation* hudVehicleInformation;
    HudLoadingScreen* m_field134;  
    HudSquad* m_field138;
    HudCommander* m_field13c;
    HudChat* m_field140;
    HudChat* hudChat;
    HudMessages* m_field148;
    HudInitOwner* m_field14c;
    int m_field150;
    float m_field154, m_field158;
    bool m_field15c;
    uint32_t m_field160;                           
     
    uintptr_t m_field164, m_field168, m_field16c, m_field170, m_field174;
    uintptr_t m_field178;                          
    int m_field17c, m_field180;
    uintptr_t m_field184, m_field188;              
    intptr_t m_field18c[22];                      
    unsigned short m_field1e4;                         
    Vec3 m_field1e8;                                   
    float m_field1f4;
    float m_field1f8, m_field1fc;
    float m_field200, m_field204, m_field208, m_field20c;
    float m_field210, m_field214;
    float m_field218, m_field21c, m_field220, m_field224;
    bool m_field228, m_field229, m_field22a;
    float m_field22c;                                  
    bool m_field230;
    float m_field234, m_field238;                       
    float m_field23c;                                  
    bool m_field240, m_field241, m_field242;
    int m_field244;
    bool m_field248, m_field249, m_field24a, m_field24b, m_field24c, m_field24d;
    int m_field250, m_field254;                         
    meme::Bf2PictureNode* m_field258;                  
    uint32_t m_field25c, m_field260;
    float m_field264, m_field268, m_field26c;
    SquadOrder m_order;                               
    float m_field2a0, m_field2a4, m_field2a8, m_field2ac;
    bool m_field2b0;                                    
    float m_field2b4, m_field2b8, m_field2bc;             
    bool m_field2c0, m_field2c1, m_field2c2;
    float m_field2c4, m_field2c8, m_field2cc;
    float m_field2d0, m_field2d4, m_field2d8;
    HudBlinkManager* m_field2dc;
    std::list<std::string> m_field2e0;
    int m_field2ec;
    ISound* m_field2f0;                                
    bool m_field2f4, m_field2f5;
    float m_field2f8;                                  
    bool m_field2fc;
    float m_field300;                                  
    std::string m_field304;
    bool m_field320;
    int m_field324, m_field328;
    std::vector<HudPendingRequest> m_field32c;          
    std::list<std::string> m_field33c;
    uint32_t m_field348, m_field34c;
    float m_field350, m_field354, m_field358;
    bool m_field35c;
};

} } }
#endif
#endif
