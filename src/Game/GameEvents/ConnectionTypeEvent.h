/* RECON: partial */ #line 1 "Game/GameEvents/ConnectionTypeEvent.h"
#ifndef GAME_GAMEEVENTS_CONNECTIONTYPEEVENT_H
#define GAME_GAMEEVENTS_CONNECTIONTYPEEVENT_H

#include "../Common/GameEvent.h"
#include "../IGameServer.h"

namespace dice {
namespace hfe {

extern const int GEConnectionType;

class ConnectionTypeEvent : public GameEvent
{
public:

    enum { CONNECTION_TYPE_COUNT = 7, CONNECTION_TYPE_MAX = CONNECTION_TYPE_COUNT - 1 };

    explicit ConnectionTypeEvent(ConnectionType type)
        : GameEvent()
        , m_connectionType(static_cast<unsigned char>(static_cast<int>(type)))
    /* RECON: unverified */ {
    }
    ConnectionTypeEvent() : m_connectionType(0) /* RECON: unverified */ {}
    virtual ~ConnectionTypeEvent() /* RECON: different 33:26779 33:46720 */ {}

    virtual int getType() const { return GEConnectionType; }
    virtual void logInfo(bool, int);
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_connectionType;
};

}
}

#endif
