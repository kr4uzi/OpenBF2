/* RECON: partial */ #line 1 "Physics/BasicPhysicsSystem.h"
 
 
 
 

#ifndef PHYSICS_BASICPHYSICSSYSTEM_H      
#define PHYSICS_BASICPHYSICSSYSTEM_H

#include <string>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"                   

namespace dice {
namespace hfe {
namespace world {

 
 
class IPhysicsSystem : public IBase
{
public:
     
    virtual ~IPhysicsSystem() /* RECON: unverified */ {}

    virtual void        update(float deltaTime)                     = 0;    
    virtual void        setGravity(float gravity)                   = 0;    
    virtual float       getGravity()                                = 0;    
    virtual void        setWind(Vec3 wind)                          = 0;    
    virtual Vec3        getWind()                                   = 0;    
    virtual void        setAirDensityZeroAtHeight(float height)     = 0;    
    virtual float       getAirDensityZeroAtHeight()                 = 0;    
    virtual std::string listProperties()                            = 0;    
};

 
class BasicPhysicsSystem : public IPhysicsSystem
{
public:
    BasicPhysicsSystem();

     
    virtual void  addRef();                                              
    virtual int   getRef();                                              
    virtual int   release();                                             
    virtual void* queryInterface(unsigned int iid) const;                

    virtual ~BasicPhysicsSystem();                                       


    virtual void        update(float deltaTime);                         
    virtual void        setGravity(float gravity);                       
    virtual float       getGravity();                                    
    virtual void        setWind(Vec3 wind);                              
    virtual Vec3        getWind();                                       
    virtual void        setAirDensityZeroAtHeight(float height);         
    virtual float       getAirDensityZeroAtHeight();                     
    virtual std::string listProperties();                                

private:
     
     

     
     
     
      volatile int   m_refCount;                    
                                                     
                                                     
      float m_gravity;                     
      Vec3  m_wind;                        
      Vec3  m_reportedWind;                
      Vec3  m_unusedVec3;                  
     
      float m_airDensityZeroAtHeight;      
};

 
extern IBase* basicPhysicsSystem;

}  
}  
}  

#endif  
