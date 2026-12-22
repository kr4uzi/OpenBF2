/* RECON: partial */ #line 1 "Game/Objects/Weapons/ZoomComponents/DefaultZoomComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_ZOOMCOMPONENTS_DEFAULTZOOMCOMP_H
#define GAME_OBJECTS_WEAPONS_ZOOMCOMPONENTS_DEFAULTZOOMCOMP_H

#include <vector>

#include "ZoomComp.h"

namespace dice {
namespace hfe {
namespace world {

class DefaultZoomComp;

class DefaultZoomCompTemplate : public ZoomCompTemplate
{
public:
    DefaultZoomCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);
    virtual ~DefaultZoomCompTemplate();

    void addZoomFactor(float value);
    void setZoomDelay(float value);
    void setChangeFovDelay(float value);

    float getZoomDelay() const /* RECON: unverified */ { return m_zoomDelay; }
    int getZoomDelayInTicks() const /* RECON: unverified */ { return m_zoomDelayInTicks; }
    void setZoomLod(int value) /* RECON: unverified */ { m_zoomLod = value; }
    int getZoomLod() const /* RECON: unverified */ { return m_zoomLod; }
    void setZoomOutAfterFire(bool value) /* RECON: unverified */ { m_zoomOutAfterFire = value; }
    bool getZoomOutAfterFire() const /* RECON: unverified */ { return m_zoomOutAfterFire; }
    float getChangeFovDelay() const /* RECON: unverified */ { return m_changeFovDelay; }
    int getChangeFovDelayInTicks() const /* RECON: unverified */ { return m_changeFovDelayInTicks; }
    void setMouseSpeedMod(float value) /* RECON: unverified */ { m_mouseSpeedMod = value; }
    float getMouseSpeedMod() const /* RECON: unverified */ { return m_mouseSpeedMod; }
    void setDisableMuzzleWhenZoomed(bool value) /* RECON: unverified */ { m_disableMuzzleWhenZoomed = value; }
    bool getDisableMuzzleWhenZoomed() const /* RECON: unverified */ { return m_disableMuzzleWhenZoomed; }
    const std::vector<float>& getZoomFactors() const /* RECON: unverified */ { return m_zoomFactors; }

private:
      volatile int m_refCount;
      std::vector<float> m_zoomFactors;
      float m_zoomDelay;
      int m_zoomDelayInTicks;
      int m_zoomLod;
      bool m_zoomOutAfterFire;
      float m_changeFovDelay;
      int m_changeFovDelayInTicks;
      float m_mouseSpeedMod;
      bool m_disableMuzzleWhenZoomed;
};

 
 
class DefaultZoomComp : public ZoomComp
{
public:
    explicit DefaultZoomComp(DefaultZoomCompTemplate* objectTemplate);
    virtual ~DefaultZoomComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float, unsigned int);
    virtual bool requestFire(bool, bool);
    virtual void postFire(WeaponFireEvent&);
    virtual void fireComplete(unsigned int);
    virtual void reload(ReloadState);
    virtual bool busy();
    virtual void reset();
    virtual bool getSignalToggle();
    virtual void toggle(TemplateMessage);
    virtual void changeTarget(int);
    virtual void setCameraNr(int);
    virtual int getCameraNr() const;
    virtual void changeViewMode();
    virtual bool allowEffects() const;

     
     
    virtual void setZoomLod(int lod);
    virtual float getMouseSpeedMod();
    virtual float getZoomFactor(unsigned int index) const;

private:
    void changeZoom(int camera, bool immediate);
    int getZoomLod() const;
    bool is1P() const;

      volatile int m_refCount;
      int m_currentZoom;
      unsigned int m_changeTick;
      bool m_pendingZoomLod;
      bool m_signalToggle;
      bool m_pendingFov;
                   
      int m_dword28;
      bool m_waitingForBusy;
                   
      DefaultZoomCompTemplate* m_defaultTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
