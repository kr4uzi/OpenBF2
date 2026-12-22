#line 1 "Sound/ISoundObjectTemplate.h"
 

#ifndef SOUND_ISOUNDOBJECTTEMPLATE_H      
#define SOUND_ISOUNDOBJECTTEMPLATE_H

#include <string>
#include "../Core/IBase.h"

namespace dice {
namespace hfe {

struct Mat4;                            
class ISoundTemplate;                   

class ISoundObjectTemplate : public IBase
{
public:
     
    virtual void  setIsUsed() = 0;                                            
    virtual void  setFilename(const std::string&) = 0;                        
    virtual std::string getFilename() const = 0;                              
    virtual void  setVolumeEnvelope(const std::string&) = 0;                  
    virtual std::string getVolumeEnvelope() const = 0;                        
    virtual void  setPitchEnvelope(const std::string&) = 0;                   
    virtual std::string getPitchEnvelope() const = 0;                         
    virtual void  setLoopCount(int) = 0;                                      
    virtual int   getLoopCount() const = 0;                                   
    virtual void  setVolume(float) = 0;                                       
    virtual float getVolume() const = 0;                                      
    virtual void  setPitch(float) = 0;                                        
    virtual float getPitch() const = 0;                                       
    virtual void  setMinDistance(float) = 0;                                  
    virtual float getMinDistance() const = 0;                                 
    virtual void  setHalfVolumeDistance(float) = 0;                           
    virtual float getHalfVolumeDistance() const = 0;                          
    virtual void  setReverbLevel(float) = 0;                                  
    virtual float getReverbLevel() const = 0;                                 
    virtual void  setSoundRadius(float) = 0;                                  
    virtual float getSoundRadius() const = 0;                                 
    virtual void  setLowSamples(int) = 0;                                     
    virtual int   getLowSamples() const = 0;                                  
    virtual void  setMediumSamples(int) = 0;                                  
    virtual int   getMediumSamples() const = 0;                               
    virtual void  setRelativeTransformation(const Mat4*) = 0;                 
    virtual ISoundTemplate* impl() const = 0;                                 
};

}  
}  

#endif
