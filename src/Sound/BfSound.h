/* RECON: partial */ #line 1 "Sound/BfSound.h"
 

#ifndef SOUND_BFSOUND_H      
#define SOUND_BFSOUND_H

#include <string>
#include "NullSound.h"
#include <list>
#include "../Core/ConsoleObjectMacro.h"     
#if !DEDICATED
#include <map>
#include <vector>
#include "ISoundFileIO.h"
#include "ISoundTrace.h"
#include "ISoundObstructionEvaluator.h"
#include "../Game/IEventListener.h"
#include "../Math/Mat4.h"
#include "../Core/WeakPtr.h"
#endif

namespace dice {
namespace hfe {

 
ISoundTemplate* getActiveSoundObjectTemplate();
ISoundEngine* getSoundEngineAccess();

struct Mat4;                            
class ConsoleObject;                    
typedef std::list<ConsoleObject*> ConsoleObjectList;    
class ISoundTemplate2;                  
class SoundObjectTemplate;
namespace world { class IObject; }
 

#ifndef ENUMDEF_MuteState
#define ENUMDEF_MuteState
enum MuteState { MuteState_UNRECOVERED = 0 };
#endif


class IBfSound
{
public:
    virtual void  addRef() = 0;                                               
    virtual int   getRef() = 0;                                               
    virtual int   release() = 0;                                              
    virtual void* queryInterface(unsigned int) const = 0;                     
    virtual ~IBfSound() {}                                                    
    virtual void  update(int) = 0;                                            
    virtual void  update(int, const Mat4&, const Vec3&, bool) = 0;            
     
     
    virtual ISound* createSound(ISoundTemplate*, world::IObject*) = 0;        
    virtual void  loadSoundFiles() = 0;                                       
    virtual ISoundEngine* engine() const = 0;                                 
                                                                              
                                                                              
    virtual void  playSound(const std::string&) = 0;                          
    virtual void  stopSound(const std::string&) = 0;                          
    virtual void  playSound(int) = 0;                                         
    virtual void  stopSound(int) = 0;                                         
    virtual int   getSoundId(const std::string&) const = 0;
     
    virtual ISound* getSound(const std::string&) const = 0;                   
    virtual ISound* getSound(int) const = 0;                                  
    virtual void  addSound(const std::string&) = 0;                           
    virtual void  addMenuSound(const std::string&, const std::string&,
                               float, bool) = 0;                              
     
    virtual int   initialize(int, const std::string&, int) = 0;               
    virtual int   qualityLevel() const = 0;                                   
    virtual void  addTrigger(const std::string&) = 0;                         
    virtual void  removeTrigger(SoundObjectTemplate*) = 0;                    
    virtual void* getTriggerList() = 0;                                       
    virtual void  setProperty(const std::string&, float) = 0;                 
    virtual std::string getProperty(const std::string&) const = 0;            
    virtual void  setReverb(const std::string&) = 0;                          
    virtual void  tinnitusSetup(const std::string&, float, float,
                                float, float) = 0;
                                 
    virtual void* getTinnitusSetup() const = 0;                               
    virtual void  startTinnitus() = 0;                                        
    virtual void  stopTinnitus() = 0;                                         
    virtual void  startManDown() = 0;                                         
    virtual void  stopManDown() = 0;                                          
    virtual void  windSetup(const std::string&, float) = 0;                   
    virtual void  startWind() = 0;                                            
    virtual void  stopWind() = 0;                                             
    virtual bool  isOutdoors(const Vec3&) = 0;                                
     
    virtual void  setShowStats(bool) = 0;                                     
    virtual bool  getShowStats() const = 0;                                   
    virtual void  setShowSoundSources(bool) = 0;                              
    virtual bool  getShowSoundSources() const = 0;                            
    virtual void  mute() = 0;                                                 
    virtual void  unmute() = 0;                                               
     
    virtual void  setVolumeForGroup(int, float) = 0;                          
    virtual float getVolumeForGroup(int) const = 0;                           
    virtual void  setMuteState(MuteState, bool) = 0;                          
    virtual std::string getAllSoundTemplates() const = 0;                     
                                                                              
                                                                              
                                                                              
