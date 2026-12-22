/* RECON: partial */ #line 1 "Game/GameEvents/VoipOnOffEvent.h"
#ifndef GAME_GAMEEVENTS_VOIPONOFFEVENT_H
#define GAME_GAMEEVENTS_VOIPONOFFEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEVoipOnOff;

class VoipOnOffEvent : public GameEvent
{
public:

    VoipOnOffEvent(int playerId, bool voipEnabled)
        : GameEvent()
        , m_playerId(static_cast<unsigned char>(playerId))
        , m_voipEnabled(voipEnabled)
    /* RECON: unverified */ {
    }
    VoipOnOffEvent() : m_playerId(0), m_voipEnabled(false) /* RECON: unverified */ {}
    virtual ~VoipOnOffEvent() /* RECON: different 33:37754 33:61823 */ {}

    virtual int getType() const { return GEVoipOnOff; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_playerId;
      bool          m_voipEnabled;
};

}
}

#endif
