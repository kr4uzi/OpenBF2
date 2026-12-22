#line 1 "Sound/NullSound.h"
 
 
 
 
 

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
    virtual void  setFilename(const char*) {}                        
    virtual const char* getFilename() const;
    virtual void  setFilenames(const char**, int) {}
    virtual const char** getFilenames(int*) const;
    virtual void  setLoopCount(unsigned int) {}
    virtual unsigned int getLoopCount() const { return 0; }
    virtual void  setVolume(float) {}
    virtual float getVolume() const { return 0.0f; }                 
    virtual void  setVolumeEnvelope(float, float, float, float, bool,
                                    unsigned int, const SoundEnvelopePoint*) {}
    virtual const SoundEnvelopePoint* getVolumeEnvelope(
                                    float*, float*, float*, float*, bool*, unsigned int*)
                                    { return 0; }
    virtual void* getVolumeEvaluator() const { return 0; }
    virtual void  setPitch(float) {}
    virtual float getPitch() const { return 0.0f; }                  
    virtual void  setPitchEnvelope(float, float, float, float, bool,
                                   unsigned int, const SoundEnvelopePoint*) {}
    virtual const SoundEnvelopePoint* getPitchEnvelope(
                                   float*, float*, float*, float*, bool*, unsigned int*)
                                   { return 0; }
    virtual void* getPitchEvaluator() const { return 0; }
    virtual void  setVolumeGroup(int) {}
    virtual int   getVolumeGroup() const { return 0; }
    virtual void  setPan(float) {}
    virtual float getPan() const { return 0.0f; }
    virtual void  setMinDistance(float) {}
    virtual float getMinDistance() const { return 0.0f; }            
    virtual void  setHalfVolumeDistance(float) {}
    virtual float getHalfVolumeDistance() const { return 0.0f; }     
    virtual void  setIs3dSound(bool) {}
    virtual bool  getIs3dSound() const { return false; }
    virtual void  setStopType(int) {}
    virtual int   getStopType() const { return 0; }
    virtual void  setReverbLevel(float) {}
    virtual float getReverbLevel() const { return 0.0f; }            
    virtual void  setPosition(const Vec3&) {}
    virtual const Vec3& getPosition() const;
    virtual void  setDirection(const Vec3&) {}
    virtual const Vec3& getDirection() const;
    virtual void  setRadius(float) {}
    virtual float getRadius() const { return 0.0f; }                 
    virtual void  setConeInnerAngle(float) {}
    virtual float getConeInnerAngle() const { return 0.0f; }
    virtual void  setConeOuterAngle(float) {}
    virtual float getConeOuterAngle() const { return 0.0f; }
    virtual void  setConeOuterVolume(float) {}
    virtual float getConeOuterVolume() const { return 0.0f; }
    virtual void  setGlobalEffectLevel(float) {}
    virtual float getGlobalEffectLevel() const { return 0.0f; }
    virtual void  setIsUsed() {}
    virtual void  setMaxSamples(SoundQuality, int) {}
    virtual int   getMaxSamples(SoundQuality) const { return 0; }
    virtual void  setFlags(unsigned int) {}
    virtual unsigned int getFlags() const { return 0; }
    virtual SoundFile* checkSampleAvailable(int) const { return 0; }
    virtual ISound* createSound();
     

    Vec3 m_zeroVector;                          
};

class NullSoundEngine : public ISoundEngine
{
public:
    NullSoundEngine();                          

    virtual int   initialize(SoundQuality, const char*, int) { return 4; }
     
    virtual bool  isInitialized() const { return false; }                         
    virtual void  shutdown() {}
    virtual int   getQualityLevel() const { return 0; }
    virtual ISoundTemplate* createTemplate();
     
    virtual void  loadSoundFiles() {}
    virtual void  stopAllSamples() {}
    virtual void  setMasterVolume(float) {}
    virtual float getMasterVolume() const { return 0.0f; }
    virtual void  setVolumeForGroup(int, float) {}
    virtual float getVolumeForGroup(int) const { return 0.0f; }
    virtual void  setListenerPosition(const Vec3*) {}
     
