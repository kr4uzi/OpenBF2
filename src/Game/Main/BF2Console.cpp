/* RECON: partial 33:1024 */ #line 1 "Game/Main/BF2Console.cpp"
 

#include "BF2Console.h"

#include "../../IO/Console/Console.h"     
#include "../../Core/StringUtil.h"        

#include <cstring>                        

#include "../../Core/ConsoleObjects.h"     
namespace dice {
namespace hfe {

class IBase;
static inline ConsoleObjects* consoleObjects() /* RECON: unverified */ { return mainConsoleObjects; }

struct ConsoleObjectRegistry
{
    int                        header;
    std::list<ConsoleObject*>  objects;
};

static inline const ConsoleObjectRegistry& consoleRegistry()
/* RECON: unverified */ {
    return *reinterpret_cast<const ConsoleObjectRegistry*>(&consoleObjects()->getConsoleObjects());
}

 
 
char consoleCharBuffer[256];                                  
int  consoleCharCount = 0;                                    
int  consoleCharRead  = 0;                                    
int  consoleCharWrite = 0;                                    

 
 
BF2Console::BF2Console()
    : m_consoleActive(false)                                  
{
     
}

 
 
 
 
BF2Console::~BF2Console()
{
}

 
void BF2Console::outputToConsole(const std::string& text)
{
    io::mainConsole->output(text);                            
}

 
 
const std::string& BF2Console::getWorkingFile()
{
    return io::mainConsole->getWorkingFile();                 
}

 
 
void BF2Console::runConsoleCommand(const std::string& command)
/* RECON: different 33:68068 */ {
    if (command.empty())                                      
        return;                                               
    int access = io::mainConsole->getAccess();                
    io::mainConsole->setAccess(1);                            
    std::string line(command);
    line.append("\n", strlen("\n"));                          
                                                              
    io::mainConsole->executeLine(line, io::Console::ignoredString_,       
                                 false, false, false, false, false);      
                                                              
    io::mainConsole->setAccess(access);                       
}

 
 
 
void BF2Console::runConsoleFile(const std::string& filePath)
/* RECON: unverified 33:53547 */ {
    int access = io::mainConsole->getAccess();
    io::mainConsole->setAccess(1);
     
     
     
    if (filePath.find(".con") == std::string::npos)           
    {
        io::mainConsole->run(filePath + ".con", "", "", "", "", "", "", "", "",
                             io::Console::ignoredString_);    
    }
    else
    {
        io::mainConsole->run(filePath, "", "", "", "", "", "", "", "",
                             io::Console::ignoredString_);    
    }
    io::mainConsole->setAccess(access);                       
}

 
void BF2Console::registerConsoleObjects(std::list<ConsoleObject*>& objects)
/* RECON: different 33:66821 */ {
    consoleObjects()->registerConsoleObjects(objects);        
}

 
 
 
std::list<std::string>& BF2Console::getConsoleCommands(const std::string& command)
{
    m_commands.clear();
    const ConsoleObjectRegistry& reg = consoleRegistry();
    for (std::list<ConsoleObject*>::const_iterator it = reg.objects.begin(); it != reg.objects.end(); ++it)
    {
        ConsoleObject* co = *it;                              
         
         
        if (compareIgnoreCase(co->getObjectName(), command.c_str()) == 0
            && co->isActive())
        {
             
             
            m_commands.push_front(co->getFunctionName());
        }
    }
    return m_commands;
}

 
 
 
std::list<std::string>& BF2Console::getVoidConsoleCommands(const std::string& command)
{
    m_commands.clear();
    const ConsoleObjectRegistry& reg = consoleRegistry();
    for (std::list<ConsoleObject*>::const_iterator it = reg.objects.begin(); it != reg.objects.end(); ++it)
    {
        ConsoleObject* co = *it;
        if (compareIgnoreCase(co->getObjectName(), command.c_str()) == 0
            && compareIgnoreCase(co->getReturnType(), "Void") == 0          
            && co->getMaxNoArgs() == 0
            && co->isActive())
        {
            m_commands.push_front(co->getFunctionName());
        }
    }
    return m_commands;
}

 
 
 
void BF2Console::updateConsole()
/* RECON: different 33:36686 */ {
    if (!m_consoleActive)                                     
        return;

    for (;;)
    {
        int readIdx = consoleCharRead;
        int count   = consoleCharCount;                       
                                                              
                                                              
        unsigned char ch;
         
         
        if (count == 0 && readIdx == consoleCharWrite)
        {
            ch = 0;
        }
        else
        {
            if (readIdx > 255)                                
            {                                                 
                readIdx = 0;                                  
                consoleCharRead = 0;                          
            }
            ch = static_cast<unsigned char>(consoleCharBuffer[readIdx]);
            consoleCharRead = readIdx + 1;
            int c = count - 1;                                
            if (c < 0)                                        
                c = 0;
            consoleCharCount = c;                             
        }
        if (ch == 0)                                          
            return;                                           
        if (ch == 0xA7)                                       
            continue;                                         
        io::mainConsole->updateAsciiKey((char)ch);            
                                                              
    }
}

 
 
 
 
 
void BF2Console::setConsoleActive(bool active)
{
    m_consoleActive = active;                                 
    io::mainConsole->setConsoleActive(active);                
}

}  
}  
