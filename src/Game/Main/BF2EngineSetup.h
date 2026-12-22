#line 1 "Game/Main/BF2EngineSetup.h"
 
 

#ifndef BF2ENGINESETUP_H             
#define BF2ENGINESETUP_H

namespace dice {
namespace hfe {

class BF2Engine;

class BF2EngineSetup
{
public:
    explicit BF2EngineSetup(BF2Engine* engine);
    ~BF2EngineSetup();

     
     
    bool        initModules();
    bool        initLateModules();
     
     
     
     
    bool        shutdownModules();

    bool        initFileSystem();
    bool        initRenderer();
    bool        initConsole();
    bool        initNetwork();
     
    void        shutdownNetwork();
    bool        initAI();
    void        shutdownAI();

     
     
    bool initSwiff();                
                                     
    void shutdownSwiff();              

private:
    BF2Engine* m_engine;             
    void*      m_swiffPlayerDll;     
    int        m_unknown8;           
    bool       m_aiInitialised;      
                                     
};

}  
}  

#endif  
