/* RECON: partial */ #line 1 "Game/GameEvents/HandleDropEvent.h"
#ifndef GAME_GAMEEVENTS_HANDLEDROPEVENT_H
#define GAME_GAMEEVENTS_HANDLEDROPEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

extern const int GEHandleDrop;

class HandleDropEvent : public GameEvent
{
public:

    HandleDropEvent(unsigned char playerId, unsigned short kitNetId,
                    unsigned short vehicleNetId, const Vec3& position);
    HandleDropEvent() : m_playerId(0), m_kitNetId(0), m_vehicleNetId(0)
        /* RECON: unverified */ { m_position.x = 0.0f; m_position.y = 0.0f; m_position.z = 0.0f; }
    virtual ~HandleDropEvent() /* RECON: different 33:37380 33:41678 */ {}

    virtual int getType() const { return GEHandleDrop; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char  m_playerId;

      unsigned short m_kitNetId;
      unsigned short m_vehicleNetId;

      Vec3           m_position;
};

}
}

#endif
