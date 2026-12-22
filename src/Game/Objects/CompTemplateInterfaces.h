#line 1 "Game/Objects/CompTemplateInterfaces.h"
 
 

#ifndef GAME_OBJECTS_COMPTEMPLATEINTERFACES_H      
#define GAME_OBJECTS_COMPTEMPLATEINTERFACES_H

#include "IObjectTemplateComponent.h"

namespace dice {
namespace hfe {
 struct Vec3;       
typedef Vec3 Vec3;
struct Mat4;
namespace world {

 

 
class IWeaponCompTemplate : public IObjectTemplateComponent
{
public:
     
     
    virtual void preCache() const {}                      
};

 
class IProjectileCompTemplate : public IObjectTemplateComponent
{
};

 
 

 
 
class IIkTemplateComponent         : public IObjectTemplateComponent
{
public:
    virtual void        setPositionLeft(const Vec3&)        = 0;    
    virtual const Vec3& getPositionLeft() const             = 0;    
    virtual void        setRotationLeft(const Vec3&)        = 0;    
    virtual Vec3        getRotationLeft() const             = 0;    
    virtual const Mat4& getRotationLeftMat() const          = 0;    
    virtual void        setPoleVectorLeft(const Vec3&)      = 0;    
    virtual const Vec3& getPoleVectorLeft() const           = 0;    
    virtual void        setPositionRight(const Vec3&)       = 0;    
    virtual const Vec3& getPositionRight() const            = 0;    
    virtual void        setRotationRight(const Vec3&)       = 0;    
    virtual Vec3        getRotationRight() const            = 0;    
    virtual const Mat4& getRotationRightMat() const         = 0;    
    virtual void        setPoleVectorRight(const Vec3&)     = 0;    
    virtual const Vec3& getPoleVectorRight() const          = 0;    
};
class IAbilityGLCompTemplate       : public IObjectTemplateComponent {};
class IAbilityHudCompTemplate      : public IObjectTemplateComponent {};
class IArmorGLCompTemplate         : public IObjectTemplateComponent {};
class IHelpHudCompTemplate         : public IObjectTemplateComponent {};
class IPostProcessCompTemplate     : public IObjectTemplateComponent {};
class IRadioGLCompTemplate         : public IObjectTemplateComponent {};
class IStrategicObjectCompTemplate : public IObjectTemplateComponent {};
class IVehicleHudCompTemplate      : public IObjectTemplateComponent {};
class IWarningHudCompTemplate      : public IObjectTemplateComponent {};
class IWeaponHudCompTemplate       : public IObjectTemplateComponent {};

 
 
class IWindAffectorTemplate : public IObjectTemplateComponent
{
public:
    virtual unsigned int getInterfaceID();                
};

}  
}  
}  

#endif  
