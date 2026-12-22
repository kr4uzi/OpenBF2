/* RECON: partial */ #line 1 "Game/Main/Demo.h"
 
 
 
 

#ifndef GAME_MAIN_DEMO_H             
#define GAME_MAIN_DEMO_H

#include "../IEventListener.h"       
#include <string>

namespace dice {
namespace hfe {

class IGame;                         
class IGameClient;                   
class BF2Render;
class BF2Console;                    
class TickCalculator;
class DemoRecorder;                  
class DemoConfig;                    
struct TimeDemoStats;                

namespace io { class PlayerInput; class IStream; }

 
class Demo : public IEventListener
{
public:
    Demo();
    ~Demo();                                                     

     
    bool playDemo(IGameClient*, const DemoConfig&);              
    bool playDemo(IGameClient*, const std::string& configFile);  
    void recordDemo(IGame*, const std::string& name, BF2Console*);
    void stop(IGame*);
    void killDemoRecorder();

     
    void   beginMainLoop(BF2Render*, BF2Console*);               
    double overridePreferredFrameTime(double);                   
    bool   allowLockFps() const;                                 
    bool   overrideAdvanceTime();                                
    void   updateTicks(float* timeStep, int* tickCount,          
                       int* playbackTicks, float* playbackStep,  
                       const TickCalculator* engineCalc);
    void   handlePlayerInput(int simulationRate);                
    bool   endMainLoop(BF2Render*, bool quit);                   
                                                                 

     
    void addPlayerInput(const io::PlayerInput&);
    void visualUpdate(float, float, float, int);                 
    bool allowRendering() const;                                 
    DemoRecorder* recorder() const /* RECON: unverified */ { return demoRecorder; }      
    io::IStream* openFileForWriting(const char*);                  

     
     
    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*);

     
     
    friend class BF2Engine;
    friend class GameClient;           

private:
     
     
    TickCalculator* tickCalculator;      
    DemoRecorder*   demoRecorder;        
    TimeDemoStats*  timeDemoStats;       
    bool            isPlayback;          
                                         
};

}  
}  

#endif  
