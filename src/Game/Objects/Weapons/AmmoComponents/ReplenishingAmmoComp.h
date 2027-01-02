/* RECON: partial */ #line 1 "Game/Objects/Weapons/AmmoComponents/ReplenishingAmmoComp.h"
 

#ifndef GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_REPLENISHINGAMMOCOMP_H
#define GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_REPLENISHINGAMMOCOMP_H

#include <iosfwd>
#include <vector>

#include "AmmoComp.h"
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class IPlayer;
class ISoldier;


#ifndef ENUMDEF_ReplenishingType
#define ENUMDEF_ReplenishingType
enum ReplenishingType {
    RTHeal = 0,
    RTAmmo = 1
};
#endif


 
 
std::ostream& operator<<(std::ostream& stream, ReplenishingType type);
std::istream& operator>>(std::istream& stream, ReplenishingType& type);

class ReplenishingAmmoCompTemplate;

class ReplenishingAmmoComp : public AmmoComp
{
public:
    explicit ReplenishingAmmoComp(ReplenishingAmmoCompTemplate* objectTemplate);
    virtual ~ReplenishingAmmoComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void* getAbilityObjectList();
    virtual bool getAbilityWorking();
    virtual float getAbility() const;
    virtual bool requestFire(bool released, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void fireStop(bool alternate);
    virtual bool requestReload(bool automatic);
    virtual void enable();

    virtual void queueReload();
    virtual bool canBeRefilled();
    virtual float refillPercent(float percent, bool testOnly);
    virtual unsigned int refillAbsolute(unsigned int amount, bool testOnly);
    virtual float getReloadTimeLeftInPercent() const;
    virtual int getMaxNrOfMags() const;
    virtual int getMagVectorSize() const;
    virtual std::vector<int>* getAmmo();

    virtual bool canReload() const;

private:
    void updateAbilityObjectAim();
    void updateAbilityObjectRadius();
    bool isAbilityWorkPossible(IObject* object);
    void taxAbility(float amount);
    ISoldier* getSoldier() const;

     
     
     
      volatile int m_refCount;
      std::vector<unsigned int> m_unusedValues;
      bool m_abilityStopped;
      bool m_releaseRequired;
                  
      ReplenishingAmmoCompTemplate* m_replenishingTemplate;
      float m_targetRefreshTimer;
      std::vector<WeakPtr<IObject> > m_abilityObjects;
};

class ReplenishingAmmoCompTemplate : public AmmoCompTemplate
{
public:
    ReplenishingAmmoCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);
    virtual ~ReplenishingAmmoCompTemplate();

    void setAbilityDrain(float value);
    void setAbilityStrength(float value);
    void setAbilityCost(float value) /* RECON: unverified */ { m_abilityCost = value; }
    void setAbilityMaterial(int value) /* RECON: unverified */ { m_abilityMaterial = value; }
    void setAbilityRadius(float value) /* RECON: unverified */ { m_abilityRadius = value; }
    void setReplenishingType(ReplenishingType value) /* RECON: unverified */ { m_replenishingType = value; }
    void setOnlyActiveWhileFiring(bool value) /* RECON: unverified */ { m_onlyActiveWhileFiring = value; }

    float getAbilityDrain() const /* RECON: unverified */ { return m_abilityDrain; }
    float getAbilityDrainPerTick() const /* RECON: unverified */ { return m_abilityDrainPerTick; }
    float getAbilityStrength() const /* RECON: unverified */ { return m_abilityStrength; }
    float getAbilityStrengthPerTick() const /* RECON: unverified */ { return m_abilityStrengthPerTick; }
    float getAbilityCost() const /* RECON: unverified */ { return m_abilityCost; }
    int getAbilityMaterial() const /* RECON: unverified */ { return m_abilityMaterial; }
    float getAbilityRadius() const /* RECON: unverified */ { return m_abilityRadius; }
    ReplenishingType getReplenishingType() const /* RECON: unverified */ { return m_replenishingType; }
    bool getOnlyActiveWhileFiring() const /* RECON: unverified */ { return m_onlyActiveWhileFiring; }

private:
    friend class ReplenishingAmmoComp; // [CHOSEN, not recovered] allows direct read of m_abilityRadius

    volatile int m_refCount;
    float m_abilityDrain;
    float m_abilityDrainPerTick;
    float m_abilityStrength;
    float m_abilityStrengthPerTick;
    float m_abilityCost;
    int m_abilityMaterial;
    float m_abilityRadius;
    ReplenishingType m_replenishingType;
    bool m_onlyActiveWhileFiring;
};

 
bool checkObjectTeam(IObject* object, IPlayer* player);
IWeaponObject* getPrimWeapon(IPlayer* player);

}  
}  
}  

#endif  
