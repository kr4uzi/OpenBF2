#line 1 "AI/AIInterface/BFKnowledge/SoldierPose.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_SOLDIERPOSE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_SOLDIERPOSE_H

#include <iosfwd>

namespace dice {
namespace hfe {
namespace ai {


#ifndef ENUMDEF_SoldierPose
#define ENUMDEF_SoldierPose
enum SoldierPose {
    SPNotAvailable = 0,
    SPStanding     = 1,      
    SPCrouching    = 2,
    SPLying        = 3,
    SPSwimming     = 4
};
#endif


std::istream& operator>>(std::istream& stream, SoldierPose& pose);
std::ostream& operator<<(std::ostream& stream, SoldierPose pose);

}  
}  
}  

#endif  
