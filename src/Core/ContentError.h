/* RECON: partial */ #line 1 "Core/ContentError.h"
 
 
#ifndef CORE_CONTENTERROR_H
#define CORE_CONTENTERROR_H

#include "../Game/Main/BF2Log.h"
#include "../IO/Console/Console.h"

#include <cstdio>
#include <set>
#include <sstream>
#include <string>
#include <utility>

namespace dice {
namespace hfe {

 
 
 
inline void reportContentError(const char* file, int line, const std::string& text,
                               const std::string& content = "")
/* RECON: unverified */ {
    typedef std::pair<std::string, std::pair<std::string, std::string> > Key;
    static std::set<Key> reported;
    if (!reported.insert(Key(file, std::make_pair(text, content))).second)
        return;

    const std::string path(file);
    const std::string::size_type name = path.rfind('/');
    const std::string::size_type dir = path.rfind('/', name - 1);
    const std::string module = path.substr(dir + 1, name - dir - 1);
    std::ostringstream out;
    out << path << '(' << line << "): Error: " << module << ": " << text << '\n';
    const std::string entry = out.str();

     
     
    if (bfGlobal_callback[DebugTypeError] == &BF2Log::debugCallback &&
        bfGlobal_callbackData[DebugTypeError])
    {
        BF2Log* log = static_cast<BF2Log*>(bfGlobal_callbackData[DebugTypeError]);
        log->addLogEntry(DebugTypeError, entry);
        log->flushWrite();
    }
    if (io::mainConsole)
        io::mainConsole->output(entry);
    else
    {
        std::fputs(entry.c_str(), stderr);
        std::fflush(stderr);
    }
}

}  
}  

#endif  
