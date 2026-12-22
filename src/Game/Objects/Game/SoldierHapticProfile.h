#line 1 "Game/Objects/Game/SoldierHapticProfile.h"
 
 
 
 
 
 
#ifndef GAME_OBJECTS_GAME_SOLDIERHAPTICPROFILE_H
#define GAME_OBJECTS_GAME_SOLDIERHAPTICPROFILE_H
#include "../../../Core/BuildConfig.h"
#if !DEDICATED
namespace dice { namespace hfe {
class IHapticSettings;
namespace world {
class IPlayerControlObjectTemplate;

 

#ifndef ENUMDEF_HapticProfile
#define ENUMDEF_HapticProfile
enum HapticProfile {
    HapticProfileSoldier,
    HapticProfileAir,
    HapticProfileHeli,
    HapticProfileLand,
    HapticProfileSea
};
#endif


 
 
 
 
void applyHapticProfile(IHapticSettings* settings, HapticProfile profile);

 
 
 
 
HapticProfile hapticProfileForEntered(IPlayerControlObjectTemplate* entered,
                                      IPlayerControlObjectTemplate* root);

} } }
#endif
#endif
