#line 1 "Game/Objects/Game/DestroyableObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_DESTROYABLEOBJECT_H      
#define GAME_OBJECTS_GAME_DESTROYABLEOBJECT_H

#include "../Base/Bundle.h"

namespace dice {
namespace hfe {
namespace world {

class DestroyableObjectTemplate;

 
 
 
 
 
 
class DestroyableObject : public Bundle
{
public:
    explicit DestroyableObject(const DestroyableObjectTemplate* objectTemplate);    
    virtual ~DestroyableObject();                     

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  disableCachedObject();              
    virtual void  enableCachedObject();               
    virtual bool  handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                  int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void  initNetworkableComp();              

protected:
      volatile int m_refCount;                       
};

}  
}  
}  

#endif  
