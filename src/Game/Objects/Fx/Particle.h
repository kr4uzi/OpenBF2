#line 1 "Game/Objects/Fx/Particle.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_PARTICLE_H      
#define GAME_OBJECTS_FX_PARTICLE_H

#include "../Object.h"

namespace dice {
namespace hfe {
namespace world {

class Emitter;
class ParticleTemplate;

 
 
 
 
class IParticle : public IBase
{
};

class Particle : public Object, public IParticle
{
public:
     
     
     
    explicit Particle(const ParticleTemplate* objectTemplate);
     
    virtual ~Particle();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
     
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual void init();                                  
    virtual void handleFrameUpdate(float deltaTime);
    virtual void handleUpdate(float deltaTime, unsigned int flags);

    virtual bool handleCollision(IObject* other, const Vec3& first, const Vec3& normal,
                                 const Vec3& contact, int firstMaterial, int secondMaterial,
                                 CollisionFaceInfo* firstFace,
                                 CollisionFaceInfo* secondFace);

    virtual void updateGeometry();                        
    virtual int  getMaterial() const;                     
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);


     
     
     
    void setEmitter(Emitter* emitter);

     
     
     
    static int mNoParticlesDebug;

private:
     
     
     
    volatile int      m_refCount;           
     
     
     
    void*    m_scaleable;          
    float    m_age;                
     
    float    m_timeToLive;         
    float    m_size;               
    float    m_transparency;       
    float    m_gravityModifier;    
    float    m_drag;               
     
     
    int      m_frameUpdated;       
     
    IObject* m_lightSource;        
     
     
    unsigned int m_emitterId;      

public:
     
     
     
     
    int      m_geometryPart;       
     
     
    int      m_assignedGeometryPart;    
    bool     m_randomizeGeomPart;  
};

}  
}  
}  

#endif  
