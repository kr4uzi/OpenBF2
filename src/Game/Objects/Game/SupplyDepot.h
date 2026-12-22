#line 1 "Game/Objects/Game/SupplyDepot.h"
 
#ifndef GAME_OBJECTS_GAME_SUPPLYDEPOT_H
#define GAME_OBJECTS_GAME_SUPPLYDEPOT_H
#include "../Base/SimpleObject.h"
#include "../Base/SimpleObjectTemplate.h"
#include <vector>

namespace dice { namespace hfe { namespace world {

class SupplyDepotTemplate : public SimpleObjectTemplate
{
public:
    SupplyDepotTemplate();
    virtual ~SupplyDepotTemplate();
    virtual unsigned int getClassID() const;
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool makeScript(io::IStream*);
    void addAmmoType(int, int, float, float);
    void addVehicleType(std::string, int, float, float);
    void setHealth(int, float, float);
    bool hasAmmoType(int);

    float m_radius;                    
    int m_team;
    bool m_workOnVehicles;
    bool m_workOnSoldiers;
    std::vector<int> m_ammoTypes;       
    std::vector<float> m_initialAmmo;
    std::vector<float> m_maxAmmo;
    std::vector<float> m_ammoRate;
    std::vector<float> m_inverseAmmoRate;
    std::vector<float> m_ammoRegeneration;
    float m_healRate;                  
    float m_inverseHealRate;
    float m_initialHealth;
    float m_maxHealth;                 
    float m_healthRegeneration;
    std::vector<std::string> m_vehicleNames;
    std::vector<float> m_initialRepair;
    std::vector<float> m_maxRepair;
    std::vector<float> m_repairRate;
    std::vector<float> m_inverseRepairRate;
    std::vector<float> m_repairRegeneration;
    float m_updateInterval;            
};

class SupplyDepot : public SimpleObject
{
public:
    explicit SupplyDepot(const SupplyDepotTemplate*);
    virtual ~SupplyDepot();
    virtual void init();
    virtual void destroy(bool);
    virtual void handleUpdate(float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    void update(float);
    void reset();
    void reloadAmmo(IObject*);
    void healSoldier(IObject*);
    void repairVehicle(IObject*);
    void workOnSoldiers();
    void workOnVehicles();
    bool getWorkOnVehicles();
    bool getWorkOnSoldiers();
    bool hasVehicleType(unsigned int);
    bool isHealing();
    bool isRepairing();
    bool isReloading();
     
     
    bool showRepairIconInMenu(IPlayer*);
    bool showHealIconInMenu(IPlayer*);
    bool showAmmoIconInMenu(IPlayer*);
    void debugInfo();
private:
    const SupplyDepotTemplate* m_depotTemplate;  
    int m_team;
    std::vector<float> m_ammo;
    std::vector<int> m_ammoToGive;
    std::vector<float> m_ammoTime;
    float m_health;
    std::vector<float> m_repair;
    std::vector<unsigned int> m_vehicleIds;
    float m_healthToGive;               
    bool m_hasRepair;
    bool m_hasAmmo;                     
    bool m_hasHeal;
    float m_lastUpdate;                 
};

} } }
#endif
