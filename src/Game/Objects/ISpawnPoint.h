/* RECON: partial */ #line 1 "Game/Objects/ISpawnPoint.h"
 
 

#ifndef GAME_OBJECTS_ISPAWNPOINT_H      
#define GAME_OBJECTS_ISPAWNPOINT_H

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace world { class IObject; }

class ISpawnPoint : public IBase
{
public:
    virtual bool  spawn(world::IObject* object, float) = 0;          
    virtual bool  isOccupied(float) const = 0;                        
    virtual void  setActive(bool active) = 0;                         
    virtual bool  getActive(bool isAI, int team) = 0;                 
    virtual bool  getEnterOnSpawn() = 0;                              
    virtual bool  getAIEnterOnSpawn() = 0;                            
    virtual world::IObject* getObjectToEnter(bool, int) = 0;          
    virtual void  setSpawnGroupId(int groupId) = 0;                   
    virtual int   getSpawnGroupId() = 0;                              
     
    virtual bool  getSpawnPosition(Vec3& out, bool checkAI) = 0;      
    virtual const Vec3& getSpawnRotation() = 0;                       
    virtual void  setOverrideEnterOnSpawn(bool) = 0;                  
    virtual bool  getOverrideEnterOnSpawn() = 0;                      
    virtual void  setProneOnSpawn(bool) = 0;                          
    virtual bool  getProneOnSpawn() = 0;                              
    virtual bool  getOnlyForAI() const = 0;                           
    virtual bool  getOnlyForHuman() const = 0;                        
protected:
    ~ISpawnPoint() /* RECON: unverified */ {}
};

}  
}  

#endif  
