#line 1 "Sound/SoundObjectTemplate.h"
 
 
 
 
 

#ifndef SOUND_SOUNDOBJECTTEMPLATE_H      
#define SOUND_SOUNDOBJECTTEMPLATE_H

#include <vector>
#include "NullSound.h"
#include "ISoundObjectTemplate.h"
#include "../Game/Objects/ObjectTemplate.h"

namespace dice {
namespace hfe {

 
 
 
void setTemplateFilenames(ISoundTemplate* impl, const std::string& filenames);
 
void parseTemplateFilenames(std::vector<const char*>* out, std::string* scratch,
                            const std::string& filenames);
void parseTemplateFilenames(std::vector<const char*>* out, std::string* scratch,
                            const std::string& filenames);

class SoundObjectTemplate : public world::ObjectTemplate, public ISoundObjectTemplate
{
public:
    SoundObjectTemplate();                                     

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      

    virtual unsigned int getClassID() const;                   
    virtual ~SoundObjectTemplate();                            
    virtual void templateInitialize();                         
                                                               
                                                               
    virtual bool writeBinary(io::IStream*) const;              
    virtual bool readBinary(io::IStream*);                     
    virtual void* queryImplementation(unsigned int classId);   
    virtual world::IObject* createObject() const;              
                                                               
    virtual void preCache() const;                             
    virtual bool makeScript(io::IStream*);

     
    virtual void  setIsUsed();                                 
    virtual void  setFilename(const std::string&);             
    virtual std::string getFilename() const;
    virtual void  setVolumeEnvelope(const std::string&);
    virtual std::string getVolumeEnvelope() const;
    virtual void  setPitchEnvelope(const std::string&);
    virtual std::string getPitchEnvelope() const;
    virtual void  setLoopCount(int);                           
    virtual int   getLoopCount() const;                        
    virtual void  setVolume(float);                            
    virtual float getVolume() const;                           
    virtual void  setPitch(float);
    virtual float getPitch() const;
    virtual void  setMinDistance(float);
    virtual float getMinDistance() const;
    virtual void  setHalfVolumeDistance(float);                
    virtual float getHalfVolumeDistance() const;
    virtual void  setReverbLevel(float);
    virtual float getReverbLevel() const;
    virtual void  setSoundRadius(float);
    virtual float getSoundRadius() const;
    virtual void  setLowSamples(int);                          
    virtual int   getLowSamples() const;                       
    virtual void  setMediumSamples(int);                       
    virtual int   getMediumSamples() const;                    
    virtual void  setRelativeTransformation(const Mat4*);      
    virtual ISoundTemplate* impl() const;                      

     
    void tweak(float volume, float pitch, float minDistance, float halfVolumeDistance,
               float reverbLevel, float soundRadius);

    volatile int             m_refCount;                                
    ISoundTemplate* m_impl;                                    
    float           m_volume;                                  
    float           m_pitch;                                   
    float           m_minDistance;                             
    float           m_halfVolumeDistance;                      
    float           m_reverbLevel;                             
    float           m_soundRadius;                             
    float           m_volumeMultiplier;                        
    float           m_pitchMultiplier;                         
    float           m_minDistanceMultiplier;                   
    float           m_halfVolumeDistanceMultiplier;            
    float           m_reverbLevelMultiplier;                   
    float           m_soundRadiusMultiplier;                   
    unsigned char   m_isAmbientAnimSound;                      
};

}  
}  

#endif
