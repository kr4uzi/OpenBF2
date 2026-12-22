#line 1 "Core/RegistryFile.h"
 
 
 
#ifndef CORE_REGISTRYFILE_H
#define CORE_REGISTRYFILE_H

#if !DEDICATED
#include "Registry.h"
#include <map>
#include <string>

namespace dice { namespace hfe { namespace registryFile {

 
typedef std::map<std::string, std::string> Values;

 
 
Values parse(const std::string& text, const char* sourceName);

 
bool readValue(const Values& values, RegKeyCategory category, const std::string& path,
               const std::string& name, std::string& output);

 
bool keyExists(const Values& values, RegKeyCategory category, const std::string& path);

 
 
 
bool readGameValue(const Values& values, RegKeyCategory category, const std::string& name,
                   const std::string& modName, std::string& output);

#ifdef _WIN32
 
 
bool unprotect(const std::string& blob, std::string& text);

 
 
bool readProtectedFile(const std::wstring& path, Values& values);

 
std::wstring protectedFilePath();
#endif

} } }
#endif
#endif
