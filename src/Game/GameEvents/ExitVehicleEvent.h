/* RECON: partial */ #line 1 "Game/GameEvents/ExitVehicleEvent.h"
#ifndef GAME_GAMEEVENTS_EXITVEHICLEEVENT_H
#define GAME_GAMEEVENTS_EXITVEHICLEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEExitVehicle;

class ExitVehicleEvent : public GameEvent
{
public:

    ExitVehicleEvent(int playerId, bool field0D)
        : GameEvent()
        , m_playerId(static_cast<unsigned char>(playerId))
        , m_field0D(field0D)
    /* RECON: unverified */ {
    }
    ExitVehicleEvent() : m_playerId(0), m_field0D(false) /* RECON: unverified */ {}
    virtual ~ExitVehicleEvent() /* RECON: different 33:30595 33:50542 */ {}

    virtual int getType() const { return GEExitVehicle; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_playerId;
      bool          m_field0D;
};

}
}

#endif
