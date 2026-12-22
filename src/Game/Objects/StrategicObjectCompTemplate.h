#line 1 "Game/Objects/StrategicObjectCompTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_STRATEGICOBJECTCOMPTEMPLATE_H      
#define GAME_OBJECTS_STRATEGICOBJECTCOMPTEMPLATE_H

#include <cstdint>
#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
class StrategicObjectCompTemplate : public IStrategicObjectCompTemplate, public io::IConsoleSaveable
{
public:
    StrategicObjectCompTemplate();  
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
    virtual void setStrategicObjectName(std::string);
    virtual const std::string& getStrategicObjectName();
    virtual void  setDestroyedIcon(std::string);                      
    virtual const std::string& getDestroyedIcon();
    virtual intptr_t getDestroyedIconPtr();                      
    virtual void  setIntactIcon(std::string);                         
    virtual const std::string& getIntactIcon();
    virtual intptr_t getIntactIconPtr();                         
    virtual void  setPart(int);                  virtual int  getPart();
    virtual void  set3dMapIcon(int);             virtual int  get3dMapIcon() const;
    virtual bool  has3dMapIcon() const;
    virtual void  setIsOnePiece(bool);           virtual bool getIsOnePiece() const;
    virtual ~StrategicObjectCompTemplate();
    virtual bool  makeScript(io::IStream*);                           

protected:
    friend class StrategicObjectComp;  
      volatile int   m_refCount;

      std::string m_strategicObjectName;
      int         m_part;

      std::string m_destroyedIcon;          
      std::string m_intactIcon;             
     
      intptr_t m_destroyedIconPtr;
      intptr_t m_intactIconPtr;

      int   m_mapIcon3D;                    
      bool  m_isOnePiece;
      bool  _byte29;                        
      bool  _byte2A;
      bool  _byte2B;
};

}  
}  
}  

#endif  
