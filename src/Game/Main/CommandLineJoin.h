/* RECON: partial */ #line 1 "Game/Main/CommandLineJoin.h"
 
 
 
 
 
 
 
 
 
 
 

#ifndef GAME_MAIN_COMMANDLINEJOIN_H
#define GAME_MAIN_COMMANDLINEJOIN_H

#include <string>

namespace dice {
namespace hfe {
namespace commandLine {

 
inline bool isParserSpace(char c)
/* RECON: unverified */ {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

 
 
 
 
inline bool containsOptionToken(const std::string& arg)
/* RECON: unverified */ {
    for (std::string::size_type plus = arg.find('+'); plus != std::string::npos;
         plus = arg.find('+', plus + 1))
    {
        std::string::size_type end = plus + 1;
        while (end < arg.size() && !isParserSpace(arg[end]) && arg[end] != '"'
               && arg[end] != '+')
            ++end;
        if (end > plus + 1 && (end == arg.size() || isParserSpace(arg[end])))
            return true;
    }
    return false;
}

 
 
 
inline bool hasInteriorSpace(const std::string& arg)
/* RECON: unverified */ {
    std::string::size_type c = 0;
    while (c < arg.size() && !isParserSpace(arg[c]))
        ++c;
    for (; c < arg.size(); ++c)
        if (!isParserSpace(arg[c]))
            return true;
    return false;
}

 
inline bool isBlank(const std::string& arg)
/* RECON: unverified */ {
    for (std::string::size_type c = 0; c < arg.size(); ++c)
        if (!isParserSpace(arg[c]))
            return false;
    return true;
}

 
 
 
 
 
 
 
 
 
 
 
inline std::string joinArgs(int argc, const char* const* argv)
/* RECON: unverified */ {
    std::string out;
    bool quoteSeen = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg(argv[i] ? argv[i] : "");
        if (i > 1)
            out += ' ';

        quoteSeen = quoteSeen || arg.find('"') != std::string::npos;

        if (!quoteSeen && isBlank(arg) && argc > 2)
        {
            out += "\"\"";
        }
        else if (!quoteSeen && hasInteriorSpace(arg) && !containsOptionToken(arg))
        {
            out += '"';
            out += arg;
            out += '"';
        }
        else
        {
            out += arg;
        }
    }
    return out;
}

}  
}  
}  

#endif  
