/* RECON: partial */ #line 1 "Game/LocalProfileManager.h"
 
 
 
 
#ifndef GAME_LOCALPROFILEMANAGER_H
#define GAME_LOCALPROFILEMANAGER_H
#include "../Core/IBase.h"
#include "IEventListener.h"
#include <string>
#include <vector>
 
 
namespace dice { namespace hfe {

struct LocalProfile {
    LocalProfile();  
    ~LocalProfile() /* RECON: unverified */ {}  
    std::string name;         
    std::string profileName;  
    std::string nick;         
    std::string gamespyNick;  
    std::string email;        
    std::string password;     
    float totalPlayedTime;  
    int numTimesLoggedIn;   
};

struct LocalDemoBookmark {
     
    std::string field00, field1c, field38, field54;
};

class ILocalProfileManager : public IBase {
public:
    virtual bool hasDefaultProfile() = 0;
    virtual bool createDefaultProfile() = 0;
    virtual bool init() = 0;
    virtual bool login(int profileIndex, const std::string& unusedName,
                       const std::string& password) = 0;  
    virtual void shutdown() = 0;              
    virtual bool createProfile(const std::string& profileName, const std::string& nick) = 0;
    virtual bool deleteProfile(int profileIndex) = 0;
    virtual bool createOnlineAccount(const std::string& nick, const std::string& email,
                                     const std::string& password, const std::string& country) = 0;  
     
     
    virtual bool hasCurrentProfile(int ignored) = 0;
     
     
    virtual bool slot34(int ignored, int ignored2) = 0;
    virtual bool hasProfile(const std::string& profileName) = 0;
    virtual bool loadCurrentProfile() = 0;  
    virtual bool saveCurrentProfile() = 0;
    virtual LocalProfile* getCurrentProfile() = 0;
    virtual bool getLocalProfiles(std::vector<LocalProfile>& output, bool validOnly) = 0;
    virtual std::string getProfilesPath() = 0;  
    virtual bool findProfileDirectory(const std::string& profileName, std::string& directory) = 0;
    virtual bool loadProfileFile(const std::string& relativePath) = 0;
    virtual bool applySettings(bool audioOnly) = 0;
    virtual bool loginOnline(const std::string& name, const std::string& password, bool remember) = 0;  
    virtual bool loginOnlineAlternate(const std::string& name, const std::string& password, bool remember) = 0;
    virtual void setName(const std::string& value) = 0;
    virtual void setGamespyNick(const std::string& value) = 0;
    virtual void setEmail(const std::string& value) = 0;  
    virtual void setPassword(const std::string& value, bool encoded) = 0;
    virtual void setNick(const std::string& value) = 0;
    virtual void setNumTimesLoggedIn(int value) = 0;
    virtual std::string getName() = 0;  
    virtual std::string getGamespyNick() = 0;
    virtual std::string getEmail() = 0;
    virtual std::string getPassword() = 0;
    virtual std::string getNick() = 0;  
    virtual int getNumTimesLoggedIn() = 0;
    virtual bool hasDefaultVoiceSettings() = 0;
    virtual bool loadVoiceSettings() = 0;
    virtual bool saveVoiceSettings() = 0;  
    virtual bool readVoiceSettings(float& playback, float& capture, float& threshold, bool& boost) = 0;  
    virtual void addDemoBookmark(const std::string& field00, const std::string& field1c, const std::string& field38, const std::string& field54) = 0;  
    virtual unsigned int getNumDemoBookmarks() = 0;  
    virtual LocalDemoBookmark* getDemoBookmark(unsigned int index) = 0;  
    virtual bool removeDemoBookmark(unsigned int index) = 0;  
    virtual float getTotalPlayedTime() = 0;  
    virtual void setTotalPlayedTime(float value) = 0;  
    virtual bool validateProfileName(const std::string& name, std::string& error) = 0;  
    virtual bool quickLogin(const std::string& name, const std::string& password) = 0;  
    virtual bool saveGlobalSettings() = 0;  
    virtual bool validateProfileFiles(const std::string& directory) = 0;  
     
     
     
