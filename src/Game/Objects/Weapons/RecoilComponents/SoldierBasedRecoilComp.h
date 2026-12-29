/* RECON: partial */ #line 1 "Game/Objects/Weapons/RecoilComponents/SoldierBasedRecoilComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_SOLDIERBASEDRECOILCOMP_H
#define GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_SOLDIERBASEDRECOILCOMP_H

#include <vector>

#include "WeaponBasedRecoilComp.h"
#include "../../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

class SoldierBasedRecoilCompTemplate;

struct ZeroRandomDistribution : public RandomDistribution
{
    ZeroRandomDistribution() /* RECON: unverified */ { value = 0.0f; }
};

class SoldierBasedRecoilComp : public RecoilComp
{
public:
    explicit SoldierBasedRecoilComp(SoldierBasedRecoilCompTemplate* objectTemplate);
    virtual ~SoldierBasedRecoilComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void postFire(WeaponFireEvent& event);
    virtual void setZoom(int zoom);
    virtual float getPitchRecoil();
    virtual float getYawRecoil();
#if DEDICATED && !defined(_MSC_VER)
     
    float getRecoilExtended(bool pitch);
#endif
    virtual bool getGoBackOnRecoil() const;
    virtual const RandomDistribution& getRandomRecoilForceUp() const;
    virtual const RandomDistribution& getRandomRecoilForceLeftRight() const;
    virtual bool getHasRandomRecoilForce() const;
    virtual float getRecoilForceModifier() const;
    virtual const std::vector<float>& getRecoilVector() const;

    virtual void disable();
    virtual void reset();

private:
    void calcRecoil();
    float getRecoil(float recoil);
#if DEDICATED && !defined(_MSC_VER)
    float getRecoilValueExtended(float recoil);
#endif
    unsigned int tickAtRetailIndex(int index) const;

      volatile int m_soldierRefCount;
     
      unsigned int m_recoilTicks[10];
      int m_currentRecoilIndex;
      bool m_zoomed;
      unsigned char m_padding8D[3];
      float m_pitchRecoil;
      float m_yawRecoil;
      SoldierBasedRecoilCompTemplate* m_soldierTemplate;
};

class SoldierBasedRecoilCompTemplate : public RecoilCompTemplate
{
public:
    SoldierBasedRecoilCompTemplate();
    virtual ~SoldierBasedRecoilCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void setTemplate(IObjectTemplate* objectTemplate);
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

     
     
    void setHasRecoilForce(bool value) /* RECON: unverified */ { m_hasRecoilForce = value; }
    bool getHasRecoilForce() const /* RECON: unverified */ { return m_hasRecoilForce; }
    void setGoBackOnRecoil(bool value);
    bool getGoBackOnRecoil() const /* RECON: unverified */ { return m_goBackOnRecoil; }
    void setRecoilForceUp(const RandomDistribution& value) /* RECON: unverified */ { m_recoilForceUp = value; }
    const RandomDistribution& getRecoilForceUp() const /* RECON: unverified */ { return m_recoilForceUp; }
    void setRecoilForceLeftRight(const RandomDistribution& value)
    /* RECON: unverified */ {
        static_cast<RandomDistribution&>(m_recoilForceLeftRight) = value;
    }
    const RandomDistribution& getRecoilForceLeftRight() const
    /* RECON: unverified */ {
        return m_recoilForceLeftRight;
    }
    void setZoomModifier(float value) /* RECON: unverified */ { m_zoomModifier = value; }
    float getZoomModifier() const /* RECON: unverified */ { return m_zoomModifier; }
    void setRecoilGraphNumFrames(int value);
    int getRecoilGraphFrameCount() const /* RECON: unverified */ { return m_recoilGraphFrameCount; }
    void setRecoilGraphExponent(float value);
    float getRecoilGraphExponent() const /* RECON: unverified */ { return m_recoilGraphExponent; }
    void setRecoilGraphTotalMove(float value);
    float getRecoilGraphTotalMovement() const /* RECON: unverified */ { return m_recoilGraphTotalMovement; }
    const std::vector<float>& getRecoilGraph() const /* RECON: unverified */ { return m_recoilGraph; }
    const std::vector<float>& getRecoilGraphGoBack() const /* RECON: unverified */ { return m_recoilGraphGoBack; }

private:
    void calcRecoilVectors();

      volatile int m_soldierRefCount;
      RandomDistribution m_recoilForceUp;
      ZeroRandomDistribution m_recoilForceLeftRight;
      bool m_hasRecoilForce;
      bool m_goBackOnRecoil;
      unsigned char m_padding36[2];
      float m_zoomModifier;
      int m_recoilGraphFrameCount;
      float m_recoilGraphExponent;
      float m_recoilGraphTotalMovement;
     
      std::vector<float> m_recoilGraph;
      std::vector<float> m_recoilGraphGoBack;
};

#if defined(_M_IX86) || defined(__i386__)


#endif
#if defined(__i386__) && !defined(_MSC_VER)


#endif

}  
}  
}  

#endif  
