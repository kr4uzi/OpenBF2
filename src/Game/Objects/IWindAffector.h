/* RECON: partial */ #line 1 "Game/Objects/IWindAffector.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_IWINDAFFECTOR_H
#define GAME_OBJECTS_IWINDAFFECTOR_H

#include "IObjectComponent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IWindAffector : public IObjectComponent
{
public:
    virtual void        update(float deltaTime) = 0;                          
    virtual bool        getIsActive() const = 0;                              
    virtual void        setIsActive(bool active) = 0;                         
    virtual float       getBoundingRadius() const = 0;                        
    virtual const Vec3& getAbsolutePosition() const = 0;                      
    virtual void        getAbsoluteWindDirectionAndSpeed(
                            const Vec3& position, Vec3& direction,
                            float& speed) const = 0;                           
    virtual Vec3        getAbsoluteWind(const Vec3& position) const = 0;       

    virtual ~IWindAffector() /* RECON: unverified */ {}                                                
    virtual unsigned int getClassID() const = 0;                              
};

}  
}  
}  

#endif  
