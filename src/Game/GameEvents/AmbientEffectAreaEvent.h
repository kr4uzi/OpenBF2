/* RECON: partial */ #line 1 "Game/GameEvents/AmbientEffectAreaEvent.h"
#ifndef GAME_GAMEEVENTS_AMBIENTEFFECTAREAEVENT_H
#define GAME_GAMEEVENTS_AMBIENTEFFECTAREAEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world { class IObject; class AmbientEffectArea; }

extern const int GEAmbientEffectArea;

class AmbientEffectAreaEvent : public GameEvent
{
public:

    AmbientEffectAreaEvent(world::IObject* area, int team, Vec3 position,
                           unsigned short objectNetId);
    AmbientEffectAreaEvent()
        : m_areaId(0), m_team(0), m_objectNetId(0), m_area(0)
        /* RECON: unverified */ { m_position.x = m_position.y = m_position.z = 0.0f; }
    virtual ~AmbientEffectAreaEvent() /* RECON: different 33:25541 33:57374 */ {}

    virtual int getType() const { return GEAmbientEffectArea; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      Vec3                      m_position;
      unsigned int              m_areaId;
      unsigned char             m_team;
      unsigned short            m_objectNetId;
      world::AmbientEffectArea* m_area;
};

}
}

#endif
