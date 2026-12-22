#line 1 "IO/Console/Parser.h"
 
#ifndef IO_CONSOLE_PARSER_H
#define IO_CONSOLE_PARSER_H

#include "../File/IFileSystem.h"
#include <list>
#include <map>
#include <sstream>
#include <string>

namespace dice { namespace hfe {

#ifndef ENUMFWD_AccessType
#define ENUMFWD_AccessType
enum AccessType {};
#endif

namespace console {

class Parser
{
public:
    Parser();
    ~Parser();
    bool incDepth();
    bool decDepth();
    bool exchangeConstant(const std::string&, std::string&);
    bool exchangeVariable(const std::string&, std::string&);
    std::string listVariables(const std::string& filter);
    std::string listConstants(const std::string& filter);
    bool exchangeVarsAndConsts(const std::string&, std::string&, std::string& error);
    bool setVariable(const std::string&, const std::string&);
     
    bool addVariable(const std::string&, const std::string&);
    bool addConstant(const std::string&, const std::string&);
     
     
    int getArgs(std::istringstream&, std::string* expanded, std::string* raw,
                int maxArgs, std::string& error, int expandFrom);
    bool calcBooleanExpr(const std::string&, const std::string&, const std::string&,
                         bool& result, std::string& error);

     
    int handleCommand(const std::string&, std::string&, AccessType);
    bool run(const std::string&, const std::string&, const std::string&,
             const std::string&, const std::string&, const std::string&,
             const std::string&, const std::string&, const std::string&, std::string&);

    struct Level
    {
        Level();
        void reset();
        std::map<std::string, std::string, NoCaseStringCompare> m_variables;  
        std::map<std::string, std::string, NoCaseStringCompare> m_constants;  
         
        bool m_recordingLoop;
        std::list<std::string> m_loopLines;  
        int m_whileDepth;                   
        std::string m_lhs, m_op, m_rhs;      
        int m_remDepth, m_noExecutionDepth;  
        bool m_executing, m_branchTaken, m_ifOpen, m_elseSeen;  
        bool m_returning;                   
    };

private:
    friend class InteractiveConsole;
     
    void (*m_exitCallBack)(void*);
    void* m_exitCallBackData;
    std::string m_currentScript;  
    int m_currentScriptLine;      
    Level m_levels[10];           
    Level* m_currentLevel;        
    int m_depth;                 
};

 
extern Parser* currentParser;

} } }
#endif
