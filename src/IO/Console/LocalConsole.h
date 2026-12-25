#line 1 "IO/Console/LocalConsole.h"
 
#ifndef IO_CONSOLE_LOCALCONSOLE_H
#define IO_CONSOLE_LOCALCONSOLE_H
#include "BackendConsole.h"
#include "Parser.h"
namespace dice { namespace hfe { namespace console {
 
class LocalConsole : public Console
{
public:
    bool connect(const std::string&, int, void (*)(const std::string&)) ;
    bool disconnect() ;
    bool isConnected() ;
    ResultType executeLine(const std::string&, std::string&) ;
    ResultType executeLine(const std::string&) ;
    bool executeLines(const std::list<std::string>&,
                      std::list<std::pair<ResultType, std::string> >&) ;
    bool executeLines(const std::list<std::string>&) ;
    int autoComplete(const char*, const char*, std::list<std::string>&) ;
    Parser* getParser() ;
    virtual ~LocalConsole() ;
private:
    Parser m_parser;
};
} } }
#endif
