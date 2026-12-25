/* RECON: partial */ #line 1 "Game/Main/ModRestartPolicy.h"
#pragma once

#include <string>

namespace dice { namespace hfe { namespace modrestart {

 
 
 
 
 
 
 
 
inline bool acceptableModPath(const std::string& path)
/* RECON: unverified */ {
    for (std::string::size_type i = 0; i < path.size(); ++i)
    {
        if (path[i] == '\0' || path[i] == '"')
            return false;
        if (path[i] != '+' || i + 1 == path.size())
            continue;
        const char next = path[i + 1];
        if ((next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z') || next == '?')
            return false;
    }
    return true;
}

} } }
