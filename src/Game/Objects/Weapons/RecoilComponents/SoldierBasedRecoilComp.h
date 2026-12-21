#ifndef GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_SOLDIERBASEDRECOILCOMP_H
#define GAME_OBJECTS_WEAPONS_RECOILCOMPONENTS_SOLDIERBASEDRECOILCOMP_H

#include <vector>

#include "WeaponBasedRecoilComp.h"
#include "../../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

class SoldierBasedRecoilCompTemplate;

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

    bf2x87::Real getRecoilExtended(bool pitch);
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
    bf2x87::Real getRecoilValueExtended(float recoil);
    unsigned int tickAtRetailIndex(int index) const;

      int m_soldierRefCount;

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

    void setHasRecoilForce(bool value) { m_hasRecoilForce = value; }
    bool getHasRecoilForce() const { return m_hasRecoilForce; }
    void setGoBackOnRecoil(bool value);
    bool getGoBackOnRecoil() const { return m_goBackOnRecoil; }
    void setRecoilForceUp(const RandomDistribution& value) { m_recoilForceUp = value; }
    const RandomDistribution& getRecoilForceUp() const { return m_recoilForceUp; }
    void setRecoilForceLeftRight(const RandomDistribution& value)
    {
        m_recoilForceLeftRight = value;
    }
    const RandomDistribution& getRecoilForceLeftRight() const
    {
        return m_recoilForceLeftRight;
    }
    void setZoomModifier(float value) { m_zoomModifier = value; }
    float getZoomModifier() const { return m_zoomModifier; }
    void setRecoilGraphNumFrames(int value);
    int getRecoilGraphFrameCount() const { return m_recoilGraphFrameCount; }
    void setRecoilGraphExponent(float value);
    float getRecoilGraphExponent() const { return m_recoilGraphExponent; }
    void setRecoilGraphTotalMove(float value);
    float getRecoilGraphTotalMovement() const { return m_recoilGraphTotalMovement; }
    const std::vector<float>& getRecoilGraph() const { return m_recoilGraph; }
    const std::vector<float>& getRecoilGraphGoBack() const { return m_recoilGraphGoBack; }

private:
    void calcRecoilVectors();

      int m_soldierRefCount;
      RandomDistribution m_recoilForceUp;
      RandomDistribution m_recoilForceLeftRight;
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

typedef char check_sizeof_SoldierBasedRecoilComp_____0x9C[(sizeof(SoldierBasedRecoilComp) == 0x9C) ? 1 : -1];

typedef char check_sizeof_SoldierBasedRecoilCompTemplate_____0x60[(sizeof(SoldierBasedRecoilCompTemplate) == 0x60) ? 1 : -1];

}
}
}

#endif
