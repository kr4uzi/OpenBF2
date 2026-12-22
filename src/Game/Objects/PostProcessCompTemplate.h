#line 1 "Game/Objects/PostProcessCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_POSTPROCESSCOMPTEMPLATE_H      
#define GAME_OBJECTS_POSTPROCESSCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;
class PostProcessComp;

 
class PostProcessCompTemplate : public IPostProcessCompTemplate, public io::IConsoleSaveable
{
public:
    PostProcessCompTemplate();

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
    virtual void  setTvInterference(float);      virtual float getTvInterference();
    virtual void  setTvDistortionRoll(float);    virtual float getTvDistortionRoll();
    virtual void  setTvDistortionFreq(float);    virtual float getTvDistortionFreq();
    virtual void  setTvDistortionScale(float);   virtual float getTvDistortionScale();
    virtual ~PostProcessCompTemplate();
    virtual bool  makeScript(io::IStream*);                           

protected:
    friend class PostProcessComp;

      volatile int   m_refCount;

      bool  m_needsBuild;                    
      char  _padD[3];                        

     
     
      std::string m_unknownString10;         
      std::string m_unknownString14;         

      float m_tvInterference;
      float m_tvDistortionRoll;
      float m_tvDistortionFreq;
      float m_tvDistortionScale;
};

}  
}  
}  

#endif  
