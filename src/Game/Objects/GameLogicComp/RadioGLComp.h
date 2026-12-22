#line 1 "Game/Objects/GameLogicComp/RadioGLComp.h"
 
 
 
 
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_RADIOGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_RADIOGLCOMP_H

#include "IRadioGLComp.h"

namespace dice {
namespace hfe {
namespace world {

class RadioGLCompTemplate;

class RadioGLComp : public IRadioGLComp
{
public:
    explicit RadioGLComp(RadioGLCompTemplate* objectTemplate);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;                     
    virtual void  init(IObject* object);                             
    virtual void  setObject(IObject* object);
    virtual IObject* getObject() const;
    virtual void  handleUpdate(float deltaTime);                     

     
    virtual void  playFailMessage(bool warn);
    virtual void  setFailMessageEnabled(bool enabled);               
    virtual void  playUseMessage(bool warn);                         
    virtual void  setUseMessageEnabled(bool enabled);                
    virtual void  playDestroyedMessage();                            
    virtual void  playRepairedMessage();                             
    virtual void* getGLInfo();                                       
    virtual ~RadioGLComp();                                          

     
    virtual bool  hasUpdate();                                       
    virtual bool  getFailMessageEnabled();                           
    virtual bool  getUseMessageEnabled();                            

    bool is1P();                                                     

private:
    volatile int                  m_refCount;                                 
    RadioGLCompTemplate* m_template;                                 
    IObject*             m_object;                                   
    bool                 m_failMessageEnabled;                       
    bool                 m_useMessageEnabled;                        
    bool                 m_playRepairedLatch;                        
    bool                 m_playDestroyedLatch;                       
};

}  
}  
}  

#endif  
