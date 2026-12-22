/* RECON: partial 33:4544 */ #line 1 "IO/Console/LocalConsole.cpp"
 
#include "LocalConsole.h"
#include "Manager.h"
#include "Object.h"
#include "../../Core/StringUtil.h"
#include "Console.h"
#include <cstring>
namespace dice { namespace hfe { namespace console {
 
LocalConsole::~LocalConsole() /* RECON: different 33:12214 33:59090 33:61111 */ {}
 
bool LocalConsole::connect(const std::string&, int, void (*)(const std::string&)) { return true; }
bool LocalConsole::disconnect() { return true; }
bool LocalConsole::isConnected() { return true; }
 
Console::ResultType LocalConsole::executeLine(const std::string& line, std::string& result)
/* RECON: different 33:63197 */ {
    return static_cast<ResultType>(m_parser.handleCommand(line, result, static_cast<AccessType>(2)));
}
Console::ResultType LocalConsole::executeLine(const std::string& line)
/* RECON: different 33:46346 */ {
    std::string result;
    return static_cast<ResultType>(m_parser.handleCommand(line, result, static_cast<AccessType>(2)));
}
 
bool LocalConsole::executeLines(const std::list<std::string>& lines,
                              std::list<std::pair<ResultType, std::string> >& results)
/* RECON: different 33:34449 */ {
    for (__typeof__(lines.begin()) it = lines.begin(); it != lines.end(); ++it)
    {
        std::string result;
        const __typeof__(static_cast<ResultType>(m_parser.handleCommand(*it, result, static_cast<AccessType>(2)))) status = static_cast<ResultType>(m_parser.handleCommand(*it, result, static_cast<AccessType>(2)));
        results.push_back(std::make_pair(status, result));
    }
    return true;
}
bool LocalConsole::executeLines(const std::list<std::string>& lines)
/* RECON: different 33:25066 */ {
    for (__typeof__(lines.begin()) it = lines.begin(); it != lines.end(); ++it)
    {
        std::string result;
        m_parser.handleCommand(*it, result, static_cast<AccessType>(2));
    }
    return true;
}
 
int LocalConsole::autoComplete(const char* prefix, const char* type, std::list<std::string>& results)
/* RECON: different 33:27984 */ {
    __typeof__(manager->getObjects(type)) objects = manager->getObjects(type);
    if (!objects) return -1;
    const int length = static_cast<int>(std::strlen(prefix));
    for (__typeof__(objects->begin()) it = objects->begin(); it != objects->end(); ++it)
        if (compareIgnoreCase(prefix, (*it)->m_name, length) == 0)
            results.push_back(std::string((*it)->m_name));
    if (results.empty()) return -1;
    const char* first = results.front().c_str();
    const int limit = static_cast<int>(results.front().size());
    int common = length;
    for (; common < limit; ++common)
        for (__typeof__(results.begin()) it = results.begin(); it != results.end(); ++it)
            if (compareIgnoreCase(first, it->c_str(), common + 1) != 0) return common;
    return common;
}
 
Parser* LocalConsole::getParser() { return &m_parser; }
} } }
