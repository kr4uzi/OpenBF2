/* RECON: partial */ #line 1 "Game/GameLogic/SpawnSystem/SpawnManager.h"
 
 

#ifndef GAME_GAMELOGIC_SPAWNSYSTEM_SPAWNMANAGER_H      
#define GAME_GAMELOGIC_SPAWNSYSTEM_SPAWNMANAGER_H

#include <list>
#include <map>
#include <string>

#include "../../../Core/IBase.h"
#include "../../../Core/Ids.h"       

namespace dice {
namespace hfe {

class ISpawnPoint;
class ISpawnGroup;
namespace world { class IPlayer; }

 
 
 
 
class ISpawnManager : public IBase
{
protected:
    ~ISpawnManager() /* RECON: unverified */ {}
};

class SpawnManager : public ISpawnManager
{
public:
     
    virtual void  addRef();                                    
    virtual int   getRef();                                    
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      

    SpawnManager();
    virtual ~SpawnManager();                                   

     
    virtual void  addSpawnPoint(ISpawnPoint* point, int group);           
    virtual void  remove(const ISpawnPoint* point);                       
    virtual void  removeAll();                                            
    virtual void  removeGroup(int groupId);                               
    virtual ISpawnGroup* getSpawnGroup(int groupId);                      
     
    virtual const std::list<int>& getGroupsForTeam(int team);             
    virtual const std::list<int>& getGroupsForPlayer(world::IPlayer* player);    
    virtual bool  canTeamGetAnySpawnGroup(int team);                      
     
     
     
    virtual int createDynamicSpawnGroup();                                
    virtual int createExistingDynamicSpawnGroup(int groupId);             
                                                                          
    virtual const std::map<int, ISpawnGroup*>& getSpawnGroups();          

    virtual int   getMappedSpawnGroupId(int groupId, int forWhom);        
     
    virtual int   createClientSpawnGroup(unsigned char spawnGroupId, unsigned int netId, int team,
                                         bool active, bool onlyForAI, bool hasSpawnPoints,
                                         unsigned char quantisedX, unsigned char quantisedZ);
                                                                          
    virtual void  removeClientSpawnGroup(int groupId);                    
    virtual void  createAllSpawnGroupsOnClient(int client);               

     
    static IBase* create(unsigned int iid, IBase* outer);

     
     
    ISpawnGroup* getCreateSpawnGroup(unsigned int groupId, unsigned int netId, bool clientCreated);
    void _removeGroup(int groupId, bool clientRemoved);
    bool createSpawnGroupOnClients(int connectionId, ISpawnGroup* group);    
    void removeSpawnGroupOnClients(int connectionId, ISpawnGroup* group);
    void listSpawnGroups();                                               

private:
     
     
      int m_refCount;

     
     
    std::list<ISpawnPoint*> m_spawnPoints;

     
     
     
    std::map<int, ISpawnGroup*> m_spawnGroups;

     
    int m_unknown14;

      int m_nextGroupId;    
                                      
    std::map<std::pair<int, int>, int> m_mappedGroupIds;

     
    int m_unknown24;

     
     
     
    std::list<int> m_groupsForTeam;

      std::string m_soldierSpawn;    
      std::string m_vehicleSpawn;    

public:
     
    void makeAverageGroupPositionDirty(int groupId);

private:
    void markGroupDirty(ISpawnGroup* group);   
};

}  
}  

#endif  
