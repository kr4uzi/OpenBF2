/* RECON: partial */ #line 1 "Game/GameEvents/ChangeSquadNameEvent.h"
#ifndef GAME_GAMEEVENTS_CHANGESQUADNAMEEVENT_H
#define GAME_GAMEEVENTS_CHANGESQUADNAMEEVENT_H

#include <string>

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEChangeSquadName;

class ChangeSquadNameEvent : public GameEvent
{
public:

    enum { MAX_NAME_LENGTH = 31 };

    ChangeSquadNameEvent(int team, int squadId, int playerId, const std::string& name);
    ChangeSquadNameEvent() : m_nameLength(0), m_team(0), m_squadId(0), m_playerId(0)
        /* RECON: unverified */ { m_name[0] = '\0'; }
    virtual ~ChangeSquadNameEvent() /* RECON: different 33:37389 33:47347 */ {}

    virtual int getType() const { return GEChangeSquadName; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      char          m_name[MAX_NAME_LENGTH + 1];
      unsigned char m_nameLength;
      unsigned char m_team;
      unsigned char m_squadId;
      unsigned char m_playerId;
};

}
}

#endif
