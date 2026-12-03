// [TEMP] [CHOSEN, not recovered] Forward to the production file-local helper.
#include "../../BF2/Game/GameLogic/GameLogicConsole.cpp"
#include "squad_console.h"
namespace retail_seam {
dice::hfe::SquadManager* serverSquadManager() { return dice::hfe::getServerSquadManager(); }
}
