/* RECON: partial 33:1969 */ #include "../../../IO/Input/Input.h"
#include <iostream>
#include "SpriteParticle.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice { namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
SpriteParticleTemplate::SpriteParticleTemplate() : m_refCount(1)
{
    updateFlags(0x40, 0);
    m_particleSystem = 0;
}

SpriteParticleTemplate::~SpriteParticleTemplate() {}
/* RECON_SIMILAR 33:32537 -> 33:21643 dice::hfe::world::EntryPointTemplate::makeScript(dice::hfe::io::IStream*) [161/290] */
bool SpriteParticleTemplate::makeScript(io::IStream* stream)
/* recon:slot_33_32537 */ {
    std::ostringstream script;
    if (!ObjectTemplate::makeScript(stream)) return false;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_32537 */

SpriteParticle::SpriteParticle(const SpriteParticleTemplate* objectTemplate)
    : Object(objectTemplate), m_particleSystem(0), m_visualBoundingRadius(1.0f),
      m_removeParticleSystem(false)
{
    updateFlags(8, 0);
}

void SpriteParticle::handleUpdate(float, unsigned int) /* recon:slot_33_30012 */ {} /* end:slot_33_30012 */
void SpriteParticle::addParticle(const Vec3&, const Vec3&, float) /* recon:slot_33_30041 */ {} /* end:slot_33_30041 */
void SpriteParticle::removeParticleSystem() /* recon:slot_33_39113 */ { m_removeParticleSystem = true; } /* end:slot_33_39113 */
} } }
