// [TEMP] [CHOSEN, not recovered] Forward to the production file-local helpers.
#include "../../BF2/Game/GameLogic/CombatAreaConsole.cpp"
#include "combat_area.h"
namespace retail_seam {
dice::hfe::CombatArea* activeCombatArea() { return dice::hfe::CAM_acc_active(); }
}
