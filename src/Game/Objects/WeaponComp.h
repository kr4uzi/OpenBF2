/* RECON: partial */ #line 1 "Game/Objects/WeaponComp.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONCOMP_H      
#define GAME_OBJECTS_WEAPONCOMP_H

#include "IObjectComponent.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;

 
 
 
class WeaponComp : public IObjectComponent
{
public:
    WeaponComp() : m_refCount(1) /* RECON: unverified */ {}

    virtual void  addRef();                              
    virtual int   getRef();                              
    virtual int   release();                             
    virtual void* queryInterface(unsigned int) const;    

    virtual void  init(IObject*);                        
    virtual void  setObject(IObject*);                   
    virtual IObject* getObject() const;                  

    virtual bool  hasUpdate() const;                     
    virtual void  handleUpdate(float);                   

    virtual ~WeaponComp();                               

protected:
      int      m_refCount;
      IObject* m_object;        
                                          
      IObject* m_initObject;    
                                          
};

 
 
class ProjectileComp : public IObjectComponent
{
public:
    ProjectileComp();

    virtual void  addRef();                              
    virtual int   getRef();                              
    virtual int   release();                             
    virtual void* queryInterface(unsigned int) const;    

    virtual void  init(IObject*);                        
    virtual void  setObject(IObject*);                   
    virtual IObject* getObject() const;                  

    virtual bool  hasUpdate() const;                     
    virtual void  handleUpdate(float);                   

    virtual ~ProjectileComp();

protected:
      int      m_refCount;
      IObject* m_object;
      IObject* m_initObject;
};

}  
}  
}  

#endif
