/* RECON: partial */ #line 1 "Game/Objects/Game/Spring.h"
 
 

#ifndef GAME_OBJECTS_GAME_SPRING_H      
#define GAME_OBJECTS_GAME_SPRING_H

#include <memory>

#include "../Base/Bundle.h"
#include "../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
class WheelSound;
namespace world {

class SpringTemplate;
class IObjectTemplate;

template<class T>
class OwnedPtr
{
public:
    OwnedPtr() : m_ptr(0) /* RECON: unverified */ {}
    ~OwnedPtr() /* RECON: unverified */ { if (m_ptr) delete m_ptr; }
    void reset(T* p)
    /* RECON: unverified */ {
        if (p != m_ptr)
        {
            if (m_ptr)
                delete m_ptr;
            m_ptr = p;
        }
    }
    T* get() const /* RECON: unverified */ { return m_ptr; }
    T* operator->() const /* RECON: unverified */ { return m_ptr; }
    operator T*() const /* RECON: unverified */ { return m_ptr; }
private:
    OwnedPtr(const OwnedPtr&);
    OwnedPtr& operator=(const OwnedPtr&);
    T* m_ptr;
};

 
 
bool isEffectBundle(const IObjectTemplate* objectTemplate);

class Spring : public Bundle
{
public:
    explicit Spring(const SpringTemplate* objectTemplate);
    virtual ~Spring();

    virtual void init();
    virtual void handleUpdate(float, unsigned int);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();
    virtual IObject* getEngine() const;                                      

    friend class hfe::WheelSound;                                            
    friend class PhysicsSpring;                                              
                                                                             

protected:
      bool  m_hasContact;
      bool  m_byte13D;
      bool  m_occupied;
      int   m_dword140;
      int   m_material;
      int   m_prevMaterial;
      Vec3  m_contactPosition;
      Vec3  m_contactNormal;
      float m_rotationSpeed;
      std::auto_ptr<WheelSound> m_wheelSound;
      mutable WeakPtr<IObject> m_engine;                           
};

}  
}  
}  

#endif  
