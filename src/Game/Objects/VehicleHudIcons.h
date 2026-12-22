#line 1 "Game/Objects/VehicleHudIcons.h"
 
#ifndef GAME_OBJECTS_VEHICLEHUDICONS_H
#define GAME_OBJECTS_VEHICLEHUDICONS_H

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

namespace dice { namespace hfe { namespace world {

#if defined(_M_IX86)


#endif

 
 
 
 
struct VehicleHudIcons
{
    VehicleHudIcons();

    std::vector<std::string> vehicleIcons;     
    std::vector<std::string> abilityIcons;     
    std::string miniMapIcon;                  
    std::string typeIcon;                     
    std::string spottedIcon;                  
     
     
     
    std::vector<intptr_t> vehicleIconPtrs;    
    std::vector<intptr_t> abilityIconPtrs;    
    intptr_t miniMapIconPtr;                 
    intptr_t typeIconPtr;                    
    intptr_t spottedIconPtr;                 
};

} } }

#endif
