/* RECON: partial */ #line 1 "Game/GameEvents/CommanderCamEvent.h"
#ifndef GAME_GAMEEVENTS_COMMANDERCAMEVENT_H
#define GAME_GAMEEVENTS_COMMANDERCAMEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
extern const int GECommanderCam;
class CommanderCamEvent : public GameEvent
{
public:
    explicit CommanderCamEvent(Vec3 position)
        : GameEvent()
        , m_position(position)
    /* RECON: unverified */ {
    }
    CommanderCamEvent() /* RECON: unverified */ { m_position.x = 0.0f; m_position.y = 0.0f; m_position.z = 0.0f; }
    virtual ~CommanderCamEvent() /* RECON: different 33:28781 33:49227 */ {}

    virtual int  getType() const { return GECommanderCam; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      Vec3 m_position;
};

}
}

#endif
