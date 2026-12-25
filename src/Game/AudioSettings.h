/* RECON: partial */ #line 1 "Game/AudioSettings.h"
 
 
#ifndef GAME_AUDIOSETTINGS_H
#define GAME_AUDIOSETTINGS_H
#include "../Core/IBase.h"
#include <iosfwd>
#include <string>
#include <vector>
#if !DEDICATED
namespace dice { namespace hfe {

 
struct AudioSettingsData {
    AudioSettingsData();
    void reset();
    void copyFrom(const AudioSettingsData&);     
    bool differsFrom(const AudioSettingsData&) const;
     
     
    bool anyRestartFieldEqual(const AudioSettingsData&) const;
    void write(std::ostream&) const;
    bool voipEnabled;                           
    float voipPlaybackVolume;                   
    float voipCaptureVolume;                    
    float voipCaptureThreshold;                 
    bool voipBoostEnabled;                      
    bool voipUsePushToTalk;                      
    std::string provider;                       
    std::string soundQuality;                   
    float effectsVolume;                        
    float musicVolume;                          
    float helpVoiceVolume;                      
    bool englishOnlyVoices;                     
    bool enableEAX;                             
    bool alwaysAllowSystemOpenAL;               
    int forceNumberOfVoices;                    
};

struct AudioSettingsEnum {
    void add(const char* name, int value);
    int getValue(const char* name) const;         
    const char* getName(int value) const;         
    std::vector<std::string> names;
    std::vector<int> values;
};

 
 
 
class IAudioSettings : public IBase {
public:
    virtual std::string getFileName() = 0;
    virtual std::string getSettingsScript() = 0;
    virtual bool apply(bool reportErrors) = 0;   
    virtual bool hasChanges() = 0;               
    virtual void revertChanges() = 0;            
    virtual void setDefaults() = 0;              
                                                 
    virtual bool needsRestart() = 0;             
    virtual bool hasEax() = 0;                   
    virtual bool hasZenithBoard() = 0;           
    virtual int  getStatus() = 0;                
    virtual bool  getVoipEnabled() const = 0;
    virtual void  setVoipEnabled(bool value) = 0;            
    virtual float getVoipPlaybackVolume() const = 0;
    virtual void  setVoipPlaybackVolume(float value) = 0;
    virtual float getVoipCaptureVolume() const = 0;
    virtual void  setVoipCaptureVolume(float value) = 0;     
    virtual float getVoipCaptureThreshold() const = 0;
    virtual void  setVoipCaptureThreshold(float value) = 0;
    virtual bool  getVoipBoostEnabled() const = 0;
    virtual void  setVoipBoostEnabled(bool value) = 0;       
    virtual bool  getVoipUsePushToTalk() const = 0;
    virtual void  setVoipUsePushToTalk(bool value) = 0;
    virtual std::string getProvider() const = 0;
    virtual void  setProvider(std::string value) = 0;        
    virtual std::string getSoundQuality() const = 0;
    virtual void  setSoundQuality(std::string value) = 0;    
    virtual float getEffectsVolume() const = 0;
    virtual void  setEffectsVolume(float value) = 0;         
    virtual float getMusicVolume() const = 0;
    virtual void  setMusicVolume(float value) = 0;
    virtual float getHelpVoiceVolume() const = 0;
    virtual void  setHelpVoiceVolume(float value) = 0;       
    virtual bool  getEnglishOnlyVoices() const = 0;
    virtual void  setEnglishOnlyVoices(bool value) = 0;
    virtual bool  getEnableEAX() const = 0;
    virtual void  setEnableEAX(bool value) = 0;              
    virtual std::vector<std::string> getProviderNames(int* count) = 0;       
    virtual std::vector<std::string> getSoundQualityNames(int* count) = 0;   
    virtual bool  getAlwaysAllowSystemOpenAL() const = 0;    
    virtual void  setAlwaysAllowSystemOpenAL(bool value) = 0;  
    virtual int   getForceNumberOfVoices() const = 0;        
    virtual void  setForceNumberOfVoices(int value) = 0;     
     
};

struct AudioSettingsFixture;
class AudioSettings  : public IAudioSettings {
public:
    AudioSettings();                             
     
     
    ~AudioSettings();
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    std::string getFileName() ;
    std::string getSettingsScript() ;
    bool apply(bool reportErrors) ;
    bool hasChanges() ;
    void revertChanges() ;
    void setDefaults() ;
    bool needsRestart() ;                
    bool hasEax() ;                      
    bool hasZenithBoard() ;              
    int  getStatus()  /* RECON: unverified */ { return m_status; }    
     
     
    bool  getVoipEnabled() const                 /* RECON: unverified */ { return m_pending.voipEnabled; }              
 
