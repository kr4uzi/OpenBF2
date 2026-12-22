/* RECON: partial */ #line 1 "Scene/Object/ObjectTemplateUtil.h"
 
 

#ifndef SCENE_OBJECT_OBJECTTEMPLATEUTIL_H      
#define SCENE_OBJECT_OBJECTTEMPLATEUTIL_H

#include <iosfwd>
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IObjectTemplate;
class IObjectTemplateComponent;
class IPlayer;
class IEntryPointObject;

 
 
 
 
IObjectTemplate* getActiveTemplate(unsigned int classId);

 
 
IObjectTemplateComponent* getActiveTemplateComponent(unsigned int iid);
void*                     getActiveTemplateComponent(unsigned int iid, unsigned int cid);

 
 
 
struct IObjectTemplate_ptrproxy
{
    const IObjectTemplate* ptr;
    IObjectTemplate_ptrproxy() : ptr(0) /* RECON: unverified */ {}
};

struct IObject_ptrproxy
{
    IObject* ptr;
    IObject_ptrproxy() : ptr(0) /* RECON: unverified */ {}
    IObject_ptrproxy(IObject* p) : ptr(p) /* RECON: unverified */ {}
};

std::istream& operator>>(std::istream& in, IObjectTemplate_ptrproxy& proxy);
std::ostream& operator<<(std::ostream& out, const IObjectTemplate_ptrproxy& proxy);
std::istream& operator>>(std::istream& in, IObject_ptrproxy& proxy);
std::ostream& operator<<(std::ostream& out, const IObject_ptrproxy& proxy);

 
std::ostream& operator<<(std::ostream& out, const IPlayer* player);
std::istream& operator>>(std::istream& in, IPlayer*& player);

 
IEntryPointObject* findEntryPoint(IPlayer* player, const Vec3& position, float radius);
 
 
void togglePlayerEntryPoint(IPlayer* player, IEntryPointObject* entry, float radius);

}  
}  
}  

#endif  