    virtual int getLoginProfileIndex() = 0;       
    virtual std::string getLoginPassword() = 0;   
     
     
     
     
};

#if !DEDICATED
struct LocalProfileFixture;
class LocalProfileManager  : public ILocalProfileManager, public IEventListener {
public:
    LocalProfileManager();                        
     
     
     
    ~LocalProfileManager();                       
    static IBase* create(unsigned int iid, IBase* outer);  
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    bool hasDefaultProfile() ;             
    bool createDefaultProfile() ;          
    bool init() ;                          
    bool login(int profileIndex, const std::string& unusedName, const std::string& password) ;
    void shutdown() ;                      
    bool createProfile(const std::string& profileName, const std::string& nick) ;
    bool deleteProfile(int profileIndex) ;
    bool createOnlineAccount(const std::string& nick, const std::string& email,
                             const std::string& password, const std::string& country) ;
    bool hasCurrentProfile(int ignored) ;
    bool slot34(int ignored, int ignored2) ;
    bool hasProfile(const std::string& profileName) ;
    bool loadCurrentProfile() ;
    bool saveCurrentProfile() ;
    LocalProfile* getCurrentProfile() ;
    bool getLocalProfiles(std::vector<LocalProfile>& output, bool validOnly) ;
    std::string getProfilesPath() ;
    bool findProfileDirectory(const std::string& profileName, std::string& directory) ;
    bool loadProfileFile(const std::string& relativePath) ;
    bool applySettings(bool audioOnly) ;
    bool loginOnline(const std::string& name, const std::string& password, bool remember) ;
    bool loginOnlineAlternate(const std::string& name, const std::string& password, bool remember) ;
    void setName(const std::string& value) ;
    void setGamespyNick(const std::string& value) ;
    void setEmail(const std::string& value) ;
    void setPassword(const std::string& value, bool encoded) ;
    void setNick(const std::string& value) ;
    void setNumTimesLoggedIn(int value) ;
    std::string getName() ;
    std::string getGamespyNick() ;
    std::string getEmail() ;
    std::string getPassword() ;
    std::string getNick() ;
    int getNumTimesLoggedIn() ;
    bool hasDefaultVoiceSettings() ;
    bool loadVoiceSettings() ;
    bool saveVoiceSettings() ;
    bool readVoiceSettings(float& playback, float& capture, float& threshold, bool& boost) ;
    void addDemoBookmark(const std::string& field00, const std::string& field1c, const std::string& field38, const std::string& field54) ;
    unsigned int getNumDemoBookmarks() ;
    LocalDemoBookmark* getDemoBookmark(unsigned int index) ;
    bool removeDemoBookmark(unsigned int index) ;
    float getTotalPlayedTime() ;
    void setTotalPlayedTime(float value) ;
    bool validateProfileName(const std::string& name, std::string& error) ;
    bool quickLogin(const std::string& name, const std::string& password) ;
    bool saveGlobalSettings() ;
    bool validateProfileFiles(const std::string& directory) ;
    int getLoginProfileIndex() ;
    std::string getLoginPassword() ;
    void handleEvent(EventCategory, unsigned int, EventNode*, void*) ;  
     
     
    void applyFirstStartVideoDefaults();
private:
    friend struct LocalProfileFixture;
    void reportProfileError(const std::string& message);  
    bool writeProfileFile(const std::string& path, const std::string& contents);  
    bool setMapListPath();  
    int m_refCount;                             
    LocalProfile* m_currentProfile;              
    std::vector<LocalDemoBookmark> m_demoBookmarks;  
    bool m_hasDefaultProfile;                   
    bool m_profilesDirty;                       
    bool m_filterValidProfiles;                 
    std::vector<LocalProfile> m_profiles;         
    int m_field34;                              
    std::string m_field38;                      
    bool m_field54;
};

#endif  
} }
#endif
