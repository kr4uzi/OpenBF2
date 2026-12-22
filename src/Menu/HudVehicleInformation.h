/* RECON: partial */ #line 1 "Menu/HudVehicleInformation.h"
 
#ifndef MENU_HUDVEHICLEINFORMATION_H
#define MENU_HUDVEHICLEINFORMATION_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include "../Game/IEventListener.h"
#include <cstdint>
#include <set>
#include <string>
namespace dice { namespace meme { class System; class BfOccupiedVehicleData; class Bf2MenuMapNode; } }
namespace dice { namespace hfe { class HudInformationLayer; namespace world { class IObject; class IPlayer; class IObjectComponent; } } }
namespace dice { namespace hfe { namespace hud {
class BF2HudManager;
class HudBlinkManager;

 
void dispatchHudMapApplyVehicleZoom(meme::Bf2MenuMapNode*);

 
 
 
class HudVehicleInformationPrimary {
public:
    virtual void setSystem(meme::System*) = 0;
    virtual bool init() = 0;
    virtual bool refresh() = 0;  
    virtual void unknown0C() = 0;  
    virtual void unknown10() = 0;
    virtual void unknown14() = 0;
    virtual void unknown18() = 0;
    virtual void update(float) = 0;  
    virtual bool updatePostProcessing() = 0;
    virtual int getGuiIndex() = 0;
protected:
    ~HudVehicleInformationPrimary() /* RECON: unverified */ {}
};

class HudVehicleInformation : public HudVehicleInformationPrimary, public IEventListener {
public:
    HudVehicleInformation();  
    ~HudVehicleInformation();  
    void setSystem(meme::System*) ;
    bool init() ;  
    bool refresh() ;
    void unknown0C() ;
    void unknown10() ;
    void unknown14() ;
    void unknown18() ;
    void update(float) ;  
    bool updatePostProcessing() ;  
    int getGuiIndex() ;
    void handleEvent(EventCategory, unsigned int, EventNode*, void*) ;
    void reset(bool keepKilledState);
    void clear();
    void setCloseToMedic(bool);
    void setCloseToRepair(bool);
    void setCloseToAmmo(bool);
    void setMouseLook(bool);  
    bool canSelectWeapon(bool checkVehicle);  
     
     
    void updateHudMode();
private:
     
     
    void updateLayout();
    void updateProximity(float);
    void updatePlayerInformation(world::IObject*);
    void updatePlayerAngles(world::IPlayer*);
     
     
    float advanceOccupantTimer(float deltaTime);
     
    void updateVehicleArmor(world::IObject*);
    void updateVehicleInformation(world::IObject*, float);
    void updateVehicleAngles(world::IObject*);
     
    void handleGameEvent(unsigned int, EventNode*, void*);
    void handleHudEvent(unsigned int, EventNode*, void*);
    void refreshVehicle();  
     
    void applyHudState(int mode);   
    void updateGuiIndex();          
     
     
     
    void updateOccupantIcons(world::IObject*);
    void setupVehicle(world::IObject*);
    void setupOccupiedVehicle(world::IObject*, bool isLocalPlayer);  
     
    void handleMissileLockEvent(world::IPlayer* local, void* data);                  
    void handleCrossHairEvent(unsigned int id, world::IPlayer* local, void* data);
    void assignString(char*&, const char*);  
    void assignString(wchar_t*&, const wchar_t*);  
    friend class BF2HudManager;
     
     
    friend class HudAmmo;
    friend class ::dice::hfe::HudInformationLayer;
    friend struct HudVehicleInformationFixture;
    meme::System* m_system;  
    uint32_t m_unknown00c;  
    HudBlinkManager* m_blinkManager;  
    meme::BfOccupiedVehicleData* m_occupiedData;  
    float m_field018, m_field01c;  
    bool m_field020, m_field021;
    float m_field024;  
    std::string m_connectionMessage;  
    uint32_t m_unknown044, m_unknown048;  
    int m_occupantX[10];  
    int m_occupantY[10];  
     
    int m_maxClimbSpeed;  
    int m_guiIndex, m_field0a4, m_field0a8, m_field0ac, m_field0b0;
    float m_field0b4;
    bool m_usingParachute;  
    float m_field0bc;  
    uint32_t m_unknown0c0;  
    char* m_occupantNames[10];  
    bool m_occupantShow[10];  
    float m_occupantColors[10][3];  
     
    int m_field170;
     
    int   m_field174;
    float m_field178, m_field17c, m_field180, m_field184, m_field188;
    float m_bottomLeftHealthAlpha, m_bottomLeftVehicleAlpha;  
    float m_bottomLeftHealthFadedAlpha, m_bottomLeftVehicleFadedAlpha;  
    float m_field19c, m_field1a0;
    uint32_t m_unknown1a4;  
    float m_playerHealth, m_playerStamina, m_nightVisionGauge, m_vehicleStamina, m_vehicleArmor;
    float m_playerAngle, m_playerBanking, m_playerElevation;
    float m_vehicleAngle, m_vehicleTurretAngle, m_vehicleBanking, m_vehicleElevation;
    float m_vehicleElevationSpeedAngle, m_unknown1dc, m_gunnerAngle, m_torque, m_field1e8, m_torqueAngle;
    int m_angleOfAttack;  
    float m_playerHealthColor[4], m_vehicleArmorColor[4];  
    float m_playerSprintColor[4], m_vehicleSprintColor[4], m_nightVisionColor[4];  
     
     
     
    bool m_field244, m_playerStaminaShow, m_playerStaminaBlink, m_nightVisionGaugeShow;
    bool m_nightVisionGaugeBlink, m_vehicleStaminaShow, m_vehicleStaminaBlink, m_playerHealthShow;
    bool m_playerHealthBlink, m_unknown24d, m_vehiclePassengersShow, m_vehicleIconShow;
    bool m_vehicleArmorShow, m_vehicleArmorBlink, m_turretIconShow, m_killedState, m_warningIconShow;
    std::set<int> m_warningSources;  
    bool m_referenceCrossShow;  
    char* m_warningIconPath;  
    char* m_vehicleArmorString;
    char* m_playerHealthString;
    char* m_localKitName;
    char* m_vehicleName;
    char* m_vehicleIconPath;
    char* m_speedString;
    char* m_altitudeString;
    char* m_torqueString;
     
    float m_unknown28c;  
    bool m_closeToMedic, m_closeToRepair, m_closeToAmmo, m_field293, m_field294;
    bool m_squadInfoBarShow, m_showCommanderIcon, m_showSquadIcon;
    wchar_t* m_squadInfoText;  
    char* m_squadInfoIconPath;  
    int m_crossHairMode;  
    float m_field2a4, m_field2a8;
    bool m_field2ac;
    static char s_emptyString;  
    static wchar_t s_emptyWideString;  
};
} } }
#endif
#endif
