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
#include <iostream>
#include <list>
#include <string>

namespace {
    float* g_demo_useSlomoCam = dice::hfe::Vars::getFloat("demo-slomo-cam", 0);
    bool g_enableTimeDemoStats = false;

    struct DemoMovieDevice
    {
        virtual void slot00() = 0;
        virtual void slot01() = 0;
        virtual void slot02() = 0;
        virtual void slot03() = 0;
        virtual void slot04() = 0;
        virtual void slot05() = 0;
        virtual void slot06() = 0;
        virtual void slot07() = 0;
        virtual void slot08() = 0;
        virtual void slot09() = 0;
        virtual void slot10() = 0;
        virtual void slot11() = 0;
        virtual void slot12() = 0;
        virtual void slot13() = 0;
        virtual void slot14() = 0;
        virtual void slot15() = 0;
        virtual void slot16() = 0;
        virtual void slot17() = 0;
        virtual void slot18() = 0;
        virtual void slot19() = 0;
        virtual void slot20() = 0;
        virtual void slot21() = 0;
        virtual void slot22() = 0;
        virtual void slot23() = 0;
        virtual void beginMovie(const dice::hfe::DemoConfig& config) = 0;
        virtual void endMovie() = 0;
    };

    struct DemoRenderView
    {
        char             unknown[0x10];
        DemoMovieDevice* movieDevice;
    };
}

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

 
 
 
Demo::Demo()
{
    tickCalculator = 0;
    demoRecorder   = 0;
    timeDemoStats  = 0;
    isPlayback     = false;
}

Demo::~Demo()                                    
{
    killDemoRecorder();                          
}

bool Demo::playDemo(IGameClient* client, const DemoConfig& config)
{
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
        TimeDemoStats* stats = new TimeDemoStats;
        stats->frameCount     = -10;
        stats->totalTime      = 0.0;
        stats->shortestTime   = 1.7976931348623157e308;
        stats->shortestFrame  = 0;
        stats->longestTime    = -1.0;
        stats->longestFrame   = 0;
        stats->frameStartTime = 0.0;
        timeDemoStats = stats;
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
{
    if (demoRecorder)
    {
        console->outputToConsole("already recording\n");     
        return;
    }
    {
        DemoConfig cfg;
        cfg.demoMode = DemoConfig::RECORD;
        cfg.demoFile = getFixPathDelimiters(name, '/');
        std::string base = cfg.demoFile;
        if (extractFileExt(name).length() == 0)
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
    }
    game->recordDemo(demoRecorder);
     
}
static int stub_5(int*) /* RECON: stub 33:32847 */ { int a[40]; a[0] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }
void Demo::stop(IGame* game_)
{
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
        DemoRenderView* view = reinterpret_cast<DemoRenderView*>(render);
        view->movieDevice->beginMovie(demoRecorder->demoConfig);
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

inline const DemoConfig& configOf(const DemoRecorder* recorder)
/* RECON: unverified */ {
    return recorder->demoConfig;
}

bool Demo::endMainLoop(BF2Render* render, bool quit)         
{
    if (!demoRecorder)
        return false;
    if (timeDemoStats)
    {
        const DemoConfig& config = demoRecorder->demoConfig;
        int stopFrame = config.vtuneFrame;
        if (stopFrame >= 0 && timeDemoStats->frameCount == stopFrame)    
        {
            if (config.vtuneRendering)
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
            timeDemoStats->frameTimes.push_back(ft);
        }
        if (g_enableTimeDemoStats)
            ++timeDemoStats->frameCount;
    }
    if (demoRecorder->quit())                                
    {
        DemoRenderView* view = reinterpret_cast<DemoRenderView*>(render);
        if (view)
        {
            DemoMovieDevice* device = view->movieDevice;
            if (device)
                device->endMovie();
        }
        quit = true;
    }
    if (quit)
    {
        if (demoRecorder && timeDemoStats)                   
        {
            g_system->getWallClockTime();                    
                                                             
            double avg = timeDemoStats->totalTime / timeDemoStats->frameCount;   

            std::stringstream report;
                                                             
            report << std::endl;                             
            report << "------------------------------------------------------------------------------" << std::endl;
            report << "T I M E D E M O - R E P O R T" << std::endl;          
            report << "------------------------------------------------------------------------------" << std::endl;
            report << "Demo: "   << configOf(demoRecorder).demoFile   << std::endl;
            report << "Camera: " << configOf(demoRecorder).cameraFile << std::endl;
            report << "Target Frame Rate: " << configOf(demoRecorder).renderFps << std::endl;
            report << "Resolution: " << configOf(demoRecorder).renderWidth
                   << "x"            << configOf(demoRecorder).renderHeight << std::endl;
            report << "Field of View: " << configOf(demoRecorder).renderFieldOfView << std::endl;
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

            io::IStream* f = openFileForWriting("timedemo_report.txt");
            if (f)
            {
                f->write(report.str().c_str(), report.str().length());
                f->release();                                   
            }
            f = openFileForWriting("timedemo_frametimes.csv");
            if (f)
            {
                std::list<double>::const_iterator it = timeDemoStats->frameTimes.begin();
                int frameId = 0;
                std::stringstream head;
                head << "frameId;frameTime;frameRate;";
                head << std::endl;
                f->write(head.str().c_str(), head.str().length());
                for (; it != timeDemoStats->frameTimes.end(); ++it)
                {
                    std::stringstream line;
                    line << frameId++ << ";" << *it << ";" << 1.0 / *it;
                    line << std::endl;
                    f->write(line.str().c_str(), line.str().length());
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
        float t;
        if (*g_demo_useSlomoCam > 0.0f && useSlomo)
            t = a;
        else
            t = b;
        demoRecorder->demoVisualUpdate(t, c);
    }
}

void Demo::updateTicks(float* timeStep, int* tickCount, int* playbackTicks, float* playbackStep,
                       const TickCalculator* engineCalc)
{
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
{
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
    if (!demoRecorder)
        return true;
    return !demoRecorder->isRenderingSound();
}

bool Demo::allowLockFps() const
/* RECON: different 33:49949 */ {
    return !demoRecorder
        || (!demoRecorder->isRenderingToFile()
            && !demoRecorder->demoConfig.timeDemo);          
}

double Demo::overridePreferredFrameTime(double preferred)    
{
    if (!demoRecorder || !demoRecorder->isRenderingSound())
        return preferred;                                    
    game->setSimulationRate(100);                            
    return 0.03333333333333333;                              
}

bool Demo::overrideAdvanceTime()
{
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
{
     
     
    return io::fileManager->open(std::string(name),
                                 (io::IFileSystem::FileMode)0,
                                 (io::IFileSystem::FileAccess)2, 0);
}

void Demo::handleEvent(EventCategory category, unsigned int id, EventNode*, void*)
/* RECON: different 33:43788 */ {
    if (category == (EventCategory)2 && id == 8)             
        g_enableTimeDemoStats = true;
}

 
 

}  
}  