    virtual void  tweakTemplate(const std::string&, float, float, float,
                                float, float, float) = 0;                     
    virtual bool  loadMusic(const std::string&) = 0;                          
    virtual void  setForceUpdate() = 0;                                       
    virtual bool  getForceUpdate() const = 0;                                 
};

 
class BfSoundNull : public IBfSound
{
public:
    BfSoundNull() : m_refCount(1) /* RECON: unverified */ {}            

    virtual void  addRef()  { ++m_refCount; }
    virtual int   getRef()  { return m_refCount; }
    virtual int   release();                                                  
    virtual void* queryInterface(unsigned int) const /* RECON: different 33:33286 */ { return 0; }            
                                                                              
                                                                              
    virtual void  update(int) {}
    virtual void  update(int, const Mat4&, const Vec3&, bool) {}
     
     
    virtual ISound* createSound(ISoundTemplate*, world::IObject*) /* RECON: unverified 33:19190 */ { return g_nullSound; }
    virtual void  loadSoundFiles() {}
    virtual ISoundEngine* engine() const /* RECON: unverified 33:16008 */ { return g_nullSoundEngine; }
    virtual void  playSound(const std::string&) {}
    virtual void  stopSound(const std::string&) {}
    virtual void  playSound(int) {}
    virtual void  stopSound(int) {}
    virtual int   getSoundId(const std::string&) const /* RECON: different 33:35487 */ { return 0; }
    virtual ISound* getSound(const std::string&) const { return 0; }
    virtual ISound* getSound(int) const { return 0; }
    virtual void  addSound(const std::string&) {}
    virtual void  addMenuSound(const std::string&, const std::string&, float, bool) {}
    virtual int   initialize(int, const std::string&, int) { return 0; }      
    virtual int   qualityLevel() const { return 0; }
    virtual void  addTrigger(const std::string&) {}
    virtual void  removeTrigger(SoundObjectTemplate*) {}
    virtual void* getTriggerList() { return 0; }
    virtual void  setProperty(const std::string&, float) {}
    virtual std::string getProperty(const std::string&) const /* RECON: different 33:19724 */ { return std::string(); }
    virtual void  setReverb(const std::string&) {}
    virtual void  tinnitusSetup(const std::string&, float, float, float, float) {}
    virtual void* getTinnitusSetup() const { return 0; }
    virtual void  startTinnitus() {}
    virtual void  stopTinnitus() {}
    virtual void  startManDown() {}
    virtual void  stopManDown() {}
    virtual void  windSetup(const std::string&, float) {}
    virtual void  startWind() {}
    virtual void  stopWind() {}
    virtual bool  isOutdoors(const Vec3&) { return true; }
    virtual void  setShowStats(bool) {}
    virtual bool  getShowStats() const { return false; }                      
    virtual void  setShowSoundSources(bool) {}
    virtual bool  getShowSoundSources() const { return false; }               
    virtual void  mute() {}
    virtual void  unmute() {}
    virtual void  setVolumeForGroup(int, float) {}                            
    virtual float getVolumeForGroup(int) const { return 0.0f; }
    virtual void  setMuteState(MuteState, bool) {}
    virtual std::string getAllSoundTemplates() const /* RECON: different 33:10463 */ { return std::string(); }
    virtual void  tweakTemplate(const std::string&, float, float, float,
                                float, float, float) {}
    virtual bool  loadMusic(const std::string&) { return true; }              
    virtual void  setForceUpdate() {}
    virtual bool  getForceUpdate() const { return false; }                    

