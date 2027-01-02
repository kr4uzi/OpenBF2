/* RECON: partial 33:4538 */ #line 1 "IO/Console/InteractiveConsole.cpp"
#include <iostream>
#include "InteractiveConsole.h"
#include "BackendConsole.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace dice { namespace hfe { namespace console {

template <class T>
inline T max(T a, T b)
/* RECON: unverified */ {
    return a < b ? b : a;
}

 
InteractiveConsole::InteractiveConsole(::dice::hfe::console::Console* backend)
    : m_maxHistorySize(1024), m_maxCommandHistorySize(10), m_linesWritten(0),
      m_maxLineSize(77), m_currentLineLength(0), m_prompt("> "), m_scrollPageSize(8),
      m_autoComplLength(10000), m_autoComplNoDot(false), m_autoComplPresses(0),
      m_pendingExtendedKey(false), m_echoErrors(true), m_echo(true), m_console(backend)
{
    m_parser = backend->getParser();
    m_consoleActive = false;
    m_currentLineBuffer[0] = '\0';
}

 
 
InteractiveConsole::~InteractiveConsole()
{
    ::operator delete(m_console);
}

 
void InteractiveConsole::output(const std::string& text) // [CHOSEN, not recovered] existing parameter name and placement retained
{
    int position = -1; // [CHOSEN, not recovered] signed index type inferred
    char line[128]; // [CHOSEN, not recovered] capacity inferred from aligned stack slots
    do // [CHOSEN, not recovered] outer loop syntax inferred
    {
        ++position; // [CHOSEN, not recovered] prefix increment spelling inferred
        int length = 0; // [CHOSEN, not recovered] local scope and name inferred
        while (text[position] != '\0' && text[position] != '\n') // [CHOSEN, not recovered] direct string subscripting inferred
        {
            line[length] = text[position]; // [CHOSEN, not recovered] separate copy statement inferred
            ++length; // [CHOSEN, not recovered] separate prefix increment inferred
            ++position; // [CHOSEN, not recovered] separate prefix increment inferred
            if (length > m_maxLineSize) // [CHOSEN, not recovered] nested wrap check inferred
            {
                line[length] = '\0'; // [CHOSEN, not recovered] terminator literal spelling inferred
                if (m_lines.size() >= static_cast<unsigned int>(m_maxHistorySize)) // [CHOSEN, not recovered] explicit unsigned cast inferred
                {
                    m_lines.pop_front(); // [CHOSEN, not recovered] direct deque call inferred
                    m_lines.push_back(std::string(line)); // [CHOSEN, not recovered] explicit temporary construction inferred
                }
                else // [CHOSEN, not recovered] separate insertion branches inferred
                    m_lines.push_back(std::string(line)); // [CHOSEN, not recovered] explicit temporary construction inferred
                ++m_linesWritten; // [CHOSEN, not recovered] prefix increment spelling inferred
                length = 1; // [CHOSEN, not recovered] reset statement order inferred
                line[0] = ' '; // [CHOSEN, not recovered] space literal spelling inferred
            }
        }
        line[length] = '\0'; // [CHOSEN, not recovered] terminator literal spelling inferred
        if (length != 0) // [CHOSEN, not recovered] explicit nonzero comparison inferred
        {
            if (m_lines.size() >= static_cast<unsigned int>(m_maxHistorySize)) // [CHOSEN, not recovered] explicit unsigned cast inferred
            {
                m_lines.pop_front(); // [CHOSEN, not recovered] direct deque call inferred
                m_lines.push_back(std::string(line)); // [CHOSEN, not recovered] explicit temporary construction inferred
            }
            else // [CHOSEN, not recovered] separate insertion branches inferred
                m_lines.push_back(std::string(line)); // [CHOSEN, not recovered] explicit temporary construction inferred
            ++m_linesWritten; // [CHOSEN, not recovered] prefix increment spelling inferred
        }
    } while (text[position] != '\0'); // [CHOSEN, not recovered] trailing indexed test inferred
}

 
void InteractiveConsole::autoCompletion()
/* RECON: different 33:30592 */ {
    std::string token;
    std::istringstream input(m_currentLineBuffer);
    input >> token;
    std::string prefix, parts[5];
    int count = 0, position = 0;
    do
    {
        while (token[position] != '\0' && token[position] != '.')
        {
            parts[count] += token[position];
            ++position;
        }
        ++count;
        if (token[position] == '\0') break;
        if (count != 1) prefix.append(1, '.');
        ++position;
        prefix.append(parts[count - 1]);
    } while (count < 5);
    std::list<std::string> candidates;
    if (count == 0) return;
    if (count == 1)
    {
        const int common = m_console->autoComplete(parts[0].c_str(), 0, candidates);
        if (common > 0)
        {
            std::strncpy(m_currentLineBuffer, candidates.front().c_str(), common);
            m_currentLineBuffer[common] = '\0';
            m_currentLineLength = common;
        }
    }
    else if (count == 2)
    {
        const int common = m_console->autoComplete(parts[1].c_str(), parts[0].c_str(), candidates);
        if (common > 0)
        {
            char buffer[256];
            const int length = static_cast<int>(parts[0].size());
            std::strncpy(buffer, candidates.front().c_str(), common);
            buffer[common] = '\0';
            std::sprintf(m_currentLineBuffer, "%s.%s", parts[0].c_str(), buffer);
            m_currentLineLength = length + 1 + common;
        }
    }
    const int length = static_cast<int>(std::strlen(m_currentLineBuffer));
    if (m_autoComplLength == length) ++m_autoComplPresses;
    else m_autoComplPresses = 0;
    if (m_autoComplPresses == 1)
    {
        output(m_prompt + m_currentLineBuffer);
        for (std::list<std::string>::iterator it = candidates.begin(); it != candidates.end(); ++it)
        {
            std::string line(*it);
            if (!prefix.empty())
                line = prefix + '.' + line;
            output(line);
        }
    }
    m_autoComplLength = length;
}

 
void InteractiveConsole::executeLine(const std::string& text, std::string& result,
                                     bool echo, bool showResult, bool history,
                                     bool interactive, bool countLines)
{
    char buffer[128];
    std::string line;
    std::istringstream input(text);
    while (!input.getline(buffer, 128).eof())
    {
        line.assign(buffer);
        if (echo) output(std::string(m_prompt) += line);  // [CHOSEN, not recovered] append form of the expression guessed
        if (history && !line.empty() &&
            (m_commandHistory.size() == 0 ||
             m_commandHistory[m_commandHistory.size() - 1] != line))
        {
            if (m_commandHistory.size() >= static_cast<unsigned int>(m_maxCommandHistorySize))
            {
                m_commandHistory.pop_front();
                m_commandHistory.push_back(line);
            }
            else
                m_commandHistory.push_back(line);
        }
        if (!line.empty())
        {
            std::istringstream command(line);
            std::string token, value;
            command >> token;
            switch (m_console->executeLine(line, value))
            {
            case console::Console::Result:
                if (showResult) output(value);
                break;
            case console::Console::Silent:
                break;
            case console::Console::Error:
                if (!interactive && m_echoErrors)
                {
                    std::stringstream message;
                    message << "Error " << m_parser->m_currentScript << " (" << m_parser->m_currentScriptLine << "): " << line;
                    output(message.str());
                    output(std::string("Error ") + m_parser->m_currentScript + ": " + value);
                }
                else if (showResult)
                    output(std::string("Error: ") + value);
                break;
            case console::Console::Echo:
                if (!interactive && m_echo)
                    output(std::string("Echo: ") + value);
                else if (showResult)
                    output(std::string("Echo: ") + value);
                break;
            }
            if (countLines) ++m_parser->m_currentScriptLine;
            result.append(value);
        }
    }
}

 
void InteractiveConsole::executeLines(const std::list<std::string>& lines,
                                     std::list<std::string>& results, bool echo, bool errors, bool history)
{
    std::list<std::string>::const_iterator it;
    for (it = lines.begin(); it != lines.end(); ++it)
    {
        std::string result;
        executeLine(*it + "\n", result, echo, errors, history, false, false);
        results.insert(results.end(), result);
    }
}

 
void InteractiveConsole::updateAsciiKey(char key)
{
    if (key == '\r')
    {
        m_currentLineBuffer[m_currentLineLength] = '\n';
        m_currentLineBuffer[m_currentLineLength + 1] = '\0';
        std::string result;
        executeLine(std::string(m_currentLineBuffer), result, true, true, true, true, false);
        m_currentLineBuffer[0] = '\0';
        m_currentLineLength = 0;
    }
    else if (key == '\b')
    {
        if (m_currentLineLength > 0)
            m_currentLineBuffer[--m_currentLineLength] = '\0';
    }
    else if (key == '\x7f')
    {
        m_currentLineBuffer[0] = '\0';
        m_currentLineLength = 0;
    }
    else if (key == '\t')
        autoCompletion();
    else if (key == '\x10' || key == '\x0e')
    {
        int size = static_cast<int>(m_commandHistory.size());
        if (size != 0)
        {
            m_historyCursor += key == '\x10' ? -1 : 1;
            if (m_historyCursor < 0)
                m_historyCursor = size - 1;
            if (m_historyCursor >= size)
                m_historyCursor = 0;
            size = static_cast<int>(m_commandHistory[m_historyCursor].size());
            std::strcpy(m_currentLineBuffer, m_commandHistory[m_historyCursor].c_str());
            m_currentLineLength = size;
        }
    }
    else if (key == '\x02' || key == '\x06')
    {
        const unsigned int pages = static_cast<unsigned int>(m_lines.size()) /
                                   static_cast<unsigned int>(m_scrollPageSize);
        if (pages != 0)
        {
            m_scrollPage += key == '\x02' ? 1 : -1;
            if (m_scrollPage < 0)
                m_scrollPage = 0;
            if (m_scrollPage >= static_cast<int>(pages))
                m_scrollPage = static_cast<int>(pages) - 1;
        }
    }
    else if (key != '\0' && m_currentLineLength < m_maxLineSize)
    {
        m_currentLineBuffer[m_currentLineLength++] = key;
        m_currentLineBuffer[m_currentLineLength] = '\0';
    }
    m_historyCursor = (key == '\x10' || key == '\x0e') * m_historyCursor;
    m_scrollPage = (key == '\x02' || key == '\x06') * m_scrollPage;
}

 
void InteractiveConsole::updateGameInput(const io::GameInput&) {}
void InteractiveConsole::updateKeyMacros(const io::GameInput&) {}

 
void InteractiveConsole::getLines(int requested, std::vector<std::string>& out) const
{
    int start = 0;
    int lines = static_cast<int>(m_lines.size());
    int count = lines;
    std::string current(m_prompt);
    if (lines > requested - 1)
    {
        count = requested - 1;
        start = lines - count - m_scrollPage * m_scrollPageSize;
        if (start < 0)
            start = 0;
    }
    if (m_scrollPage != 0)
        --count;
    for (int i = 0; i < count; ++i)
        out.push_back(m_lines[start + i]);
    if (m_scrollPage != 0)
        out.push_back("++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++");
    current.append(m_currentLineBuffer);
    out.push_back(current);
}

 
void InteractiveConsole::setPrompt(const std::string& prompt)
{
    m_prompt = prompt + " ";
}

 
bool InteractiveConsole::bindKeyToConsoleScript(int key, const std::string& script)
{
    if (static_cast<unsigned int>(key) - 1 < 12)
    {
        std::string* binding = &m_keyBindings[key - 1];
        binding->assign(script);
        return true;
    }
    return false;
}

 
void InteractiveConsole::update(char key, std::string& current, std::vector<std::string>& out)
{
    if (m_pendingExtendedKey)
    {
        if (key == 'H') key = '\x10';
        if (key == 'P') key = '\x0e';
        m_pendingExtendedKey = false;
    }
    if (static_cast<unsigned char>(key) == 0xe0)
        m_pendingExtendedKey = true;
    else
    {
        updateAsciiKey(key);
        current.assign(m_currentLineBuffer);
        int start = static_cast<int>(m_lines.size()) - m_linesWritten;
        for (unsigned int i = max(0, start); i < m_lines.size(); ++i)
            out.push_back(m_lines[i]);
        m_linesWritten = 0;
    }
}

 
void InteractiveConsole::setMaxHistorySize(int size)
{
    m_maxHistorySize = size;
    while (m_lines.size() > static_cast<unsigned int>(m_maxHistorySize))
        m_lines.pop_front();
}

 
void InteractiveConsole::setMaxCommandHistorySize(int size)
{
    m_maxCommandHistorySize = size;
    while (m_commandHistory.size() > static_cast<unsigned int>(m_maxHistorySize))
        m_commandHistory.pop_front();
}

 
bool InteractiveConsole::run(const std::string& file, const std::string& a1, const std::string& a2,
                             const std::string& a3, const std::string& a4, const std::string& a5,
                             const std::string& a6, const std::string& a7, const std::string& a8,
                             std::string& result)
{
    return m_parser->run(file, a1, a2, a3, a4, a5, a6, a7, a8, result);
}
void InteractiveConsole::setExitCallBack(void (*fn)(void*), void* data)
{
    Parser* parser = m_parser;
    parser->m_exitCallBack = fn;
    parser->m_exitCallBackData = data;
}
bool InteractiveConsole::addVariable(const std::string& name, const std::string& value)
{
    return m_parser->addVariable(name, value);
}
bool InteractiveConsole::addConstant(const std::string& name, const std::string& value)
{
    return m_parser->addConstant(name, value);
}
std::string InteractiveConsole::listVariables(const std::string& filter)
{
    return m_parser->listVariables(filter);
}
std::string InteractiveConsole::listConstants(const std::string& filter)
{
    return m_parser->listConstants(filter);
}
void InteractiveConsole::setEchoErrors(bool value) { m_echoErrors = value; }
bool InteractiveConsole::getEchoErrors() const { return m_echoErrors; }
void InteractiveConsole::setEcho(bool value) { m_echo = value; }
bool InteractiveConsole::getEcho() const { return m_echo; }
void InteractiveConsole::setMaxLineSize(int value) { m_maxLineSize = value; }
int InteractiveConsole::getMaxLineSize() const { return m_maxLineSize; }
int InteractiveConsole::getMaxHistorySize() const { return m_maxHistorySize; }
int InteractiveConsole::getMaxCommandHistorySize() const { return m_maxCommandHistorySize; }

} } }
