#line 1 "AI/AIInterface/BFKnowledge/InformationType.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_INFORMATIONTYPE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_INFORMATIONTYPE_H

#include <iosfwd>

namespace dice {
namespace hfe {
namespace ai {

 
 

#ifndef ENUMDEF_InformationType
#define ENUMDEF_InformationType
enum InformationType {
    ITProduction     = 0,
    ITAmmunition     = 1,
    ITRepair         = 2,
    ITUnit           = 3,
    ITAir            = 4,
    ITHelicopter     = 5,
    ITGround         = 6,
    ITNaval          = 7,
    ITControlpoint   = 8,
    ITRadar          = 9,
    ITAirfield       = 10,
    ITTransportation = 11,
    ITArtillery      = 12,
    ITFixed          = 13,
    ITCover          = 14,
    ITMobile         = 15,
    ITUnmanned       = 16,
    ITLowPriority    = 17,
    ITStructure      = 18,
    ITBiological     = 19,
    ITVegetation     = 20,
    ITSoldier        = 21,    
    ITObstructedView = 22,
    ITNoTemperature  = 23,
    ITHasWreck       = 24,    
    ITObstacle       = 25,    
    ITHasCarHorn     = 26
};
#endif


std::ostream& operator<<(std::ostream& stream, InformationType type);
std::istream& operator>>(std::istream& stream, InformationType& type);

}  
}  
}  

#endif  
