/* RECON: partial */ #line 1 "Geom/DecalSystem/IDecalManager.h"
 
 
#ifndef BF2_GEOM_DECALSYSTEM_IDECALMANAGER_H
#define BF2_GEOM_DECALSYSTEM_IDECALMANAGER_H

#include "../../Core/IBase.h"
#include "IDecalTemplate.h"

namespace dice {
namespace hfe {
namespace geom {

class IDecalManager : public IBase
{
public:
     
     
    virtual void  reserved10() = 0;                                     
     
     
     
     
    virtual void* createClient(void* owner) = 0;
     
    virtual void  enqueue(void* decalObject) = 0;
     
     
     
    virtual IDecalTemplate* addTemplate(const DecalTemplateString& name) = 0;
    virtual void  reserved20(void* argument) = 0;                       
     
     
    virtual void  addInstance(void* decalObject) = 0;
    virtual void  removeInstance(void* decalObject) = 0;                
    virtual void  resetPool() = 0;                                      
    virtual void  update(float deltaTime) = 0;                          
     
     
     
     
    virtual void  setTimeToLive(float seconds) = 0;                     
    virtual float getTimeToLive() const = 0;                            
    virtual void  setFadeDistance(float distance) = 0;                  
    virtual float getFadeDistance() const = 0;                          
     
     
    virtual void  setStartFadePercentageOfFadeDistance(float percentage) = 0;
    virtual float getStartFadePercentageOfFadeDistance() const = 0;     
    virtual void  setFadeOutAtPercentageOfTimeToLive(float percentage) = 0;  
    virtual float getFadeOutAtPercentageOfTimeToLive() const = 0;       
    virtual void  reserved54() = 0;                                     

protected:
    ~IDecalManager() /* RECON: unverified */ {}
};

}  
}  
}  

#endif
