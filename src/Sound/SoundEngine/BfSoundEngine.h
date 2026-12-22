/* RECON: partial */ #line 1 "Sound/SoundEngine/BfSoundEngine.h"

 


#ifndef SOUND_SOUNDENGINE_BFSOUNDENGINE_H
#define SOUND_SOUNDENGINE_BFSOUNDENGINE_H

#include "../NullSound.h"
#include "Ambient.h"
#include "SoundTrigger.h"
#include "../../Math/Mat4.h"

#include <list>
#include <map>
#include <string>
#include <vector>

namespace dice {
namespace hfe {

class Sample;
class Sound;
class SoundFile;
class SoundTemplate;
class Reverb;
class ISoundProvider;
class OpenALProvider;

 
float clamp01(float v);

 
class SoundProperties
{
public:
    
#ifndef ENUMDEF_Index
#define ENUMDEF_Index
enum Index
    {
        AmbientFadeTime = 0,             
        AmbientForcedFadeTime,           
        AmbientIndoorObstruction,        
        AmbientIndoorObstructionSpeed,   
        DistanceDelayThreshold,          
        DistanceDelayFactor,             
        MaxDistanceCutoff,               
        PrioKFrontBack,                  
        PrioKRightLeft,                  
        PrioKAge,                        
        PrioAgeOnlyDistance,             
        PrioKDistance,                   
        Balance2d3dDefault,              
        Balance2d3dEax,                  
        AirAbsorptionMinDistance,        
        AirAbsorptionMaxDistance,        
        AirAbsorptionMax,                
        AirAbsorptionEaxMinDistance,     
        AirAbsorptionEaxMaxDistance,     
        AirAbsorptionEaxDbPerMeter,      
        SoundfileUseUsageRefcount,       
        Dbg0,                            
        Dbg1,                            
        Dbg2,                            
        Dbg3,                            
        UseSourcePool,                   
        RequiredBufferSize,              
        Use2dOcclusion,                  
        Listener3dObstruction,           
        Listener3dObstructionFactor,     
        AllowAnySystemOpenAL,            
        EnableCulling,                   
        MinFreeSources,                  
        Count
    };
#endif


    SoundProperties();
     
    void defineProperty(int index, const char* name, float value);
    void  set(int index, float value);                   
     
    float get(int index) const /* RECON: unverified */ { return m_values[index]; }
    void  setByName(const char* name, float value);      
    float getByName(const char* name) const;             

    std::map<std::string, int> m_index;                  
    float                      m_values[Count];          
};

 
 
struct SoundStats
{
    const char* providerInfo;        
    int         playing;             
    int         waiting;             
    int         delayed;             
    int         loadedSampleBytes;   
    int         streamedBytes;       
    int         streamingBufferBytes;  
    int         alBuffers;           
    int         streamingBuffers;    
    int         loadedFiles;         
    int         sounds;              
    int         samples;             
    int         sources;             
    int         maxVoices;           
};

 
 
 
struct SampleReadyLater
{
    bool operator()(const Sample* a, const Sample* b) const;
};
 
struct SamplePriorityOrder
{
    bool operator()(const Sample* a, const Sample* b) const;
};

 
class BfSoundEngine : public ISoundEngine
{
public:
    BfSoundEngine();
    virtual ~BfSoundEngine();

    virtual int   initialize(SoundQuality quality, const char* provider, int voices);
    virtual bool  isInitialized() const /* RECON: unverified */ { return m_initialized; }
    virtual void  shutdown();
    virtual int   getQualityLevel() const /* RECON: unverified */ { return m_quality; }
    virtual ISoundTemplate* createTemplate();
    virtual void  loadSoundFiles();
    virtual void  stopAllSamples();
    virtual void  setMasterVolume(float v);
    virtual float getMasterVolume() const /* RECON: unverified */ { return m_masterVolume; }
    virtual void  setVolumeForGroup(int group, float v);
    virtual float getVolumeForGroup(int group) const;
    virtual void  setListenerPosition(const Vec3* p);
    virtual const Vec3* getListenerPosition() const /* RECON: unverified */ { return m_listenerPosition; }
    virtual void  setListenerOrientation(const Vec3* facing, const Vec3* up);
    virtual const Vec3* getListenerOrientationFacing() const /* RECON: unverified */ { return m_listenerFacing; }
    virtual const Vec3* getListenerOrientationUp() const /* RECON: unverified */ { return m_listenerUp; }
    virtual void  setListenerVelocity(const Vec3* v);
    virtual const Vec3* getListenerVelocity() const /* RECON: unverified */ { return m_listenerVelocity; }
    virtual void  setListenerReverb(float r);
    virtual float getListenerReverb() const /* RECON: unverified */ { return m_listenerReverb; }
    virtual void  setDopplerEffect(float f);
    virtual float getDopplerEffect() const;
    virtual void  update(int steps);
    virtual void  setTinnitusSound(const char** names, int count);
    virtual void  startTinnitus(float attack, float hold, float release, float volume, int index);
    virtual void  stopTinnitus(bool force);
    virtual void  addTrigger(ISoundTemplate* t);
    virtual int   numTriggers() const;
    virtual void  setTrigger(ISound* s);
    virtual ISound* getTrigger() const;
    virtual void  removeTrigger(ISoundTemplate* t);
    virtual void  removeAllTriggers();
    virtual void  setProperty(const char* name, float v);
    virtual float getProperty(const char* name) const;
    virtual void  setReverb(const char* name);
    virtual void  setSoundFileIO(ISoundFileIO* io);
    virtual void  setSoundTrace(ISoundTrace* trace);
    virtual void* getSoundFiles(int* count);
    virtual void* get3dProviders(int* count);
    virtual void* getStats();
    virtual void  playAmbient(ISound* s, float fadeSeconds);
    virtual void  stopAmbient(float fadeSeconds);
    virtual void  setInteractiveMode(bool b) /* RECON: unverified */ { m_interactiveMode = b; }
    virtual bool  getInteractiveMode() const /* RECON: unverified */ { return m_interactiveMode; }
    virtual int   getEaxVersion() const;
    virtual const PlayingSampleInfo* queryPlayingSamples(int* count);    
    virtual void  setProfilerClient(IProfilerClient* p);
    virtual bool  loadMusic(const char* name);
    virtual bool  playMusic();
    virtual bool  stopMusic(float fadeSeconds);
    virtual bool  getIsUnderwater() const /* RECON: unverified */ { return m_underwater; }
    virtual void  setIsUnderwater(bool b) /* RECON: unverified */ { m_underwater = b; }
    virtual float getUnderwaterOcclusion() const /* RECON: unverified */ { return m_underwaterOcclusion; }
    virtual void  setUnderwaterOcclusion(float o) /* RECON: unverified */ { m_underwaterOcclusion = o; }

     
    Sample*    playSample(Sound* sound, int index, const Vec3* position);
    bool       stopSample(Sample* s, bool force);
    void       stopSound(Sound* sound, bool force);
    SoundFile* getOrCreateSoundFile(std::string name);                       
    void       toListenerSpace(Sound* sound, Vec3* position, Vec3* velocity);
    float      airAbsorption(float distance);

private:
    bool  refreshProviders();
    int   openProvider(const std::string& name);
     
