/* RECON: partial */ #line 1 "Game/GameEvents/ChangePlayerNameEvent.h"
#ifndef GAME_GAMEEVENTS_CHANGEPLAYERNAMEEVENT_H
#define GAME_GAMEEVENTS_CHANGEPLAYERNAMEEVENT_H

#include <string>

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {
namespace world { class IPlayer; }

extern const int GEChangePlayerName;

class ChangePlayerNameEvent : public GameEvent
{
public:
    enum { NAME_BUFFER_SIZE = 32, MAX_NAME_LENGTH = NAME_BUFFER_SIZE - 1 };

    explicit ChangePlayerNameEvent(world::IPlayer* player);
    ChangePlayerNameEvent(int playerId, const std::string& name);
    ChangePlayerNameEvent() : m_playerId(0) /* RECON: unverified */ { m_name[0] = '\0'; }
    virtual ~ChangePlayerNameEvent() /* RECON: different 33:35762 33:45220 */ {}

    virtual int getType() const { return GEChangePlayerName; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      char          m_name[NAME_BUFFER_SIZE];
      unsigned char m_playerId;
};

}
}

#endif