    virtual const Vec3* getListenerPosition() const { return &m_zeroVector; }           
    virtual void  setListenerOrientation(const Vec3*, const Vec3*) {}
    virtual const Vec3* getListenerOrientationFacing() const { return &m_zeroVector; }  
    virtual const Vec3* getListenerOrientationUp() const { return &m_zeroVector; }      
    virtual void  setListenerVelocity(const Vec3*) {}
    virtual const Vec3* getListenerVelocity() const { return &m_zeroVector; }           
    virtual void  setListenerReverb(float) {}
    virtual float getListenerReverb() const { return 0.0f; }                 
    virtual void  setDopplerEffect(float) {}
    virtual float getDopplerEffect() const { return 0.0f; }                  
    virtual void  update(int) {}
    virtual void  setTinnitusSound(const char**, int) {}
    virtual void  startTinnitus(float, float, float, float, int) {}
    virtual void  stopTinnitus(bool) {}
    virtual void  addTrigger(ISoundTemplate*) {}
    virtual int   numTriggers() const { return 0; }                          
    virtual void  setTrigger(ISound*) {}
    virtual ISound* getTrigger() const { return 0; }                         
    virtual void  removeTrigger(ISoundTemplate*) {}
    virtual void  removeAllTriggers() {}
    virtual void  setProperty(const char*, float) {}
    virtual float getProperty(const char*) const { return 0.0f; }            
    virtual void  setReverb(const char*) {}
    virtual void  setSoundFileIO(ISoundFileIO*) {}
    virtual void  setSoundTrace(ISoundTrace*) {}
    virtual void* getSoundFiles(int*) { return 0; }                          
    virtual void* get3dProviders(int*) { return 0; }                         
    virtual void* getStats() { return 0; }                                   
    virtual void  playAmbient(ISound*, float) {}
    virtual void  stopAmbient(float) {}
    virtual void  setInteractiveMode(bool) {}
    virtual bool  getInteractiveMode() const { return false; }               
    virtual int   getEaxVersion() const { return 0; }                        
    virtual const PlayingSampleInfo* queryPlayingSamples(int*) { return 0; }  
    virtual void  setProfilerClient(IProfilerClient*) {}
    virtual bool  loadMusic(const char*) { return true; }                    
    virtual bool  playMusic() { return true; }                               
    virtual bool  stopMusic(float) { return false; }                         
    virtual bool  getIsUnderwater() const { return false; }                  
    virtual void  setIsUnderwater(bool) {}
    virtual float getUnderwaterOcclusion() const { return 0.0f; }            
    virtual void  setUnderwaterOcclusion(float) {}
     
    virtual void  setSWReverb(float, float, float, float, float) {}
     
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
    NullSound() {}                              

    virtual int   addRef()  { return 1; }                                     
    virtual int   release() { return 1; }                                     
    virtual void  setSoundFlags(unsigned int) {}
    virtual unsigned int getSoundFlags() const { return 0; }
    virtual void  play() {}
    virtual void  play(int) {}
    virtual void  playAt(const Vec3&) {}
    virtual void  playAt(const Vec3&, int) {}
    virtual int   playSample(int) { return 0; }
    virtual int   playSample(int, int) { return 0; }
    virtual int   playSampleAt(const Vec3&, int) { return 0; }
    virtual int   playSampleAt(const Vec3&, int, int) { return 0; }
    virtual void  stop() {}
    virtual void  forceStop() {}
    virtual bool  isPlaying() { return false; }
    virtual void  setParent(ISoundNode*) {}
    virtual ISoundNode* getParent() const { return 0; }
    virtual void  setVolumeEvaluator(ISoundEvaluator*, const float*) {}
    virtual ISoundEvaluator* getVolumeEvaluator() const { return 0; }
    virtual void  setPitchEvaluator(ISoundEvaluator*, const float*) {}
    virtual ISoundEvaluator* getPitchEvaluator() const { return 0; }
    virtual void  setObstructionEvaluator(ISoundObstructionEvaluator*) {}
    virtual ISoundObstructionEvaluator* getObstructionEvaluator() const { return 0; }
    virtual void  setIs1PSound(bool) {}
    virtual bool  getIs1PSound() const { return false; }
    virtual void  setUserData(int, void*) {}
    virtual void* getUserData(int) const { return 0; }
    virtual void* getSampleInfo(int) const { return 0; }
    virtual ISoundTemplate* getTemplate() const;    
};

 
 
extern ISound*         g_nullSound;
extern ISoundTemplate* g_nullSoundTemplate;
extern ISoundEngine*   g_nullSoundEngine;

}  
}  

#endif
