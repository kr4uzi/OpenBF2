/* RECON: partial */ #line 1 "Game/GameEvents/SetPrivateSquadEvent.h"
#ifndef GAME_GAMEEVENTS_SETPRIVATESQUADEVENT_H
#define GAME_GAMEEVENTS_SETPRIVATESQUADEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GESetPrivateSquad;

class SetPrivateSquadEvent : public GameEvent
{
public:
    SetPrivateSquadEvent(int team, int squadId, bool isPrivate);
    SetPrivateSquadEvent() : m_team(0), m_squadId(0), m_isPrivate(false) /* RECON: unverified */ {}
    virtual ~SetPrivateSquadEvent() /* RECON: different 33:40122 33:54090 */ {}

    virtual int getType() const { return GESetPrivateSquad; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_team;
      unsigned char m_squadId;
      bool          m_isPrivate;
};

}
}

#endif
