#ifndef GAME_GAMEEVENTS_VOIPSESSIONEVENT_H
#define GAME_GAMEEVENTS_VOIPSESSIONEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEVoipSession;

class VoipSessionEvent : public GameEvent
{
public:

    explicit VoipSessionEvent(int sessionId)
        : GameEvent()
        , m_sessionId(static_cast<unsigned short>(sessionId))
    {
    }

    VoipSessionEvent() {}
    virtual ~VoipSessionEvent() {}

    virtual int getType() const { return GEVoipSession; }

    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);

protected:
      unsigned short m_sessionId;
};

}
}

#endif
