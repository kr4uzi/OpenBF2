/* RECON: partial */ #line 1 "Game/GameEvents/VoipPlayerMuteEvent.h"
#ifndef GAME_GAMEEVENTS_VOIPPLAYERMUTEEVENT_H
#define GAME_GAMEEVENTS_VOIPPLAYERMUTEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEVoipPlayerMuteEvent;

class VoipPlayerMuteEvent : public GameEvent
{
public:

    VoipPlayerMuteEvent(bool muted, unsigned char mutedPlayerId, unsigned char targetPlayerId)
        : GameEvent()
        , m_muted(muted)
        , m_mutedPlayerId(static_cast<unsigned char>(mutedPlayerId))
        , m_targetPlayerId(static_cast<unsigned char>(targetPlayerId))
    /* RECON: unverified */ {
    }
    VoipPlayerMuteEvent() : m_muted(false), m_mutedPlayerId(0), m_targetPlayerId(0) /* RECON: unverified */ {}
    virtual ~VoipPlayerMuteEvent() {}

    virtual int getType() const { return GEVoipPlayerMuteEvent; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      bool          m_muted;
      unsigned char m_mutedPlayerId;
      unsigned char m_targetPlayerId;
};

}
}

#endif
