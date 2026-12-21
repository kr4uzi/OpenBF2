#ifndef GAME_OBJECTS_FX_SPRITEPARTICLE_H
#define GAME_OBJECTS_FX_SPRITEPARTICLE_H
#include "../../../Core/Ids.h"
#include "../Object.h"
#include "../ObjectTemplate.h"

namespace dice { namespace hfe { namespace world {

class SpriteParticleTemplate : public ObjectTemplate
{
public:
    SpriteParticleTemplate();
    virtual ~SpriteParticleTemplate();
    virtual void addRef() { ++m_refCount; }
    virtual int getRef() { return m_refCount; }
    virtual int release() {
        int count = m_refCount;
        --count;
        m_refCount = count;
        if (!count) delete this;
        return count;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return const_cast<SpriteParticleTemplate*>(this);
        if (iid == IID_IObjectTemplate)
            return const_cast<SpriteParticleTemplate*>(this);
        if (iid == io::IID_IConsoleSaveable)
            return static_cast<io::IConsoleSaveable*>(const_cast<SpriteParticleTemplate*>(this));
        return 0;
    }
    virtual unsigned int getClassID() const { return CID_SpriteParticleTemplate; }
    virtual void* queryImplementation(unsigned int cid) {
        if (cid == CID_SpriteParticleTemplate)
            return this;
        if (cid == CID_ObjectTemplate)
            return this;
        return 0;
    }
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
    virtual ~SpriteParticle() {}
    virtual void handleUpdate(float, unsigned int);
    virtual float getVisualBoundingRadius() const { return m_visualBoundingRadius; }
    void addParticle(const Vec3&, const Vec3&, float);
    void removeParticleSystem();
private:
    void* m_particleSystem;
    float m_visualBoundingRadius;
    bool m_removeParticleSystem;
};

} } }

namespace dice { namespace hfe { namespace world {
inline IObject* SpriteParticleTemplate::createObject() const { return new SpriteParticle(this); }
} } }
#endif
