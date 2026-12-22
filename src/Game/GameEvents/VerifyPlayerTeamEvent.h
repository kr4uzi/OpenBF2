/* RECON: partial */ #line 1 "Game/GameEvents/VerifyPlayerTeamEvent.h"
#ifndef GAME_GAMEEVENTS_VERIFYPLAYERTEAMEVENT_H
#define GAME_GAMEEVENTS_VERIFYPLAYERTEAMEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {
namespace world { class IPlayer; }

extern const int GEVerifyPlayerTeam;

class VerifyPlayerTeamEvent : public GameEvent
{
public:

    VerifyPlayerTeamEvent(world::IPlayer* localPlayer, world::IPlayer* player);
    VerifyPlayerTeamEvent()
        : m_playerTeamId(0), m_localPlayerTeamId(0), m_playerId(0), m_localPlayerId(0) /* RECON: unverified */ {}
    virtual ~VerifyPlayerTeamEvent() /* RECON: different 33:47674 33:53363 */ {}

    virtual int getType() const { return GEVerifyPlayerTeam; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_playerTeamId;
      unsigned char m_localPlayerTeamId;
      unsigned char m_playerId;
      unsigned char m_localPlayerId;
};

}
}

#endif
