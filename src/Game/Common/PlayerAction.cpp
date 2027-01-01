/* RECON: partial 33:601 */ #line 1 "Game/Common/PlayerAction.cpp"
#include <iostream>
#include "PlayerAction.h"
#include "PlayerActionArithmetic.h"
#include "../../IO/Input/PlayerInput.h"
#include "../../Core/Debug.h"

namespace dice {
namespace hfe {

 
void PlayerAction::print() const
{
    char buffer[0x138];  // [CHOSEN, not recovered] unused buffer for stack size
}

namespace {

 
 
const int playerInputIsMappedArray[] = {
    32, 34, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
    28, 29, 30,  8, 31, 47,  9, 10, 13, 12, 37, 38, 62, 36, 35, 39,
    40, 41, 42, 11, 43, 44, 33, 45, 46,
    64       
};

 
const float kPressedThreshold = 0.5f;    

}  

 
 
ActionAxisResult convertAxisToInternalResolution(float value)
{
#if DEDICATED && !defined(_MSC_VER)
    return action_arithmetic::quantize(value);
#else
    float scaled = value * 100.0f;                   

    if (scaled > 32767.0f)                           
        scaled = 32767.0f;
    else if (!(scaled >= -32767.0f))                 
        scaled = -32767.0f;

    return (float)(short)(int)scaled / 100.0f;
#endif
}

 
 
void PlayerAction::setAxis(const io::PlayerInput& input, int axis)
/* RECON: unverified */ {
    float value = 0.0f;

    if (axis <= 63)
    {
         
        const unsigned int mapLow  = (unsigned int)(input.mappingFlags & 0xFFFFFFFFULL);
        const unsigned int mapHigh = (unsigned int)(input.mappingFlags >> 32);

        const bool mapped = ((axis & 0x20) ? (mapHigh >> (axis & 0x1F))
                                           : (mapLow  >> (axis & 0x1F))) & 1u;
        if (mapped)
            value = input.inputs[axis];
    }

#if DEDICATED && !defined(_MSC_VER)
    m_axis[axis] = action_arithmetic::encodeQuantized(convertAxisToInternalResolution(value));
#else
    m_axis[axis] = (short)(int)(convertAxisToInternalResolution(value) * 100.0f);
#endif
}

 
void PlayerAction::set(const PlayerAction& other)
/* RECON: unverified */ {
    for (int i = 0; i < 6; ++i)           
        m_axis[i] = other.m_axis[i];
    m_buttonMaskLow  = other.m_buttonMaskLow;     
    m_buttonMaskHigh = other.m_buttonMaskHigh;    
    m_inputIndex = other.m_inputIndex;    
    m_flag       = other.m_flag;          
}
void PlayerAction::set(const io::PlayerInput& input)
/* RECON: different 33:61210 */ {
    for (int axis = 0; axis <= 5; ++axis)
        setAxis(input, axis);

    m_buttonMaskLow  = 0;
    m_buttonMaskHigh = 0;
    m_flag           = 0;

     
    const unsigned int mapLow  = (unsigned int)(input.mappingFlags & 0xFFFFFFFFULL);
    const unsigned int mapHigh = (unsigned int)(input.mappingFlags >> 32);

    for (const int* p = playerInputIsMappedArray; *p != 64; ++p)
    {
        const int idx = *p;
        if (idx > 63)                        
            continue;

        const bool mapped = ((idx & 0x20) ? (mapHigh >> (idx & 0x1F))
                                          : (mapLow  >> (idx & 0x1F))) & 1u;
        if (!mapped)
            continue;

        if (!(input.inputs[idx] > kPressedThreshold))     
            continue;

        const int bit = idx - 8;
        if (bit > 63)                        
        {
            Debug(DEBUGTYPE_6, "Game/Common/PlayerAction.cpp", 186, __FILE__)
                << "playeraction, input out of range, only supports 32:buttons at the momemnt. bit:"
                << bit;
        }

        if (bit > 31)
            m_buttonMaskHigh |= 1u << (idx - 40);
        else
            m_buttonMaskLow  |= 1u << bit;
    }

    m_flag = input.flag;
}


 
 
namespace {

 
unsigned int mapHalf(const io::PlayerInput& input, int half)
/* RECON: unverified */ {
    return (unsigned int)(input.mappingFlags >> (half * 32));
}

void setMapHalf(io::PlayerInput& input, int half, unsigned int v)
/* RECON: unverified */ {
    const unsigned long long keep = half ? (input.mappingFlags & 0xFFFFFFFFULL)
                                         : (input.mappingFlags & 0xFFFFFFFF00000000ULL);
    input.mappingFlags = keep | ((unsigned long long)v << (half * 32));
}

bool inputIsMapped(const io::PlayerInput& input, int idx)
/* RECON: unverified */ {
    return ((mapHalf(input, (idx & 0x20) ? 1 : 0) >> (idx & 0x1F)) & 1u) != 0;
}

 
void setInputIsMapped(io::PlayerInput& input, int idx, bool mapped)
/* RECON: unverified */ {
    const int          half = (idx & 0x20) ? 1 : 0;
    const unsigned int bit  = 1u << (idx & 0x1F);
    const unsigned int cur  = mapHalf(input, half);
    setMapHalf(input, half, mapped ? (cur | bit) : (cur & ~bit));    
}

 
void setInput(io::PlayerInput& input, int idx, float value)
/* RECON: unverified */ {
    if ((unsigned int)idx > 63u)
    {
         
         
         
        Debug(DEBUGTYPE_6, "IO/Input/Input.h", 203, __FILE__)
            << "2 setInput out of range: " << idx;
        return;
    }
    if (inputIsMapped(input, idx))
        input.inputs[idx] = value;
}

void setInput(io::PlayerInput& input, int idx, bool pressed)
/* RECON: unverified */ {
     
    setInput(input, idx, pressed ? 1.0f : 0.0f);
}

}  

 
 
void PlayerAction::getAxis(io::PlayerInput& out, int axis) const
/* RECON: unverified */ {
    setInputIsMapped(out, axis, true);
#if DEDICATED && !defined(_MSC_VER)
    setInput(out,axis,((float)((((m_axis[axis]))/((100))))));
#else
    setInput(out, axis, (float)m_axis[axis] / 100.0f);    
#endif
}

 
 
bool PlayerAction::get(io::PlayerInput& out) const
/* RECON: different 33:24157 */ {
    for (int i = 0; i <= 63; ++i)
        out.inputs[i] = 0.0f;

    for (int axis = 0; axis <= 5; ++axis)
        getAxis(out, axis);

    for (const int* p = playerInputIsMappedArray; *p != 64; ++p)
    {
        const int idx = *p;
        const int bit = idx - 8;

        setInputIsMapped(out, idx, true);        

        if (bit > 31)
            setInput(out, idx, (m_buttonMaskHigh & (1u << (idx - 40))) != 0);
        else
            setInput(out, idx, (m_buttonMaskLow  & (1u << bit)) != 0);
    }

    out.flag = m_flag;
    return true;                                 
}

}  
}  
/* RECON: missing 33:38333 dice::hfe::io::Input::setInputIsMapped */
/* RECON: missing 33:45265 dice::hfe::io::Input::setInput */
