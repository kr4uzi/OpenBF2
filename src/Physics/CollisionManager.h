#line 1 "Physics/CollisionManager.h"
 
 
 
 

#ifndef PHYSICS_COLLISIONMANAGER_H      
#define PHYSICS_COLLISIONMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "../Core/IBase.h"
#include "../Core/WeakPtr.h"
#include "../Game/IEventListener.h"         
#include "../IO/File/IFileSystem.h"         
#include "../Math/Vec3.h"                   
#include "CollisionMeshTemplate.h"          

namespace dice {
namespace hfe {

 
namespace world {

 
 
class ICollisionMesh;
class IObject;

 
 
 
class ICollisionManager : public IBase
{
public:
     
     
    virtual ~ICollisionManager() {}

    virtual void init()                                             = 0;    
    virtual void setUseDeferredLoading(bool on)                     = 0;    
    virtual bool getUseDeferredLoading() const                      = 0;    

     
     
     
     
    virtual void create(const std::string& name)                    = 0;    

    virtual CollisionMeshTemplate* getCollisionMeshTemplate(const std::string& name) = 0;   
    virtual ICollisionMesh* getCollisionMeshPart(const std::string& name,
                                                 int part)          = 0;    
    virtual void deleteCollisionMesh(const std::string& name)       = 0;    

    virtual void addToPostFrameUpdate(ICollisionMesh* mesh)         = 0;    
    virtual void postFrameUpdate()                                  = 0;    

    virtual void debugHeightmap(std::vector<Vec3>& out, int mode) const = 0;    

     
    virtual void setGeometry(bool on)                               = 0;    
    virtual void setActiveLod(int lod)                              = 0;    
    virtual void setDrawDistance(float distance)                    = 0;    
    virtual void drawOnlyRoot(bool on)                              = 0;    
    virtual void drawMeshes(bool on)                                = 0;    

     
     
    virtual void drawPivots(bool on)                                = 0;    
    virtual void drawBoundingBoxes(bool on)                         = 0;    

    virtual void drawNormals(bool on)                               = 0;    
    virtual void drawTestedFaces(bool on)                           = 0;    
    virtual void drawIntersectFaces(bool on)                        = 0;    
    virtual void drawSoldierMesh(bool on)                           = 0;    
    virtual void drawPrimitives(bool on)                            = 0;    
    virtual void drawForces(bool on)                                = 0;    

    virtual void drawDebugCollisionMeshes()                         = 0;    
    virtual void drawLine(const Vec3& a, const Vec3& b, unsigned int color)     = 0;    
    virtual void drawTriangle(const Vec3& a, const Vec3& b, const Vec3& c,
                              unsigned int color)                   = 0;    
    virtual void drawForce(const Vec3& origin, const Vec3& force,
                           unsigned int color)                      = 0;    

    virtual void getNameOfObjectInFocus()                           = 0;    
    virtual void updateFlagsOfObjectInFocus(unsigned int mask, unsigned int value) = 0;  
    virtual void setSleepinessOfObjectInFocus(int sleepiness)       = 0;    
    virtual void identityRotateObjectInFocus()                      = 0;    
    virtual void rotateObjectInFocusAroundAxis(unsigned int axis, float radians) = 0;    
    virtual void rotateObjectInFocusAroundVector(const Vec3& axis, float radians) = 0;   

    virtual void buildDebugCollisionMeshes()                        = 0;    
    virtual void destroyDebugCollisionMeshes()                      = 0;    
};

class CollisionManager : public ICollisionManager, public IEventListener
{
public:
    CollisionManager();

     
    virtual void  addRef();                                              
    virtual int   getRef();                                              
    virtual int   release();                                             
    virtual void* queryInterface(unsigned int iid) const;                

    virtual ~CollisionManager();                                         


