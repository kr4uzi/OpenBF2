/* RECON: partial */ #line 1 "Game/GameEvents/EnterVehicleEvent.h"
#ifndef GAME_GAMEEVENTS_ENTERVEHICLEEVENT_H
#define GAME_GAMEEVENTS_ENTERVEHICLEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEEnterVehicle;

class EnterVehicleEvent : public GameEvent
{
public:

    EnterVehicleEvent(int playerId, unsigned short netId, bool setAsDefaultVehicle)
        : GameEvent()
        , m_playerId(static_cast<unsigned char>(playerId))
        , m_netId(netId)
        , m_setAsDefaultVehicle(setAsDefaultVehicle)
    /* RECON: unverified */ {
    }
    EnterVehicleEvent() : m_playerId(0), m_netId(0), m_setAsDefaultVehicle(false) /* RECON: unverified */ {}
    virtual ~EnterVehicleEvent() /* RECON: different 33:36609 33:67374 */ {}

    virtual int getType() const { return GEEnterVehicle; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char  m_playerId;

      unsigned short m_netId;
      bool           m_setAsDefaultVehicle;
};

}
}

#endif
