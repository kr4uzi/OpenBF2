#line 1 "Game/Objects/RadioGLCompTemplate.h"
 

#ifndef GAME_OBJECTS_RADIOGLCOMPTEMPLATE_H      
#define GAME_OBJECTS_RADIOGLCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;
class RadioGLComp;

 
 
class RadioGLCompTemplate : public IRadioGLCompTemplate, public io::IConsoleSaveable
{
public:
    RadioGLCompTemplate();                        

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual void setFailMessage(std::string);      virtual std::string getFailMessage();        
    virtual void setUseMessage(std::string);       virtual std::string getUseMessage();         
    virtual void setDestroyedMessage(std::string); virtual std::string getDestroyedMessage();   
    virtual void setRepairedMessage(std::string);  virtual std::string getRepairedMessage();    
    virtual void setSpottedMessage(std::string);   virtual std::string getSpottedMessage();     
    virtual ~RadioGLCompTemplate();
    virtual bool makeScript(io::IStream*);

     
    friend class RadioGLComp;

protected:
      volatile int   m_refCount;

      bool  m_needsBuild;                   
                                                   
      bool  _byteD;                         
      bool  _byteE;
      bool  _byteF;

      std::string m_failMessage;
      std::string m_useMessage;
      std::string m_destroyedMessage;
      std::string m_repairedMessage;
      std::string m_spottedMessage;

      std::string _string24;                
      std::string _string28;                
};

}  
}  
}  

#endif  
