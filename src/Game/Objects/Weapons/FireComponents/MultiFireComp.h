/* RECON: partial */ #line 1 "Game/Objects/Weapons/FireComponents/MultiFireComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_MULTIFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_MULTIFIRECOMP_H

#include <list>
#include <string>
#include <vector>

#include "FireComp.h"

namespace dice {
namespace hfe {
namespace world {

class MultiFireCompTemplate;

class MultiFireComp : public FireComp
{
public:
    explicit MultiFireComp(MultiFireCompTemplate* objectTemplate);
    virtual ~MultiFireComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool requestFire(bool released, bool alternate);
    virtual void outOfAmmo(bool alternate);
    virtual int fire(bool alternate, int index);
    virtual void enable();
    virtual void fireComplete(unsigned int tick);
    virtual void postReload();
    virtual bool busy();
    virtual const Mat4& getProjectileOrigin() const;
    virtual bool launchesProjectiles(int index) const;

    const Mat4& getMediumProjectileOrigin();

private:
    void createAllBarrels();
    void fireCompleteUpdateStates();
    void dummyLaunchProjectile(int index);
    bool launchProjectile(int index);
    void getProjectileOriginForBarrel(int index, Mat4& out) const;
    const Mat4& getProjectileOriginFromCamera() const;

     
     
      volatile int m_refCount;
      std::vector<unsigned int> m_unusedValues;  
      std::vector<IObject*> m_barrels;
      unsigned int m_fireCompleteAtTick;
      int m_pendingBarrel;
      std::vector<bool> m_barrelWaiting;
      std::vector<unsigned int> m_barrelFireAtTicks;
      bool m_requestingFire;
                  
      int m_currentBarrel;
      int m_unknown174;  
      MultiFireCompTemplate* m_multiTemplate;
      mutable FireCompTransform m_mediumProjectileOrigin;
};

class MultiFireCompTemplate : public FireCompTemplate
{
public:
    MultiFireCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual ~MultiFireCompTemplate();
    virtual bool makeScript(io::IStream* stream);

    void addBarrelName(const std::string& name);
    void removeBarrelName(const std::string& name);
    bool isBarrel(const std::string& name);

    void setUseDummyProjectiles(bool value) /* RECON: unverified */ { m_useDummyProjectiles = value; }
    bool getUseDummyProjectiles() const /* RECON: unverified */ { return m_useDummyProjectiles; }
    std::list<std::string>& getBarrelNames() /* RECON: unverified */ { return m_barrelNames; }
    const std::list<std::string>& getBarrelNames() const /* RECON: unverified */ { return m_barrelNames; }
    void setUseSequentialBarrels(bool value) /* RECON: unverified */ { m_useSequentialBarrels = value; }
    bool getUseSequentialBarrels() const /* RECON: unverified */ { return m_useSequentialBarrels; }

private:
     
    volatile int m_refCount;
    bool m_useDummyProjectiles;
    std::list<std::string> m_barrelNames;
    bool m_useSequentialBarrels;
};

}  
}  
}  

#endif  
