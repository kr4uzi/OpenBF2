#line 1 "Game/Main/BF2Log.h"
 
 
 
 

#ifndef GAME_MAIN_BF2LOG_H           
#define GAME_MAIN_BF2LOG_H

#include <string>

#include "../../Core/Debug.h"        

namespace dice {
namespace hfe {

namespace io { class File; }         

class BF2Log
{
public:
    BF2Log();
    virtual ~BF2Log();                                           

     
     
    virtual bool initDebugCallback();

     
     
     
    bool initLogFiles(const std::string& baseName);

     
    bool getDebugCallbackDisabled() const;                       
    void setDebugCallbackDisabled(bool);                         
    bool getDoNotDisplayErrorWindow() const;                     
    void setDoNotDisplayErrorWindow(bool);
    bool getExitInsteadOfErrorWindow() const;                    
    void setExitInsteadOfErrorWindow(bool);                      
                                                                 
    bool getDebugOutputOnlyToFile() const;                       
    void setDebugOutputOnlyToFile(bool);

     
     
     
     
    void renameAndReOpenPureLog(const std::string&, const std::string&);

     
    void addPureLogEntry(const std::string&);                    
    void addLogEntry(DebugType, const std::string&);             
                                                                 
                                                                 
    void displayErrorWindow(const std::string&, DebugType);

     
     
    void flushWrite();

    void setLogInsteadOfAssert(bool, const std::string&);

     
     
    static void debugCallback(DebugType type,
                              const std::string& module, const std::string& file,
                              int line,
                              const std::string& func, const std::string& text,
                              const std::string& fullFileName,
                              void* data);

private:
    bool        m_debugCallbackDisabled;     
    bool        m_doNotDisplayErrorWindow;   
    bool        m_exitInsteadOfErrorWindow;  
    bool        m_debugOutputOnlyToFile;     
    std::string m_logFileName;               
    std::string m_string0C;                  
     
    std::string m_logName;                   
    std::string m_pureLogName;               
    io::File*   m_logFile;                   
    io::File*   m_pureLogFile;               
};

}  
}  

#endif  
