/* RECON: partial */ #line 1 "Game/GameEvents/HandlePickupEvent.h"
#ifndef GAME_GAMEEVENTS_HANDLEPICKUPEVENT_H
#define GAME_GAMEEVENTS_HANDLEPICKUPEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEHandlePickup;

class HandlePickupEvent : public GameEvent
{
public:

    HandlePickupEvent(unsigned char playerId, unsigned short kitNetId,
                      unsigned short vehicleNetId);
    HandlePickupEvent() : m_playerId(0), m_kitNetId(0), m_vehicleNetId(0) /* RECON: unverified */ {}
    virtual ~HandlePickupEvent() /* RECON: different 33:51032 33:53468 */ {}

    virtual int getType() const { return GEHandlePickup; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char  m_playerId;

      unsigned short m_kitNetId;
      unsigned short m_vehicleNetId;
};

}
}

#endif
