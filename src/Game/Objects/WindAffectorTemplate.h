#line 1 "Game/Objects/WindAffectorTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_WINDAFFECTORTEMPLATE_H      
#define GAME_OBJECTS_WINDAFFECTORTEMPLATE_H

#include <string>

#include "../../Math/Vec3.h"
#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;
class WindAffector;

extern const char* WindAffectorTypeNames[4];

 
 
class WindAffectorTemplate : public IWindAffectorTemplate, public io::IConsoleSaveable
{
public:
    WindAffectorTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual void  setWindType(const std::string&);                    
    virtual const std::string& getWindType() const;
    virtual int   getWindTypeEnum() const;
    virtual void  setWindIsDynamic(bool);        virtual bool  getWindIsDynamic() const;
    virtual void  setWindDirection(const Vec3&);
    virtual const Vec3& getWindDirection() const;
    virtual void  setWindSpeed(float);           virtual float getWindSpeed() const;
    virtual void  setWindFalloff(float);         virtual float getWindFalloff() const;
    virtual void  setWindRadialFalloff(float);   virtual float getWindRadialFalloff() const;
    virtual void  setWindBlowTime(float);        virtual float getWindBlowTime() const;
    virtual ~WindAffectorTemplate();
    virtual bool  makeScript(io::IStream*);                           

protected:
    friend class WindAffector;

      volatile int   m_refCount;

      bool  m_windIsDynamic;
      bool  _byteD;                         
      bool  _byteE;
      bool  _byteF;

      int         m_windTypeEnum;           
      std::string m_windType;               

      Vec3  m_windDirection;          
      float       m_windSpeed;
      float       m_windFalloff;
      float       m_windRadialFalloff;
      float       m_windBlowTime;           
};

}  
}  
}  

#endif  
