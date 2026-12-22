/* RECON: partial */ #line 1 "Game/Common/SpawnGroupEvents.h"
 
 
 

#ifndef GAME_COMMON_SPAWNGROUPEVENTS_H      
#define GAME_COMMON_SPAWNGROUPEVENTS_H

#include "GameEvent.h"

namespace dice {
namespace hfe {

namespace io { class BitStream; }

class CreateSpawnGroupEvent : public GameEvent                
{
public:
     
     
     
    CreateSpawnGroupEvent();

    CreateSpawnGroupEvent(unsigned char spawnGroupId, unsigned short netId, int team, bool active,
                          bool aiOnly, bool hasSpawnPoints, unsigned char x, unsigned char z);    
    virtual ~CreateSpawnGroupEvent() /* RECON: unverified */ {}                        

    virtual int  getType() const;                              
    virtual void logInfo(bool, int);                           
    virtual void eventReceivedByRemote(void*);                 
    virtual void executeClient();                              
    virtual bool serialize(io::BitStream* stream);             
    virtual bool deSerialize(io::BitStream* stream);           

      unsigned char  m_spawnGroupId;
      int            m_team;
      bool           m_active;
      bool           m_aiOnly;                       
      bool           m_hasSpawnPoints;
      unsigned char  m_x;                            
      unsigned char  m_z;
      unsigned short m_netId;                        
};

class RemoveSpawnGroupEvent : public GameEvent                
{
public:
     
     
     
    RemoveSpawnGroupEvent();

    RemoveSpawnGroupEvent(unsigned char spawnGroupId, unsigned short netId);    
    virtual ~RemoveSpawnGroupEvent() /* RECON: unverified */ {}                        

    virtual int  getType() const;                              
    virtual void logInfo(bool, int);                           
    virtual void eventReceivedByRemote(void*);                 
    virtual void executeClient();                              
    virtual bool serialize(io::BitStream* stream);             
    virtual bool deSerialize(io::BitStream* stream);           

      int            m_spawnGroupId;                 
      unsigned short m_netId;                        
                                                               
                                                               
                                                               
                                                               
};

}  
}  

#endif  
