/* RECON: partial */ #line 1 "Game/Objects/GameLogicComp/DamageEffects.h"
 
 
 
#ifndef GAME_OBJECTS_GAMELOGICCOMP_DAMAGEEFFECTS_H
#define GAME_OBJECTS_GAMELOGICCOMP_DAMAGEEFFECTS_H

#include <list>

#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectTemplate;

class DamageEffects
{
public:
     
     
     
    void preCache() const;

     
     
     
     
     
     
     
    const std::list<const IObjectTemplate*>& getEffects(bool spectacular) const
    /* RECON: unverified */ {
        return (spectacular && !m_spectacularEffects.empty()) ? m_spectacularEffects : m_effects;
    }
 
    const std::list<Vec3>& getPositions(bool spectacular) const
    /* RECON: unverified */ {
        return (spectacular && !m_spectacularPositions.empty()) ? m_spectacularPositions : m_positions;
    }
 
    const std::list<Vec3>& getDirections(bool spectacular) const
    /* RECON: unverified */ {
        return (spectacular && !m_spectacularDirections.empty()) ? m_spectacularDirections : m_directions;
    }

      std::list<const IObjectTemplate*> m_effects;
      std::list<Vec3>                   m_positions;
      std::list<Vec3>                   m_directions;

      std::list<const IObjectTemplate*> m_spectacularEffects;
      std::list<Vec3>                   m_spectacularPositions;
      std::list<Vec3>                   m_spectacularDirections;
};

}  
}  
}  

#endif  