    volatile int m_refCount;                             
};

 
extern IBfSound*     g_bfSound;
extern ISoundEngine* g_soundEngine;

 
ConsoleObjectList& bfSoundConsoleObjects();

#if !DEDICATED

 

class BfSound : public IBfSound,
                public ISoundFileIO,
                public ISoundTrace,
                public IEventListener,
                public ISoundObstructionEvaluator
{
public:
    BfSound();
    virtual ~BfSound();
    void init();
     
    virtual void  addRef();                                          
    virtual int   getRef();
    virtual int   release();                                         
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  update(int steps);
    virtual void  update(int steps, const Mat4& listener,
                         const Vec3& velocity, bool windActive);
    virtual ISound* createSound(ISoundTemplate*, world::IObject*);
    virtual void  loadSoundFiles();
    virtual ISoundEngine* engine() const;                            
    virtual void  playSound(const std::string&);
    virtual void  stopSound(const std::string&);
    virtual void  playSound(int);
    virtual void  stopSound(int);
    virtual int   getSoundId(const std::string&) const;
    virtual ISound* getSound(const std::string&) const;
    virtual ISound* getSound(int) const;
    virtual void  addSound(const std::string&);
    virtual void  addMenuSound(const std::string&, const std::string&, float, bool);
    virtual int   initialize(int, const std::string&, int);
    virtual int   qualityLevel() const;
    virtual void  addTrigger(const std::string&);
    virtual void  removeTrigger(SoundObjectTemplate*);
    virtual void* getTriggerList();                                  
    virtual void  setProperty(const std::string&, float);
    virtual std::string getProperty(const std::string&) const;
    virtual void  setReverb(const std::string&);
    virtual void  tinnitusSetup(const std::string&, float, float, float, float);
    virtual void* getTinnitusSetup() const;                          
    virtual void  startTinnitus();
    virtual void  stopTinnitus();
    virtual void  startManDown();
    virtual void  stopManDown();
    virtual void  windSetup(const std::string&, float);
    virtual void  startWind();
    virtual void  stopWind();
    virtual bool  isOutdoors(const Vec3&);
    virtual void  setShowStats(bool);                                
    virtual bool  getShowStats() const;
    virtual void  setShowSoundSources(bool);
    virtual bool  getShowSoundSources() const;
    virtual void  mute();
    virtual void  unmute();
    virtual void  setVolumeForGroup(int, float);
    virtual float getVolumeForGroup(int) const;
    virtual void  setMuteState(MuteState, bool);
    virtual std::string getAllSoundTemplates() const;
    virtual void  tweakTemplate(const std::string&, float, float, float, float, float, float);
    virtual bool  loadMusic(const std::string&);
    virtual void  setForceUpdate();
    virtual bool  getForceUpdate() const;

     
    virtual void* open(const char* name);
    virtual int   close(void* handle);
    virtual int   seek(void* handle, int offset, int origin);
    virtual int   read(void* handle, void* buffer, int bytes);

     
    virtual void  error(const char*, const char*, int) /* RECON: unverified */ {}
    virtual void  warning(const char*, const char*, int) /* RECON: unverified */ {}
    virtual void  info(const char*, const char*, int) /* RECON: unverified */ {}
    virtual void  assertFailed(const char*, const char*, int) /* RECON: unverified */ {}
    virtual void  debug(const char*, const char*, int) /* RECON: unverified */ {}

     
    virtual void  handleEvent(EventCategory category, unsigned int id,
                              EventNode* node, void* data);

     
    virtual float evaluate(ISound* sound, const Vec3* position);

     
     
    struct TinnitusSetup
    {
        int   state;         
        float attack;        
        float hold;          
        float release;       
        float volume;        
    };
    struct VolumeGroup
    {
        float volume;        
        float current;       
        float target;        
    };

private:
    void  updateWind(bool active);
    void  updateGroups();
    void  loadGameSounds();                                          
    void  drawStats();                                               
    void  drawSoundSources();                                        

    int                         m_refCount;              
    std::map<std::string, int>  m_soundIds;              
    std::vector<ISound*>        m_sounds;                
    std::vector<ISound*>        m_menuSounds;            
    std::string                 m_providerName;          
    TinnitusSetup               m_tinnitus;              
    bool                        m_showStats;             
    bool                        m_showSoundSources;      
    Mat4                        m_listenerMatrix;        
    Vec3                        m_listenerVelocity;      
    int                         m_muteCount;             
    float                       m_savedMasterVolume;     
    ISound*                     m_windSound;             
    float                       m_windFactor;            
    float                       m_windParam;             
                                                         
    bool                        m_windPlaying;           
    bool                        m_windOn;                
    WeakPtr<world::IObject>     m_ignoreObject;          
                                                         
    VolumeGroup                 m_groups[8];             
    bool                        m_muteStates[4];         
    bool                        m_forceUpdate;           
};
#endif  

}  
}  

#endif
