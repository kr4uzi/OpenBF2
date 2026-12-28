/* RECON: partial */ #line 1 "Game/Objects/Game/ObjectSpawner.h"
 
 

#ifndef GAME_OBJECTS_GAME_OBJECTSPAWNER_H      
#define GAME_OBJECTS_GAME_OBJECTSPAWNER_H

#include <map>
#include <vector>

#include "../Base/SimpleObject.h"
#include "../IObjectSpawner.h"
#include "../../../Physics/ICollisionMesh.h"

namespace dice {
namespace hfe {
namespace world {

class ObjectSpawnerTemplate;
class ICollisionMesh;

 
void getEngineFromChildsAndSiblings(IObject* object, IObject*& out);

 
 
class ObjectSpawner : public SimpleObject, public IObjectSpawner
{
public:
    explicit ObjectSpawner(const ObjectSpawnerTemplate* objectTemplate);    
    virtual ~ObjectSpawner();                         

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

    virtual void  init();                             
    virtual void  destroy(bool force);                
    virtual void  handleUpdate(float dt, unsigned int);    
    virtual bool  makeScript(io::IStream*);

     
    virtual void setTeam(int team);                   
    virtual int  getTeam();
    virtual void setActive(bool active);
    virtual bool getActive();
    virtual void setControledById(int id);            
    virtual int  getControledById();
    virtual void setTeamOnStart(unsigned int team);   
    virtual int  getTeamOnStart();
    virtual void setControlPointId(int id);           
    virtual int  getControlPointId();                 
    virtual void setVisibleTeam(int team);
    virtual int  getVisibleTeam();
    virtual void setSpawnOffset(Vec3 offset);
    virtual Vec3 getSpawnOffset();

     
    void  reset();                                    
    void  calcSpawnDelay();                           
    ICollisionMesh* getCollisionMesh(int unusedIndex);    
    bool  getHasUseButton();                          
    float getUseButtonRadius();
    int   getLastSpawned() const;
    void  dropSpawnedObject();                        
    int   getHoldObjectId();                          
    int   spawnObject();                              
    bool  getSnappedPosition(Vec3& position);         
    bool  snapSpawnedObject(IObject* object);
    void  moveIntersectingSoldiers(IObject* object);
    void  playEffectOnObjectSpawner();

protected:
     
     
     
      volatile int   m_refCount;                     

     
     
     
    struct CollisionMeshSlot
    {
        CollisionMeshSlot() : mesh(0), valid(true) /* RECON: unverified */ {}
        ~CollisionMeshSlot() /* RECON: unverified */ { delete mesh; }
        ICollisionMesh* mesh;                         
        bool            valid;                        
    };
      CollisionMeshSlot m_collisionMeshes[3];    

      const ObjectSpawnerTemplate* m_template;    
      int   m_controlPointId;               
                                                      
                                                      
      std::vector<int> m_spawnedObjectIds;  
      int   m_lastSpawnedId;                
      float m_spawnDelay;                   
                                                      
                                                      
      std::vector<float> m_timeToLive;      
      bool  m_active;                       
      char  _pad181[3];
      int   m_team;                         
      int   m_teamOnStart;                  
      std::map<unsigned int, const IObjectTemplate*> m_spawnedTemplates;    
                                                      
                                                      
      int   m_nrOfObjectToSpawn;            
      bool  m_useButtonPressed;             
                                                      
      char  _pad19D[3];
      Vec3  m_spawnOffset;                  
      const IObjectTemplate* m_effectOnSpawnTemplate;    
                                                      
                                                      
      bool  m_holdObject;                   
      bool  _bool1B1;                       
      char  _pad1B2[2];
      int   m_visibleTeam;                  
      int   m_blockedSpawnCount;            
                                                      
};

}  
}  
}  

#endif  
