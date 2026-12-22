/* RECON: partial */ #line 1 "Game/Objects/FireCompTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_FIRECOMPTEMPLATE_H      
#define GAME_OBJECTS_FIRECOMPTEMPLATE_H

#include <vector>

#include "../../Core/Random.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Input/Input.h"
#include "../../Math/Vec3.h"
#include "CompTemplateInterfaces.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
 

#ifndef ENUMFWD_FireRate
#define ENUMFWD_FireRate
enum FireRate {};
#endif


 
 
 
class FireCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
public:
    FireCompTemplate();

    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual ~FireCompTemplate();

    virtual bool  makeScript(io::IStream*);

     
    void setRoundsPerMinute(int roundsPerMinute);
    void setFireLaunchDelay(float delay);

     
    int getRoundsPerMinute() const /* RECON: unverified */ { return m_roundsPerMinute; }
    int getTimePerRound() const /* RECON: unverified */ { return m_timePerRound; }

    void setFireStartDelay(const RandomDistribution& delay) /* RECON: unverified */ { m_fireStartDelay = delay; }
    const RandomDistribution& getFireStartDelay() const /* RECON: unverified */ { return m_fireStartDelay; }

    float getFireLaunchDelay() const /* RECON: unverified */ { return m_fireLaunchDelay; }
    int getFireLaunchDelayInTicks() const /* RECON: unverified */ { return m_fireLaunchDelayTimes30; }

    void addFireRate(int rate) /* RECON: unverified */ { m_fireRates.push_back(static_cast<FireRate>(rate)); }
    const std::vector<FireRate>& getFireRates() const /* RECON: unverified */ { return m_fireRates; }

    void setFireInCameraDof(bool enabled) /* RECON: unverified */ { m_fireInCameraDof = enabled; }
    bool getFireInCameraDof() const /* RECON: unverified */ { return m_fireInCameraDof; }
    void setFireInCameraDofLocked(bool locked) /* RECON: unverified */ { m_fireInCameraDofLocked = locked; }
    bool getFireInCameraDofLocked() const /* RECON: unverified */ { return m_fireInCameraDofLocked; }

    void setBatchSize(int size) /* RECON: unverified */ { m_batchSize = size; }
    int getBatchSize() const /* RECON: unverified */ { return m_batchSize; }
    void setBurstSize(int size) /* RECON: unverified */ { m_burstSize = size; }
    int getBurstSize() const /* RECON: unverified */ { return m_burstSize; }

    void setFireInput(io::PlayerInputMap input) /* RECON: unverified */ { m_fireInput = input; }
    io::PlayerInputMap getFireInput() const /* RECON: unverified */ { return m_fireInput; }
    void setAltFireInput(io::PlayerInputMap input) /* RECON: unverified */ { m_altFireInput = input; }
    io::PlayerInputMap getAltFireInput() const /* RECON: unverified */ { return m_altFireInput; }
    void setIgnoreFireButton(io::PlayerInputMap input) /* RECON: unverified */ { m_ignoreFireButton = input; }
    io::PlayerInputMap getIgnoreFireButton() const /* RECON: unverified */ { return m_ignoreFireButton; }

#if !DEDICATED
    void setProjectileStartPosition(Vec3 position);
#else
    void setProjectileStartPosition(const Vec3& position)
    /* RECON: unverified */ {
        m_projectileStartPosition = position;
    }
#endif
    const Vec3& getProjectileStartPosition() const /* RECON: unverified */ { return m_projectileStartPosition; }

    void setProjectileStartRotation(const Vec3& rotation)
    /* RECON: unverified */ {
        m_projectileStartRotation = rotation;
    }
    const Vec3& getProjectileStartRotation() const /* RECON: unverified */ { return m_projectileStartRotation; }

    void setMaxProjectilesInWorld(int maximum) /* RECON: unverified */ { m_maxProjectilesInWorld = maximum; }
    int getMaxProjectilesInWorld() const /* RECON: unverified */ { return m_maxProjectilesInWorld; }

protected:
    RandomDistribution m_fireStartDelay;
    float               m_fireLaunchDelay;
    int                 m_fireLaunchDelayTimes30;

     
     
    int                 m_unknown24;                    
    int                 m_unknown28;                    

    std::vector<FireRate> m_fireRates;                  
    int                   m_roundsPerMinute;
    int                   m_timePerRound;               

    bool                m_fireInCameraDof;
    bool                m_fireInCameraDofLocked;
                                                         
    int                 m_batchSize;
    int                 m_burstSize;

    io::PlayerInputMap  m_fireInput;
    io::PlayerInputMap  m_altFireInput;
    io::PlayerInputMap  m_ignoreFireButton;

    Vec3          m_projectileStartPosition;
    Vec3          m_projectileStartRotation;

    int                 m_maxProjectilesInWorld;
};

}  
}  
}  

#endif  
