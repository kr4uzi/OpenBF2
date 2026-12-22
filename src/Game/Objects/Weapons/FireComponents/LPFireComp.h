/* RECON: partial */ #line 1 "Game/Objects/Weapons/FireComponents/LPFireComp.h"
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_LPFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_LPFIRECOMP_H

#include "FireComp.h"

namespace dice {
namespace hfe {
namespace world {

class LPFireCompTemplate;

class LPFireComp : public FireComp
{
public:
    explicit LPFireComp(LPFireCompTemplate* objectTemplate);
    virtual ~LPFireComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool requestFire(bool released, bool alternate);
    virtual int fire(bool alternate, int index);
    virtual void fireStop(bool alternate);
    virtual bool busy();
    virtual Vec3 getStartPos() const;
    virtual Vec3 getEndPos() const;
    virtual bool launchesProjectiles(int index) const;
    virtual std::vector<IObject*>* getFiredProjectiles();
    virtual void postReload();

private:
     
     
    void launchProjectile(int index);

     
     
      volatile int m_refCount;
      unsigned int m_radioMessageStartedAtTick;
      bool m_radioMessagePending;
                  
      Vec3 m_unusedPosition;        
      Vec3 m_startPosition;
      Vec3 m_endPosition;
      LPFireCompTemplate* m_lpTemplate;
};

class LPFireCompTemplate : public FireCompTemplate
{
public:
    LPFireCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual ~LPFireCompTemplate();
    virtual bool makeScript(io::IStream* stream);

    void setRadioMessageDelay(float seconds);
    float getRadioMessageDelay() const /* RECON: unverified */ { return m_radioMessageDelay; }
    int getRadioMessageDelayInTicks() const /* RECON: unverified */ { return m_radioMessageDelayTimes30; }

private:
     
     
    volatile int m_refCount;
    float m_radioMessageDelay;
    int m_radioMessageDelayTimes30;
};

}  
}  
}  

#endif  
