#line 1 "Scene/Object/WorldObjTemplPortal/IPortalPassing.h"
 
#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_IPORTALPASSING_H
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_IPORTALPASSING_H

#include "../../../Core/IBase.h"
#include "../../../Math/Vec3.h"

namespace dice { namespace hfe { namespace world {
class IObject;

 
 
class IPortalPassing : public IBase
{
public:
    virtual IObject* getSector() const = 0;
    virtual void setSector(IObject* sector) = 0;  
     
    virtual const Vec3& getPortalPassingCoordinate() const = 0;
};

} } }
#endif
