/* RECON: partial 33:1384 */ #include "Game/Objects/MaskObjectTemplate.h"
#include "Game/Objects/Game/MaskObject.h"
/* RECON_SIMILAR 33:39256 -> 33:52908 dice::hfe::world::LadderTemplate::createObject() const [9/17] */
namespace dice { namespace hfe { namespace world { IObject* MaskObjectTemplate::createObject() const
/* recon:slot_33_39256 */ {
    return new MaskObject(this);
} /* end:slot_33_39256 */ } } }

namespace dice { namespace hfe { namespace world { bool MaskObjectTemplate::makeScript(io::IStream*)
/* recon:slot_33_10770 */ {
    std::abort();
    char script[352];
    script[0] = static_cast<char>(m_maskType);
    return script[0] != 0;
} /* end:slot_33_10770 */ } } }

namespace dice { namespace hfe { namespace world { void MaskObjectTemplate::setMaskType(MaskObjectType type)
/* recon:slot_33_14160 */ {
    m_maskType = type;
} /* end:slot_33_14160 */ } } }

namespace dice { namespace hfe { namespace world { MaskObjectType MaskObjectTemplate::getMaskType() const
/* recon:slot_33_10930 */ {
    return m_maskType;
} /* end:slot_33_10930 */ } } }
