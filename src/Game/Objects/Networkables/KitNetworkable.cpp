/* RECON: partial 33:2203 */ #include <iostream>
#include "Game/Objects/Networkables/Networkables.h"
#include "Core/Ids.h"

namespace dice { namespace hfe { void KitNetworkable::addedToManager()
/* recon:slot_33_28017 */ {
} /* end:slot_33_28017 */ } }

namespace dice { namespace hfe { void KitNetworkable::removedFromManager()
/* recon:slot_33_46356 */ {
    io::INetworkable::removedFromManager();
} /* end:slot_33_46356 */ } }

namespace dice { namespace hfe { bool KitNetworkable::init(void* object)
/* recon:slot_33_59482 */ {
    m_object = static_cast<world::IObject*>(object);
    const unsigned int& iid = io::IID_INetworkableObject;
    m_networkableObject = static_cast<io::INetworkableObject*>(queryInterface(iid));
    return true;
} /* end:slot_33_59482 */ } }

namespace dice { namespace hfe { void KitNetworkable::updateStateMask(unsigned int*)
/* recon:slot_33_14845 */ {
} /* end:slot_33_14845 */ } }

namespace dice { namespace hfe { bool KitNetworkable::getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int)
/* recon:slot_33_32479 */ {
    return true;
} /* end:slot_33_32479 */ } }

namespace dice { namespace hfe { void KitNetworkable::setNetUpdate(io::BitStream&, float, bool, io::BaseLineData*, int)
/* recon:slot_33_25355 */ {
} /* end:slot_33_25355 */ } }

namespace dice { namespace hfe { void KitNetworkable::predict(float)
/* recon:slot_33_38297 */ {
} /* end:slot_33_38297 */ } }
