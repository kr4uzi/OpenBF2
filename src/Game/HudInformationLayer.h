/* RECON: partial */ #line 1 "Game/HudInformationLayer.h"
 
#ifndef GAME_HUDINFORMATIONLAYER_H
#define GAME_HUDINFORMATIONLAYER_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include "../Core/IBase.h"
#include "../Core/WeakPtr.h"
#include "../Math/Vec3.h"
#include "IEventListener.h"
#include <map>
#include <string>
namespace dice { namespace hfe {
namespace hud { class HudBlinkManager; }
namespace world { class IObject; class KitTemplate; class WeaponHudCompTemplate; }
class HudInformationLayer : public IBase, public IEventListener
{
public:
    HudInformationLayer();  
    static IBase* create(unsigned int iid, IBase* outer);
     
    void addRef() ;
    int getRef() ;
    int release() ;  
    void* queryInterface(unsigned int) const ;

    virtual int registerBool(const std::string&, bool*);  
    virtual bool* getBoolById(int);                       
    virtual bool* getBoolByName(const std::string&);       
    virtual int registerInt(const std::string&, int*);     
    virtual int* getIntById(int);                          
    virtual int* getIntByName(const std::string&);          
    virtual int registerFloat(const std::string&, float*); 
    virtual float* getFloatById(int);                     
    virtual float* getFloatByName(const std::string&);      
    virtual int registerString(const std::string&, const char**);  
    virtual const char** getStringById(int);              
    virtual const char** getStringByName(const std::string&);  
    virtual int registerWideString(const std::string&, const wchar_t**);  
    virtual const wchar_t** getWideStringById(int);         
    virtual const wchar_t** getWideStringByName(const std::string&);  

    virtual void activateHud();                           
    virtual void deactivateHud();                         
    virtual void update(float);                           
     
    virtual bool unknown58();                             
    virtual bool unknown5C();                             
    virtual void setDeathMessage(std::wstring);            
    virtual void setDisconnectMessage(std::wstring);       
    virtual void updateString(const char**, const char*);   
    virtual void updateWideString(const wchar_t**, const wchar_t*);  
    virtual bool isWithinRadius(Vec3, Vec3, float);  
    using Function = bool (*)();
    using StringFunction = bool (__fastcall *)(const std::string&);
    virtual bool registerFunction(const std::string&, Function);  
    virtual Function getFunction(const std::string&);      
    virtual bool registerStringFunction(const std::string&, StringFunction);  
    virtual StringFunction getStringFunction(const std::string&);  
    virtual void refreshColors();                         
    virtual void updateKits(int team);                     
    virtual void setServerInfo(std::string, std::string, int);  
    virtual void setServerFavorite(bool);                  
    virtual ~HudInformationLayer();                       
    void handleEvent(EventCategory, unsigned int, EventNode*, void*) ;

private:
    template<class T> struct Storage {
        std::map<int, T*> values;
        typename std::map<int, T*>::iterator current;  
        Storage() : current() /* RECON: unverified */ {}
    };
    template<class T> int registerValue(Storage<T>&, const std::string&, T*, int);
    template<class T> T* findValue(Storage<T>&, int);
    void handleHudEvent(unsigned int, EventNode*, void*);
     
    void sendTicketLevelMessage(int level);
    void updateHitDirection(bool, float);
    void findClosestControlPoint();
    void setCloseToControlPointTeam(int);
    world::WeaponHudCompTemplate* getKitWeaponHud(world::KitTemplate*, int);
    void updateControlPointCounts();
    void updateLevelTime();
    void updateTickets();
    void updateKitUnlockBlink(float);
    void updateControlPointProgress();
    void refreshServerFavorite();
    int m_refCount;  
    Storage<bool> m_bools;
    Storage<int> m_ints;
    Storage<float> m_floats;
    Storage<const char*> m_strings;
    Storage<const wchar_t*> m_wideStrings;
    std::map<std::string, int> m_names;
     
     
    std::map<std::string, Function> m_functions;             
    std::map<std::string, StringFunction> m_stringFunctions; 
    int m_nextId;
    hud::HudBlinkManager* m_blinkers;  

     
     
