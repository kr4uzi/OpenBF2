/* RECON: partial */ #line 1 "Game/GameEvents/EndOfRoundEvent.h"
#ifndef GAME_GAMEEVENTS_ENDOFROUNDEVENT_H
#define GAME_GAMEEVENTS_ENDOFROUNDEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

struct TicketHistory;

extern const int GEEndOfRound;

class EndOfRoundEvent : public GameEvent
{
public:

    EndOfRoundEvent(int roundId, const TicketHistory& ticketHistory,
                    int winnerTeamId, int victoryType);
    EndOfRoundEvent() : m_roundId(0), m_winnerTeamId(0), m_victoryType(0) /* RECON: unverified */ {}
    virtual ~EndOfRoundEvent() /* RECON: different 33:11476 33:20699 */ {}

    virtual int getType() const { return GEEndOfRound; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int m_roundId;
      int m_winnerTeamId;
      int m_victoryType;
};

}
}

#endif
