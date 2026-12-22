#line 1 "Scene/Object/ObjectUtil.h"
 

#ifndef SCENE_OBJECT_OBJECTUTIL_H      
#define SCENE_OBJECT_OBJECTUTIL_H

#include <string>
#include <vector>

#include "../../Core/IBase.h"     
#include "../../Math/Vec3.h"      

namespace dice {
namespace hfe {
namespace geom { class IGeometry; }
namespace world {

class IObjectTemplate;

class IObject;

 
 
bool setNetworkableComp(IObject* object, unsigned int networkableClassId);

 
 
IObject* findClosestParentHavingNetworkable(IObject* object);

 
 
IObject* findClosestChildOfType(IObject* root, IObject* nearObject, unsigned int classId);

 
 
 
bool getChildIndexOfType(IObject* root, IObject* wanted, unsigned int classId, int& index);

 
 
IObject* findChildTypeIndex(IObject* root, int wantedIndex, unsigned int classId, int& index);

 
 
IObject* findEngine(IObject* object, const std::string& name);

 
 
void turnOffPreCacheOnTemplateAndAllChildren(IObjectTemplate* objectTemplate);

 
 
void updateFlagsRecursive(IObject* object, unsigned int set, unsigned int clear);

 
 
IBase* getPortalMesh(IObject* object, IObject** portalObject);

 
 
geom::IGeometry* getGeometry(IObject* object, IObject** geometryObject);

 
 
bool checkIfObjectIntersectsObject(IObject* object, IObject* other);

}  

 
 
 
namespace geom {

class IPortalMesh : public IBase
{
public:
    virtual unsigned int getPortalCount() const = 0;                         
    virtual unsigned int getPortalVertexCount(unsigned int portal) const = 0;   
    virtual void getPortal(unsigned int portal,
                           std::vector<Vec3>& out) const = 0;          
    virtual const Vec3& getPortalVertex(unsigned int portal,
                                              unsigned int vertex) const = 0;   
};

}  

namespace world {

}  
}  
}  

#endif  
