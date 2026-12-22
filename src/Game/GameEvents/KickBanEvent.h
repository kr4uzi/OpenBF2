/* RECON: partial */ #line 1 "Game/GameEvents/KickBanEvent.h"
#ifndef GAME_GAMEEVENTS_KICKBANEVENT_H
#define GAME_GAMEEVENTS_KICKBANEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEKickBan;

class KickBanEvent : public GameEvent
{
public:

    KickBanEvent(int playerId, bool field10, int field14);
    KickBanEvent() : m_playerId(0), m_field10(false), m_field14(0) /* RECON: unverified */ {}
    virtual ~KickBanEvent() /* RECON: different 33:15509 33:38390 */ {}

    virtual int getType() const { return GEKickBan; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int  m_playerId;
      bool m_field10;
      int  m_field14;
};

}
}

#endif
