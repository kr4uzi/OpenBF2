/* RECON: partial */ #line 1 "Scene/Object/WindManager.h"
 
 
 
 

#ifndef SCENE_OBJECT_WINDMANAGER_H      
#define SCENE_OBJECT_WINDMANAGER_H

#include <set>

#include "../../Core/IBase.h"
#include "../../Game/Objects/IWindAffector.h"
#include "../../Math/Vec3.h"    

namespace dice {
namespace hfe {
namespace world {

 
class IWindManager : public IBase
{
protected:
    ~IWindManager() /* RECON: unverified */ {}
};

 
class WindManager : public IWindManager
{
public:
     
    virtual void  addRef();                                                  
    virtual int   getRef();                                                  
    virtual int   release();                                                 
    virtual void* queryInterface(unsigned int iid) const;                    

     
    virtual void  update(float deltaTime);                                   

     
    virtual const std::set<IWindAffector*>& getAllWindAffectors() const;     
    virtual const std::set<IWindAffector*>& getWindAffectors(
                      const Vec3& position, float radius) const;             

     
     
     
     
     
    virtual float        getGlobalWindSpeed() const;                         
    virtual void         setGlobalWindSpeed(float speed);                    
    virtual const Vec3&  getGlobalWindDirection() const;                     
    virtual void         setGlobalWindDirection(const Vec3& direction);      
    virtual const Vec3&  getGlobalWind() const;                              

     
    virtual float        getWindSpeed(const Vec3& position) const;           
    virtual const Vec3&  getWindDirection(const Vec3& position) const;       
                                                                             
    virtual void         getWindDirectionAndSpeed(const Vec3& position,
                                                  Vec3& direction,
                                                  float& speed) const;       
                                                                             
    virtual Vec3         getWind(const Vec3& position) const;                

     
    virtual void  addWindAffector(IWindAffector* affector);                  
    virtual void  removeWindAffector(IWindAffector* affector);               


    virtual ~WindManager();                                                  

public:
     
    WindManager();
    void init();

     
     
     
     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int m_refCount;

      std::set<IWindAffector*> m_windAffectors;

     
     
      std::set<IWindAffector*> m_unknown14;

     
     
     
      mutable std::set<IWindAffector*> m_affectorsInRange;

      float m_globalWindSpeed;
      Vec3  m_globalWindDirection;
      Vec3  m_globalWind;           
};

 
 
 
extern IBase* windManager;    
                              
                              

}  
}  
}  

#endif  
