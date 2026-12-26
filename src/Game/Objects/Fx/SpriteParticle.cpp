/* RECON: partial 33:1969 */ #line 1 "Game/Objects/Fx/SpriteParticle.cpp"
 
 
 
#include "SpriteParticle.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice { namespace hfe { namespace world {

SpriteParticle::SpriteParticle(const SpriteParticleTemplate* objectTemplate)
    : Object(objectTemplate), m_visualBoundingRadius(1.0f)
/* RECON: different 33:30990 */ {
    m_particleSystem = 0;
    m_removeParticleSystem = false;
    updateFlags(8, 0);
}
 
void SpriteParticle::handleUpdate(float, unsigned int) {}
void SpriteParticle::addParticle(const Vec3&, const Vec3&, float) {}
void SpriteParticle::removeParticleSystem() { m_removeParticleSystem = true; }
SpriteParticleTemplate::SpriteParticleTemplate() : m_refCount(1)
{
    updateFlags(0x40, 0);
    m_particleSystem = 0;
}
SpriteParticleTemplate::~SpriteParticleTemplate() {}
bool SpriteParticleTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!ObjectTemplate::makeScript(stream)) return false;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
static int stub_7(int*) /* RECON: stub 33:24483 */ { int a[40]; a[0] = 0; a[1] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; } SpriteParticle::~SpriteParticle() /* RECON: unverified */ {}
float SpriteParticle::getVisualBoundingRadius() const { return m_visualBoundingRadius; }

 
 
void SpriteParticleTemplate::addRef() { ++m_refCount; }

int SpriteParticleTemplate::getRef() { return m_refCount; }
int SpriteParticleTemplate::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (!count) delete this;
    return count;
}
 
void* SpriteParticleTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:64316 */ {
    void* result = const_cast<SpriteParticleTemplate*>(this);
    if (iid != IID_IBase && iid != IID_IObjectTemplate)
    {
        result = 0;
        if (iid == io::IID_IConsoleSaveable)
            result = static_cast<io::IConsoleSaveable*>(const_cast<SpriteParticleTemplate*>(this));
    }
    return result;
}
unsigned int SpriteParticleTemplate::getClassID() const { return CID_SpriteParticleTemplate; }
IObject* SpriteParticleTemplate::createObject() const { return new SpriteParticle(this); }
void* SpriteParticleTemplate::queryImplementation(unsigned int cid)
{
    if (cid == CID_SpriteParticleTemplate)
        return this;
    if (cid == CID_ObjectTemplate)
        return this;
    return 0;
}

} } }
