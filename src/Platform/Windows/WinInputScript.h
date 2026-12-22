#line 1 "Platform/Windows/WinInputScript.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef PLATFORM_WINDOWS_WININPUTSCRIPT_H
#define PLATFORM_WINDOWS_WININPUTSCRIPT_H

#include "../../Core/BuildConfig.h"
#if !DEDICATED && defined(_WIN32)
#include <windows.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>

namespace dice {
namespace hfe {
namespace inputscript {

 
bool winInputScriptActive();

 
bool winInputScriptIsRealInput(UINT message);

 
void winInputScriptPump(HWND window, bool menuActive);

 
DWORD winInputScriptTakeKeyboardData(DIDEVICEOBJECTDATA* out, DWORD capacity);
DWORD winInputScriptTakeMouseData(DIDEVICEOBJECTDATA* out, DWORD capacity);
 
 
void winInputScriptClearKeyboardData();
void winInputScriptClearMouseData();

}  
}  
}  

#endif  
#endif  
