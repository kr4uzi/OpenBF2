#line 1 "Game/Objects/GameLogicComp/AbilityGLComp.h"
 
 
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_ABILITYGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_ABILITYGLCOMP_H

#include "IAbilityGLComp.h"

namespace dice {
namespace hfe {
namespace world {

class AbilityGLCompTemplate;

class AbilityGLComp : public IAbilityGLComp
{
public:
    explicit AbilityGLComp(AbilityGLCompTemplate* objectTemplate);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;                     
    virtual void  init(IObject* object);                             
    virtual void  setObject(IObject* object);
    virtual IObject* getObject() const;
    virtual void  handleUpdate(float deltaTime);                     

     
    virtual AbilityGLInfo* getGLInfo();                              
    virtual ~AbilityGLComp();                                        

     
    virtual bool  hasUpdate();                                       

private:
    volatile int                    m_refCount;                               
    AbilityGLCompTemplate* m_template;                               
    IObject*               m_object;                                 
};

}  
}  
}  

#endif  
