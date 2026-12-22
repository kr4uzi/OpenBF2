/* RECON: partial */ #line 1 "Sound/NullSound.h"
 
 
 
 
 

#ifndef SOUND_NULLSOUND_H      
#define SOUND_NULLSOUND_H

#include "../Math/Vec3.h"      

namespace dice {
namespace hfe {

struct SoundEnvelopePoint;             
 

#ifndef ENUMDEF_SoundQuality
#define ENUMDEF_SoundQuality
enum SoundQuality { SoundQuality_High = 0, SoundQuality_Medium = 1, SoundQuality_Low = 2 };
#endif

class ISound;                          
class ISoundNode;                      
class ISoundEvaluator;                 
class ISoundObstructionEvaluator;      
class ISoundFileIO;
class ISoundTrace;
class IProfilerClient;                 
class SoundFile;


 

class ISoundTemplate
{
public:
    virtual int   addRef() = 0;                                               
    virtual int   release() = 0;                                              
    virtual void  setFilename(const char*) = 0;                               
    virtual const char* getFilename() const = 0;                              
    virtual void  setFilenames(const char**, int) = 0;                        
    virtual const char** getFilenames(int*) const = 0;                        
    virtual void  setLoopCount(unsigned int) = 0;                             
    virtual unsigned int getLoopCount() const = 0;                            
    virtual void  setVolume(float) = 0;                                       
    virtual float getVolume() const = 0;                                      
    virtual void  setVolumeEnvelope(float, float, float, float, bool,
                                    unsigned int, const SoundEnvelopePoint*) = 0;   
    virtual const SoundEnvelopePoint* getVolumeEnvelope(
                                    float*, float*, float*, float*,
                                    bool*, unsigned int*) = 0;                
    virtual void* getVolumeEvaluator() const = 0;                             
    virtual void  setPitch(float) = 0;                                        
    virtual float getPitch() const = 0;                                       
    virtual void  setPitchEnvelope(float, float, float, float, bool,
                                   unsigned int, const SoundEnvelopePoint*) = 0;    
    virtual const SoundEnvelopePoint* getPitchEnvelope(
                                   float*, float*, float*, float*,
                                   bool*, unsigned int*) = 0;                 
    virtual void* getPitchEvaluator() const = 0;                              
    virtual void  setVolumeGroup(int) = 0;                                    
    virtual int   getVolumeGroup() const = 0;                                 
    virtual void  setPan(float) = 0;                                          
    virtual float getPan() const = 0;                                         
    virtual void  setMinDistance(float) = 0;                                  
    virtual float getMinDistance() const = 0;                                 
    virtual void  setHalfVolumeDistance(float) = 0;                           
    virtual float getHalfVolumeDistance() const = 0;                          
    virtual void  setIs3dSound(bool) = 0;                                     
    virtual bool  getIs3dSound() const = 0;                                   
    virtual void  setStopType(int) = 0;                                       
    virtual int   getStopType() const = 0;                                    
    virtual void  setReverbLevel(float) = 0;                                  
    virtual float getReverbLevel() const = 0;                                 
    virtual void  setPosition(const Vec3&) = 0;                               
    virtual const Vec3& getPosition() const = 0;                              
    virtual void  setDirection(const Vec3&) = 0;                              
    virtual const Vec3& getDirection() const = 0;                             
    virtual void  setRadius(float) = 0;                                       
    virtual float getRadius() const = 0;                                      
    virtual void  setConeInnerAngle(float) = 0;                               
    virtual float getConeInnerAngle() const = 0;                              
    virtual void  setConeOuterAngle(float) = 0;                               
    virtual float getConeOuterAngle() const = 0;                              
     
    virtual void  setConeOuterVolume(float) = 0;                              
    virtual float getConeOuterVolume() const = 0;                             
    virtual void  setGlobalEffectLevel(float) = 0;                            
    virtual float getGlobalEffectLevel() const = 0;                           
    virtual void  setIsUsed() = 0;                                            
                                                                              
                                                                              
    virtual void  setMaxSamples(SoundQuality, int) = 0;                       
    virtual int   getMaxSamples(SoundQuality) const = 0;                      
    virtual void  setFlags(unsigned int) = 0;                                 
    virtual unsigned int getFlags() const = 0;                                
                                                                              
     
    virtual SoundFile* checkSampleAvailable(int) const = 0;                   
    virtual ISound* createSound() = 0;                                        
                                                                              
};


 

 
 
 
 
struct PlayingSampleInfo
{
    Vec3  position;        
    float minDistance;     
    float maxDistance;     
    float volume;          
    float obstruction;     
    Vec3  velocity;        
    float pitch;           
};

class ISoundEngine
{
public:
     
     
    virtual int   initialize(SoundQuality, const char*, int) = 0;             
    virtual bool  isInitialized() const = 0;                                  
    virtual void  shutdown() = 0;                                             
    virtual int   getQualityLevel() const = 0;                                
    virtual ISoundTemplate* createTemplate() = 0;                             
                                                                              
                                                                              
    virtual void  loadSoundFiles() = 0;                                       
    virtual void  stopAllSamples() = 0;                                       
    virtual void  setMasterVolume(float) = 0;                                 
                                                                              
