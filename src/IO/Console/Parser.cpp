/* RECON: partial 33:4562 */ #line 1 "IO/Console/Parser.cpp"
#include <iostream>
#include "Parser.h"
#include "Console.h"
#include "Manager.h"
#include "Object.h"
#include "../File/File.h"
#include "../../Core/StringUtil.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace dice { namespace hfe { namespace console {

std::string g_ignoredString = std::string();

 
Parser::Level::Level()
{
    reset();
}

 
void Parser::Level::reset()
{
    m_variables.clear();
    m_constants.clear();
    m_recordingLoop = false;
    m_loopLines.clear();
    m_whileDepth = 0;
    m_lhs.assign("");
    m_op.assign("");
    m_rhs.assign("");
    m_remDepth = 0;
    m_noExecutionDepth = 0;
    m_executing = false;
    m_ifOpen = false;
    m_elseSeen = false;
    m_branchTaken = false;
    m_returning = false;
}

 
Parser::Parser()
    : m_exitCallBack(0), m_exitCallBackData(0), m_currentScriptLine(0),
      m_currentLevel(m_levels), m_depth(0)
{
}

 
Parser::~Parser()
{
}

 
bool Parser::incDepth()
{
    if (m_depth > 8)
        return false;
    ++m_depth;
    m_levels[m_depth].reset();
    m_currentLevel = &m_levels[m_depth];
    return true;
}

 
bool Parser::decDepth()
{
    if (m_depth <= 0)
        return false;
    m_levels[m_depth].reset();
    --m_depth;
    m_currentLevel = &m_levels[m_depth];
    return true;
}

 
bool Parser::exchangeConstant(const std::string& name, std::string& out)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry;
    for (int i = m_depth; i >= 0; --i)
    {
        entry = m_levels[i].m_constants.find(name);
        if (entry != m_levels[i].m_constants.end())
        {
            out.assign(entry->second);
            return true;
        }
    }
    return false;
}

 
bool Parser::exchangeVariable(const std::string& name, std::string& out)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry;
    for (int i = m_depth; i >= 0; --i)
    {
        entry = m_levels[i].m_variables.find(name);
        if (entry != m_levels[i].m_variables.end())
        {
            out.assign(entry->second);
            return true;
        }
    }
    return false;
}

 
std::string Parser::listVariables(const std::string& filter)
{
    std::string result("");
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry = 0;
    for (int i = 0; i <= m_depth; ++i)
    {
        for (entry = m_levels[i].m_variables.begin(); entry != m_levels[i].m_variables.end(); ++entry)
        {
            if (compareIgnoreCase(filter.c_str(), entry->first.c_str(),
                                  static_cast<int>(filter.length())) == 0)
            {
                std::stringstream line;
                line << entry->first << " " << entry->second;
                if (i != 0)
                    line << " (" << i << ")";
                line << std::endl;
                result.append(line.str());
            }
        }
    }
    return result;
}

 
std::string Parser::listConstants(const std::string& filter)
{
    std::string result("");
    std::map<std::string, std::string, NoCaseStringCompare>::iterator it(0);
    for (int i = 0; i <= m_depth; ++i)
    {
        for (it = m_levels[i].m_constants.begin(); it != m_levels[i].m_constants.end(); ++it)
        {
            if (compareIgnoreCase(filter.c_str(), it->first.c_str(),
                                  static_cast<int>(filter.length())) == 0)
            {
                std::stringstream line;
                line << it->first << " " << it->second;
                if (i != 0)
                    line << " (" << i << ")";
                line << std::endl;
                result.append(line.str());
            }
        }
    }
    return result;
}

