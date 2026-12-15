#ifndef GAME_GAMEEVENTS_SUPPLYDROPEVENT_H
#define GAME_GAMEEVENTS_SUPPLYDROPEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

extern const int GESupplyDrop;

class SupplyDropEvent : public GameEvent
{
public:

    SupplyDropEvent(float positionX, float positionZ, int team)
        : GameEvent()
    {
        m_position.x = positionX;
        m_position.y = positionZ;
    
        *reinterpret_cast<unsigned char*>(&m_team) = static_cast<unsigned char>(team);
    }
    SupplyDropEvent() : m_team(0) { m_position.x = 0.0f; m_position.y = 0.0f; }
    virtual ~SupplyDropEvent() {}

    virtual int getType() const { return GESupplyDrop; }
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      Math::Vec2 m_position;
      int   m_team;
};

}
}

#endif