    virtual float getMasterVolume() const = 0;                                
    virtual void  setVolumeForGroup(int, float) = 0;                          
    virtual float getVolumeForGroup(int) const = 0;                           
    virtual void  setListenerPosition(const Vec3*) = 0;                       
     
    virtual const Vec3* getListenerPosition() const = 0;                      
    virtual void  setListenerOrientation(const Vec3*, const Vec3*) = 0;       
    virtual const Vec3* getListenerOrientationFacing() const = 0;             
    virtual const Vec3* getListenerOrientationUp() const = 0;                 
    virtual void  setListenerVelocity(const Vec3*) = 0;                       
    virtual const Vec3* getListenerVelocity() const = 0;                      
    virtual void  setListenerReverb(float) = 0;                               
    virtual float getListenerReverb() const = 0;                              
    virtual void  setDopplerEffect(float) = 0;                                
    virtual float getDopplerEffect() const = 0;                               
    virtual void  update(int) = 0;                                            
    virtual void  setTinnitusSound(const char**, int) = 0;                    
    virtual void  startTinnitus(float, float, float, float, int) = 0;         
    virtual void  stopTinnitus(bool) = 0;                                     
    virtual void  addTrigger(ISoundTemplate*) = 0;                            
    virtual int   numTriggers() const = 0;                                    
    virtual void  setTrigger(ISound*) = 0;                                    
    virtual ISound* getTrigger() const = 0;                                   
    virtual void  removeTrigger(ISoundTemplate*) = 0;                         
    virtual void  removeAllTriggers() = 0;                                    
    virtual void  setProperty(const char*, float) = 0;
     
    virtual float getProperty(const char*) const = 0;                         
    virtual void  setReverb(const char*) = 0;                                 
    virtual void  setSoundFileIO(ISoundFileIO*) = 0;                          
    virtual void  setSoundTrace(ISoundTrace*) = 0;                            
    virtual void* getSoundFiles(int*) = 0;                                    
    virtual void* get3dProviders(int*) = 0;                                   
    virtual void* getStats() = 0;                                             
    virtual void  playAmbient(ISound*, float) = 0;                            
    virtual void  stopAmbient(float) = 0;                                     
    virtual void  setInteractiveMode(bool) = 0;                               
    virtual bool  getInteractiveMode() const = 0;                             
    virtual int   getEaxVersion() const = 0;                                  
    virtual const PlayingSampleInfo* queryPlayingSamples(int* count) = 0;     
    virtual void  setProfilerClient(IProfilerClient*) = 0;                    
    virtual bool  loadMusic(const char*) = 0;                                 
    virtual bool  playMusic() = 0;                                            
                                                                              
                                                                              
                                                                              
    virtual bool  stopMusic(float) = 0;                                       
    virtual bool  getIsUnderwater() const = 0;                                
    virtual void  setIsUnderwater(bool) = 0;                                  
    virtual float getUnderwaterOcclusion() const = 0;                         
    virtual void  setUnderwaterOcclusion(float) = 0;                          

     
     
     

};


 

class NullSoundTemplate : public ISoundTemplate
{
public:
    NullSoundTemplate();                        

