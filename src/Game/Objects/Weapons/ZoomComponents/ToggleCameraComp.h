#line 1 "Game/Objects/Weapons/ZoomComponents/ToggleCameraComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_ZOOMCOMPONENTS_TOGGLECAMERACOMP_H
#define GAME_OBJECTS_WEAPONS_ZOOMCOMPONENTS_TOGGLECAMERACOMP_H

#include "ZoomComp.h"
#include "../../ToggleCameraCompTemplate.h"
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class IProjectileObject;

class ToggleCameraComp : public ZoomComp
{
public:
    explicit ToggleCameraComp(ToggleCameraCompTemplate* objectTemplate);
    virtual ~ToggleCameraComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool requestFire(bool released, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void enable();
    virtual void reset();
    virtual int getPrevCameraId() const;
    virtual int getChangeCameraId() const;
    virtual void toggle(TemplateMessage message);
    virtual void changeTarget(int targetId);
    virtual int getCameraNr() const;
    virtual bool allowTargetSeek() const;
    virtual void changeViewMode();

     
    bool fireAllowed() const;

private:
      int m_leafRefCount;
      int m_prevCameraId;
      WeakPtr<IProjectileObject> m_projectile;
      ToggleCameraCompTemplate* m_toggleTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
