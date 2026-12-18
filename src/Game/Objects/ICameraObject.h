#ifndef GAME_OBJECTS_ICAMERAOBJECT_H
#define GAME_OBJECTS_ICAMERAOBJECT_H

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"
#include "../../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;

enum CameraViewMode
{
    CVMFirstPerson = 0, CVMInside = 1, CVMNose = 2, CVMChase = 3,
    CVMFrontChase = 4, CVMFlyBy = 5, CVMTrace = 6, CVMExternTrace = 7
};

class ICameraObject : public IBase
{
public:
    virtual const Mat4& getTransformation(float) = 0;
    virtual void setInterpolatedMode(bool) = 0;
    virtual bool setViewMode(CameraViewMode mode, IObject* object, bool) = 0;
    virtual CameraViewMode getViewMode() const = 0;
    virtual bool isActive() const = 0;
    virtual void setIsActive(bool) = 0;
    virtual void setCameraId(int id) = 0;
    virtual int  getCameraId() = 0;
    virtual void prevViewMode() = 0;
    virtual void setTraceObjectId(unsigned int id) = 0;
    virtual unsigned int getTraceObjectId() = 0;
    virtual void setExternCameraTrans(Mat4 transform) = 0;
    virtual Mat4* getExternCameraTrans() = 0;
    virtual bool getToggleMouseLook() = 0;
    virtual int  getPcoId() = 0;
    virtual void handleExplosion(float) = 0;
    virtual void resetCameraView(bool) = 0;
    virtual void updateCameraView(bool) = 0;
    virtual float getActiveFOV() const = 0;
    virtual bool getAllowDynamicLights() const { return true; }
    virtual bool getAllowDynamicSun() const { return true; }
    virtual const Vec3& getStaticSunDirection() const = 0;
    virtual const Vec3& getStaticSunColor() const = 0;
    virtual const Vec3& getStaticSunDamageColor() const = 0;
    virtual float getInsideDamageFrequency() const { return 0.0f; }
    virtual float getInsideDamageThreshold() const { return 0.0f; }
    virtual const Vec3& getStaticSunAmbientColor() const = 0;
    virtual bool allowCameraModeCycle() { return true; }
    virtual bool isOverheadCamera() const { return false; }
};

}
}
}

#endif