    virtual void init();                                                 
    virtual void setUseDeferredLoading(bool on);                         
    virtual bool getUseDeferredLoading() const;                          
    virtual void create(const std::string& name);                        
    virtual CollisionMeshTemplate* getCollisionMeshTemplate(const std::string& name);  
    virtual ICollisionMesh* getCollisionMeshPart(const std::string& name, int part);  
    virtual void deleteCollisionMesh(const std::string& name);           
    virtual void addToPostFrameUpdate(ICollisionMesh* mesh);             
    virtual void postFrameUpdate();                                      
    virtual void debugHeightmap(std::vector<Vec3>& out, int mode) const; 
    virtual void setGeometry(bool on);                                   
    virtual void setActiveLod(int lod);                                  
    virtual void setDrawDistance(float distance);                        
    virtual void drawOnlyRoot(bool on);                                  
    virtual void drawMeshes(bool on);                                    
    virtual void drawPivots(bool on);                                    
    virtual void drawBoundingBoxes(bool on);                             
    virtual void drawNormals(bool on);                                   
    virtual void drawTestedFaces(bool on);                               
    virtual void drawIntersectFaces(bool on);                            
    virtual void drawSoldierMesh(bool on);                               
    virtual void drawPrimitives(bool on);                                
    virtual void drawForces(bool on);                                    
    virtual void drawDebugCollisionMeshes();                             
    virtual void drawLine(const Vec3& a, const Vec3& b, unsigned int color);           
    virtual void drawTriangle(const Vec3& a, const Vec3& b, const Vec3& c,
                              unsigned int color);                       
    virtual void drawForce(const Vec3& origin, const Vec3& force, unsigned int color); 
    virtual void getNameOfObjectInFocus();                               
    virtual void updateFlagsOfObjectInFocus(unsigned int mask, unsigned int value);    
    virtual void setSleepinessOfObjectInFocus(int sleepiness);           
    virtual void identityRotateObjectInFocus();                          
    virtual void rotateObjectInFocusAroundAxis(unsigned int axis, float radians);      
    virtual void rotateObjectInFocusAroundVector(const Vec3& axis, float radians);     
    virtual void buildDebugCollisionMeshes();                            
    virtual void destroyDebugCollisionMeshes();                          

     
    virtual void drawDebugCollisionMeshRecursive(IObject* root);         

     
     
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* userData);           

     
    void preLevelLoad();
    void postLevelLoad();
     
    std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator
    erase(std::_Rb_tree_iterator<std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >, std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >&, std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >*>& it);
    void load(std::vector<CollisionMeshTemplate*>& templates);
    void drawDebugPrimitives();
    void rotateObjectAroundVector(IObject* object, const Vec3& axis, float radians);
     
    IObject* getObjectInFocus();

     
    static IBase* create(unsigned int iid, IBase* outer);

private:
     
     
      volatile int m_refCount;                      
     
     
      std::map<std::string, std::vector<CollisionMeshTemplate*>,
                         NoCaseStringCompare> m_collisionMeshTemplates;

     
     
      std::vector<WeakPtr<ICollisionMesh> > m_postFrameUpdate;

      bool  m_useDeferredLoading;          
                                                     
                                                     
      bool  m_unknown25;                   
                                                     
                                                     
                                                     
       
      int   m_activeLod;                   
      bool  m_geometry;                    
       
      float m_drawDistance;                

     
     
      bool m_drawOnlyRoot;
      bool m_drawMeshes;
      bool m_drawBoundingBoxes;
      bool m_drawPivots;
      bool m_drawNormals;
      bool m_drawTestedFaces;
      bool m_drawIntersectFaces;
      bool m_drawSoldierMesh;
      bool m_drawPrimitives;
      bool m_drawForces;
       

     
     
     
     
      std::vector<Vec3>         m_lineVertices;       
      std::vector<unsigned int> m_lineColors;         
      std::vector<Vec3>         m_triangleVertices;   
      std::vector<unsigned int> m_triangleColors;     
};

 
extern ICollisionManager* collisionManager;

}  
}  
}  

#endif  
