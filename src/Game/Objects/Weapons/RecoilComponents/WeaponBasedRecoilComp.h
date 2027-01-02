/* RECON: partial */ #line 1 "Game/Objects/Weapons/RecoilComponents/WeaponBasedRecoilComp.h"
 
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_WEAPONBASEDRECOILCOMP_H
#define GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_WEAPONBASEDRECOILCOMP_H

#include "../FireComponents/FireComp.h"
#include "../../CompTemplateBases.h"
#include "../../../../Core/Random.h"
#include "../../../../Math/Vec3.h"

#include <vector>

namespace dice {
namespace hfe {

namespace io { class IStream; }

namespace world {

class IObject;
class IObjectComponent;
class IObjectTemplate;

class IWeaponRecoilComp : public IWeaponComp
{
public:
    virtual ~IWeaponRecoilComp();                                       
    virtual void setZoom(int zoom) = 0;                                 
    virtual float getRecoilForceModifier() const = 0;                   
    virtual float getPitchRecoil() = 0;                                 
    virtual float getYawRecoil() = 0;                                   
    virtual const RandomDistribution& getRandomRecoilForceLeftRight() const = 0;
                                                                         
    virtual const RandomDistribution& getRandomRecoilForceUp() const = 0;
                                                                         
    virtual bool getGoBackOnRecoil() const = 0;                          
    virtual bool getHasRandomRecoilForce() const = 0;                    
    virtual const std::vector<float>& getRecoilVector() const = 0;       
};

class RecoilComp : public WeaponComp, public IWeaponRecoilComp
{
public:
    explicit RecoilComp(RecoilCompTemplate* objectTemplate);
    virtual ~RecoilComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent&);
    virtual bool preUpdate();
    virtual void updateComponent(float, unsigned int);
    virtual bool isSelectable() const;
    virtual void fireStop(bool);
    virtual bool requestFire(bool, bool);
    virtual void postFire(WeaponFireEvent&);
    virtual void fireComplete(unsigned int);
    virtual void postSwitchFireRate(FireRate);
    virtual bool requestReload(bool);
    virtual void reload(ReloadState);
    virtual void postReload();
    virtual void outOfAmmo(bool);
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject*);
    virtual void projectileWasReset(IObject*);
    virtual void enable();
    virtual void disable();
    virtual void stop();
    virtual bool busy();
    virtual void exit();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();

     
     
    virtual void setZoom(int);
    virtual float getPitchRecoil();
    virtual float getYawRecoil();
    virtual bool getGoBackOnRecoil() const;
    virtual const RandomDistribution& getRandomRecoilForceUp() const;
    virtual const RandomDistribution& getRandomRecoilForceLeftRight() const;
    virtual bool getHasRandomRecoilForce() const;
    virtual float getRecoilForceModifier() const;
    virtual const std::vector<float>& getRecoilVector() const;

protected:
      volatile int m_recoilRefCount;
      RandomDistribution m_defaultDistribution;
     
     
      unsigned char m_unresolved2C[0x2C];
      RecoilCompTemplate* m_recoilTemplate;
};

class WeaponBasedRecoilCompTemplate;

class WeaponBasedRecoilComp : public RecoilComp
{
public:
    explicit WeaponBasedRecoilComp(WeaponBasedRecoilCompTemplate* objectTemplate);
    virtual ~WeaponBasedRecoilComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;
    virtual void initComponent(WeaponInitEvent&);
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void postFire(WeaponFireEvent& event);

private:
      volatile int m_weaponRefCount;
      Vec3 m_savedRelativePosition;
      unsigned int m_recoilEndTick;
      unsigned int m_returnEndTick;
      WeaponBasedRecoilCompTemplate* m_weaponTemplate;
};

class WeaponBasedRecoilCompTemplate : public RecoilCompTemplate
{
public:
    WeaponBasedRecoilCompTemplate();
    virtual ~WeaponBasedRecoilCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

     
     
    void setRecoilForce(float value) /* RECON: unverified */ { m_recoilForce = value; }
    float getRecoilForce() const /* RECON: unverified */ { return m_recoilForce; }
    void setRecoilSpeed(float value);
    float getRecoilSpeed() const /* RECON: unverified */ { return m_recoilSpeed; }
    void setRecoilSpeedGB(float value);
    float getRecoilSpeedGB() const /* RECON: unverified */ { return m_recoilSpeedGB; }
    void setRecoilSize(float value) /* RECON: unverified */ { m_recoilSize = value; }
    float getRecoilSize() const /* RECON: unverified */ { return m_recoilSize; }
    void setCameraRecoilSpeed(float value) /* RECON: unverified */ { m_cameraRecoilSpeed = value; }
    float getCameraRecoilSpeed() const /* RECON: unverified */ { return m_cameraRecoilSpeed; }
    void setCameraRecoilSize(float value) /* RECON: unverified */ { m_cameraRecoilSize = value; }
    float getCameraRecoilSize() const /* RECON: unverified */ { return m_cameraRecoilSize; }

    float getRecoilSpeedPeriod() const /* RECON: unverified */ { return m_recoilSpeedPeriod; }
    float getRecoilSpeedGBPeriod() const /* RECON: unverified */ { return m_recoilSpeedGBPeriod; }

private:
    friend class WeaponBasedRecoilComp; // [CHOSEN, not recovered] direct member reads in postFire
      volatile int m_refCount;
      float m_recoilForce;
      float m_recoilSpeed;
      float m_recoilSpeedGB;
      float m_recoilSize;
      float m_recoilSpeedPeriod;
      float m_recoilSpeedGBPeriod;
      float m_cameraRecoilSpeed;
      float m_cameraRecoilSize;
};

#if defined(_M_IX86) || defined(__i386__)






#endif

}  
}  
}  

#endif  
