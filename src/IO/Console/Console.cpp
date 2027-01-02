/* RECON: partial 33:4518 */ #line 1 "IO/Console/Console.cpp"
 
#include <iostream>
#include "Console.h"
#include "ConsoleCompiler.h"                  
#include "../Input/GameInput.h"
#include "../File/FileManager.h"              
#include "../File/File.h"                     
#include "../../Core/StringUtil.h"
#include "../../Core/ConsoleObjects.h"     
#include "Manager.h"
#include "Object.h"
#include "../../Core/ConsoleObject.h"            
                                              
#include "../../Core/EventManager.h"          
#include "../../Core/Debug.h"

#include <cstring>
#include <cstdio>                             
#include <cctype>                             
#include <cstdlib>


 
 

 


namespace dice {
namespace hfe {

 
 
int compareIgnoreCase(const char* a, const char* b);
int compareIgnoreCase(const char* a, const char* b, int n);

namespace io {

extern OldConsole* mainConsole;               
extern OldConsole* g_executingConsole;        

namespace {
#if !DEDICATED
 
 
 
 
 
 
 
__thread OldConsole* s_unlockedInteractiveConsole = 0;

bool interactiveFullAccessEnabled()
/* RECON: unverified */ {
#if !defined(NDEBUG)
     
    const char* value = std::getenv("BF2_CLIENT_CONSOLE_FULL_ACCESS");
    return value && std::strcmp(value, "0") != 0;
#else
    return false;                                
#endif
}

class InteractiveAccessScope
{
public:
    explicit InteractiveAccessScope(OldConsole* console)
        : m_previous(s_unlockedInteractiveConsole)
    /* RECON: unverified */ {
        if (interactiveFullAccessEnabled())
            s_unlockedInteractiveConsole = console;
    }
    ~InteractiveAccessScope() /* RECON: unverified */ { s_unlockedInteractiveConsole = m_previous; }
private:
    OldConsole* m_previous;
};
#endif

bool isUnlockedInteractiveConsole(const OldConsole* console)
/* RECON: unverified */ {
#if !DEDICATED
    return s_unlockedInteractiveConsole == console;
#else
    (void)console;
    return false;
#endif
}
}  

 
std::string Console::ignoredString_;

bool console_expr(const std::string& lhs, const std::string& op, const std::string& rhs,  // [CHOSEN, not recovered] position in file chosen by register state
                  std::string& error)
{
    error = "";

    if (lhs.empty())
    {
        if (op == "=" || op == "==" || op == "equals")
            return lhs == rhs;

        error = "Error: Syntax error in expression!";
        return false;
    }

    const float lhsNum  = static_cast<float>(atof(lhs.c_str()));
    const bool  lhsBool = atoi(lhs.c_str()) != 0;

    if (op.empty())
        return lhsBool;

    if ((lhs == "!" || lhs == "not") && rhs.empty())
        return atoi(op.c_str()) == 0;

    if ((!op.empty() && rhs.empty()) || (op.empty() && !rhs.empty()))
    {
        error = "Error: Syntax error in expression!";
        return false;
    }

    const float rhsNum  = static_cast<float>(atof(rhs.c_str()));
    const bool  rhsBool = atoi(rhs.c_str()) != 0;

    if (op == "="  || op == "==" || op == "equals")            return lhs == rhs;
    if (op == "!=" || op == "notEquals")                       return lhs != rhs;
    if (op == ">"  || op == "greaterThan")                     return lhsNum >  rhsNum;
    if (op == ">=" || op == "greaterOrEqualThan")              return lhsNum >= rhsNum;
    if (op == "<"  || op == "lessThan")                        return lhsNum <  rhsNum;
    if (op == "<=" || op == "lessOrEqualThan")                 return lhsNum <= rhsNum;
    if (op == "&"  || op == "&&" || op == "and")               return lhsBool && rhsBool;
    if (op == "|"  || op == "||" || op == "or")                return lhsBool || rhsBool;

    error = "Error: Unknown operand in expression \"" + op + "\"!";
    return false;
}

 
 
 
 
 
static int stub_2(int*) /* RECON: stub 33:27691 */ { int a[40]; a[0] = 0; a[1] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
OldConsole::Level::Level()
{
    reset();
}

 
 
void OldConsole::Level::reset()
{
    m_variables.clear();
    m_constants.clear();

    m_unknown18 = false;
    m_lines1C.clear();
    m_whileDepth = 0;

    m_string24.assign("");
    m_string28.assign("");
    m_string2C.assign("");

    m_beginRemDepth         = 0;
    m_beginNoExecutionDepth = 0;
    m_unknown38             = 0;

    m_executing   = false;
    m_ifOpen      = false;
    m_elseSeen    = false;
    m_branchTaken = false;

    m_returning = false;
}

 
OldConsole::OldConsole()
    : m_consoleCompiler(0)
    , m_commandBuckets(3011, StringHashNoCaseHashFunc())  // [CHOSEN, not recovered] arguments may be constructor defaults
    , m_maxHistorySize(1024)
    , m_linesWritten(0)
    , m_maxCommandHistorySize(30)
    , m_maxLineSize(128)
    , m_currentLineLength(0)
    , m_fullAccess(false)
    , m_prompt("> ")
    , m_scrollPageSize(8)           
    , m_scrollPage(0)               
    , m_useRelativePaths(false)
    , m_allowMultipleFileLoad(true)
    , m_access(2)
    , m_autoComplLength(10000)      
    , m_autoComplNoDot(false)       
    , m_autoComplPresses(0)         
    , m_exitCallBack(0)
    , m_exitCallBackData(0)
    , m_pendingExtendedKey(false)
    , m_echoErrors(true)
    , m_echo(true)
    , m_currentScriptLine(0)
    , m_currentLevel(m_levels)
    , m_depth(0)
    , m_fromArchive(false)
    , m_unknown438(0)
    , m_aliasBuckets(3011, StringHashNoCaseHashFunc())  // [CHOSEN, not recovered] arguments may be constructor defaults
    , m_handleCommandHook(0)
{
     
     
     
    m_currentLineBuffer[0] = '\0';

     
    m_consoleActive = false;
}

 
 
OldConsole::~OldConsole()
{
}

 
 
 
void OldConsole::output(const std::string& text)
/* RECON: different 33:29473 */ {
    std::string line;

    std::string::size_type i = 0;
    for (;;)
    {
        while (i < text.size() && text[i] != '\n')
        {
            line += text[i];
            ++i;

             
            if (static_cast<int>(line.size()) > m_maxLineSize)
            {
                pushOutputLine(line);
                line.assign(1, ' ');           
            }
        }

        if (!line.empty())                     
            pushOutputLine(line);
        line.clear();

        if (i >= text.size())
            break;
        ++i;                                   
    }
}

 
 
 
 
bool OldConsole::exchangeConstant(const std::string& name, std::string& out)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it;
    for (int i = m_depth; i >= 0; --i)
    {
        it = m_levels[i].m_constants.find(name);
        if (it != m_levels[i].m_constants.end())
        {
            out.assign(it->second);
            return true;
        }
    }
    return false;
}

 

 
 
 
 
bool OldConsole::exchangeVariable(const std::string& name, std::string& out)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it;
    for (int i = m_depth; i >= 0; --i)            
    {
        it = m_levels[i].m_variables.find(name);
        if (it != m_levels[i].m_variables.end())
        {
            out.assign(it->second);
            return true;
        }
    }
    return false;
}

 


 
 

 
 
std::string OldConsole::listVariables(const std::string& filter)
/* RECON: different 33:23073 */ {
    std::string out = "";
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it = NULL;

    for (int level = 0; level <= m_depth; ++level)      
    {
        for (it = m_levels[level].m_variables.begin();
             it != m_levels[level].m_variables.end(); ++it)
        {
             
            if (compareIgnoreCase(filter.c_str(), it->first.c_str(),
                                  static_cast<int>(filter.length())) != 0)
                continue;

            std::stringstream line;
            line << it->first << " " << it->second;
            if (level)
                line << " (" << level << ")";
            line << std::endl;

            out.append(line.str());
        }
    }

    return out;
}

 
 
 
std::string OldConsole::listConstants(const std::string& filter)
{
    std::string out = "";
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it = NULL;

    for (int level = 0; level <= m_depth; ++level)
    {
        for (it = m_levels[level].m_constants.begin();
             it != m_levels[level].m_constants.end(); ++it)
        {
            if (compareIgnoreCase(filter.c_str(), it->first.c_str(),
                                  static_cast<int>(filter.length())) != 0)
                continue;

            std::stringstream line;
            line << it->first << " " << it->second;
            if (level)
                line << " (" << level << ")";
            line << std::endl;

            out.append(line.str());
        }
    }

    return out;
}

 
 
 
bool OldConsole::exchangeVarsAndConsts(const std::string& token, std::string& out,
                                       std::string& error)
{
    if (compareIgnoreCase(token.c_str(), "v_", 2) == 0)
    {
        if (exchangeVariable(token, out))
            return true;
        std::stringstream msg;
        msg << "Unknown variable " << token << "!";
        error = msg.str();
        return false;
    }

    if (compareIgnoreCase(token.c_str(), "c_", 2) == 0)
    {
        if (exchangeConstant(token, out))
            return true;
        std::stringstream msg;
        msg << "Unknown constant " << token << "!";
        error = msg.str();
        return false;
    }

    out = token;
    return true;
}


 
 
 
 
bool OldConsole::setVariable(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it(0);
    for (int i = m_depth; i >= 0; --i)                
    {
        it = m_levels[i].m_variables.find(name);
        if (it != m_levels[i].m_variables.end())
        {
            it->second.assign(value);
            return true;
        }
    }
    return false;                                     
}

 
 
 
 
 
 
int OldConsole::getArgs(std::istringstream& in, std::string* out, std::string* raw,
                        int maxArgs, std::string& error, int expandFrom)
{
    int count = 0;
    if (!in.eof() && count < maxArgs) // [CHOSEN, not recovered] initial test separated from loop
    {
        std::string* arg = raw; // [CHOSEN, not recovered] separate pointer inferred from edi
        do // [CHOSEN, not recovered] initial test separated from loop
        {
            bool inQuotes = false;
            std::string token("_");
            in >> std::ws;

            while (!in.eof())
            {
                int c = in.get();
                if (c == EOF)
                    break;
                if (!inQuotes && (c == ' ' || c == '\t'))
                    break;

                if (c == '"')
                {
                    if (inQuotes)
                        break;
                    inQuotes = true;
                }
                else if (!inQuotes && (c == ' ' || c == '\t'))
                    break;
                else
                {
                    token[0] = static_cast<char>(c);
                    arg->append(token); // [CHOSEN, not recovered] inferred pointer for current argument
                }
            }

            if (!inQuotes && raw[count].empty())
                break;

            if (in.eof() && inQuotes)
            {
                error = "no closing '\"'!";
                return -1;
            }

            out[count].assign(*arg); // [CHOSEN, not recovered] inferred pointer for current argument

            if (count < expandFrom)
            {
                if (inQuotes)
                {
                    std::stringstream os;
                    os << "'\"' not allowed in arg " << count << "!";
                    error = os.str();
                    return -1;
                }
            }
            else if (!exchangeVarsAndConsts(raw[count], out[count], error))
                return -1;

            ++count;
            ++arg; // [CHOSEN, not recovered] advance inferred argument pointer
        } while (!in.eof() && count < maxArgs); // [CHOSEN, not recovered] initial test separated from loop
    }

    return count;
}


 
 
bool OldConsole::calcBooleanExpr(const std::string& lhs, const std::string& op,
                                 const std::string& rhs, bool& result, std::string& error)
{
     
     
    result = console_expr(lhs, op, rhs, error);
    return error.empty();
}

void OldConsole::executeLine(const std::string& command, std::string& out,  // [CHOSEN, not recovered] position in file chosen by register state
                             bool outputToConsole, bool outputError,
                             bool addToHistory, bool suppressEcho, bool fullAccess)
{
    char buf[1024];
    std::string line;
    std::istringstream stream(command);

    while (!stream.getline(buf, 1023).eof())
    {
        line = buf;

        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        if (addToHistory)
            addToCommandHistory(line);

        if (outputToConsole)
            output(std::string(m_prompt) += line);

        if (line.size() > 4 && line.find("rcon ") == 0)
        {
            eventManager->postEvent(ECNetwork, 18, buf + 5, 0.0f);
            out += "\n";
            continue;
        }

        if (line.empty())
            continue;

        if (m_consoleCompiler)
            m_consoleCompiler->addLine(line);

        std::istringstream ls(line);
        std::string firstToken;
        std::string result;
        ls >> firstToken;

        int status;
        if (fullAccess)
            status = handleCommand(line, result, static_cast<AccessType>(7));  // [CHOSEN, not recovered] numeric cast, enumerator name unknown
        else if (m_access & 2)
            status = handleCommand(line, result, static_cast<AccessType>(7));  // [CHOSEN, not recovered] numeric cast, enumerator name unknown
        else
            status = handleCommand(line, result, static_cast<AccessType>(1));  // [CHOSEN, not recovered] numeric cast, enumerator name unknown

        switch (status)
        {
        case 1:
            break;

        case 0:
            if (!m_outputRedirectFile.empty())
            {
                INonlinearStream* file = static_cast<INonlinearStream*>(
                    fileManager->open(m_outputRedirectFile,
                        static_cast<IFileSystem::FileMode>(m_outputRedirectAppend ? 3 : 0),  // [CHOSEN, not recovered] numeric cast, enumerator names unknown
                        static_cast<IFileSystem::FileAccess>(1), 0));  // [CHOSEN, not recovered] numeric cast, enumerator name unknown
                if (!file)
                {
                    output(std::string("Failed to open file for writing: ") + m_outputRedirectFile);
                }
                else
                {
                    if (m_outputRedirectAppend)
                        file->seek(SEEKORIGIN_END, 0);
                    file->write(result.c_str(), result.size());
                    file->release();
                }
            }
            else if (outputError)
            {
                output(result);
            }
            break;

        case 2:
            if (firstToken != "run" && outputError)
                output(std::string("Error: ") + result);
            break;

        case 3:
            if (!suppressEcho && m_echo)
                output(std::string("Echo: ") + result);
            else if (outputError)
                output(std::string("Echo: ") + result);
            break;

        default:
            break;
        }

        m_outputRedirectFile.clear();
        if (fullAccess)
            ++m_currentScriptLine;
        out += result;
    }
}

 
 
int OldConsole::handleCommand(const std::string& cmd, std::string& result, AccessType access)
/* RECON: different 33:57230 */ {
     
    if (m_handleCommandHook != 0)
    {
        if (m_handleCommandHook(cmd.c_str(), static_cast<int>(access)))
            return 1;
    }

     
    std::string line = cmd;
    const std::string::size_type redirect = line.find('>');
     
     
    if (redirect != std::string::npos &&
        (redirect == 0 || std::isspace(static_cast<unsigned char>(line[redirect - 1]))))
    {
         
         
        m_outputRedirectFile = line.substr(redirect + 1);
        line = line.substr(0, redirect);
    }

     
    while (!line.empty() && (line[0] == ' ' || line[0] == '\t')) line.erase(0, 1);
    while (!line.empty() && (line[line.size()-1] == ' ' || line[line.size()-1] == '\t' ||
                             line[line.size()-1] == '\r' || line[line.size()-1] == '\n'))
        line.erase(line.size()-1);

    if (line.empty())
        return 1;

    std::istringstream kin(line);
    std::string kw;
    kin >> kw;
     
     
    if (compareIgnoreCase(kw, "rem") == 0)
        return 1;

     
    if (m_currentLevel->m_returning)
        return 1;

     
     
     
    std::string args[13], raw[13];
    int count = 0;

     
    {
        int& remDepth = m_currentLevel->m_beginRemDepth;
        int& noExecDepth = m_currentLevel->m_beginNoExecutionDepth;
        if (compareIgnoreCase(kw, "beginRem") == 0)
        {
            if (m_depth == 0) { result = "\"beginRem\" not allowed on the highest level!"; return 2; }
            if (remDepth > 9) { result = "\"beginRem\" max depth has been reached!"; return 2; }
            ++remDepth;
            return 1;
        }
        if (compareIgnoreCase(kw, "endRem") == 0)
        {
            if (remDepth > 0) { --remDepth; return 1; }
            result = "Can not have a \"endRem\" without a \"beginRem\"!";
            return 2;
        }
        if (remDepth > 0)
            return 1;
        if (compareIgnoreCase(kw, "beginNoExecution") == 0)
        {
            if (m_depth == 0) { result = "\"beginNoExecution\" not allowed on the highest level!"; return 2; }
            if (noExecDepth > 9) { result = "\"beginNoExecution\" max depth has been reached!"; return 2; }
            ++noExecDepth;
            return 1;
        }
        if (compareIgnoreCase(kw, "endNoExecution") == 0)
        {
            if (noExecDepth > 0) { --noExecDepth; return 1; }
            result = "Can not have a \"endNoExecution\" without a \"beginNoExecution\"!";
            return 2;
        }

         
         
        if (m_currentLevel->m_ifOpen && !m_currentLevel->m_executing)
        {
            if (compareIgnoreCase(kw, "if") == 0)
            { ++m_currentLevel->m_unknown38; return 1; }
            if (compareIgnoreCase(kw, "elseIf") != 0 && compareIgnoreCase(kw, "else") != 0 &&
                compareIgnoreCase(kw, "endIf") != 0)
                return 1;
            if (m_currentLevel->m_unknown38 > 0)
            { --m_currentLevel->m_unknown38; return 1; }
        }

         
         
         
        if (m_currentLevel->m_unknown18)
        {
            m_currentLevel->m_lines1C.push_back(cmd);
            if (compareIgnoreCase(kw, "while") == 0)
            { ++m_currentLevel->m_whileDepth; return 1; }
            if (compareIgnoreCase(kw, "endWhile") != 0)
                return 1;
            if (m_currentLevel->m_whileDepth > 0)
            { --m_currentLevel->m_whileDepth; return 1; }
        }

         
         
        if (compareIgnoreCase(kw, "quit") == 0 || compareIgnoreCase(kw, "exit") == 0)
        {
            if (m_exitCallBack != 0)                        
                m_exitCallBack(m_exitCallBackData);         
             
            result = "*** Game will exit! ***";
            return 0;
        }

         
        if (compareIgnoreCase(kw, "return") == 0)
        {
            if (m_depth == 0)
            {
                result = "return requires a script scope";
                return 2;
            }
            m_currentLevel->m_returning = true;
            return 1;
        }

        {
            const bool declaration = compareIgnoreCase(kw, "var") == 0 ||
                compareIgnoreCase(kw, "const") == 0;
            count = getArgs(kin, args, raw, 13, result,
                (declaration ? 1 : 0) + (m_currentLevel->m_unknown18 ? 10 : 0));
        }
        if (count < 0)
            return 2;

         
         
        if (compareIgnoreCase(kw, "if") == 0)
        {
            if (m_depth == 0) { result = "\"if\" not allowed on the highest level!"; return 2; }
            if (count == 0) { result = "\"if\" requires a expression!"; return 2; }
            if (count > 3) { result = "Syntax error in boolean expression!"; return 2; }
            bool cond;
            if (!calcBooleanExpr(args[0], args[1], args[2], cond, result)) return 2;
            incDepth();
            m_currentLevel->m_executing = cond;
            m_currentLevel->m_ifOpen = true;
            m_currentLevel->m_branchTaken = cond;
            return 1;
        }
        if (compareIgnoreCase(kw, "endIf") == 0)
        {
            if (count > 0) { result = "\"endIf\" takes no arguments!"; return 2; }
            if (!m_currentLevel->m_ifOpen)
            { result = "Can not have an \"endIf\" without an \"if\"!"; return 2; }
            decDepth();
            return 1;
        }
        if (compareIgnoreCase(kw, "else") == 0)
        {
            if (count > 0) { result = "\"else\" takes no arguments!"; return 2; }
            if (!m_currentLevel->m_ifOpen)
            { result = "Can not have an \"else\" without an \"if\"!"; return 2; }
            if (m_currentLevel->m_elseSeen)
            { result = "Can not have an \"else\" after an \"else\"!"; return 2; }
            m_currentLevel->m_executing = !m_currentLevel->m_branchTaken;
            m_currentLevel->m_elseSeen = true;
            return 1;
        }
        if (compareIgnoreCase(kw, "elseIf") == 0)
        {
            if (!m_currentLevel->m_ifOpen)
            { result = "Can not have an \"elseIf\" without an \"if\"!"; return 2; }
            if (m_currentLevel->m_elseSeen)
            { result = "Can not have an \"elseIf\" after an \"else\"!"; return 2; }
            if (count == 0) { result = "\"elseIf\" requires a expression!"; return 2; }
            if (count > 3) { result = "Syntax error in boolean expression!"; return 2; }
            if (m_currentLevel->m_branchTaken)
            { m_currentLevel->m_executing = false; return 1; }
            bool cond;
            if (!calcBooleanExpr(args[0], args[1], args[2], cond, result)) return 2;
            m_currentLevel->m_executing = cond;
            m_currentLevel->m_branchTaken = cond;
            return 1;
        }

         
         
         
        const bool variableDeclaration = compareIgnoreCase(kw, "var") == 0;
        if (variableDeclaration || compareIgnoreCase(kw, "const") == 0)
        {
            const bool initialized = count == 3 && raw[1] == "=";
            if (!(initialized || (variableDeclaration && count == 1)))
            {
                result = variableDeclaration ? "Invalid variable declaration syntax" : "Invalid constant declaration syntax";
                return 2;
            }
            if (compareIgnoreCase(raw[0].c_str(), variableDeclaration ? "v_" : "c_", 2) != 0)
            {
                result = variableDeclaration ? "Variable name must begin with v_" : "Constant name must begin with c_";
                return 2;
            }
            const bool added = variableDeclaration ? addVariable(raw[0], args[2])
                                                   : addConstant(raw[0], args[2]);
            if (added)
                return 1;
            result = (variableDeclaration ? "Variable already declared: " : "Constant already declared: ") + raw[0];
            return 2;
        }

        if (compareIgnoreCase(kw, "echo") == 0)
        {
            std::string destination;
            for (int i = 0; i < count; ++i)
            {
                if (raw[i] != "->")
                    continue;
                if (count < i + 2)
                {
                    result = "Result capture needs a destination";
                    return 2;
                }
                if (count > i + 3)
                {
                    result = "Too many tokens after result capture";
                    return 2;
                }
                if (compareIgnoreCase(raw[i + 1].c_str(), "v_", 2) != 0)
                {
                    result = "Result destination must begin with v_";
                    return 2;
                }
                destination = raw[i + 1];
                count = i;
                break;
            }
            if (m_currentLevel->m_beginNoExecutionDepth > 0)
                return 1;
             
            result.clear();
            for (int i = 0; i < count; ++i)
                result += args[i];
            if (!destination.empty() && !setVariable(destination, result))
                addVariable(destination, result);
            return destination.empty() ? 3 : 0;
        }

        if (compareIgnoreCase(kw, "run") == 0 || compareIgnoreCase(kw, "include") == 0)
        {
             
             
            if (compareIgnoreCase(kw, "run") == 0 && !(static_cast<int>(access) & 2))
            {
                return 1;
            }
            std::string destination;
            for (int i = 0; i < count; ++i)
            {
                if (raw[i] != "->")
                    continue;
                if (count < i + 2)
                {
                    result = "Result capture needs a destination";
                    return 2;
                }
                if (count > i + 3)
                {
                    result = "Too many tokens after result capture";
                    return 2;
                }
                if (compareIgnoreCase(raw[i + 1].c_str(), "v_", 2) != 0)
                {
                    result = "Result destination must begin with v_";
                    return 2;
                }
                destination = raw[i + 1];
                count = i;
                break;
            }
            if (m_currentLevel->m_beginNoExecutionDepth > 0) return 1;
             
            if (count > 9)
                return 2;
            if (count < 1)
            {
                result = "\"run/include\" requires atleast 1 argument (filename [arg1 arg2 arg3 arg4])!";
                return 2;
            }
             
             
             
             
            std::string scriptArgs[8];
            for (int i = 1; i < count; ++i) scriptArgs[i - 1] = args[i];
            std::string* scriptResult = &ignoredString_;
            if (count == 9) scriptResult = &result;
            else scriptArgs[count <= 5 ? 4 : count - 1] = result;
            const bool ok = compareIgnoreCase(kw, "run") == 0
                ? run(args[0], scriptArgs[0], scriptArgs[1], scriptArgs[2], scriptArgs[3],
                    scriptArgs[4], scriptArgs[5], scriptArgs[6], scriptArgs[7], *scriptResult)
                : include(args[0], scriptArgs[0], scriptArgs[1], scriptArgs[2], scriptArgs[3],
                    scriptArgs[4], scriptArgs[5], scriptArgs[6], scriptArgs[7], *scriptResult);
            if (!ok) return 2;
            if (!destination.empty() && !setVariable(destination, result))
                addVariable(destination, result);
            return 0;
        }
    }

     
    {
        std::istringstream in(line);
        std::string token;

        if ((in >> token) && !token.empty())
        {
            const std::string::size_type dot = token.find('.');
             
            if (dot != std::string::npos)
            {
                const std::string objectName = token.substr(0, dot);
                const std::string methodName = token.substr(dot + 1);

                int argc = count;
                std::string destination;
                for (int i = 0; i < argc; ++i)
                {
                    if (raw[i] != "->")
                        continue;
                    if (argc < i + 2)
                    {
                        result = "Result capture needs a destination";
                        return 2;
                    }
                    if (argc > i + 3)
                    {
                        result = "Too many tokens after result capture";
                        return 2;
                    }
                    if (compareIgnoreCase(raw[i + 1].c_str(), "v_", 2) != 0)
                    {
                        result = "Result destination must begin with v_";
                        return 2;
                    }
                    destination = raw[i + 1];
                    argc = i;
                    break;
                }

                ConsoleObject* binding = mainConsoleObjects
                    ? mainConsoleObjects->getConsoleObject(objectName, methodName) : 0;

                if (!binding)
                {
                    result = "Unknown object or method!";  
                    return 2;
                }

                 
                 
                if (!binding->isActive())                           
                {
                    result = "Method is not active!";
                    return 2;
                }

                 
                const int methodAccess = binding->getAccess();           
                if (isUnlockedInteractiveConsole(this))
                {
                     
                }
                else if (methodAccess & 4)
                {
                     
                     
                    if (!m_fromArchive)             { result = "Unauthorised method!"; return 2; }
                    if (!(access & 2))              { result = "Unauthorised method!"; return 2; }
                }
                else if (!(static_cast<int>(access) & methodAccess))
                {
                    result = "Unauthorised method!";
                    return 2;
                }

                 
                 
                if (binding->getType() == 2 && argc != 0)
                { result = "Property is only readable!"; return 2; }
                if (binding->getType() == 3 && argc == 0)
                { result = "Property is only setable!"; return 2; }
                if ((binding->getType() == 1 || binding->getType() == 3) && argc > 1)
                { result = "Properties only takes one argument!"; return 2; }

                if (argc < binding->getMinNoArgs())                 
                {
                     
                     
                    std::ostringstream text;
                    text << "Too few arguments, the min no of arguments is "
                         << binding->getMinNoArgs() << '!';
                    result = text.str();
                     
                    return 2;
                }
                if (argc > binding->getMaxNoArgs())                 
                {
                     
                    std::ostringstream text;
                    text << "Too many arguments, the max no of arguments is "
                         << binding->getMaxNoArgs() << '!';
                    result = text.str();
                    return 2;
                }

                 
                 
                if (m_currentLevel && m_currentLevel->m_beginNoExecutionDepth > 0)
                    return 1;

                 
                console::Object* object = static_cast<console::Object*>(binding->getObject());
                if (!object)
                {
                    g_executingConsole = this;
                    result = binding->execute(args, argc);
                }
                else if (!(object->getFlags() & 1))
                    result = object->execute(args, argc, 0);
                else
                {
                    console::Object* property = console::manager->getObjectProperty(object->m_type);
                    if (!property) { result = "Binding has no active object property"; return 2; }
                    if (property->getFlags() & 1)
                    { result = "Nested method object properties are unavailable"; return 2; }
                    void* receiver = property->getReturnObjectPtr(0);
                    void* converted = object->applyConverter(receiver);
                    if (!converted && !receiver) { result = "Binding has no active receiver"; return 2; }
                    result = object->execute(args, argc, receiver);
                }

                 
                 
                if (!destination.empty() && !setVariable(destination, result))
                    addVariable(destination, result);
                return 0;
            }
        }
    }

     
    result = "Wrong syntax!";
    return 2;
}

int OldConsole::addAlias(std::string& name, std::string& command, std::string& result)
/* RECON: different 33:62605 */ {
    Debug(DebugTypeError, "IO/Console/Console.cpp", 0x811, "").getStream()
        << "alias not supported any longed in console";
    setLowerCase(name);
    if (compareIgnoreCase(name, std::string("exit")) == 0)
    {
        result = "Wrong syntax!: \"exit\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("quit")) == 0)
    {
        result = "Wrong syntax!: \"exit\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("run")) == 0)
    {
        result = "Wrong syntax!: \"run\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("include")) == 0)
    {
        result = "Wrong syntax!: \"include\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("alias")) == 0)
    {
        result = "Wrong syntax!: \"alias\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("unalias")) == 0)
    {
        result = "Wrong syntax!: \"unalias\" not allowed as alias.";
        return 2;
    }
    if (compareIgnoreCase(name, std::string("listalias")) == 0)
    {
        result = "Wrong syntax!: \"unalias\" not allowed as alias.";
        return 2;
    }
    for (std::string::size_type i = 0; i < name.size(); ++i)
    {
        if ((name[i] < 'a' || name[i] > 'z') &&
            (name[i] < '0' || name[i] > '9') && name[i] != '_')
        {
            result = "Wrong syntax!: \"" + name + "\" not allowed as alias.";
            return 2;
        }
    }
    m_aliases.insert(std::make_pair(name, command));
    return 1;
}

 
 
 
void OldConsole::addToCommandHistory(const std::string& command)
/* RECON: different 33:65342 */ {
    if (command.empty())             
        return;

    m_commandHistory.push_back(command);

     
    while (m_maxCommandHistorySize > 0 &&
           static_cast<int>(m_commandHistory.size()) > m_maxCommandHistorySize)
    {
        m_commandHistory.pop_front();
    }
}

 
 
 
 
 
void Console::setConsoleActive(bool active)
{
    m_consoleActive = active;
}

 
 
 
bool Console::getConsoleActive()
{
    return m_consoleActive;
}

 
 
 
 
 
 
void Console::loadCommandHistory(const std::string&)
{
}

 
 
void OldConsole::pushOutputLine(const std::string& line)
/* RECON: unverified */ {
    if (static_cast<int>(m_lines.size()) >= m_maxHistorySize)
        m_lines.pop_front();                   

    m_lines.push_back(line);
    ++m_linesWritten;
}

 
 
 
 
void Console::saveCommandHistory(const std::string&)
{
}

 
 
 
 
 
 
 
 
 
void OldConsole::updateAsciiKey(char key)
/* RECON: different 33:16612 */ {
    switch (key)
    {
    case 13:                                     
    {
#if !DEDICATED
        InteractiveAccessScope interactiveAccess(this);
        if (isUnlockedInteractiveConsole(this))
            output("[CHOSEN] Local client console full access enabled for this command.");
#endif
        m_currentLineBuffer[m_currentLineLength]     = '\n';
        m_currentLineBuffer[m_currentLineLength + 1] = '\0';

        std::string result;
        const int savedAccess = mainConsole->getAccess();
        mainConsole->setAccess(isUnlockedInteractiveConsole(this) ? 2 : 1);

        executeLine(std::string(m_currentLineBuffer), result, true, true, true, false, false);

        m_currentLineBuffer[0] = '\0';
        m_currentLineLength    = 0;
        mainConsole->setAccess(savedAccess);
        break;
    }

    case 8:                                      
        if (m_currentLineLength <= 0)
            break;
        --m_currentLineLength;
        m_currentLineBuffer[m_currentLineLength] = '\0';
        break;

    case 127:                                    
        m_currentLineBuffer[0] = '\0';
        m_currentLineLength    = 0;
        break;

    case 9:                                      
    {
#if !DEDICATED
        InteractiveAccessScope interactiveAccess(this);
#endif
        const int savedAccess = mainConsole->getAccess();
        mainConsole->setAccess(isUnlockedInteractiveConsole(this) ? 2 : 1);
        autoCompletion();
        mainConsole->setAccess(savedAccess);
        break;
    }

    case 16:                                     
    case 14:                                     
    {
        const int count = static_cast<int>(m_commandHistory.size());
        if (!count)
            break;

        m_historyCursor = (key == 16) ? m_historyCursor - 1 : m_historyCursor + 1;

         
        if (m_historyCursor < 0)
            m_historyCursor = count - 1;
        if (m_historyCursor >= count)
            m_historyCursor = 0;

        const std::string& recalled = m_commandHistory[m_historyCursor];
        std::strcpy(m_currentLineBuffer, recalled.c_str());
        m_currentLineLength = static_cast<int>(recalled.length());
        break;
    }

    case 2:                                      
    case 6:                                      
    {
        const int pages = static_cast<int>(m_lines.size()) / m_scrollPageSize;
        if (!pages)
            break;

        m_scrollPage = (key == 2) ? m_scrollPage + 1 : m_scrollPage - 1;

         
        if (m_scrollPage < 0)
            m_scrollPage = 0;
        if (m_scrollPage >= pages)
            m_scrollPage = pages - 1;
        break;
    }

    case 0:                                      
        break;

    default:                                     
        if (m_currentLineLength >= m_maxLineSize)
            break;                               
        m_currentLineBuffer[m_currentLineLength] = key;
        ++m_currentLineLength;
        m_currentLineBuffer[m_currentLineLength] = '\0';
        break;
    }

     
    m_historyCursor = m_historyCursor * ((key == 16 || key == 14) ? 1 : 0);
    m_scrollPage    = m_scrollPage    * ((key == 2  || key == 6)  ? 1 : 0);
}

bool OldConsole::include(const std::string& file,  // [CHOSEN, not recovered] position in file chosen by register state
                         const std::string& arg1, const std::string& arg2,
                         const std::string& arg3, const std::string& arg4,
                         const std::string& arg5, const std::string& arg6,
                         const std::string& arg7, const std::string& arg8,
                         std::string& result)
{
    File f;
    std::string fileName = file;

    if (file.find('.') == std::string::npos)
        fileName = file + ".inc";

    if (m_useRelativePaths)
    {
        if (fileName.c_str()[0] == '/' || fileName.c_str()[0] == '\\')
            fileName = std::string(fileName.c_str() + 1);
        else
            fileName = m_workingPath + fileName;
    }

    fixPathDelimiters(fileName, '/');

    if (!f.open(fileName, static_cast<IFileSystem::FileMode>(2),
                static_cast<IFileSystem::FileAccess>(0), 2))
    {
        if (compareIgnoreCase(extractFileExt(file).c_str(), "tweak") != 0)
        {
            result = "Could not open file: " + fileName + "!";
            BF_ASSERT(false);  // [CHOSEN, not recovered] guessed assertion in failed open block
            return false;
        }
        return true;
    }

    const int fileSize = f.getSize();
    if (fileSize > 0)
    {
        char* text = new char[fileSize + 2];

        const unsigned int bytesRead = f.read(text, fileSize);
        if (bytesRead != static_cast<unsigned int>(fileSize))
        {
            result = "Could not read file: " + fileName + "!";
            return false;
        }

        text[bytesRead]     = '\n';
        text[bytesRead + 1] = '\0';

        const std::string savedScript     = m_currentScript;
        const int         savedScriptLine = m_currentScriptLine;
        m_currentScript     = fileName;
        m_currentScriptLine = 0;

        const std::string savedWorkingPath = m_workingPath;
        const std::string savedWorkingFile = m_workingFile;

        if (m_useRelativePaths)
        {
            std::string::size_type slash = fileName.rfind('/');
            if (slash == std::string::npos)
                slash = fileName.rfind('\\');

            m_workingPath = fileName.substr(0, slash + 1);
        }
        m_workingFile = fileName;

        if (m_consoleCompiler)
            m_consoleCompiler->setWorkingDir(m_workingPath);

        int argCount;
        if      (!arg8.empty()) argCount = 8;
        else if (!arg7.empty()) argCount = 7;
        else if (!arg6.empty()) argCount = 6;
        else if (!arg5.empty()) argCount = 5;
        else if (!arg4.empty()) argCount = 4;
        else if (!arg3.empty()) argCount = 3;
        else if (!arg2.empty()) argCount = 2;
        else if (!arg1.empty()) argCount = 1;
        else                    argCount = 0;

        std::stringstream count;
        count << argCount;

        addVariable("v_noArg", count.str());
        addVariable("v_arg1", arg1);
        addVariable("v_arg2", arg2);
        addVariable("v_arg3", arg3);
        addVariable("v_arg4", arg4);
        addVariable("v_arg5", arg5);
        addVariable("v_arg6", arg6);
        addVariable("v_arg7", arg7);
        addVariable("v_arg8", arg8);
        addVariable("v_result", "");

        std::string discarded;
        executeLine(std::string(text), discarded, false, false, false, false, true);

        exchangeVariable("v_result", result);

        m_workingPath = savedWorkingPath;
        m_workingFile = savedWorkingFile;
        if (m_consoleCompiler)
            m_consoleCompiler->setWorkingDir(m_workingPath);

        m_currentScript     = savedScript;
        m_currentScriptLine = savedScriptLine;

        delete[] text;
    }

    return true;
}

 
 
 
 
 
 
bool addConstantToAllConsoles(const std::string& name, const std::string& value)
{
    if (compareIgnoreCase(name.c_str(), "c_", 2) != 0)
        return false;
    return mainConsole->addConstant(name, value);
}

 
 
 
 
void OldConsole::setConsoleCompiler(ConsoleCompiler* compiler)
{
    m_consoleCompiler = compiler;
}

 
 
 
bool OldConsole::incDepth()
{
    if (m_depth > 8)
        return false;

    ++m_depth;
    m_levels[m_depth].reset();               
    m_currentLevel = &m_levels[m_depth];
    return true;
}

 
 
 
bool OldConsole::decDepth()
{
    if (m_depth <= 0)
        return false;

    m_levels[m_depth].reset();               
    --m_depth;
    m_currentLevel = &m_levels[m_depth];
    return true;
}

 
 
 
 
 
bool OldConsole::addVariable(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it;
    it = m_levels[m_depth].m_variables.find(name);

    if (it != m_levels[m_depth].m_variables.end())
    {
        it->second.assign(value);                    
        return false;                                
    }

    m_levels[m_depth].m_variables.insert(
        std::map<std::string, std::string, NoCaseStringCompare>::value_type(name, value));
    return true;                                     
}

 
 
 
bool OldConsole::addConstant(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it;
    it = m_levels[m_depth].m_constants.find(name);

    if (it != m_levels[m_depth].m_constants.end())
        return false;

    m_levels[m_depth].m_constants.insert(
        std::map<std::string, std::string, NoCaseStringCompare>::value_type(name, value));
    return true;
}


 
 
static int stub_33(int*) /* RECON: stub 33:57230 */ { int a[40]; stub_33(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_33(a); } return x+y+z; }  
void OldConsole::setCurrentLine(std::string& line)
{
    std::strncpy(m_currentLineBuffer, line.c_str(), 256);
    m_currentLineLength = static_cast<int>(std::strlen(m_currentLineBuffer));
}





void OldConsole::autoCompletion()
/* RECON: different 33:49702 */ {
    char* const line = m_currentLineBuffer;

     
     
    const std::string typed(line);
    std::istringstream in(typed);

    std::string command;                             
    std::string argument;                            
    in >> command >> argument;

     
     
    const int length = static_cast<int>(std::strlen(line));
    if (m_autoComplLength == length)
        ++m_autoComplPresses;
    else
        m_autoComplPresses = 0;

     
    if (m_autoComplPresses == 1 || (!m_autoComplNoDot && m_autoComplPresses == 2))
    {
        std::string echo;
        echo = m_prompt;
        echo += line;
        output(echo);                                
    }

    if (argument[0] != '\0')
    {
         
        std::vector<std::string> matches;

        for (std::map<std::string, bool>::const_iterator it = m_autoComplArguments.begin();
             it != m_autoComplArguments.end(); ++it)
        {
            if (compareIgnoreCase(argument.c_str(), it->first.c_str(),
                                  static_cast<int>(argument.length())) == 0)
                matches.push_back(it->first);
        }

        if (matches.size() == 1)
        {
            std::sprintf(line, "%s %s", command.c_str(), matches[0].c_str());
        }
        else if (matches.size() > 1)
        {
            if (m_autoComplPresses == 2)
            {
                for (std::vector<std::string>::size_type i = 0; i < matches.size(); ++i)
                    output(matches[i]);              
            }
            else
            {
                 
                 
                bool differs = false;
                int  j       = 0;
                for (j = 0; j < 100; ++j)
                {
                    for (std::vector<std::string>::size_type k = 1; k < matches.size(); ++k)
                    {
                        if (static_cast<int>(matches[k].length()) >= j - 1)    
                        {
                            if (std::tolower(matches[0][j]) != std::tolower(matches[k][j]))
                                differs = true;
                        }
                        else
                        {
                            differs = true;
                        }
                    }

                    if (differs)
                        break;
                }

                const std::string common(matches[0], 0, j);
                std::sprintf(line, "%s %s", command.c_str(), common.c_str());
            }
        }
         

        m_autoComplLength   = static_cast<int>(std::strlen(line));
        m_currentLineLength = m_autoComplLength;
        return;
    }

     
    std::string::size_type dot = 0;
    for (dot = 0; ; ++dot)
    {
        if (command[dot] == '\0')
            break;
        if (command[dot] == '.')
            break;
    }

    std::string object = command.substr(0, dot);
    m_autoComplNoDot   = (command[dot] != '.');

    const ConsoleObjects::ConsoleObjectList& objects = mainConsoleObjects->getConsoleObjects();

    std::string completion;                          
    completion.erase();                              

    int                  shortest   = 10000;         
    const ConsoleObject* firstMatch = 0;             
    const ConsoleObject* lastMatch  = 0;             
    std::list<const ConsoleObject*> matched;

    if (m_autoComplNoDot)
    {
         
        Hash<std::string, std::string, StringHashNoCaseHashFunc> seen;    
        const int n = static_cast<int>(object.length());

        for (ConsoleObjects::ConsoleObjectList::const_iterator it = objects.begin();
             it != objects.end(); ++it)
        {
            const ConsoleObject* const obj = *it;

            if (!obj->isActive())
                continue;
            if (!isUnlockedInteractiveConsole(this) && (m_access & 2) == 0 && (obj->getAccess() & 2) != 0)
                continue;

             
             
            if (seen.get(std::string(obj->getObjectName()), completion))
                continue;

            completion = std::string(obj->getObjectName()) + ".";

            if (compareIgnoreCase(object.c_str(), completion.c_str(), n) == 0)
            {
                lastMatch = obj;
                if (!firstMatch)
                    firstMatch = obj;
                if (static_cast<int>(completion.length()) < shortest)
                    shortest = static_cast<int>(completion.length());

                matched.push_back(obj);

                if (m_autoComplPresses == 1)
                    output(completion);
            }

             
            const std::string  name   = std::string(obj->getObjectName());
            const unsigned int bucket = seen.bucketOf(name);
            if (!seen.exists(name, bucket))
                seen.insert(name, completion, bucket);
        }
    }
    else
    {
         
        const int n = static_cast<int>(command.length());

        for (ConsoleObjects::ConsoleObjectList::const_iterator it = objects.begin();
             it != objects.end(); ++it)
        {
            const ConsoleObject* const obj = *it;

            if (!obj->isActive())
                continue;
            if (!isUnlockedInteractiveConsole(this) && (m_access & 2) == 0 && (obj->getAccess() & 2) != 0)
                continue;
            if (compareIgnoreCase(object.c_str(), obj->getObjectName()) != 0)
                continue;

            completion = std::string(obj->getObjectName()) + "." + obj->getFunctionName() + " ";

            if (compareIgnoreCase(command.c_str(), completion.c_str(), n) != 0)
                continue;

            lastMatch = obj;
            if (!firstMatch)
                firstMatch = obj;
            if (static_cast<int>(completion.length()) < shortest)
                shortest = static_cast<int>(completion.length());

            matched.push_back(obj);

            if (m_autoComplPresses == 1)
                output(completion);

            if (m_autoComplPresses == 2)
            {
                 
                 
                 
                 
                const bool optional = (obj->getMinNoArgs() != obj->getMaxNoArgs());

                for (int i = 0; i < obj->getMaxNoArgs(); ++i)
                {
                    if (optional && i == obj->getMinNoArgs())
                        completion += " [";
                    else
                        completion += " ";

                    completion += mainConsoleObjects->typeAsString(std::string(obj->getArgType(i)));
                }

                if (optional)
                    completion += "]";

                completion += " -> ";
                completion += mainConsoleObjects->typeAsString(std::string(obj->getReturnType()));

                if (obj->hasRange())
                {
                     
                    const std::pair<std::string, std::string> range = obj->getRangeAsString();
                    completion += " (";
                    completion += range.first;
                    completion += ", ";
                    completion += range.second;
                    completion += ")";
                }

                output(completion);
            }
        }
    }

     
     
    m_autoComplLength = length;

    if (!lastMatch)
        return;

     
     
    int accepted = static_cast<int>(command.length());
    while (accepted <= shortest)
    {
        ++accepted;

        bool differs = false;
        for (std::list<const ConsoleObject*>::const_iterator it = matched.begin();
             it != matched.end(); ++it)
        {
             
             
            if (m_autoComplNoDot)
            {
                const std::string candidate = std::string((*it)->getObjectName()) + ".";
                const std::string yardstick = std::string(lastMatch->getObjectName()) + ".";
                if (compareIgnoreCase(yardstick.c_str(), candidate.c_str(), accepted) != 0)
                    differs = true;
            }
            else
            {
                 
                const std::string candidate = std::string((*it)->getObjectName()) + "."
                                            + (*it)->getFunctionName();
                const std::string yardstick = std::string(lastMatch->getObjectName()) + "."
                                            + lastMatch->getFunctionName();
                if (compareIgnoreCase(yardstick.c_str(), candidate.c_str(), accepted) != 0)
                    differs = true;
            }

            if (differs)
                break;
        }

        if (differs)
            shortest = 0;
    }

    const int keep = accepted - 1;

    std::string full;
    if (m_autoComplNoDot)
        full = std::string(firstMatch->getObjectName()) + ". ";
    else
        full = std::string(firstMatch->getObjectName()) + "." + firstMatch->getFunctionName() + " ";

    std::strncpy(line, full.c_str(), keep);          
    m_autoComplLength   = keep;
    line[keep]          = '\0';
    m_currentLineLength = keep;
}

 
 
 
 
void OldConsole::setAccess(int v)                 { m_access = v; }

 
 
static inline bool isInputMapped(const GameInput& input, GameInputMap index)
/* RECON: unverified */ {
    return (input.mappingFlags >> index) & 1;
}

static inline bool isInputPressed(const GameInput& input, GameInputMap index)
/* RECON: unverified */ {
    return isInputMapped(input, index) && input.inputs[index] > 0.5f;
}

void OldConsole::updateGameInput(const GameInput& input)
/* RECON: different 33:32439 */ {
    const int savedAccess = mainConsole->getAccess();
    mainConsole->setAccess(1);                        

    if (isInputPressed(input, GIUp))
        updateAsciiKey(16);
    else if (isInputPressed(input, GIDown))
        updateAsciiKey(14);
    else if (isInputPressed(input, GIPageUp))
        updateAsciiKey(2);
    else if (isInputPressed(input, GIPageDown))
        updateAsciiKey(6);

    mainConsole->setAccess(savedAccess);
}

 
 
 
 
 
void OldConsole::updateKeyMacros(const GameInput&) { }

 
 
 

 
 
 
bool OldConsole::runFullAccess(const std::string& file,
                               const std::string& a1, const std::string& a2,
                               const std::string& a3, const std::string& a4,
                               const std::string& a5, const std::string& a6,
                               const std::string& a7, const std::string& a8,
                               std::string& result)
{
    m_fullAccess = true;

    const bool ok = run(file, a1, a2, a3, a4, a5, a6, a7, a8, result);    

    m_fullAccess = false;
    return ok;
}
 
 
void OldConsole::setPrompt(const std::string& prompt)  // [CHOSEN, not recovered] position in file chosen by register state
{
    m_prompt = prompt + " ";
}

namespace {
// Sets the access of the main console and restores the previous one at the end of the scope.
class ConsoleAccessScope  // [CHOSEN, not recovered] invented helper class and name
{
public:
    explicit ConsoleAccessScope(int access)
        : m_previous(mainConsole->getAccess())
    /* RECON: unverified */ {
        mainConsole->setAccess(access);
    }
    ~ConsoleAccessScope() /* RECON: unverified */ { mainConsole->setAccess(m_previous); }
private:
    const int m_previous;
};
}

bool OldConsole::run(const std::string& filePath,  // [CHOSEN, not recovered] position in file chosen by register state
                     const std::string& arg1, const std::string& arg2,
                     const std::string& arg3, const std::string& arg4,
                     const std::string& arg5, const std::string& arg6,
                     const std::string& arg7, const std::string& arg8,
                     std::string& result)
{
    File file;
    std::string fileName = filePath;

    if (filePath.find('.') == std::string::npos)
        fileName = filePath + ".con";

    if (m_useRelativePaths)
    {
        if (fileName.c_str()[0] == '/' || fileName.c_str()[0] == '\\')
            fileName = std::string(fileName.c_str() + 1);
        else
            fileName = m_workingPath + fileName;
    }
    fixPathDelimiters(fileName, '/');

    if (!file.open(fileName, static_cast<IFileSystem::FileMode>(2),
                   static_cast<IFileSystem::FileAccess>(0), 2))
    {
        char buffer[256];  // [CHOSEN, not recovered] unused buffer for stack size
        result = "Could not open file: " + fileName + "!";
        return false;
    }

    m_fromArchive = fileManager && fileManager->isLastFileOpenedFromArchive();

    int access = getAccess();
    if (!m_fullAccess && !m_fromArchive && fileManager->hasMountedArchives())
        access = 1;

    const ConsoleAccessScope accessScope(access);

    const int fileSize = file.getSize();
    if (fileSize > 0)
    {
        char* text = new char[fileSize + 2];

        const unsigned int bytesRead = file.read(text, fileSize);
        if (bytesRead != static_cast<unsigned int>(fileSize))
        {
            result = "Could not read file: " + fileName + "!";
            return false;
        }

        text[bytesRead]     = '\n';
        text[bytesRead + 1] = '\0';

        BF_ASSERT(m_depth >= 0);  // [CHOSEN, not recovered] assertion condition guessed

        const int savedDepth = m_depth;
        incDepth();

        const std::string savedScript     = m_currentScript;
        const int         savedScriptLine = m_currentScriptLine;
        m_currentScript     = fileName;
        m_currentScriptLine = 0;

        const std::string savedWorkingPath = m_workingPath;
        const std::string savedWorkingFile = m_workingFile;

        if (m_useRelativePaths)
        {
            std::string::size_type slash = fileName.rfind('/');
            if (slash == std::string::npos)
                slash = fileName.rfind('\\');

            m_workingPath = fileName.substr(0, slash + 1);
            if (m_consoleCompiler)
                m_consoleCompiler->setWorkingDir(m_workingPath);
        }
        m_workingFile = fileName;

        int argCount;
        if      (!arg8.empty()) argCount = 8;
        else if (!arg7.empty()) argCount = 7;
        else if (!arg6.empty()) argCount = 6;
        else if (!arg5.empty()) argCount = 5;
        else if (!arg4.empty()) argCount = 4;
        else if (!arg3.empty()) argCount = 3;
        else if (!arg2.empty()) argCount = 2;
        else if (!arg1.empty()) argCount = 1;
        else                    argCount = 0;

        std::stringstream count;
        count << argCount;

        addVariable("v_noArg", count.str());
        addVariable("v_arg1", arg1);
        addVariable("v_arg2", arg2);
        addVariable("v_arg3", arg3);
        addVariable("v_arg4", arg4);
        addVariable("v_arg5", arg5);
        addVariable("v_arg6", arg6);
        addVariable("v_arg7", arg7);
        addVariable("v_arg8", arg8);
        addVariable("v_result", "");

        std::string discarded;
        executeLine(std::string(text), discarded, false, false, false, false, true);

        exchangeVariable("v_result", result);

        m_workingPath = savedWorkingPath;
        m_workingFile = savedWorkingFile;
        if (m_consoleCompiler)
            m_consoleCompiler->setWorkingDir(m_workingPath);

        m_currentScript     = savedScript;
        m_currentScriptLine = savedScriptLine;

        while (savedDepth < m_depth)
            decDepth();

        delete[] text;
    }

    return true;
}

bool OldConsole::bindKeyToConsoleScript(int key, const std::string& script)
{
    if (static_cast<unsigned int>(key - 1) > 11u)
        return false;

    m_keyBindings[key - 1] = script;
    return true;
}
 
 
void OldConsole::update(char key, std::string& currentLine, std::vector<std::string>& newLines)
/* RECON: different 33:26569 */ {
    char translated = key;

    if (m_pendingExtendedKey)
    {
        if (translated == 72) translated = 16;       
        if (translated == 80) translated = 14;       
        m_pendingExtendedKey = false;                
    }

    if (translated == -32)                           
    {
        m_pendingExtendedKey = true;
        return;
    }

    updateAsciiKey(translated);                      

    currentLine = m_currentLineBuffer;

     
    int first = static_cast<int>(m_lines.size()) - m_linesWritten;
    first = first > 0 ? first : 0;

    for (; first < m_lines.size(); ++first)
        newLines.push_back(m_lines[first]);

    m_linesWritten = 0;
}

 
 
void OldConsole::setMaxHistorySize(int size)
{
    m_maxHistorySize = size;

    while (m_lines.size() > (unsigned int)m_maxHistorySize)
        m_lines.pop_front();
}
 
 
void OldConsole::setMaxCommandHistorySize(int size)
{
    m_maxCommandHistorySize = size;

     
    while (m_commandHistory.size() > static_cast<unsigned int>(m_maxHistorySize))
        m_commandHistory.pop_front();
}
 
static int stub_48(int*) /* RECON: stub 33:62605 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_48(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_48(a); } return x+y+z; }  
std::string OldConsole::getWorkingFileAndLine() const
{
    return formatString("%s(%d)", getWorkingFile().c_str(), m_currentScriptLine);
}
 
 
void OldConsole::loadCommandHistory(const std::string&)      { }

 
 
void OldConsole::saveCommandHistory(const std::string&)      { }
 
 
void OldConsole::addAutoComplArgument(const std::string&)    { }
 
 
void OldConsole::removeAutoComplArgument(const std::string&) { }
 
 
void OldConsole::setExitCallBack(void (*fn)(void*), void* userData)
{
    m_exitCallBack     = fn;         
    m_exitCallBackData = userData;   
}

 
 
 
 
void OldConsole::setEchoErrors(bool v)            { m_echoErrors = v; }              
 
 
bool OldConsole::getEchoErrors() const            { return m_echoErrors; }
 
 
void OldConsole::setEcho(bool v)                  { m_echo = v; }                    

 
 
bool OldConsole::getEcho() const                  { return m_echo; }
 
 
void OldConsole::setMaxLineSize(int v)            { m_maxLineSize = v; }             

 
 
 
int  OldConsole::getMaxLineSize() const           { return m_maxLineSize; }

 
 
 
int  OldConsole::getMaxHistorySize() const        { return m_maxHistorySize; }       

 
 
 
int  OldConsole::getMaxCommandHistorySize() const { return m_maxCommandHistorySize; }  
void OldConsole::setUseRelativePaths(bool v)      { m_useRelativePaths = v; }        
bool OldConsole::getUseRelativePaths() const      { return m_useRelativePaths; }
void OldConsole::setAllowMultipleFileLoad(bool v) { m_allowMultipleFileLoad = v; }   

 
 
 
 
 
bool OldConsole::getAllowMultipleFileLoad() const { return m_allowMultipleFileLoad; }

 
 
const std::string& OldConsole::getWorkingPath() const   { return m_workingPath; }    

 
 
 
 
void OldConsole::setWorkingPath(const std::string& p)   { m_workingPath.assign(p); }

 
 
 
 
 
 
const std::string& OldConsole::getWorkingFile() const   { return m_workingFile; }    

 
 
 

 
 
 
 
 
 
int  OldConsole::getAccess() const                { return m_access; }

 
void OldConsole::setHandleCommandHook(bool (*hook)(const char*, int))
{
    m_handleCommandHook = hook;      
}

 
namespace {
OldConsole g_mainConsole;       
}

 
static std::list<std::string> s_batchLines;
 
 
OldConsole* g_executingConsole = 0;

OldConsole* mainConsole = &g_mainConsole;       

 
 
 
 
void OldConsole::executeLines(const std::list<std::string>& lines, std::list<std::string>& results,
                              bool outputToConsole, bool outputError, bool addToHistory)
/* RECON: different 33:54102 */ {
     
    s_batchLines.clear();

    for (std::list<std::string>::const_iterator it = lines.begin(); it != lines.end(); ++it)
    {
        std::string command = *it;
        command.append("\n");

        std::string result;
        executeLine(command, result, outputToConsole, outputError, addToHistory, false, false);

        results.insert(results.end(), result);
    }
}

void OldConsole::getLines(int rows, std::vector<std::string>& out) const
/* RECON: different 33:44443 */ {
    int scrollOffset = 0;
    const int total = static_cast<int>(m_lines.size());
    int count        = total;

    std::string currentLine = m_prompt;

    if (total > rows - 1)
    {
        count        = rows - 1;
        scrollOffset = total - count - m_scrollPage * m_scrollPageSize;
        if (scrollOffset < 0)
            scrollOffset = 0;
    }

    if (m_scrollPage)
        --count;

    for (int i = 0; i < count; ++i)
        out.push_back(m_lines[scrollOffset + i]);

    if (m_scrollPage)
    {
        out.push_back(std::string(
            "++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++"));
    }

    currentLine.append(m_currentLineBuffer);
    out.push_back(currentLine);
}
}
}  
}  
/* RECON: missing 33:15182 std::list::insert */
/* RECON: missing 33:20156 std::list::operator= */
/* RECON: missing 33:38221 dice::hfe::Hash::clear */
/* RECON: missing 33:66884 std::_List_base::__clear */
