#line 1 "Game/Objects/ToggleCameraCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_TOGGLECAMERACOMPTEMPLATE_H      
#define GAME_OBJECTS_TOGGLECAMERACOMPTEMPLATE_H

#include "ZoomCompTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class ToggleCameraCompTemplate : public ZoomCompTemplate
{
public:
    ToggleCameraCompTemplate();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int);
    virtual bool  makeScript(io::IStream*);

    void setChangeCameraId(int value);
    int getChangeCameraId() const { return m_changeCameraId; }
    void setChangeCameraViewMode(int value) { m_changeCameraViewMode = value; }
    int getChangeCameraViewMode() const { return m_changeCameraViewMode; }
    void setStartCameraId(int value) { m_startCameraId = value; }
    int getStartCameraId() const { return m_startCameraId; }
    void setStartCameraViewMode(int value) { m_startCameraViewMode = value; }
    int getStartCameraViewMode() const { return m_startCameraViewMode; }
    void setUseProjectileCamera(bool value) { m_useProjectileCamera = value; }
    bool getUseProjectileCamera() const { return m_useProjectileCamera; }
    void setAllowUntoggledFire(bool value) { m_allowUntoggledFire = value; }
    bool getAllowUntoggledFire() const { return m_allowUntoggledFire; }

protected:
     
      volatile int  m_refCount;

      int  m_changeCameraId;
      int  m_changeCameraViewMode;
      int  m_startCameraId;
      int  m_startCameraViewMode;

      bool m_useProjectileCamera;
      bool m_allowUntoggledFire;
                  
};

}  
}  
}  

#if defined(_MSC_VER) && defined(_M_IX86)


#endif

#endif  
