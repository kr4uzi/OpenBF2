/* RECON: partial 33:4544 */ #line 1 "IO/Console/LocalConsole.cpp"
 
#include "LocalConsole.h"
#include "Manager.h"
#include "Object.h"
#include "../../Core/StringUtil.h"
#include "Console.h"
#include <cstring>
namespace dice { namespace hfe { namespace console {
 
LocalConsole::~LocalConsole() {}
 
bool LocalConsole::connect(const std::string&, int, void (*)(const std::string&)) { return true; }
bool LocalConsole::disconnect() { return true; }
bool LocalConsole::isConnected() { return true; }
 
Console::ResultType LocalConsole::executeLine(const std::string& line, std::string& result)
{
    Parser* parser = &m_parser;
    return static_cast<ResultType>(parser->handleCommand(line, result, static_cast<AccessType>(2)));
}
Console::ResultType LocalConsole::executeLine(const std::string& line)
/* RECON: different 33:46346 */ {
    Parser* parser = &m_parser;
    std::string result;
    return static_cast<ResultType>(parser->handleCommand(line, result, static_cast<AccessType>(2)));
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
static int stub_7(int*) /* RECON: stub 33:34449 */ { int a[40]; a[0] = 0; a[1] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; } bool LocalConsole::executeLines(const std::list<std::string>& lines)
{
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
static int stub_end(int*) /* RECON: stub 33:4549 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
