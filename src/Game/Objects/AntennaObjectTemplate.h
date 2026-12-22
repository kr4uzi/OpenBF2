#line 1 "Game/Objects/AntennaObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_ANTENNAOBJECTTEMPLATE_H      
#define GAME_OBJECTS_ANTENNAOBJECTTEMPLATE_H

#include "Base/SimpleObjectTemplate.h"

namespace dice {
namespace anim { class Skeleton; }
namespace hfe {
namespace world {

class AntennaObjectTemplate : public SimpleObjectTemplate
{
    friend class AntennaObject;              
    friend struct GameTemplateConsoleAccess;   
public:
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    AntennaObjectTemplate();                           
    virtual unsigned int getClassID() const;
    virtual ~AntennaObjectTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;     
    virtual bool  makeScript(io::IStream*);

    void setSkeleton(const std::string& name);
    const std::string& getSkeleton() const;

protected:
     
      int   m_refCount;            
      anim::Skeleton* m_skeleton;   

     
      float maxSwayAngle[2];       

     
      float stiffness;             
      float damping;               
      float accelerationFactor;    
      float speedFactor;           

     

     
};

}  
}  
}  

#endif  