    void  closeProvider();
     
    void  clearTriggers();
    void  updateVoiceLimit(int voices);
    void  loadAllFiles();
    void  unloadFiles(bool unloadStatic, bool unloadStreams);
    void  flushPending();
    void  stopNewSamples();
    void  clearList(std::list<Sample*>& l);
    void  clearDelayed();
    bool  stopInList(std::list<Sample*>& l, Sample* s, bool force);
    void  stopSoundInList(std::list<Sample*>& l, Sound* sound, bool force);
    void  stopAllInList(std::list<Sample*>& l, bool force);
    void  processStopRequests();
    bool  shouldCull(Sound* sound, const Vec3* position);
     
     
    int   cullingDelay(Sample* sample);
    void  schedule(Sample* s);
    void  updateBalance();
    void  updateTinnitus();
    void  updateListener();
    void  updateStats();
    void  updateSamples(int steps);
    void  startDelayed();
    bool  startWaiting();
    void  stealVoice();
    void  dropStale(std::list<Sample*>& l);
    void  computePriorities(std::list<Sample*>& l);
    void  pushDelayed(Sample* s);                

public:
    bool                        m_initialized;           
    int                         m_quality;               
    std::vector<SoundFile*>     m_soundFiles;            
    std::vector<const char*>    m_providerNames;         
    ISoundProvider*             m_activeProvider;        
    ISoundProvider*             m_provider;              
    std::vector<Sample*>        m_newSamples;            
    std::list<Sample*>          m_playing;               
    std::list<Sample*>          m_waiting;               
    std::vector<Sample*>        m_delayed;               
    SampleReadyLater            m_delayedCompare;        
    std::vector<Sample*>        m_stopRequests;
     
    int                         m_sampleRate;            
    int                         m_bits;                  
    float                       m_masterVolume;          
    float                       m_groupVolume[8];        
    float                       m_gain2d;                
    float                       m_gain3d;                
    const Vec3*                 m_listenerPosition;      
    const Vec3*                 m_listenerFacing;        
    const Vec3*                 m_listenerUp;            
    const Vec3*                 m_listenerVelocity;      
    Mat4                        m_listenerMatrix;        
    Vec3                        m_listenerVelocityLocal; 
    bool                        m_ownsTrace;             
    bool                        m_ownsFileIO;            
    int                         m_frame;                 
    int                         m_updateCount;           
    SoundStats                  m_stats;                 
    int                         m_maxVoices;             
    float                       m_listenerReverb;        
    ISound*                     m_tinnitusSound;         
    int                         m_tinnitusStart;         
    int                         m_tinnitusEnd;           
    float                       m_tinnitusVolume;        
    float                       m_tinnitusT;             
    float                       m_tinnitusLevel;         
    float                       m_tinnitusFadeOutAt;     
    AmbientPlayer               m_ambient;               
    SoundTriggerManager         m_triggers;              
    bool                        m_interactiveMode;       
    std::vector<int>            m_unresolvedVector;      
    Reverb*                     m_reverb;                
    int                         m_voices;                
    std::string                 m_providerName;          
    int                         m_lastQuality;           
    bool                        m_underwater;            
    float                       m_underwaterOcclusion;   
};

 
extern BfSoundEngine*   g_soundEngineInstance;   
extern SoundProperties* g_soundProperties;       
extern const int        g_framesPerSecond;
extern const Vec3       g_zeroVector;            
extern const Vec3       g_defaultFacing;
extern const Vec3       g_defaultUp;
extern Mat4             g_identityMatrix;
extern float            g_maxDistanceCutoff;
 
extern float            g_airMinDistance;        
extern float            g_airMaxDistance;        
extern float            g_airMax;                
extern float            g_airEaxMinDistance;     
extern float            g_airEaxMaxDistance;     

 
 

 
extern "C" ISoundEngine* getSoundEngine();
extern "C" void          shutdownSoundEngine();

}  
}  

#endif  
