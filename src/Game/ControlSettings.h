#line 1 "Game/ControlSettings.h"
 
 
#ifndef GAME_CONTROLSETTINGS_H
#define GAME_CONTROLSETTINGS_H
#include "../Core/IBase.h"
#include <string>
#if !DEDICATED
namespace dice { namespace hfe {
namespace io { class IControlMap; }

 
 
 
class IControlSettings : public IBase {
public:
    virtual std::string getFileName() = 0;                     
    virtual std::string getSettingsScript() = 0;               
    virtual bool restoreControlMaps() = 0;                     
    virtual void backupControlMaps() = 0;                      
    virtual void backupControlMapsByName() = 0;                
    virtual bool setDefaults() = 0;                            
    virtual void resetControlMaps() = 0;                       
    virtual void updateInputDevices() = 0;                     
    virtual int mapNextInput(int input, bool alternate, int unused, bool second, bool gameInput) = 0;  
    virtual bool selectControlMap(const std::string& name) = 0;  
    virtual bool getBindingDescription(io::IControlMap* map, int input, bool alternate, bool second,
                                       bool gameInput, std::string& key, std::wstring& text) = 0;
    virtual std::string getActiveControlMapName() = 0;         
    virtual float getMouseSensitivity() = 0;                   
    virtual void setMouseSensitivity(float) = 0;
     
     
    virtual float getSlot48() = 0;                             
    virtual void setSlot4C(float) = 0;                         
    virtual float getSlot50() = 0;                             
    virtual void setSlot54(float) = 0;                         
    virtual float getYawFactor() = 0;                          
    virtual void setYawFactor(float) = 0;                      
    virtual float getPitchFactor() = 0;                        
    virtual void setPitchFactor(float) = 0;
    virtual bool getInvertMouse() = 0;                         
    virtual void setInvertMouse(bool) = 0;                     
    virtual float getKeyboardSensitivity() = 0;                
    virtual void setKeyboardSensitivity(float) = 0;
    virtual bool apply() = 0;                                  
    virtual void deleteControlMapBackups() = 0;                
    virtual void activateMouse() = 0;                          
    virtual void deactivateMouse() = 0;                        
    virtual bool isMappingInput() = 0;                         
    virtual void setMappingInput(bool) = 0;                    
    virtual std::string getMappedInputName() = 0;              
     
};

struct ControlSettingsFixture;
class ControlSettings  : public IControlSettings {
public:
    ControlSettings();                                         
     
     
    ~ControlSettings();                                        
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;                                    
    int getRef() ;                                     
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    std::string getFileName() ;
    std::string getSettingsScript() ;
    bool restoreControlMaps() ;
    void backupControlMaps() ;
    void backupControlMapsByName() ;
    bool setDefaults() ;
    void resetControlMaps() ;
    void updateInputDevices() ;
    int mapNextInput(int input, bool alternate, int unused, bool second, bool gameInput) ;
    bool selectControlMap(const std::string& name) ;
    bool getBindingDescription(io::IControlMap* map, int input, bool alternate, bool second,
                               bool gameInput, std::string& key, std::wstring& text) ;
    std::string getActiveControlMapName() ;
    float getMouseSensitivity() ;            void setMouseSensitivity(float value) ;
    float getSlot48() ;                      void setSlot4C(float value) ;
    float getSlot50() ;                      void setSlot54(float value) ;
    float getYawFactor() ;                   void setYawFactor(float value) ;
    float getPitchFactor() ;                 void setPitchFactor(float value) ;
    bool getInvertMouse() ;                  void setInvertMouse(bool value) ;
    float getKeyboardSensitivity() ;         void setKeyboardSensitivity(float value) ;
    bool apply() ;
    void deleteControlMapBackups() ;
    void activateMouse() ;
    void deactivateMouse() ;
    bool isMappingInput() ;
    void setMappingInput(bool value) ;
    std::string getMappedInputName() ;
private:
    friend struct ControlSettingsFixture;
    int m_refCount;                           
    bool m_mappingInput;                      
    io::IControlMap* m_map;                   
    std::string m_mappedInputName;            
};

} }
#endif
#endif
