/* RECON: partial */ #line 1 "Game/Objects/Fx/WheelEffectBundle.h"
 
 
 
#ifndef GAME_OBJECTS_FX_WHEELEFFECTBUNDLE_H
#define GAME_OBJECTS_FX_WHEELEFFECTBUNDLE_H
#include "../Base/SimpleObject.h"
#include "../../../Math/Plane3.h"
#include <map>

namespace dice { namespace hfe { namespace world {
class WheelEffectBundleTemplate;
class EffectBundle;

struct WheelMatrixRow
{
    WheelMatrixRow() : x(0), y(0), z(0), w(0) /* RECON: unverified */ {}
    float x, y, z, w;
};

struct WheelMatrix
{
    WheelMatrix() /* RECON: unverified */ { row[0].x = row[1].y = row[2].z = row[3].w = 1.0f; }
    WheelMatrixRow row[4];
};

struct WheelContactOffset
{
    WheelContactOffset(float x, float y, float z) /* RECON: unverified */ { v[0] = x; v[1] = y; v[2] = z; }
    float v[3];
};

class WheelEffectBundle : public SimpleObject
{
public:
    explicit WheelEffectBundle(const WheelEffectBundleTemplate* objectTemplate);
    virtual ~WheelEffectBundle();
    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void destroy(bool force);
    virtual void handleVisualUpdate(float deltaTime, float interpolation);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);
    virtual int getMaterial() const;
     
    virtual void setCollisionPlane(const Plane3& plane);
    virtual void setRotationMatrixPtr(const Mat4* matrix);

    void setCurrentMaterial(int material, const Vec3& contactOffset, bool recursive);
    void updateCurrentState();
    void updateEffectProperties();
    void stopEffect();

     
     
     
    friend int getWheelMaterials(const WeakPtr<IObject>& wheel, int* outSurface);

protected:
    std::map<int, EffectBundle*> m_effects;  
    int m_material;                        
    unsigned int m_unknown;                
    WheelContactOffset m_contactOffset;
    WheelMatrix m_matrix;                  
    const Mat4* m_rotationMatrix;          
    EffectBundle* m_currentEffect;         
    bool m_playing;                        
    unsigned int m_expiryFrame;            
};
} } }
#endif