    void  setVoipEnabled(bool value)             /* RECON: unverified */ { m_pending.voipEnabled = value; }             
 
    float getVoipPlaybackVolume() const          /* RECON: unverified */ { return m_pending.voipPlaybackVolume; }       
 
    void  setVoipPlaybackVolume(float value)     /* RECON: unverified */ { m_pending.voipPlaybackVolume = value; }      
    float getVoipCaptureVolume() const           /* RECON: unverified */ { return m_pending.voipCaptureVolume; }        
    void  setVoipCaptureVolume(float value)      /* RECON: unverified */ { m_pending.voipCaptureVolume = value; }       
 
    float getVoipCaptureThreshold() const        /* RECON: unverified */ { return m_pending.voipCaptureThreshold; }     
 
    void  setVoipCaptureThreshold(float value)   /* RECON: unverified */ { m_pending.voipCaptureThreshold = value; }    
    bool  getVoipBoostEnabled() const            /* RECON: unverified */ { return m_pending.voipBoostEnabled; }         
    void  setVoipBoostEnabled(bool value)        /* RECON: unverified */ { m_pending.voipBoostEnabled = value; }        
    bool  getVoipUsePushToTalk() const           /* RECON: unverified */ { return m_pending.voipUsePushToTalk; }        
    void  setVoipUsePushToTalk(bool value)       /* RECON: unverified */ { m_pending.voipUsePushToTalk = value; }       
 
    std::string getProvider() const              /* RECON: unverified */ { return m_pending.provider; }                 
 
    void  setProvider(std::string value)         /* RECON: unverified */ { m_pending.provider = value; }                
 
    std::string getSoundQuality() const          /* RECON: unverified */ { return m_pending.soundQuality; }             
 
    void  setSoundQuality(std::string value)     /* RECON: unverified */ { m_pending.soundQuality = value; }            
    float getEffectsVolume() const               /* RECON: unverified */ { return m_pending.effectsVolume; }            
    void  setEffectsVolume(float value)          /* RECON: unverified */ { m_pending.effectsVolume = value; }           
    float getMusicVolume() const                 /* RECON: unverified */ { return m_pending.musicVolume; }              
    void  setMusicVolume(float value)            /* RECON: unverified */ { m_pending.musicVolume = value; }             
    float getHelpVoiceVolume() const             /* RECON: unverified */ { return m_pending.helpVoiceVolume; }          
    void  setHelpVoiceVolume(float value)        /* RECON: unverified */ { m_pending.helpVoiceVolume = value; }         
    bool  getEnglishOnlyVoices() const           /* RECON: unverified */ { return m_pending.englishOnlyVoices; }        
    void  setEnglishOnlyVoices(bool value)       /* RECON: unverified */ { m_pending.englishOnlyVoices = value; }       
    bool  getEnableEAX() const                   /* RECON: unverified */ { return m_pending.enableEAX; }                
 
    void  setEnableEAX(bool value)               /* RECON: unverified */ { m_pending.enableEAX = value; }               
    std::vector<std::string> getProviderNames(int* count) ;        
    std::vector<std::string> getSoundQualityNames(int* count) ;    
 
    bool  getAlwaysAllowSystemOpenAL() const     /* RECON: unverified */ { return m_pending.alwaysAllowSystemOpenAL; }  
 
    void  setAlwaysAllowSystemOpenAL(bool value) /* RECON: unverified */ { m_pending.alwaysAllowSystemOpenAL = value; } 
    int   getForceNumberOfVoices() const         /* RECON: unverified */ { return m_pending.forceNumberOfVoices; }      
    void  setForceNumberOfVoices(int value)      /* RECON: unverified */ { m_pending.forceNumberOfVoices = value; }     
private:
    friend struct AudioSettingsFixture;
    bool applyRecord(AudioSettingsData& data, bool reportErrors);  
    void reportError(const std::string& message);  
    int m_refCount;                              
    int m_status;                                
    AudioSettingsEnum m_providers;               
    AudioSettingsEnum m_qualities;               
    AudioSettingsData m_current;                 
    AudioSettingsData m_pending;                 
};

} }
#endif
#endif
