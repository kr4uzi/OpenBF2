/* RECON: partial */ #line 1 "Game/Objects/IObjectSpawner.h"
 
 

#ifndef GAME_OBJECTS_IOBJECTSPAWNER_H      
#define GAME_OBJECTS_IOBJECTSPAWNER_H

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

 
class ITeamObject : public IBase
{
public:
    virtual void setTeam(int team) = 0;               
    virtual int  getTeam() = 0;                       
protected:
    ~ITeamObject() /* RECON: unverified */ {}
};

 
class IObjectSpawner : public ITeamObject
{
public:
    virtual void setActive(bool active) = 0;          
    virtual bool getActive() = 0;                     
    virtual void setControledById(int id) = 0;        
    virtual int  getControledById() = 0;              
    virtual void setTeamOnStart(unsigned int team) = 0;    
    virtual int  getTeamOnStart() = 0;                
    virtual void setControlPointId(int id) = 0;       
    virtual int  getControlPointId() = 0;             
    virtual void setVisibleTeam(int team) = 0;        
    virtual int  getVisibleTeam() = 0;                
    virtual void setSpawnOffset(Vec3 offset) = 0;     
    virtual Vec3 getSpawnOffset() = 0;                
protected:
    ~IObjectSpawner() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
