#line 1 "Game/GlobalSettings.h"
 
#ifndef GAME_GLOBALSETTINGS_H
#define GAME_GLOBALSETTINGS_H
#include "../Core/IBase.h"
#include <string>
#if !DEDICATED
namespace dice { namespace hfe {

 
 
class IGlobalSettings : public IBase {
public:
    virtual std::string getFileName() = 0;                   
    virtual std::string getSettingsScript() = 0;             
    virtual bool apply() = 0;                                
    virtual void setDefaults() = 0;                          
    virtual std::string getDefaultUser() = 0;                
    virtual void setDefaultUser(std::string value) = 0;      
    virtual std::string getNamePrefix() = 0;                 
    virtual void setNamePrefix(std::string value) = 0;       
};

class GlobalSettings  : public IGlobalSettings {
public:
    GlobalSettings();                                        
    ~GlobalSettings();                                       
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;                                  
    int getRef() ;                                   
    int release() ;                                  
    void* queryInterface(unsigned int iid) const ;
    std::string getFileName() ;
    std::string getSettingsScript() ;
    bool apply() ;
    void setDefaults() ;
    std::string getDefaultUser() ;
    void setDefaultUser(std::string value) ;
    std::string getNamePrefix() ;
    void setNamePrefix(std::string value) ;

private:
    friend struct GlobalSettingsFixture;
    int m_refCount;                                          
    std::string m_defaultUser;                               
    std::string m_namePrefix;                                
};

} }
#endif
#endif
