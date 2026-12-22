/* RECON: partial */ #line 1 "Game/Main/BF2Console.h"
 
 
 

#ifndef GAME_MAIN_BF2CONSOLE_H       
#define GAME_MAIN_BF2CONSOLE_H

#include <list>
#include <string>

namespace dice {
namespace hfe {

class ConsoleObject;

 
 
extern char consoleCharBuffer[256];            
extern int  consoleCharCount;                  
extern int  consoleCharRead;                   
extern int  consoleCharWrite;                  

class BF2Console
{
public:
    BF2Console();
    ~BF2Console();                                          
                                                            
                                                            
                                                            

    void outputToConsole(const std::string&);               
    const std::string& getWorkingFile();                    
                                                            
    void runConsoleCommand(const std::string&);             
    void runConsoleFile(const std::string&);                

    void registerConsoleObjects(std::list<ConsoleObject*>&);   

     
     
     
    std::list<std::string>& getConsoleCommands(const std::string&);
    std::list<std::string>& getVoidConsoleCommands(const std::string&);

     
     
     
     
    void updateConsole();
     
     
     
    bool getConsoleActive() const /* RECON: unverified */ { return m_consoleActive; }
    void setConsoleActive(bool);                            
                                                            

private:
     
      bool                   m_consoleActive;     
                                                            
                                                            
      std::list<std::string> m_commands;          
                                                            
};

}  
}  

#endif  
