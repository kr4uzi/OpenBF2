/* RECON: partial 33:4363 */ #include <iostream>
#include "AIObjectReal.h"
#include "IAIObjectPlugIn.h"
#include "../../../Core/Debug.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Core/Ids.h"
#include "../../../Game/IGameLogic.h"

namespace dice {
namespace hfe {
namespace ai {
unsigned int AIObjectReal::getHandle(int side) const
/* recon:slot_33_34821 */ {
    return m_handles[side];
} /* end:slot_33_34821 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
int AIObjectReal::getPlayerControlObjectId()
/* RECON: different 33:18328 */ /* recon:slot_33_18328 */ {
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        m_object->queryInterface(world::IID_IPlayerControlObject));
    if (pco)
        return pco->getPcoId();
    return 0;
} /* end:slot_33_18328 */
}
}
}
