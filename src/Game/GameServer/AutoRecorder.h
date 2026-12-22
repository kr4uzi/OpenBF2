#line 1 "Game/GameServer/AutoRecorder.h"
 
 
 

#ifndef GAME_GAMESERVER_AUTORECORDER_H      
#define GAME_GAMESERVER_AUTORECORDER_H

#include <string>
#if !defined(_WIN32)
#include <atomic>
#endif

#include "../IEventListener.h"
#include "../../Core/Mutex.h"
#include "../../Core/Thread.h"

namespace dice {
namespace hfe {

class AutoRecorder;
class Demo;
class GameServer;

 
 
 
 
class AutoRecorderHookThread : public Thread
{
public:
    AutoRecorderHookThread();                                  
    virtual ~AutoRecorderHookThread();

    void init(AutoRecorder* owner, Mutex* mutex, const std::string& hookCommand);
    void processFile(const std::string& file);                 

    virtual void run();                                        

private:
    friend class AutoRecorder;                                 

      int          m_state;           
      std::string  m_pendingFile;     
      std::string  m_hookCommand;     
      AutoRecorder* m_owner;          
      Mutex*       m_mutex;           
#if defined(_WIN32)
      bool         m_quit;            
#else
     
    std::atomic<bool> m_quit;
#endif
};

 
 
 
class AutoRecorder : public IEventListener
{
public:
    AutoRecorder(GameServer* gameServer, Demo* demo);
    virtual ~AutoRecorder();

     
    virtual void handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data);

    void update();
    void roundStarted();
    void roundFinished();

     
    void hookCompleted(const char* error);

private:
    std::string makeFilename();

      GameServer*  m_gameServer;
      Demo*        m_demo;
      bool         m_recording;
      std::string  m_demoFile;        
      std::string  m_lastFile;        
      std::string  m_mapName;         
      Mutex        m_mutex;
      AutoRecorderHookThread m_hookThread;
      bool         m_hookDone;        
      std::string  m_hookError;       
};

}  
}  

#endif  
