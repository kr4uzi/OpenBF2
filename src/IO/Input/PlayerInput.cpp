/* RECON: partial 33:4730 */ #line 1 "IO/Input/PlayerInput.cpp"
 
 

#include "PlayerInput.h"
#include "GameInput.h"
#include "../../Core/Debug.h"
#include "../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace io {

std::ostream& operator<<(std::ostream& os, PlayerInputMap map);
std::ostream& operator<<(std::ostream& os, GameInputMap map);

#if !DEDICATED
 
 
 
bool GameInput::getInputAsBool(GameInputMap index) const
/* RECON: unverified */ {
    const int value = static_cast<int>(index);
    if (value >= 74) return false;
    const unsigned char shift = static_cast<unsigned char>(value);
    if (shift >= 64 || !(mappingFlags & (1ULL << shift))) return false;
    return (((inputs[value]))>((0.5f)));
}
#endif

 
template <class T, unsigned int N>
void Input<T, N>::setInput(T index, float value)
/* RECON: unverified */ {
    if (static_cast<unsigned int>(index) > N - 1)
    {
        Debug(DEBUGTYPE_6, "IO/Input/Input.h", 191)
            << "1 setInput out of range: " << index << ". Max is: " << N;
    }
    if (static_cast<int>(index) <= static_cast<int>(N - 1))
    {
        if ((mappingFlags >> index) & 1)
            inputs[index] = value;
    }
}

 
 
 
 
template <class T, unsigned int N>
void Input<T, N>::setInput(T index, bool value)
/* RECON: different 33:28402 33:45265 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (static_cast<unsigned int>(index) > N - 1)
#else
     
    if (static_cast<int>(index) > static_cast<int>(N - 1)
#if !DEDICATED
        || (N == 64 && static_cast<int>(index) < 0)
#endif
        )
#endif
    {
        Debug(DEBUGTYPE_6, "IO/Input/Input.h", 203)
            << "2 setInput out of range: " << index << ". Max is: " << N;
    }
    if (static_cast<int>(index) <= static_cast<int>(N - 1))
    {
        if ((mappingFlags >> index) & 1)
            inputs[index] = value;
    }
}

 
template class Input<PlayerInputMap, 64>;
template class Input<GameInputMap, 74>;

}  
}  
}  
