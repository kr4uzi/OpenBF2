#line 1 "Game/Objects/SpawnPointTemplate.h"
 
 

#ifndef GAME_OBJECTS_SPAWNPOINTTEMPLATE_H      
#define GAME_OBJECTS_SPAWNPOINTTEMPLATE_H

#include "ObjectTemplate.h"
#include "ISpawnPointTemplate.h"  

namespace dice {
namespace hfe {

 
 
 
class SpawnPointTemplate : public world::ObjectTemplate, public ISpawnPointTemplate    
{
public:
    SpawnPointTemplate();                                  

     
     
    static IBase* create(unsigned int iid, IBase* outer);

    virtual void  addRef();                                
    virtual int   getRef();
    virtual int   release();                               
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;               
    virtual ~SpawnPointTemplate();
    virtual void* queryImplementation(unsigned int);       
    virtual world::IObject* createObject() const;          
                                                           
    virtual bool  makeScript(io::IStream*);

     
    virtual void  setSpawnPositionOffset(Vec3&);
    virtual Vec3& getSpawnPositionOffset();
    virtual void  setSpawnPreventionDelay(float);
    virtual float getSpawnPreventionDelay();
    virtual void  setGroup(unsigned int);
    virtual unsigned int getGroup();
    virtual void  setControlPointId(unsigned int);
    virtual unsigned int getControlPointId() const;
    virtual void  setActive(bool);                         
    virtual bool  getActive();
    virtual void  setEnterOnSpawn(bool);
    virtual bool  getEnterOnSpawn();
    virtual void  setAIEnterOnSpawn(bool);
    virtual bool  getAIEnterOnSpawn();
    virtual void  setSpawnAsParaTroper(bool);              
    virtual bool  getSpawnAsParaTroper();
    virtual void  setMinSpawnHeight(float);
    virtual float getMinSpawnHeight() const;
    virtual void  setScatterSpawnPositions(bool);
    virtual bool  getScatterSpawnPositions();
    virtual void  setOnlyForAI(bool);
    virtual bool  getOnlyForAI() const;
    virtual void  setOnlyForHuman(bool);
    virtual bool  getOnlyForHuman() const;
    virtual void  setAllowSpawnCloseToVehicle(bool);
    virtual bool  getAllowSpawnCloseToVehicle() const;

     
      volatile int   m_refCount;                  
      Vec3  m_spawnPositionOffset;       
                                                  
                                                  
      float m_spawnPreventionDelay;      
      unsigned int m_group;              
      unsigned int m_controlPointId;     
      bool  m_active;                    
      bool  m_enterOnSpawn;              
      bool  m_aiEnterOnSpawn;            
      bool  m_spawnAsParaTroper;         
      float m_minSpawnHeight;            
      bool  m_scatterSpawnPositions;     
      bool  m_onlyForHuman;              
      bool  m_onlyForAI;                 
      bool  m_allowSpawnCloseToVehicle;  
};

}  
}  


#endif  
