#line 1 "IO/Console/InteractiveConsole.h"
 
#ifndef IO_CONSOLE_INTERACTIVECONSOLE_H
#define IO_CONSOLE_INTERACTIVECONSOLE_H

#include "Console.h"
#include "Parser.h"

namespace dice { namespace hfe { namespace console {
class Console;

 
 
class InteractiveConsole : public io::Console
{
public:
    explicit InteractiveConsole(::dice::hfe::console::Console*);
    ~InteractiveConsole() ;
    void output(const std::string&) ;
    void autoCompletion();
    void executeLine(const std::string&, std::string&, bool, bool, bool, bool, bool) ;
    void executeLines(const std::list<std::string>&, std::list<std::string>&, bool, bool, bool) ;
    void updateAsciiKey(char) ;
    void updateGameInput(const io::GameInput&) ;
    void updateKeyMacros(const io::GameInput&) ;
    void getLines(int, std::vector<std::string>&) const ;
    void setPrompt(const std::string&);
    bool bindKeyToConsoleScript(int, const std::string&) ;
    void update(char, std::string&, std::vector<std::string>&) ;
    void setMaxHistorySize(int) ;
    void setMaxCommandHistorySize(int) ;

    bool run(const std::string&, const std::string&, const std::string&, const std::string&,
             const std::string&, const std::string&, const std::string&, const std::string&,
             const std::string&, std::string&) ;
    void setExitCallBack(void (*)(void*), void*) ;
    bool addVariable(const std::string&, const std::string&) ;
    bool addConstant(const std::string&, const std::string&) ;
    std::string listVariables(const std::string&) ;
    std::string listConstants(const std::string&) ;
    void setEchoErrors(bool) ;
    bool getEchoErrors() const ;
    void setEcho(bool) ;
    bool getEcho() const ;
    void setMaxLineSize(int) ;
    int getMaxLineSize() const ;
    int getMaxHistorySize() const ;
    int getMaxCommandHistorySize() const ;

private:
    std::deque<std::string> m_lines;           
    int m_maxHistorySize;                     
    std::deque<std::string> m_commandHistory;  
    int m_maxCommandHistorySize;              
    int m_linesWritten;                       
    char m_currentLineBuffer[256];            
    int m_maxLineSize, m_currentLineLength;    
    std::string m_prompt;                     
    int m_scrollPageSize, m_scrollPage, m_historyCursor;  
    std::string m_keyBindings[12];            
    int m_autoComplLength;                    
    bool m_autoComplNoDot;                    
    int m_autoComplPresses;                   
    bool m_pendingExtendedKey, m_echoErrors, m_echo;  
    ::dice::hfe::console::Console* m_console;  
    Parser* m_parser;                        
};

} } }
#endif
