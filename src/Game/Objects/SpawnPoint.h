#line 1 "Game/Objects/SpawnPoint.h"
 
 

#ifndef GAME_OBJECTS_SPAWNPOINT_H      
#define GAME_OBJECTS_SPAWNPOINT_H

#include "Object.h"
#include "ISpawnPoint.h"
#include "SpawnPointTemplate.h"

namespace dice {
namespace hfe {

 
class SpawnPoint : public world::Object, public ISpawnPoint
{
public:
    explicit SpawnPoint(const SpawnPointTemplate* objectTemplate);    
    virtual ~SpawnPoint();                                            

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 
                                                      
                                                      

     
    virtual void  destroy(bool force);                
    virtual void  setAbsolutePosition(const Vec3&);   
    virtual void  updateFlags(unsigned int set, unsigned int clear);    
    virtual bool  makeScript(io::IStream*);           
    virtual void  init();                             

     
     
     
    virtual bool  spawn(world::IObject* obj, float);  
                                                      
    virtual bool  isOccupied(float) const;            
    virtual void  setActive(bool);                    
    virtual bool  getActive(bool, int);               
    virtual world::IObject* getObjectToEnter(bool, int);
    virtual bool  getEnterOnSpawn();                  
    virtual bool  getAIEnterOnSpawn();                
    virtual void  setSpawnGroupId(int);               
    virtual int   getSpawnGroupId();                  
     
    virtual bool  getSpawnPosition(Vec3& out, bool checkAI);  
     
    virtual const Vec3& getSpawnRotation();           
                                                      
    virtual void  setOverrideEnterOnSpawn(bool);      
    virtual bool  getOverrideEnterOnSpawn();          
    virtual void  setProneOnSpawn(bool);              
    virtual bool  getProneOnSpawn();                  
    virtual bool  getOnlyForAI() const;               
    virtual bool  getOnlyForHuman() const;            

     
    bool findValidSpawnPos(const Vec3& base, Vec3& candidate);

private:
     
     
      volatile int   m_refCount;                    
      const SpawnPointTemplate* m_spawnTemplate;    
                                                      
      float m_spawnPreventionDelay;        
      int   m_spawnGroupId;                
      float m_lastSpawnTime;               
                                                      
      bool  m_active;                      
      char  _pad145[3];
     
      Vec3  m_lastSpawnPosition;           
      bool  m_overrideEnterOnSpawn;        
      bool  m_proneOnSpawn;                
      bool  m_bool156;                     
      char  _pad157[1];
};


 
ISpawnPoint* getSpawnPoint(world::IObject* object);


 
float getSoldierYPosOffset();

}  
}  

#endif  