static int stub_10(int*) /* RECON: stub 33:18315 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
bool Parser::exchangeVarsAndConsts(const std::string& token, std::string& out, std::string& error)
{
    if (compareIgnoreCase(token.c_str(), "v_", 2) == 0)
    {
        if (exchangeVariable(token, out))
            return true;
        std::stringstream message;
        message << "Unknown variable " << token << "!";
        error.assign(message.str());
        return false;
    }
    if (compareIgnoreCase(token.c_str(), "c_", 2) == 0)
    {
        if (exchangeConstant(token, out))
            return true;
        std::stringstream message;
        message << "Unknown constant " << token << "!";
        error.assign(message.str());
        return false;
    }
    out.assign(token);
    exchangeConstant(out, out);
    return true;
}

 
bool Parser::setVariable(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry;
    for (int i = m_depth; i >= 0; --i)
    {
        entry = m_levels[i].m_variables.find(name);
        if (entry != m_levels[i].m_variables.end())
        {
            entry->second.assign(value);
            return true;
        }
    }
    return false;
}

 
bool Parser::addVariable(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry;
    entry = m_levels[m_depth].m_variables.find(name);
    if (entry != m_levels[m_depth].m_variables.end())
        return false;
    m_levels[m_depth].m_variables.insert(
        std::map<std::string, std::string, NoCaseStringCompare>::value_type(name, value));
    return true;
}

 
bool Parser::addConstant(const std::string& name, const std::string& value)
{
    std::map<std::string, std::string, NoCaseStringCompare>::iterator entry;
    entry = m_levels[m_depth].m_constants.find(name);
    if (entry != m_levels[m_depth].m_constants.end())
        return false;
    m_levels[m_depth].m_constants.insert(
        std::map<std::string, std::string, NoCaseStringCompare>::value_type(name, value));
    return true;
}

 
int Parser::getArgs(std::istringstream& in, std::string* expanded, std::string* raw,  // [CHOSEN, not recovered] parameter names follow existing declaration
                    int maxArgs, std::string& error, int expandFrom)  // [CHOSEN, not recovered] parameter names follow existing declaration
{
    int count;  // [CHOSEN, not recovered] local name and declaration placement
    for (count = 0; count < maxArgs; ++count)  // [CHOSEN, not recovered] for loop expresses observed counter updates
    {
        while (!in.eof() && std::isspace(in.peek()))  // [CHOSEN, not recovered] combined condition and isspace qualification
            in.get();
        if (in.eof())  // [CHOSEN, not recovered] separate test after skipping whitespace
            return count;  // [CHOSEN, not recovered] early return shares count exit
        if (in.peek() == '"')  // [CHOSEN, not recovered] quoted branch written first
        {
            in.get();
            char c;  // [CHOSEN, not recovered] local name and declaration placement
            while (!in.eof() && (c = static_cast<char>(in.get())) != '"')  // [CHOSEN, not recovered] read and test within loop condition
                raw[count] += c;  // [CHOSEN, not recovered] operator spelling for single character append
            if (in.eof())  // [CHOSEN, not recovered] separate error test after loop
            {
                error = "no closing '\"'!";  // [CHOSEN, not recovered] assignment spelling for literal error
                return -1;
            }
            raw[count] = expanded[count];  // [CHOSEN, not recovered] assignment spelling, direction follows call operands
            if (count < expandFrom)  // [CHOSEN, not recovered] error branch written as direct test
            {
                std::stringstream message;  // [CHOSEN, not recovered] stream name and declaration placement
                message << "'\"' not allowed in arg " << count << "!";  // [CHOSEN, not recovered] retained message text and insertion chain
                error = message.str();  // [CHOSEN, not recovered] assignment spelling for formatted error
                return -1;
            }
        }
        else  // [CHOSEN, not recovered] unquoted branch written second
        {
            in >> raw[count];
            expanded[count] = raw[count];  // [CHOSEN, not recovered] assignment spelling for extracted argument
            if (count >= expandFrom && !exchangeVarsAndConsts(raw[count], expanded[count], error))  // [CHOSEN, not recovered] combined threshold and exchange tests
                return -1;
        }
    }
    return count;
}

 
bool Parser::calcBooleanExpr(const std::string& lhs, const std::string& op,
                             const std::string& rhs, bool& result, std::string& error)
{
    result = io::console_expr(lhs, op, rhs, error);
    return error.empty();
}

 
Parser* currentParser = 0;
int Parser::handleCommand(const std::string& line, std::string& result, AccessType access)
/* RECON: different 33:62231 */ {
    currentParser = this;
    std::string objectName, methodName, token, args[13], raw[13];
    std::istringstream input(line);
    input >> token;
    if (token.empty())
        return 1;
    if (m_currentLevel->m_returning)
        return 1;
    if (compareIgnoreCase(token.c_str(), "rem") == 0) return 1;
    if (compareIgnoreCase(token.c_str(), "beginRem") == 0)
    {
        if (m_depth == 0)
        {
            result = "\"beginRem\" not allowed on the highest level!";
            return 2;
        }
        if (m_currentLevel->m_remDepth >= 10)
        {
            result = "\"beginRem\" max depth has been reached!";
            return 2;
        }
        ++m_currentLevel->m_remDepth;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "endRem") == 0)
    {
        if (m_currentLevel->m_remDepth <= 0)
        {
            result = "Can not have a \"endRem\" without a \"beginRem\"!";
            return 2;
        }
        --m_currentLevel->m_remDepth;
        return 1;
    }
    if (m_currentLevel->m_remDepth > 0) return 1;
    if (m_currentLevel->m_ifOpen && !m_currentLevel->m_executing)
    {
        if (compareIgnoreCase(token.c_str(), "if") == 0)
        { ++m_currentLevel->m_noExecutionDepth; return 1; }
        if (compareIgnoreCase(token.c_str(), "elseIf") == 0 ||
            compareIgnoreCase(token.c_str(), "else") == 0 ||
            compareIgnoreCase(token.c_str(), "endIf") == 0)
        {
            if (m_currentLevel->m_noExecutionDepth > 0)
            { --m_currentLevel->m_noExecutionDepth; return 1; }
        }
        else
            return 1;
    }
    if (m_currentLevel->m_recordingLoop)
    {
        m_currentLevel->m_loopLines.push_back(line);
        if (compareIgnoreCase(token.c_str(), "while") == 0)
        { ++m_currentLevel->m_whileDepth; return 1; }
        if (compareIgnoreCase(token.c_str(), "endWhile") == 0)
        {
            if (m_currentLevel->m_whileDepth > 0)
            { --m_currentLevel->m_whileDepth; return 1; }
        }
        else
            return 1;
    }
    if (compareIgnoreCase(token.c_str(), "return") == 0)
    {
        if (m_depth == 0)
        {
            result = "\"return\" not allowed on the highest level!";
            return 2;
        }
        m_currentLevel->m_returning = true;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "quit") == 0 || compareIgnoreCase(token.c_str(), "exit") == 0)
    {
        if (m_exitCallBack) m_exitCallBack(m_exitCallBackData);
        result = "*** Game will exit! ***";
        return 0;
    }
    int expandFrom = 0;
    if (compareIgnoreCase(token.c_str(), "var") == 0 || compareIgnoreCase(token.c_str(), "const") == 0)
        expandFrom = 1;
    int count = getArgs(input, args, raw, 13, result,
                        expandFrom + static_cast<int>(m_currentLevel->m_recordingLoop) * 10);
    if (count < 0) return 2;
    bool echo = false;
    bool runScript = false;  // [CHOSEN, not recovered] flag for the invented dead call
    if (compareIgnoreCase(token.c_str(), "echo") == 0)
        echo = true;
    if (compareIgnoreCase(token.c_str(), "while") == 0)
    {
        if (m_depth == 0)
        {
            result = "\"while\" not allowed on the highest level!";
            return 2;
        }
        if (count == 0)
        {
            result = "\"while\" requires a expression!";
            return 2;
        }
        if (count > 3)
        {
            result = "Syntax error in boolean expression!";
            return 2;
        }
        m_currentLevel->m_lhs = raw[0];
        m_currentLevel->m_op = raw[1];
        m_currentLevel->m_rhs = raw[2];
        bool value;
        if (!calcBooleanExpr(m_currentLevel->m_lhs, m_currentLevel->m_op, m_currentLevel->m_rhs, value, result))
            return 2;
        m_currentLevel->m_loopLines.clear();
        m_currentLevel->m_recordingLoop = true;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "endWhile") == 0)
    {
        if (count > 0)
        {
            result = "\"endWhile\" takes no arguments!";
            return 2;
        }
        Level* level = m_currentLevel;
        if (!level->m_recordingLoop)
        {
            result = "Can not have a \"endWhile\" without a \"while\"!";
            return 2;
        }
        level->m_recordingLoop = false;
        level->m_loopLines.pop_back();  // [CHOSEN, not recovered] removal of last loop line guessed
        int remaining = 1000;
        while (remaining != 0)  // [CHOSEN, not recovered] form of the loop guessed
        {
            std::string lhs, op, rhs;
            if (!exchangeVarsAndConsts(level->m_lhs, lhs, result)) return 2;
            if (!exchangeVarsAndConsts(level->m_op, op, result)) return 2;
            if (!exchangeVarsAndConsts(level->m_rhs, rhs, result)) return 2;
            bool value;
            if (!calcBooleanExpr(lhs, op, rhs, value, result)) return 2;
            if (!value) break;
            std::list<std::string>::iterator it;
            incDepth();
            for (it = level->m_loopLines.begin(); it != level->m_loopLines.end(); ++it)
            {
                std::string ignored;
                handleCommand(*it + '\n', ignored, static_cast<AccessType>(2));
            }
            decDepth();
            --remaining;
        }
        if (remaining == 0)
        {
            result = "Number of loops in while loop exceeded 1000, breaking!!";
            return 2;
        }
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "var") == 0)
    {
        if (count != 1 && (count != 3 || raw[1] != "="))
        {
            result = "\"var\" syntax: (variableName [= initValue])!";
            return 2;
        }
        if (compareIgnoreCase(raw[0].c_str(), "v_", 2) != 0)
        {
            result = "The variable name must begin with \"v_\"!";
            return 2;
        }
        if (!addVariable(raw[0], args[2]))
        {
            std::stringstream message;
            message << "Variable redefinition \"" << raw[0] << "\"!";
            result = message.str();
            return 2;
        }
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "const") == 0)
    {
        if (count != 3 || raw[1] != "=")
        {
            result = "\"const\" syntax: (constName = value)!";
            return 2;
        }
        if (compareIgnoreCase(raw[0].c_str(), "c_", 2) != 0)
        {
            result = "The constant name must begin with \"c_\"!";
            return 2;
        }
        if (!addConstant(raw[0], args[2]))
        {
            std::stringstream message;
            message << "Constant redefinition \"" << raw[0] << "\"!";
            result = message.str();
            return 2;
        }
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "if") == 0)
    {
        if (m_depth == 0)
        {
            result = "\"if\" not allowed on the highest level!";
            return 2;
        }
        if (count == 0)
        {
            result = "\"if\" requires a expression!";
            return 2;
        }
        if (count > 3)
        {
            result = "Syntax error in boolean expression!";
            return 2;
        }
        bool value;
        if (!calcBooleanExpr(args[0], args[1], args[2], value, result))
            return 2;
        incDepth();
        m_currentLevel->m_executing = value;
        m_currentLevel->m_ifOpen = true;
        m_currentLevel->m_branchTaken = value;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "endIf") == 0)
    {
        if (count > 0)
        {
            result = "\"endIf\" takes no arguments!";
            return 2;
        }
        if (!m_currentLevel->m_ifOpen)
        {
            result = "Can not have an \"endIf\" without an \"if\"!";
            return 2;
        }
        decDepth();
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "else") == 0)
    {
        if (count > 0)
        {
            result = "\"else\" takes no arguments!";
            return 2;
        }
        if (!m_currentLevel->m_ifOpen)
        {
            result = "Can not have an \"else\" without an \"if\"!";
            return 2;
        }
        if (m_currentLevel->m_elseSeen)
        {
            result = "Can not have an \"else\" after an \"else\"!";
            return 2;
        }
        m_currentLevel->m_executing = !m_currentLevel->m_branchTaken;
        m_currentLevel->m_elseSeen = true;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "elseIf") == 0)
    {
        if (!m_currentLevel->m_ifOpen)
        {
            result = "Can not have an \"elseIf\" without an \"if\"!";
            return 2;
        }
        if (m_currentLevel->m_elseSeen)
        {
            result = "Can not have an \"elseIf\" after an \"else\"!";
            return 2;
        }
        if (count == 0)
        {
            result = "\"elseIf\" requires a expression!";
            return 2;
        }
        if (count > 3)
        {
            result = "Syntax error in boolean expression!";
            return 2;
        }
        if (m_currentLevel->m_branchTaken)
        {
            m_currentLevel->m_executing = false;
            return 1;
        }
        bool value;
        if (!calcBooleanExpr(args[0], args[1], args[2], value, result))
            return 2;
        m_currentLevel->m_executing = value;
        m_currentLevel->m_branchTaken = value;
        return 1;
    }
    if (compareIgnoreCase(token.c_str(), "v_", 2) == 0)
    {
        std::string error;
        if (!exchangeVarsAndConsts(token, result, error))
        {
            result = error;
            return 2;
        }
        if (args[0].empty()) return 0;
        if (count == 2 && args[0] == "=")
        {
            setVariable(token, args[1]);
            return 1;
        }
        result = "Wrong syntax!";
        return 2;
    }
    if (compareIgnoreCase(token.c_str(), "c_", 2) == 0)
    {
        if (count == 0)
        {
            std::string error;
            if (!exchangeVarsAndConsts(token, result, error))
            {
                result = error;
                return 2;
            }
            return 0;
        }
        result = "Wrong syntax!";
        return 2;
    }
    {  // [CHOSEN, not recovered] separate block for the tail guessed
    std::string::size_type dot = 0;
    while (token[dot] != '\0' && token[dot] != '.') ++dot;
    objectName = token.substr(0, dot);
    bool assign = false;
    std::string variable;
    for (int i = 0; i < count; ++i)
    {
        if (compareIgnoreCase(raw[i].c_str(), "->") == 0)
        {
            if (count < i + 2)
            {
                result = "A variable is required after \"->\"!";
                return 2;
            }
            if (count > i + 3)
            {
                result = "There can only be one variable after \"->\"!";
                return 2;
            }
            if (compareIgnoreCase(raw[i + 1].c_str(), "v_", 2) != 0)
            {
                result = "The variable after \"->\" must have a name that begins with \"v_\"!";
                return 2;
            }
            count = i;
            assign = true;
            variable = raw[i + 1];
            break;
        }
    }
    if (!echo)
    {
        if (token[dot] == '.')
        {
            ++dot;
            std::string::size_type start = dot;
            while (token[dot] != '\0') ++dot;
            methodName = token.substr(start, token.length());  // [CHOSEN, not recovered] length argument guessed
        }
        else
            methodName = "";
        Object* object;
        if (methodName.empty())
            object = manager->getObject(objectName.c_str(), 0);
        else
            object = manager->getObject(methodName.c_str(), objectName.c_str());
        if (object)
        {
            if (object->getFlags() & 1)
            {
                Object* property = manager->getObjectProperty(object->m_type);
                if (!property)
                {
                    result = "Method is not active (2)!";
                    return 2;
                }
                if (property->getFlags() & 1)
                {
                    result = "Do not support MethodObjectProperty yet!";
                    return 2;
                }
                void* receiver = property->getReturnObjectPtr(0);
                if (!object->applyConverter(receiver) && !receiver)
                {
                    result = "Method is not active (3)!";
                    return 2;
                }
                result = object->execute(args, count, receiver);
            }
            else
                result = object->execute(args, count, 0);
        }
    }
    if (runScript)  // [CHOSEN, not recovered] invented call, never taken
    {
        run(args[0], args[1], args[2], args[3], args[4], args[5], args[6], args[7], args[8], result);
    }
    if (echo)
    {
        result = "";
        for (int i = 0; i < count; ++i) result.append(args[i]);
        if (!assign) return 3;
    }
    if (assign)
    {
        if (!setVariable(variable, result)) addVariable(variable, result);
    }
    }
    return 0;
}

 
bool Parser::run(const std::string& fileName, const std::string& a1, const std::string& a2,
                 const std::string& a3, const std::string& a4, const std::string& a5,
                 const std::string& a6, const std::string& a7, const std::string& a8,
                 std::string& result)
{
    { char text[320]; }  // [CHOSEN, not recovered] stack space of a compiled-out statement
    io::File file;
    std::string path(fileName);
    if (fileName.find('.') == std::string::npos)
        path.assign(fileName + ".con");
    if (!file.open(path, static_cast<io::IFileSystem::FileMode>(2),
                   static_cast<io::IFileSystem::FileAccess>(0), 0))
    {
        result = "Could not open file: " + path + "!";
        return false;
    }
    const int size = file.getSize();
    if (size > 0)
    {
        char* buffer = new char[static_cast<unsigned int>(size) + 1];
        { char text[288]; char more[32]; }  // [CHOSEN, not recovered] stack space of a compiled-out statement
        const unsigned int read = file.read(buffer, static_cast<unsigned int>(size));
        if (read != static_cast<unsigned int>(size))
        {
             
            result = "Could not read file: " + path + "!";
            return false;
        }
        buffer[read] = '\0';
        const int savedDepth = m_depth;
        incDepth();
        const std::string savedScript(m_currentScript);
        const int savedLine = m_currentScriptLine;
        m_currentScript.assign(path);
        m_currentScriptLine = 0;
        int count;
        if (!a8.empty())
            count = 8;
        else if (!a7.empty())
            count = 7;
        else if (!a6.empty())
            count = 6;
        else if (!a5.empty())
            count = 5;
        else if (!a4.empty())
            count = 4;
        else if (!a3.empty())
            count = 3;
        else if (!a2.empty())
            count = 2;
        else if (!a1.empty())
            count = 1;
        else
            count = 0;
        std::stringstream number;
        number << count;
        addVariable("v_noArg", number.str());
        addVariable("v_arg1", a1);
        addVariable("v_arg2", a2);
        addVariable("v_arg3", a3);
        addVariable("v_arg4", a4);
        addVariable("v_arg5", a5);
        addVariable("v_arg6", a6);
        addVariable("v_arg7", a7);
        addVariable("v_arg8", a8);
        addVariable("v_result", "");
        char line[128];
        std::istringstream stream((std::string(buffer)));
        while (!stream.getline(line, 128).eof())
        {
            std::string command(line);
            std::string ignored;
            handleCommand(command, ignored, static_cast<AccessType>(2));
        }
        exchangeVariable("v_result", result);
        m_currentScript.assign(savedScript);
        m_currentScriptLine = savedLine;
        while (savedDepth < m_depth)
            decDepth();
        delete[] buffer;
    }
    g_ignoredString.clear();
    return true;
}

} } }
