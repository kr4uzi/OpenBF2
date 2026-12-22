#line 1 "Core/PluginDll.h"
 

#ifndef CORE_PLUGINDLL_H
#define CORE_PLUGINDLL_H

#if !defined(_WIN32)
 
 
 
void* LoadLibrary(const char* name);
void* GetProcAddress(void* handle, const char* name);
bool  FreeLibrary(void* handle);
#endif

namespace dice {
namespace hfe {

 
 
#if defined(_MSC_VER)
void* __fastcall LoadLibraryBf(const char* name);
bool  __fastcall FreeLibraryBf(void* handle, const char* diagnosticName);
#else
void* LoadLibraryBf(const char* name);
bool  FreeLibraryBf(void* handle, const char* diagnosticName);
#endif

}  
}  

#endif  
