#line 1 "Game/Objects/Weapons/DeviationComponents/SimpleDeviationComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_SIMPLEDEVIATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_SIMPLEDEVIATIONCOMP_H

#include "DeviationComp.h"

namespace dice {
namespace hfe {
namespace world {

class SimpleDeviationCompTemplate;

class SimpleDeviationComp : public DeviationComp
{
public:
    explicit SimpleDeviationComp(SimpleDeviationCompTemplate* objectTemplate);
    virtual ~SimpleDeviationComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void updateDeviation(io::PlayerInput input, bool movementState, bool firing);
    virtual float getMaxDeviation() const;
    virtual void setAIDeviation(float deviation);

private:
      volatile int m_simpleRefCount;
      Random m_simpleRandom;  
      float m_aiDeviation;
      SimpleDeviationCompTemplate* m_simpleTemplate;
};

class SimpleDeviationCompTemplate : public DeviationCompTemplate
{
public:
    SimpleDeviationCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void objectCreated(IObject* object);
    virtual void objectDestroyed(IObject* object);
    virtual void setTemplate(IObjectTemplate* objectTemplate);
    virtual void* queryImplementation(unsigned int classId);
    virtual ~SimpleDeviationCompTemplate();
    virtual bool makeScript(io::IStream* stream);

private:
      volatile int m_simpleRefCount;
};

#if defined(_M_IX86) || defined(__i386__)




#endif

}  
}  
}  

#endif  
