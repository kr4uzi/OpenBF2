#line 1 "Core/PosixRegistry.h"
 
#ifndef CORE_POSIXREGISTRY_H
#define CORE_POSIXREGISTRY_H

#if !defined(_WIN32) && !DEDICATED
#include "RegistryFile.h"

namespace dice { namespace hfe { namespace posixRegistry {

 
registryFile::Values readFile();

 
 
bool readValue(RegKeyCategory category, const std::string& path,
               const std::string& name, std::string& output);

 
bool keyExists(RegKeyCategory category, const std::string& path);

} } }
#endif
#endif
