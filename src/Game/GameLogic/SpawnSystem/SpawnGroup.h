/* RECON: partial */ #line 1 "Game/GameLogic/SpawnSystem/SpawnGroup.h"
 
 
 

#ifndef GAME_GAMELOGIC_SPAWNSYSTEM_SPAWNGROUP_H      
#define GAME_GAMELOGIC_SPAWNSYSTEM_SPAWNGROUP_H

#include <string>
#include <vector>

#include "../../../Core/IBase.h"
#include "../../../IO/Network/NetworkableBase.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

class ISpawnPoint;

 
 
class ISpawnGroup : public IBase
{
public:
    virtual ~ISpawnGroup() /* RECON: unverified */ {}                                         
    virtual void  setTeam(int team) = 0;                              
    virtual int   getTeam() const = 0;                                
    virtual void  setSquad(int squad) = 0;                            
    virtual int   getSquad() const = 0;                               
    virtual void  setActive(bool active) = 0;                         
    virtual bool  getActive(bool isAI) const = 0;                     
    virtual void  setPos(Vec3 position) = 0;                          
    virtual const Vec3& getPos() = 0;                                 
    virtual void  setOnlyForHuman(bool only) = 0;                     
    virtual bool  getOnlyForHuman() const = 0;                        
    virtual std::vector<ISpawnPoint*>& getSpawnPoints() = 0;          
    virtual ISpawnPoint* getSpawnPoint(bool isAI) const = 0;          
    virtual void  setControlPointId(unsigned int id) = 0;             
    virtual unsigned int getControlPointId() = 0;                     
};

class SpawnGroup : public ISpawnGroup, public io::NetworkableBase
{
public:
    SpawnGroup();                                     
    virtual ~SpawnGroup();

     
    virtual void  addRef();                           
    virtual int   getRef();                           
    virtual int   release();                          
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void  setTeam(int team);                  
    virtual int   getTeam() const;                    
    virtual void  setSquad(int squad);                
    virtual int   getSquad() const;                   
    virtual void  setActive(bool active);             
    virtual bool  getActive(bool isAI) const;         
    virtual void  setPos(Vec3 position);              
    virtual const Vec3& getPos();                     
    virtual void  setOnlyForHuman(bool only);         
    virtual bool  getOnlyForHuman() const;            
    virtual std::vector<ISpawnPoint*>& getSpawnPoints();    
    virtual ISpawnPoint* getSpawnPoint(bool isAI) const;    
    virtual void  setControlPointId(unsigned int id);       
    virtual unsigned int getControlPointId();         

     
    virtual bool  init(void* object);                 
    virtual void  updateStateMask(unsigned int* mask);    
    virtual bool  getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int);    
    virtual void  setNetUpdate(io::BitStream&, float, bool, io::BaseLineData*, int);     
    virtual unsigned int getMinimumBitSize() const;   

     
    void addSpawnPoint(ISpawnPoint* point);           
    void removeSpawnPoint(ISpawnPoint* point);        
    void calcNewPos();                                
    void getUnsignedWorldPosition(unsigned char* outX, unsigned char* outZ);    
                                                      

     
     
    friend class SpawnManager;

protected:
     
     
     
      int   m_refCount;                      
      int   m_team;                          
      int   m_squad;                         
      Vec3  m_position;                      
      std::string m_string58;                
      bool  m_active;                        
      bool  m_teamSettable;                  
                                                      
      char  _pad5E[2];
      std::vector<ISpawnPoint*> m_spawnPoints;    
      bool  m_positionDirty;                 
                                                      
                                                      
      bool  m_positionLocked;                
                                                      
      bool  m_onlyForAI;                     
                                                      
      bool  m_onlyForHuman;                  
      unsigned int m_controlPointId;         
      bool  m_hasSpawnPoints;                
      char  _pad75[3];
      int   m_spawnGroupId;                  
      int   m_tickCount;                     
     
    struct BaseLine                                   
    {
          int           team;               
          unsigned char active;             
          unsigned char onlyForAI;          
          unsigned char hasSpawnPoints;     
          unsigned char posX;               
          unsigned char posZ;               
          char          _pad09[3];
          int           squad;              
    };
      BaseLine* m_baselines;                 
};

}  
}  

#endif  
