#line 1 "Game/Objects/WindAffector.h"
 
 
 
 
 
 

#ifndef GAME_OBJECTS_WINDAFFECTOR_H
#define GAME_OBJECTS_WINDAFFECTOR_H

#include "IWindAffector.h"

namespace dice {
namespace hfe {
namespace world {

class WindAffectorTemplate;

class WindAffector : public IWindAffector
{
public:
    explicit WindAffector(const WindAffectorTemplate* objectTemplate);

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual unsigned int getInterfaceID() const;
    virtual void  init(IObject* object);
    virtual void  destroy();
    virtual void  setObject(IObject* object);
    virtual IObject* getObject() const;

     
     
    virtual void  update(float deltaTime);
    virtual bool  getIsActive() const;
    virtual void  setIsActive(bool active);
    virtual float getBoundingRadius() const;
    virtual const Vec3& getAbsolutePosition() const;
    virtual void  getAbsoluteWindDirectionAndSpeed(const Vec3& position,
                                                   Vec3& direction,
                                                   float& speed) const;
    virtual Vec3  getAbsoluteWind(const Vec3& position) const;

    virtual ~WindAffector();
    virtual unsigned int getClassID() const;

private:
    volatile int                         m_refCount;
    const WindAffectorTemplate* m_template;
    IObject*                    m_object;
    bool                        m_active;
    float                       m_remainingBlowTime;
};

}  
}  
}  

#endif  