    virtual int   addRef();
    virtual int   release();
    virtual void  setFilename(const char*) /* RECON: unverified */ {}                        
    virtual const char* getFilename() const;
    virtual void  setFilenames(const char**, int) /* RECON: unverified */ {}
    virtual const char** getFilenames(int*) const;
    virtual void  setLoopCount(unsigned int) /* RECON: unverified */ {}
    virtual unsigned int getLoopCount() const /* RECON: unverified */ { return 0; }
    virtual void  setVolume(float) /* RECON: unverified */ {}
    virtual float getVolume() const /* RECON: unverified */ { return 0.0f; }                 
    virtual void  setVolumeEnvelope(float, float, float, float, bool,
                                    unsigned int, const SoundEnvelopePoint*) /* RECON: unverified */ {}
    virtual const SoundEnvelopePoint* getVolumeEnvelope(
                                    float*, float*, float*, float*, bool*, unsigned int*)
                                    /* RECON: unverified */ { return 0; }
    virtual void* getVolumeEvaluator() const /* RECON: unverified */ { return 0; }
    virtual void  setPitch(float) /* RECON: unverified */ {}
    virtual float getPitch() const /* RECON: unverified */ { return 0.0f; }                  
    virtual void  setPitchEnvelope(float, float, float, float, bool,
                                   unsigned int, const SoundEnvelopePoint*) /* RECON: unverified */ {}
    virtual const SoundEnvelopePoint* getPitchEnvelope(
                                   float*, float*, float*, float*, bool*, unsigned int*)
                                   /* RECON: unverified */ { return 0; }
    virtual void* getPitchEvaluator() const /* RECON: unverified */ { return 0; }
    virtual void  setVolumeGroup(int) /* RECON: unverified */ {}
    virtual int   getVolumeGroup() const /* RECON: unverified */ { return 0; }
    virtual void  setPan(float) /* RECON: unverified */ {}
    virtual float getPan() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setMinDistance(float) /* RECON: unverified */ {}
    virtual float getMinDistance() const /* RECON: unverified */ { return 0.0f; }            
    virtual void  setHalfVolumeDistance(float) /* RECON: unverified */ {}
    virtual float getHalfVolumeDistance() const /* RECON: unverified */ { return 0.0f; }     
    virtual void  setIs3dSound(bool) /* RECON: unverified */ {}
    virtual bool  getIs3dSound() const /* RECON: unverified */ { return false; }
    virtual void  setStopType(int) /* RECON: unverified */ {}
    virtual int   getStopType() const /* RECON: unverified */ { return 0; }
    virtual void  setReverbLevel(float) /* RECON: unverified */ {}
    virtual float getReverbLevel() const /* RECON: unverified */ { return 0.0f; }            
    virtual void  setPosition(const Vec3&) /* RECON: unverified */ {}
    virtual const Vec3& getPosition() const;
    virtual void  setDirection(const Vec3&) /* RECON: unverified */ {}
    virtual const Vec3& getDirection() const;
    virtual void  setRadius(float) /* RECON: unverified */ {}
    virtual float getRadius() const /* RECON: unverified */ { return 0.0f; }                 
    virtual void  setConeInnerAngle(float) /* RECON: unverified */ {}
    virtual float getConeInnerAngle() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setConeOuterAngle(float) /* RECON: unverified */ {}
    virtual float getConeOuterAngle() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setConeOuterVolume(float) /* RECON: unverified */ {}
    virtual float getConeOuterVolume() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setGlobalEffectLevel(float) /* RECON: unverified */ {}
    virtual float getGlobalEffectLevel() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setIsUsed() /* RECON: unverified */ {}
    virtual void  setMaxSamples(SoundQuality, int) /* RECON: unverified */ {}
    virtual int   getMaxSamples(SoundQuality) const /* RECON: unverified */ { return 0; }
    virtual void  setFlags(unsigned int) /* RECON: unverified */ {}
    virtual unsigned int getFlags() const /* RECON: unverified */ { return 0; }
    virtual SoundFile* checkSampleAvailable(int) const /* RECON: unverified */ { return 0; }
    virtual ISound* createSound();
     

    Vec3 m_zeroVector;                          
};

class NullSoundEngine : public ISoundEngine
{
public:
    NullSoundEngine();                          

    virtual int   initialize(SoundQuality, const char*, int) /* RECON: unverified */ { return 4; }
     
    virtual bool  isInitialized() const /* RECON: unverified */ { return false; }                         
    virtual void  shutdown() /* RECON: unverified */ {}
    virtual int   getQualityLevel() const /* RECON: unverified */ { return 0; }
    virtual ISoundTemplate* createTemplate();
     
    virtual void  loadSoundFiles() /* RECON: unverified */ {}
    virtual void  stopAllSamples() /* RECON: unverified */ {}
    virtual void  setMasterVolume(float) /* RECON: unverified */ {}
    virtual float getMasterVolume() const /* RECON: unverified */ { return 0.0f; }
    virtual void  setVolumeForGroup(int, float) /* RECON: unverified */ {}
    virtual float getVolumeForGroup(int) const /* RECON: unverified */ { return 0.0f; }
    virtual void  setListenerPosition(const Vec3*) /* RECON: unverified */ {}
     
