#line 1 "Game/Objects/Fx/WheelEffectBundle.h"
 
 
 
#ifndef GAME_OBJECTS_FX_WHEELEFFECTBUNDLE_H
#define GAME_OBJECTS_FX_WHEELEFFECTBUNDLE_H
#include "../Base/SimpleObject.h"
#include "../../../Math/Plane3.h"
#include <map>

namespace dice { namespace hfe { namespace world {
class WheelEffectBundleTemplate;
class EffectBundle;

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
    Vec3 m_contactOffset;                  
    Mat4 m_matrix;                         
    const Mat4* m_rotationMatrix;          
    EffectBundle* m_currentEffect;         
    bool m_playing;                        
    unsigned int m_expiryFrame;            
};
} } }
#endif