    struct State {
        bool field88;  
        unsigned char unknown89[3];
        float FriendlyTicketBleed;  
        bool field90;  
        unsigned char unknown91[3];
        float EnemyTicketBleed;  
        bool field98;  
        unsigned char unknown99[3];
        WeakPtr<world::IObject> weakTarget;  
        const wchar_t* DeathMessage;  
        const wchar_t* DisconnectMessage;  
        bool CPInterfaceEnabled;  
        unsigned char unknowna9[3];
        float TimePreCPIsNeutral;  
        float TimePreCPIsTaken;  
        float FriendlyCPs;  
        float EnemyCPs;  
        float EnemyNeutralCPs;  
        float FriendlyNeutralCPs;  
        float EnemyFriendlyCPs;  
        float FriendlyEnemyCPs;  
        const char* FriendlyCPString;  
        const char* EnemyCPString;  
        const char* NeutralCPString;  
        float FriendlyVictoryAlpha;  
        float EnemyVictoryAlpha;  
        float MenuMapAlpha;  
        float MenuMapIconAlpha;  
        float MenuBackgroundRed;  
        float MenuBackgroundGreen;  
        float MenuBackgroundBlue;  
        float MenuBackgroundAlpha;  
        float FriendlyTextRed;  
        float FriendlyTextGreen;  
        float FriendlyTextBlue;  
        float FriendlyTextAlpha;  
        float EnemyTextRed;  
        float EnemyTextGreen;  
        float EnemyTextBlue;  
        float EnemyTextAlpha;  
        float FriendlyBrightRed;  
        float FriendlyBrightGreen;  
        float FriendlyBrightBlue;  
        float FriendlyBrightAlpha;  
        float EnemyBrightRed;  
        float EnemyBrightGreen;  
        float EnemyBrightBlue;  
        float EnemyBrightAlpha;  
        float FriendlyTeamTopRed;  
        float FriendlyTeamTopGreen;  
        float FriendlyTeamTopBlue;  
        float FriendlyTeamTopAlpha;  
        float EnemyTeamTopRed;  
        float EnemyTeamTopGreen;  
        float EnemyTeamTopBlue;  
        float EnemyTeamTopAlpha;  
        float FriendlyTicketRed;  
        float FriendlyTicketGreen;  
        float FriendlyTicketBlue;  
        float FriendlyTicketAlpha;  
        float EnemyTicketRed;  
        float EnemyTicketGreen;  
        float EnemyTicketBlue;  
        float EnemyTicketAlpha;  
        float CrossHairColorRed;  
        float CrossHairColorGreen;  
        float CrossHairColorBlue;  
        float CrossHairColorAlpha;  
        int OrderMenuPosX;  
        int OrderMenuPosY;  
        unsigned char unknown190[4];
        int MapZoom;  
        bool ShowIngameHud;  
        unsigned char unknown199[3];
        float field19c;  
        float HitDirectionAngle;  
        float field1a4;  
        bool HitDirectionShow;  
        bool TimeInfoShow;  
        bool SetupShow;  
        bool SayAllShow;  
        bool SaySquadShow;  
        bool SayTeamShow;  
        bool ChatListShow;  
        bool CloseToFlag;  
        bool CloseToAlliedCP;  
        bool CloseToAxisCP;  
        bool CloseToNeutralCP;  
        bool MedicInRadius;  
        bool RepairInRadius;  
        bool AmmoInRadius;  
        bool CloseToMine;  
        bool ShowRankUpIcon;  
        bool ShowMedalIcon;  
        bool PlayerRankIconShow;  
        bool PlayerKitIconShow;  
        unsigned char unknown1bb[1];
        const char* RankUpIconPathString;  
        const char* MedalIconPathString;  
        bool IngameHelpShow;  
        unsigned char unknown1c5[3];
        const wchar_t* IngameHelpString;  
        bool VictoryShow;  
        bool VictoryRankShow;  
        bool MapShow;  
        bool MapBorderShow;  
        bool MapBorderAlternateShow;  
        bool MapStatic;  
        bool SpawnShow;  
        bool SpawnInfoShow;  
        bool ScoreboardShow;  
        bool VoipListShow;  
        bool LevelsListShow;  
        bool MapFullSize;  
        bool MapMinSize;  
        bool MapFullSizeAndNotSpawnShow;  
        bool MapFullSizeAndSpawnShow;  
        bool SuicideButtonShow;  
        bool ObjectiveIconShow;  
        bool SquadOptionsShow;  
        bool JoinOptionShow;  
        bool KickOptionShow;  
        bool LeaveOptionShow;  
        bool InviteOptionShow;  
        bool MapMenuShow;  
        bool SquadLeaderMenuShow;  
        bool CommanderMenuShow;  
        bool ChoiceMenuShow;  
        bool CommanderShow;  
        bool SquadInterfaceShow;  
        bool RadioInterfaceShow;  
        bool RadioVehicleInterfaceShow;  
        bool SquadLeaderInterfaceShow;  
        bool CommanderInterfaceShow;  
        bool SpottedInterfaceShow;  
        bool DemoShow;  
        bool DemoCameraInterfaceShow;  
        bool DemoPlayerNameShow;  
        bool DemoRecInterfaceShow;  
        unsigned char unknown1f1[3];
        const char* DemoPlayerNameString;  
        const wchar_t* DemoPausePlayString;  
        const wchar_t* DemoCameraString;  
        bool MembersShow;  
        bool KitsShow;  
        bool kitShow[7];  
        unsigned char unknown209[3];
        const char* optionIcons[10];  
        bool EnemyTicketsShow;  
        bool FriendlyTicketsShow;  
        bool BarTopLeftShow;  
        bool BarTopRightShow;  
        bool PlayerScoreShow;  
        bool Team1Selected;  
        bool Team2Selected;  
        unsigned char unknown23b[1];
        int PlayerTeam;  
        bool kitSelected[7];  
        bool kitAbilityShow[35];  
        bool kitUnlockArrowShow[7];  
        bool kitUnlockShow[7];  
        float kitSprint[7];  
        float kitUnlockAlpha[7];  
        bool field2b0;  
        unsigned char unknown2b1[3];
        int field2b4;  
        bool weaponFlags[32];  
        const char* LocalScore;  
        const char* kitWeapon[7];  
        const char* kitAltWeapon[7];  
        const char* kitAbilityIcons[35];  
        const wchar_t* kitNames[7];  
        const char* kitIcons[7];  
        unsigned char unknown3d8[56];
        const wchar_t* squadNames[12];  
        const wchar_t* squadLeaderNames[12];  
        const wchar_t* radioNames[12];  
        const wchar_t* radioVehicleNames[12];  
        const wchar_t* commanderNames[12];  
        const char* EnemyTicketsString;  
        const char* FriendlyTicketsString;  
        const char* ScoreString;  
        const wchar_t* TimeToSpawnString;  
        const wchar_t* SpawnInfoString;  
        const char* LevelTime;  
        const wchar_t* ActiveLevel;  
        const char* FriendlyFlagIconPathString;  
        const char* EnemyFlagIconPathString;  
        const char* Team1FlagIconPathString;  
        const char* Team2FlagIconPathString;  
        const char* FriendlyTeamNameString;  
        const char* EnemyTeamNameString;  
        const wchar_t* Team1NameString;  
        const wchar_t* Team2NameString;  
        const char* RoundRestartString;  
        const char* FriendlyTeamWinsString;  
        const char* EnemyTeamWinsString;  
        const wchar_t* WinHeadlineString;  
        const char* weaponIcons[12];  
        const char* ServerNameString;  
        const char* ServerIPString;  
        const char* ServerPortString;  
        int field588;  
        bool ServerIsFavourite;  
        unsigned char unknown58d[3];
        const char* TotalNoOfPlayers;  
        const char* YesVotes;  
        const char* NoVotes;  
        bool ShowNightVisionGauge;  
        unsigned char unknown59d[3];
    } m_state;
    friend struct HudInformationLayerFixture;
};
} }
#endif
#endif