    virtual const Vec3* getListenerPosition() const /* RECON: unverified */ { return &m_zeroVector; }           
    virtual void  setListenerOrientation(const Vec3*, const Vec3*) /* RECON: unverified */ {}
    virtual const Vec3* getListenerOrientationFacing() const /* RECON: unverified */ { return &m_zeroVector; }  
    virtual const Vec3* getListenerOrientationUp() const /* RECON: unverified */ { return &m_zeroVector; }      
    virtual void  setListenerVelocity(const Vec3*) /* RECON: unverified */ {}
    virtual const Vec3* getListenerVelocity() const /* RECON: unverified */ { return &m_zeroVector; }           
    virtual void  setListenerReverb(float) /* RECON: unverified */ {}
    virtual float getListenerReverb() const /* RECON: unverified */ { return 0.0f; }                 
    virtual void  setDopplerEffect(float) /* RECON: unverified */ {}
    virtual float getDopplerEffect() const /* RECON: unverified */ { return 0.0f; }                  
    virtual void  update(int) /* RECON: unverified */ {}
    virtual void  setTinnitusSound(const char**, int) /* RECON: unverified */ {}
    virtual void  startTinnitus(float, float, float, float, int) /* RECON: unverified */ {}
    virtual void  stopTinnitus(bool) /* RECON: unverified */ {}
    virtual void  addTrigger(ISoundTemplate*) /* RECON: unverified */ {}
    virtual int   numTriggers() const /* RECON: unverified */ { return 0; }                          
    virtual void  setTrigger(ISound*) /* RECON: unverified */ {}
    virtual ISound* getTrigger() const /* RECON: unverified */ { return 0; }                         
    virtual void  removeTrigger(ISoundTemplate*) /* RECON: unverified */ {}
    virtual void  removeAllTriggers() /* RECON: unverified */ {}
    virtual void  setProperty(const char*, float) /* RECON: unverified */ {}
    virtual float getProperty(const char*) const /* RECON: unverified */ { return 0.0f; }            
    virtual void  setReverb(const char*) /* RECON: unverified */ {}
    virtual void  setSoundFileIO(ISoundFileIO*) /* RECON: unverified */ {}
    virtual void  setSoundTrace(ISoundTrace*) /* RECON: unverified */ {}
    virtual void* getSoundFiles(int*) /* RECON: unverified */ { return 0; }                          
    virtual void* get3dProviders(int*) /* RECON: unverified */ { return 0; }                         
    virtual void* getStats() /* RECON: unverified */ { return 0; }                                   
    virtual void  playAmbient(ISound*, float) /* RECON: unverified */ {}
    virtual void  stopAmbient(float) /* RECON: unverified */ {}
    virtual void  setInteractiveMode(bool) /* RECON: unverified */ {}
    virtual bool  getInteractiveMode() const /* RECON: unverified */ { return false; }               
    virtual int   getEaxVersion() const /* RECON: unverified */ { return 0; }                        
    virtual const PlayingSampleInfo* queryPlayingSamples(int*) /* RECON: unverified */ { return 0; }  
    virtual void  setProfilerClient(IProfilerClient*) /* RECON: unverified */ {}
    virtual bool  loadMusic(const char*) /* RECON: unverified */ { return true; }                    
    virtual bool  playMusic() /* RECON: unverified */ { return true; }                               
    virtual bool  stopMusic(float) /* RECON: unverified */ { return false; }                         
    virtual bool  getIsUnderwater() const /* RECON: unverified */ { return false; }                  
    virtual void  setIsUnderwater(bool) /* RECON: unverified */ {}
    virtual float getUnderwaterOcclusion() const /* RECON: unverified */ { return 0.0f; }            
    virtual void  setUnderwaterOcclusion(float) /* RECON: unverified */ {}
     
    virtual void  setSWReverb(float, float, float, float, float) /* RECON: unverified */ {}
     
