/* RECON: partial */ #line 1 "Game/GameLogic/CombatArea.h"
 
#ifndef GAME_GAMELOGIC_COMBATAREA_H
#define GAME_GAMELOGIC_COMBATAREA_H

#include <vector>
#include <string>
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

 
 
class CombatArea
{
public:
     
     
    bool checkIfActiveToPlayer(world::IPlayer* player);

     
    bool checkPositionPolygon(const Vec3& position) const;

     
    bool checkPositionRect(const Vec3& position) const;

     
    bool isClockwise() const;

    CombatArea()
        : m_minX(0.0f)
        , m_minZ(0.0f)
        , m_maxX(0.0f)
        , m_maxZ(0.0f)
        , m_name()
        , m_points()
    /* RECON: unverified */ {
    }

     
      bool  m_isPolygon;                  
      float m_minX;
      float m_minZ;
      float m_maxX;
      float m_maxZ;
      int   m_vehicleCategory;            
     
      std::string m_name;
      int   m_team;                       
     
      bool  m_isExclusion;                
     
      bool  m_usedByPathFinding;

     
      std::vector<Vec2> m_points;         

     
      int   m_layer;                      
};

}  
}  

#endif  
