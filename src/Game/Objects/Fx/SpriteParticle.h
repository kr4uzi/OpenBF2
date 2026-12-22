#line 1 "Game/Objects/Fx/SpriteParticle.h"
 
#ifndef GAME_OBJECTS_FX_SPRITEPARTICLE_H
#define GAME_OBJECTS_FX_SPRITEPARTICLE_H
#include "../Object.h"
#include "../ObjectTemplate.h"

namespace dice { namespace hfe { namespace world {

class SpriteParticleTemplate : public ObjectTemplate
{
public:
    SpriteParticleTemplate();
    virtual ~SpriteParticleTemplate();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool makeScript(io::IStream*);
private:
    volatile int m_refCount;                  
    void* m_particleSystem;          
};

class SpriteParticle : public Object
{
public:
    explicit SpriteParticle(const SpriteParticleTemplate*);
    virtual ~SpriteParticle();
    virtual void handleUpdate(float, unsigned int);
    virtual float getVisualBoundingRadius() const;
    void addParticle(const Vec3&, const Vec3&, float);
    void removeParticleSystem();
private:
    void* m_particleSystem;          
    float m_visualBoundingRadius;   
    bool m_removeParticleSystem;    
};

} } }
#endif
