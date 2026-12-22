#line 1 "Game/Objects/ISpawnPointTemplate.h"
 
 

#ifndef GAME_OBJECTS_ISPAWNPOINTTEMPLATE_H      
#define GAME_OBJECTS_ISPAWNPOINTTEMPLATE_H

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class ISpawnPointTemplate : public IBase
{
public:
    virtual void  setSpawnPositionOffset(Vec3&) = 0;             
    virtual Vec3& getSpawnPositionOffset() = 0;                  
    virtual void  setSpawnRotation(Vec3&) {}                     
    virtual Vec3  getSpawnRotation()                             
    {
        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        return zero;
    }
    virtual void  setSpawnPreventionDelay(float) = 0;            
    virtual float getSpawnPreventionDelay() = 0;                 
    virtual void  setGroup(unsigned int) = 0;                    
    virtual unsigned int getGroup() = 0;                         
    virtual void  setControlPointId(unsigned int) = 0;           
    virtual unsigned int getControlPointId() const = 0;          
    virtual void  setActive(bool) = 0;                           
    virtual bool  getActive() = 0;                               
    virtual void  setEnterOnSpawn(bool) = 0;                     
    virtual bool  getEnterOnSpawn() = 0;                         
    virtual void  setAIEnterOnSpawn(bool) = 0;                   
    virtual bool  getAIEnterOnSpawn() = 0;                       
    virtual void  setSpawnAsParaTroper(bool) = 0;                
    virtual bool  getSpawnAsParaTroper() = 0;                    
    virtual void  setMinSpawnHeight(float) = 0;                  
    virtual float getMinSpawnHeight() const = 0;                 
    virtual void  setScatterSpawnPositions(bool) = 0;            
    virtual bool  getScatterSpawnPositions() = 0;                
    virtual void  setOnlyForAI(bool) = 0;                        
    virtual bool  getOnlyForAI() const = 0;                      
    virtual void  setOnlyForHuman(bool) = 0;                     
    virtual bool  getOnlyForHuman() const = 0;                   
    virtual void  setAllowSpawnCloseToVehicle(bool) = 0;         
    virtual bool  getAllowSpawnCloseToVehicle() const = 0;       
};

}  
}  

#endif  
