#line 1 "Game/Main/BF2.h"
 
 

#ifndef BF2_H                        
#define BF2_H

#include <string>

namespace dice {
namespace hfe {

class BF2Engine;

class BF2
{
public:
    BF2();
    ~BF2();

     
     
    bool init(const std::string& commandLine);

     
    void shutdown();

     
    bool run();

    void startDemo(const std::string& demoName);

     
     
     
    void handleInGameWinMessages();

private:
    BF2Engine* m_engine;             
};

#if !DEDICATED
 
 
 
extern char consoleCharBuffer[256];
extern int  consoleCharCount, consoleCharRead, consoleCharWrite;
#endif
 
#if (defined(_WIN32) || (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))) && !DEDICATED
extern char menuKeyBuffer[256];
extern int  menuKeyCount, menuKeyRead, menuKeyWrite;
#endif

}  
}  

#endif  
