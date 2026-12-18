/* RECON: partial 33:890 */ #include "../IO/Input/Input.h"
#include "MaterialManager.h"
#include "MMCell.h"
#include "Material.h"
#include "../Core/StringUtil.h"
#include "../IO/Stream/IStream.h"
#include "../Game/Objects/IObjectTemplate.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
Material* MaterialManager::getMaterialById(unsigned int id)
/* recon:slot_33_37581 */ {
    std::map<unsigned int, Material*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); it++)
    {
        if (id == (*it).first)
            return (*it).second;
    }
    return 0;
} /* end:slot_33_37581 */
}
}
}
