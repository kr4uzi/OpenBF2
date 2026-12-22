/* RECON: partial 33:145 */ #line 1 "Game/GameEvents/AmbientEffectAreaEvent.cpp"
#include "../../IO/Input/Input.h"
#include <iostream>
#include "AmbientEffectAreaEvent.h"

#include "../Objects/Game/AmbientEffectArea.h"
#include "../Objects/Game/AmbientEffectAreaManager.h"
#include "../Objects/IObject.h"
#include "../Objects/ObjectLayoutAccess.h"
#include "../../Core/Debug.h"
#include "../../IO/BitStream.h"
#include "../../IO/Network/NetworkManager.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace io    { extern NetworkManager* networkManager; }

const int GEAmbientEffectArea = 34;

AmbientEffectAreaEvent::AmbientEffectAreaEvent(world::IObject* area, int team, Vec3 position,
                                               unsigned short objectNetId)
    : GameEvent()
    , m_position(position)

    , m_areaId(static_cast<world::AmbientEffectArea*>(area)->m_id)
    , m_team(static_cast<unsigned char>(team))
    , m_area(static_cast<world::AmbientEffectArea*>(area))
/* RECON: different 33:11858 33:47916 */ {
    const world::AmbientEffectAreaTemplate* areaTemplate =
        static_cast<const world::AmbientEffectAreaTemplate*>(world::object_detail::LayoutAccess::objectTemplate(area));

    m_objectNetId = areaTemplate->m_attachToEventObject ? objectNetId : 0;
}

bool AmbientEffectAreaEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:27020 */ {
    int areaId = 0;
    stream->readBits(&areaId, 16);
    m_areaId = static_cast<unsigned int>(areaId);

    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int objectNetId = 0;
    stream->readBits(&objectNetId, 16);
    m_objectNetId = static_cast<unsigned short>(objectNetId);

    if (world::ambientEffectAreaManager)
    {
        m_area = world::ambientEffectAreaManager->getAreaFromId(static_cast<int>(m_areaId));
    }
    else
    {
        Debug(DEBUGTYPE_7, "Game/GameEvents/AmbientEffectAreaEvent.cpp", 68, "")
            << "Ambienteffectareamanager not found.";
    }

    stream->readBits(&m_position.x, 32);
    stream->readBits(&m_position.y, 32);
    stream->readBits(&m_position.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 
/* RECON_SIMILAR 33:54228 -> 33:62209 dice::hfe::HandleDropEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/HandleDropEvent.cpp [56/97] */
bool AmbientEffectAreaEvent::serialize(io::BitStream* stream)
/* RECON: different 33:54228 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int areaId = static_cast<int>(m_areaId);
    stream->writeBits(&areaId, 16);

    int team = m_team;
    stream->writeBits(&team, 8);

    int objectNetId = m_objectNetId;
    stream->writeBits(&objectNetId, 16);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);
    stream->writeBits(&m_position.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 

void AmbientEffectAreaEvent::executeClient()
/* RECON: different 33:49899 */ {
    if (!m_area)
        return;

    world::IObject* eventObject = 0;
    if (m_objectNetId != 0)
        eventObject = io::networkManager->getObject(m_objectNetId);

    m_area->playEffect(m_position, m_team, eventObject);
} 

bool AmbientEffectAreaEvent::executeServer(int  )
{
    return true;
} 
}
}
/* RECON: missing 33:29132 dice::hfe::GameEvent::addRef */
/* RECON: missing 33:37827 dice::hfe::GameEvent::getRef */
/* RECON: missing 33:54013 dice::hfe::GameEvent::eventReceivedByRemote */
/* RECON: missing 33:60378 dice::hfe::GameEvent::queryInterface */
/* RECON: missing 33:64553 dice::hfe::GameEvent::release */
