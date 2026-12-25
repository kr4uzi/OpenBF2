#line 1 "Scene/Object/ObjectCache.h"
 
 
 
 
 

#ifndef SCENE_OBJECT_OBJECTCACHE_H      
#define SCENE_OBJECT_OBJECTCACHE_H

#include <map>

namespace dice {
namespace hfe {

struct Mat4;

namespace world {

class IObject;
class IObjectTemplate;

class ObjectCache
{
public:
    ObjectCache();                                      

    void pushObject(IObject* object, unsigned int networkableId);
    IObject* popObject(const IObjectTemplate* objectTemplate,
                       unsigned int id, const Mat4* transform);
    void markObjectAsCreatedInCache(IObject* object);
    void unmarkObjectAsCached(IObject* object);
    void deleteAll();

private:
    friend class ObjectManager;
    void markObjectAsCreatedInCache_internal(IObject* object);

    typedef std::map<unsigned int, IObject*> Pool;       
    typedef std::map<unsigned int, Pool>     PoolMap;    

      PoolMap      m_pools;
      unsigned int m_cacheIdCounter;           
};

}  
}  
}  

#endif  
