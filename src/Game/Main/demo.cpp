/* RECON: partial 33:1069 */ #line 1 "Game/Main/demo.cpp"
 
 
 
 

#include "Demo.h"
#include "BF2Console.h"                      
#include "../IGame.h"                        
#include "../IGameClient.h"
#include "../Utility/Vars.h"
#include "../DemoRecorder/DemoConfig.h"
#include "../DemoRecorder/DemoRecorder.h"
#include "../../Core/System.h"               
#include "../../Core/StringUtil.h"           
#include "../../IO/TickCalculator.h"
#include "../../Scene/Object/PlayerManager.h"   
#include "../../IO/File/FileManager.h"       
#include "../../Core/IProfilerClient.h"      
#include <sstream>                           
#include <list>
#include <string>

namespace dice {
namespace hfe {

 
namespace WorldPref { int getTickCount(); }                  

 
 
 
 
namespace world {
extern PlayerManager* playerManager;    
}

 
 
struct TimeDemoStats
{
    int               frameCount;        
    double            totalTime;         
    double            shortestTime;      
    int               shortestFrame;     
    double            longestTime;       
    int               longestFrame;      
    std::list<double> frameTimes;        
    double            frameStartTime;    
};

 
namespace {
     
     
    float* g_demo_useSlomoCam = Vars::getFloat("demo-slomo-cam", 0);
}
 
 
static bool g_hudFrameSeen = false;                                      


Demo::Demo()
{
    tickCalculator = 0;
    demoRecorder   = 0;
    timeDemoStats  = 0;
    isPlayback     = false;
}

Demo::~Demo()                                    
/* RECON: different 33:15324 33:64289 */ {
    killDemoRecorder();                          
}

bool Demo::playDemo(IGameClient* client, const DemoConfig& config)
/* RECON: different 33:55435 */ {
    killDemoRecorder();
    tickCalculator = new TickCalculator(10, 30.0f);          
    demoRecorder   = new DemoRecorder(config);               
    if (!demoRecorder)                                       
        return false;
    if (!demoRecorder->renderMode)                           
    {
        killDemoRecorder();
        return false;
    }
    if (demoRecorder->demoConfig.timeDemo)                   
    {
        timeDemoStats = new TimeDemoStats;                   
        timeDemoStats->frameCount     = -10;                 
        timeDemoStats->totalTime      = 0.0;
        timeDemoStats->shortestTime   = 1.7976931348623157e308;      
        timeDemoStats->shortestFrame  = 0;
        timeDemoStats->longestTime    = -1.0;                
        timeDemoStats->longestFrame   = 0;
        timeDemoStats->frameStartTime = 0.0;
    }
    isPlayback = true;                                       
     
    return client->playDemo(demoRecorder);
}

bool Demo::playDemo(IGameClient* client, const std::string& configFile)
{
    DemoConfig cfg;
    if (!loadDemoConfig(&cfg, configFile))
        return false;
    return playDemo(client, cfg);
}

void Demo::recordDemo(IGame* game_, const std::string& name, BF2Console* console)
/* RECON: different 33:32847 */ {
    if (demoRecorder)
    {
        console->outputToConsole("already recording\n");     
        return;
    }
    DemoConfig cfg;
    cfg.demoMode = DemoConfig::RECORD;                       
    cfg.demoFile = getFixPathDelimiters(name, '/');          
    std::string base = cfg.demoFile;
    if (extractFileExt(name).empty())                        
    {
        base = "Demos/" + cfg.demoFile;                      
        cfg.demoFile = base + ".bf2demo";
    }
    if (world::playerManager->getLocalHumanPlayer())         
    {
        cfg.cameraFile = base + "-def.bf2cam";               
        cfg.cameraMode = DemoConfig::CAMERA_RECORD;          
    }
    tickCalculator = new TickCalculator(10, 30.0f);
    demoRecorder   = new DemoRecorder(cfg);
    if (!demoRecorder)
        return;
    if (!demoRecorder->renderMode)
    {
        killDemoRecorder();
        return;
    }
    game_->recordDemo(demoRecorder);                         
     
}

void Demo::stop(IGame* game_)
/* RECON: different 33:39351 */ {
    if (!demoRecorder)
        return;
    if (!isPlayback)                                         
    {
        game_->stopRecording();                              
        demoRecorder->writeEndOfStream(WorldPref::getTickCount());
    }
    killDemoRecorder();                                      
}

void Demo::addPlayerInput(const io::PlayerInput& input)
{
    if (demoRecorder)
        demoRecorder->addPlayerInput(input);                 
}

void Demo::beginMainLoop(BF2Render* render, BF2Console* console)
/* RECON: different 33:40732 */ {
    if (!demoRecorder)
        return;
    if (demoRecorder->startRenderMovie())
    {
         
         
        (void)render;
        console->setConsoleActive(false);
    }
    if (!demoRecorder || !timeDemoStats)                     
        return;
    timeDemoStats->frameStartTime = g_system->getWallClockTime();
    int stopFrame = demoRecorder->demoConfig.vtuneFrame;     
    if (stopFrame < 0)                                       
        return;
    if (timeDemoStats->frameCount != stopFrame)
        return;
    if (demoRecorder->demoConfig.vtuneRendering)             
        demoRecorder->byte84 = true;                         
                                                             
    else
        profilerClient->pauseVTune(false);                   
}

bool Demo::endMainLoop(BF2Render* render, bool quit)         
/* RECON: different 33:35239 */ {
    if (!demoRecorder)
        return false;
    if (timeDemoStats)
    {
        int stopFrame = demoRecorder->demoConfig.vtuneFrame;
        if (stopFrame >= 0 && timeDemoStats->frameCount == stopFrame)    
        {
            if (demoRecorder->demoConfig.vtuneRendering)     
                demoRecorder->byte84 = false;                
            else
                profilerClient->pauseVTune(false);           
        }
        if (timeDemoStats->frameCount >= 0)                  
        {
            double ft = g_system->getWallClockTime() - timeDemoStats->frameStartTime;    
            timeDemoStats->totalTime += ft;
            if (timeDemoStats->shortestTime > ft)            
            {
                timeDemoStats->shortestTime  = ft;
                timeDemoStats->shortestFrame = timeDemoStats->frameCount;
            }
            if (ft > timeDemoStats->longestTime)
            {
                timeDemoStats->longestTime  = ft;
                timeDemoStats->longestFrame = timeDemoStats->frameCount;
            }
            timeDemoStats->frameTimes.insert(timeDemoStats->frameTimes.end(), ft);
        }
        if (g_hudFrameSeen)                                  
            ++timeDemoStats->frameCount;
    }
    if (demoRecorder->quit())                                
    {
         
         
        (void)render;
        quit = true;
    }
    if (quit)
    {
        if (demoRecorder && timeDemoStats)                   
        {
            g_system->getWallClockTime();                    
                                                             
            double avg = timeDemoStats->totalTime / timeDemoStats->frameCount;   

            std::ostringstream report;                       
                                                             
            report << std::endl;                             
            report << "------------------------------------------------------------------------------" << std::endl;
            report << "T I M E D E M O - R E P O R T" << std::endl;          
            report << "------------------------------------------------------------------------------" << std::endl;
            report << "Demo: "   << demoRecorder->demoConfig.demoFile   << std::endl;
            report << "Camera: " << demoRecorder->demoConfig.cameraFile << std::endl;
            report << "Target Frame Rate: " << demoRecorder->demoConfig.renderFps << std::endl;
            report << "Resolution: " << demoRecorder->demoConfig.renderWidth
                   << "x"            << demoRecorder->demoConfig.renderHeight << std::endl;
            report << "Field of View: " << demoRecorder->demoConfig.renderFieldOfView << std::endl;  
            report << "-" << std::endl;
            report << "Total Frame Time: " << timeDemoStats->totalTime << " seconds" << std::endl;
            report << "Number of Frames: " << timeDemoStats->frameCount << std::endl;
            report << "Average Frame Rate: " << 1.0 / avg << std::endl;      
            report << "Average Frame Time: " << avg << std::endl;
            report << "Shortest Frame Time: " << timeDemoStats->shortestTime
                   << " (frame #" << timeDemoStats->shortestFrame << ")" << std::endl;
            report << "Longest Frame Time: " << timeDemoStats->longestTime
                   << " (frame #" << timeDemoStats->longestFrame << ")" << std::endl;
            report << "------------------------------------------------------------------------------" << std::endl;

            if (io::IStream* f = openFileForWriting("timedemo_report.txt"))
            {
                std::string s = report.str();
                f->write(s.c_str(), (unsigned int)s.length());  
                f->release();                                   
            }
            if (io::IStream* f = openFileForWriting("timedemo_frametimes.csv"))
            {
                {
                    std::ostringstream head;
                    head << "frameId;frameTime;frameRate;" << std::endl;     
                    std::string s = head.str();
                    f->write(s.c_str(), (unsigned int)s.length());
                }
                int frameId = 0;
                for (std::list<double>::iterator it = timeDemoStats->frameTimes.begin();
                     it != timeDemoStats->frameTimes.end(); ++it)
                {
                    std::ostringstream line;                 
                    line << frameId++ << ";" << *it << ";" << 1.0 / *it;
                    line << std::endl;
                    std::string s = line.str();
                    f->write(s.c_str(), (unsigned int)s.length());
                }
                f->release();
            }
        }
        killDemoRecorder();
    }
    return quit;
}

void Demo::visualUpdate(float a, float b, float c, int useSlomo)
/* RECON: different 33:47772 */ {
    if (demoRecorder
        && (demoRecorder->isRenderingToFile()
            || (demoRecorder && demoRecorder->isOpenForPlayback())))     
    {
        if (*g_demo_useSlomoCam <= 0.0f || !useSlomo)
            a = b;
        demoRecorder->demoVisualUpdate(a, c);
    }
}

void Demo::updateTicks(float* timeStep, int* tickCount, int* playbackTicks, float* playbackStep,
                       const TickCalculator* engineCalc)
/* RECON: unverified 33:57624 */ {
    if (!demoRecorder)
        return;
    bool renderingSound = demoRecorder->isRenderingSound();  
    double now = g_system->getWallClockTime();
    int ownTicks = tickCalculator->compute(now);             
    if (renderingSound)
    {
        *tickCount = 1;
        *timeStep  = 0.033333335f;                           
    }
    int t = *tickCount;                                      
    if (t > engineCalc->maxTicksPerFrame)                    
    {
        *tickCount = 1;                                      
        t = 1;
    }
    demoRecorder->updateTicks(t);
    if (demoRecorder->isOpenForPlayback())
    {
        *playbackTicks = ownTicks;
        *playbackStep  = tickCalculator->tickLength;
    }
}

void Demo::handlePlayerInput(int simulationRate)
/* RECON: different 33:17308 */ {
    if (!demoRecorder)
        return;
    if (demoRecorder->isRenderingToFile()
        || demoRecorder->isRenderingSound()
        || demoRecorder->isOpenForPlayback())
    {
        float t = tickCalculator->tickLength;
        if (*g_demo_useSlomoCam > 0.0f && simulationRate > 0)    
            t = t * (float(simulationRate) / 100.0f);        
        demoRecorder->handlePlayerInput(t);                  
    }
}

bool Demo::allowRendering() const
/* RECON: different 33:41143 */ {
    return !demoRecorder || !demoRecorder->isRenderingSound();
}

bool Demo::allowLockFps() const
/* RECON: different 33:49949 */ {
    return !demoRecorder
        || (!demoRecorder->isRenderingToFile()
            && !demoRecorder->demoConfig.timeDemo);          
}

double Demo::overridePreferredFrameTime(double preferred)    
/* RECON: unverified 33:31756 */ {
    if (!demoRecorder || !demoRecorder->isRenderingSound())
        return preferred;                                    
    game->setSimulationRate(100);                            
    return 0.03333333333333333;                              
}

bool Demo::overrideAdvanceTime()
/* RECON: unverified 33:30530 */ {
    if (!demoRecorder)
        return false;
    if (demoRecorder->isRenderingToFile()
        || demoRecorder->demoConfig.timeDemo)                
    {
        g_system->advanceExactTime(1000000u / (unsigned)demoRecorder->demoConfig.renderFps);
                                                             
        return true;
    }
    if (demoRecorder->isRenderingSound())
    {
        g_system->advanceExactTime(0x8235u);                 
        return true;
    }
    return false;
}

void Demo::killDemoRecorder()
{
    if (demoRecorder)
        delete demoRecorder;                                 
    demoRecorder = 0;
    delete timeDemoStats;                                    
    timeDemoStats = 0;
    delete tickCalculator;                                   
    tickCalculator = 0;                                      
                                                             
                                                             
    isPlayback = false;
}

io::IStream* Demo::openFileForWriting(const char* name)
/* RECON: unverified 33:19987 */ {
     
     
    return io::fileManager->open(std::string(name),
                                 (io::IFileSystem::FileMode)0,
                                 (io::IFileSystem::FileAccess)2, 0);
}

void Demo::handleEvent(EventCategory category, unsigned int id, EventNode*, void*)
/* RECON: different 33:43788 */ {
    if (category == (EventCategory)2 && id == 8)             
        g_hudFrameSeen = true;                               
}

 
 

}  
}  