    Vec3 m_zeroVector;
};


 

class ISound
{
public:
    virtual int   addRef() = 0;                                               
    virtual int   release() = 0;                                              
                                                                              
                                                                              
    virtual void  setSoundFlags(unsigned int) = 0;                            
    virtual unsigned int getSoundFlags() const = 0;                           
    virtual void  play() = 0;                                                 
    virtual void  play(int) = 0;                                              
    virtual void  playAt(const Vec3&) = 0;                                    
    virtual void  playAt(const Vec3&, int) = 0;                               
    virtual int   playSample(int) = 0;                                        
    virtual int   playSample(int, int) = 0;                                   
    virtual int   playSampleAt(const Vec3&, int) = 0;                         
    virtual int   playSampleAt(const Vec3&, int, int) = 0;                    
    virtual void  stop() = 0;                                                 
    virtual void  forceStop() = 0;                                            
    virtual bool  isPlaying() = 0;                                            
    virtual void  setParent(ISoundNode*) = 0;                                 
    virtual ISoundNode* getParent() const = 0;                                
    virtual void  setVolumeEvaluator(ISoundEvaluator*, const float*) = 0;     
    virtual ISoundEvaluator* getVolumeEvaluator() const = 0;                  
    virtual void  setPitchEvaluator(ISoundEvaluator*, const float*) = 0;      
    virtual ISoundEvaluator* getPitchEvaluator() const = 0;                   
    virtual void  setObstructionEvaluator(ISoundObstructionEvaluator*) = 0;   
    virtual ISoundObstructionEvaluator* getObstructionEvaluator() const = 0;  
    virtual void  setIs1PSound(bool) = 0;                                     
    virtual bool  getIs1PSound() const = 0;                                   
    virtual void  setUserData(int, void*) = 0;                                
    virtual void* getUserData(int) const = 0;                                 
    virtual void* getSampleInfo(int) const = 0;                               
    virtual ISoundTemplate* getTemplate() const = 0;                          
};

 
 
 
class NullSound : public ISound
{
public:
    NullSound() /* RECON: unverified */ {}                              

    virtual int   addRef()  /* RECON: unverified */ { return 1; }                                     
    virtual int   release() /* RECON: unverified */ { return 1; }                                     
    virtual void  setSoundFlags(unsigned int) /* RECON: unverified */ {}
    virtual unsigned int getSoundFlags() const /* RECON: unverified */ { return 0; }
    virtual void  play() /* RECON: unverified */ {}
    virtual void  play(int) /* RECON: unverified */ {}
    virtual void  playAt(const Vec3&) /* RECON: unverified */ {}
    virtual void  playAt(const Vec3&, int) /* RECON: unverified */ {}
    virtual int   playSample(int) /* RECON: unverified */ { return 0; }
    virtual int   playSample(int, int) /* RECON: unverified */ { return 0; }
    virtual int   playSampleAt(const Vec3&, int) /* RECON: unverified */ { return 0; }
    virtual int   playSampleAt(const Vec3&, int, int) /* RECON: unverified */ { return 0; }
    virtual void  stop() /* RECON: unverified */ {}
    virtual void  forceStop() /* RECON: unverified */ {}
    virtual bool  isPlaying() /* RECON: unverified */ { return false; }
    virtual void  setParent(ISoundNode*) /* RECON: unverified */ {}
    virtual ISoundNode* getParent() const /* RECON: unverified */ { return 0; }
    virtual void  setVolumeEvaluator(ISoundEvaluator*, const float*) /* RECON: unverified */ {}
    virtual ISoundEvaluator* getVolumeEvaluator() const /* RECON: unverified */ { return 0; }
    virtual void  setPitchEvaluator(ISoundEvaluator*, const float*) /* RECON: unverified */ {}
    virtual ISoundEvaluator* getPitchEvaluator() const /* RECON: unverified */ { return 0; }
    virtual void  setObstructionEvaluator(ISoundObstructionEvaluator*) /* RECON: unverified */ {}
    virtual ISoundObstructionEvaluator* getObstructionEvaluator() const /* RECON: unverified */ { return 0; }
    virtual void  setIs1PSound(bool) /* RECON: unverified */ {}
    virtual bool  getIs1PSound() const /* RECON: unverified */ { return false; }
    virtual void  setUserData(int, void*) /* RECON: unverified */ {}
    virtual void* getUserData(int) const /* RECON: unverified */ { return 0; }
    virtual void* getSampleInfo(int) const /* RECON: unverified */ { return 0; }
    virtual ISoundTemplate* getTemplate() const;    
};

 
 
extern ISound*         g_nullSound;
extern ISoundTemplate* g_nullSoundTemplate;
extern ISoundEngine*   g_nullSoundEngine;

}  
}  

#endif
