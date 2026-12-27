/* RECON: partial */ #line 1 "Game/Objects/ObjectSpawnerTemplate.h"
 
 

#ifndef GAME_OBJECTS_OBJECTSPAWNERTEMPLATE_H      
#define GAME_OBJECTS_OBJECTSPAWNERTEMPLATE_H

#include <string>

#include "Base/SimpleObjectTemplate.h"
#include "IObjectSpawnerTemplate.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class ObjectSpawnerTemplate : public SimpleObjectTemplate, public IObjectSpawnerTemplate
{
public:
    ObjectSpawnerTemplate();                          
                                                      

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    
    virtual unsigned int getClassID() const;
    virtual ~ObjectSpawnerTemplate();                 
    virtual void* queryImplementation(unsigned int);  
    virtual IObject* createObject() const;            
                                                      
    virtual void  preCache() const;                   
    virtual bool  makeScript(io::IStream*);

     
    virtual void setObjectTemplate(unsigned int index, std::string name);    
    virtual void setObjectTemplate(std::string name);                
     
    virtual std::string getObjectTemplate() const;                  
    virtual std::string getObjectTemplate(unsigned int) const;      
    virtual void  setSpawnDelay(float);               
    virtual void  spawnDelay(float);                  
    virtual void  setMaxSpawnDelay(float);            
    virtual float getMaxSpawnDelay();                 
    virtual void  setMinSpawnDelay(float);            
    virtual float getMinSpawnDelay();                 
    virtual void  setSpawnDelayAtStart(bool);         
    virtual bool  getSpawnDelayAtStart();             
    virtual void  setTimeToLive(float);               
    virtual float getTimeToLive();                    
    virtual void  setDistance(float);                 
    virtual float getDistance();                      
    virtual void  setTeam(unsigned int);              
    virtual unsigned int getTeam();                   
    virtual void  setActiveOnStart(bool);             
    virtual bool  getActiveOnStart();                 
    virtual void  setNrOfObjectToSpawn(int);          
    virtual int   getNrOfObjectToSpawn();             
    virtual void  setRadius(float);                   
    virtual float getRadius();                        
    virtual void  setMaxNrOfObjectSpawned(unsigned int);    
    virtual unsigned int getMaxNrOfObjectSpawned();   
    virtual void  setUseButtonRadius(float);          
    virtual float getUseButtonRadius();               
    virtual void  setEffectOnSpawn(std::string);      
    virtual const std::string& getEffectOnSpawn();    
    virtual void  setSpawnOffset(Vec3);               
    virtual Vec3  getSpawnOffset();                   
    virtual void  setDamageWhenLost(float);           
    virtual float getDamageWhenLost();                
    virtual void  setHoldObject(bool);                
    virtual bool  getHoldObject();                    
    virtual void  setTeamOnVehicle(bool);             
    virtual bool  getTeamOnVehicle();                 

protected:
     
    friend class ObjectSpawner;

     
     
     
     
      volatile int   m_refCount;                    
      std::string m_effectOnSpawn;         

     
     
     
    struct SpawnSlot
    {
        SpawnSlot() : resolved(0) /* RECON: unverified */ {}

        IObjectTemplate* resolved;                    
        std::string      name;                        
    };
      SpawnSlot m_objectTemplates[3];

      float m_minSpawnDelay;               
      float m_maxSpawnDelay;               
      float m_timeToLive;                  
      float m_distance;                    
      unsigned int m_team;                 
      int   m_nrOfObjectToSpawn;           
      unsigned int m_maxNrOfObjectSpawned; 
      float m_radius;                      
      float m_useButtonRadius;             
      Vec3  m_spawnOffset;                 
      float m_damageWhenLost;              
public:
      int   m_controlPointId;               
                                                      
protected:
      bool  m_holdObject;                  
      bool  m_teamOnVehicle;               
     
public:
      bool  m_byte1C2;                     
protected:
      bool  m_spawnDelayAtStart;           
      bool  m_activeOnStart;               
};

}  
}  
}  

#endif  
