/* RECON: partial */ #line 1 "Game/Common/CreateObjectEvent.h"
 
 
 

#ifndef GAME_COMMON_CREATEOBJECTEVENT_H      
#define GAME_COMMON_CREATEOBJECTEVENT_H

#include "GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class CreateObjectEvent : public GameEvent                         
{
public:
     
     
     
    CreateObjectEvent();

    CreateObjectEvent(unsigned int templateId, unsigned short networkableId, int defaultTeam,
                      const Vec3& position, const Vec3& rotation);
    CreateObjectEvent(unsigned int templateId, unsigned short networkableId, unsigned int mode,
                      int defaultTeam);                               
    virtual ~CreateObjectEvent() /* RECON: different 33:33120 33:50783 */ {}                                   

    virtual int  getType() const;                                     
    virtual void logInfo(bool, int);                                  
    virtual void eventReceivedByRemote(void*);                        
    virtual void executeClient();                                     
    virtual bool deSerialize(io::BitStream* stream);                  
    virtual bool serialize(io::BitStream* stream);                    

    unsigned int   m_templateId;                                      
    unsigned short m_networkableId;                                   
    Vec3           m_position;                                        
    Vec3           m_rotation;                                        
    int            m_defaultTeam;                                     
    unsigned int   m_mode;                                            
};

class CreateKitEvent : public GameEvent                            
{
public:
     
     
     
    CreateKitEvent();

    CreateKitEvent(unsigned int kitTemplateId, unsigned short networkableId, unsigned int creationIndex,
                   int chosenUnlockLevel, const Vec3& position);
    virtual ~CreateKitEvent() /* RECON: different 33:18099 33:38768 */ {}

    virtual int  getType() const;                                     
    virtual void logInfo(bool, int);                                  
    virtual void eventReceivedByRemote(void*);                        
    virtual void executeClient();                                     
    virtual bool deSerialize(io::BitStream* stream);                  
    virtual bool serialize(io::BitStream* stream);                    

    unsigned int   m_kitTemplateId;                                   
    unsigned short m_networkableId;                                   
    unsigned int   m_creationIndex;                                   
    int            m_chosenUnlockLevel;                               
    Vec3           m_position;                                        
};

}  
}  

#endif  
