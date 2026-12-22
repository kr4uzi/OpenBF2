/* RECON: partial */ #line 1 "Scene/Object/WorldObjTemplPortal/ISector.h"
 
#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_ISECTOR_H
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_ISECTOR_H

#include <list>
#include "../../../Core/IBase.h"

namespace dice { namespace hfe { namespace world {
class IObject;

 
class ISector : public IBase
{
public:
     
    virtual ~ISector() /* RECON: unverified */ {}
    virtual void getObjects(std::list<IObject*>& objects) const = 0;
    virtual void addObject(IObject* object) = 0;
    virtual void removeObject(IObject* object) = 0;
};

} } }
#endif
