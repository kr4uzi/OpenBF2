/* RECON: partial */ #line 1 "Game/GameEvents/DestroyObjectEvent.h"
#ifndef GAME_GAMEEVENTS_DESTROYOBJECTEVENT_H
#define GAME_GAMEEVENTS_DESTROYOBJECTEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEDestroyObject;

class DestroyObjectEvent : public GameEvent
{
public:
    explicit DestroyObjectEvent(unsigned short netId)
        : GameEvent()
        , m_netId(netId)
    /* RECON: unverified */ {
    }
    DestroyObjectEvent() : m_netId(0) /* RECON: unverified */ {}
    virtual ~DestroyObjectEvent() /* RECON: different 33:15620 33:25295 */ {}

    virtual int getType() const { return GEDestroyObject; }
    virtual void logInfo(bool, int);
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned short m_netId;
};

}
}

#endif
