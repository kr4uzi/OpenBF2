/* RECON: partial 33:4608 */ #include "NetworkManager.h"
#include <cstring>
#include "INetworkable.h"
#include "INetworkableObject.h"
#include "NetworkableInfo.h"
#include "../../Core/Debug.h"
#include "../../Core/EventManager.h"
#include "../../Core/Ids.h"
#include "../../Core/SettingsRepostitory.h"
#include "../../Core/StringUtil.h"
#include "../../Game/IGame.h"
#include "../../Game/IGameServer.h"
#include "../../Game/Objects/IObject.h"
#include "../../Game/Objects/IObjectTemplate.h"
#include "../../Game/Objects/ObjectLayoutAccess.h"
#include "../../Game/Objects/RotationalBundleTemplate.h"
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>

namespace dice {
namespace hfe {
namespace io {
void NetworkManager::callAddedToNetworkManager(NetworkableDescriptor* descriptor)
/* recon:slot_33_55391 */ {
    if (!descriptor)
        return;
    std::vector<UniqueNetProperty>::iterator p; for (p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
        std::vector<INetworkable*>::iterator n; for (n = p->networkables.begin(); n != p->networkables.end(); ++n)
            (*n)->addedToManager();
    }
} /* end:slot_33_55391 */
}
}
}
namespace dice {
namespace hfe {
namespace io {
void NetworkManager::callRemovedFromNetworkManager(NetworkableDescriptor* descriptor)
/* recon:slot_33_25765 */ {
    if (!descriptor)
        return;
    std::vector<UniqueNetProperty>::iterator p; for (p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
        std::vector<INetworkable*>::iterator n; for (n = p->networkables.begin(); n != p->networkables.end(); ++n)
            (*n)->removedFromManager();
    }
} /* end:slot_33_25765 */
}
}
}
