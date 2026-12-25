/* RECON: partial */ #line 1 "Game/ProfileManager.h"
 
 
 
#ifndef GAME_PROFILEMANAGER_H
#define GAME_PROFILEMANAGER_H
#include "../Core/IBase.h"
#include <string>
#include <vector>
#if !DEDICATED
namespace dice { namespace hfe {

struct OnlineProfileEntry {
    int profileId;                
    std::string nick;             
    std::string uniqueNick;       
};

struct OnlineProfile {
    OnlineProfile();  
     
    std::string email;            
    std::string password;         
    std::vector<OnlineProfileEntry> profiles;  
    int profileId;                
    std::string uniqueNick;       
};

struct ProfileInformation {
     
    ProfileInformation() : profileId(0) /* RECON: unverified */ {}
     
    int profileId;                
    std::string nick;             
    std::string uniqueNick;       
    std::string email;            
    std::string firstName;        
    std::string lastName;         
    std::string country;          
    int sex;                     
    int birthYear;                
    int birthMonth;               
    int birthDay;                 
};

class IProfileManager : public IBase {
public:
    virtual bool createOnlineAccount(const std::string& nick, const std::string& email,
        const std::string& password, const std::string& country) = 0;  
    virtual bool login(const std::string& uniqueNick, const std::string& password) = 0;  
    virtual bool loginAccount(const std::string& email, const std::string& password,
        const std::string& selectedUniqueNick) = 0;  
    virtual bool loginAlternate(const std::string& nick, const std::string& password) = 0;  
    virtual bool createProfile(const std::string& uniqueNick, const std::string& country) = 0;  
    virtual bool selectProfile(const std::string& name) = 0;  
    virtual void logout() = 0;  
    virtual OnlineProfile* getCurrentProfile() = 0;  
    virtual bool getProfileId(int& output) = 0;  
    virtual bool getUniqueNick(std::string& output) = 0;  
    virtual bool deleteProfile() = 0;  
    virtual bool getProfileInformation(int profileId, ProfileInformation& output) = 0;  
    virtual bool setProfileInformation(const ProfileInformation& value) = 0;  
    virtual bool isLoggedIn() = 0;  
    virtual bool update() = 0;  
    virtual bool requestNickSuggestions(const std::string& nick) = 0;  
    virtual bool getNickSuggestions(std::vector<std::string>& output) = 0;  
    virtual bool validateProfileName(const std::string& name, std::string& error) = 0;  
    virtual bool hasPendingTransition(std::string& output) = 0;  
    virtual void setPendingTransition(bool pending, const std::string& value) = 0;  
    virtual ~IProfileManager() /* RECON: unverified */ {}  
     
     
};

struct ProfileManagerFixture;
class ProfileManager : public IProfileManager {
public:
    ProfileManager();
    ~ProfileManager() ;
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    bool createOnlineAccount(const std::string&, const std::string&, const std::string&, const std::string&) ;
    bool login(const std::string&, const std::string&) ;
    bool loginAccount(const std::string&, const std::string&, const std::string&) ;
    bool loginAlternate(const std::string&, const std::string&) ;
    bool createProfile(const std::string&, const std::string&) ;
    bool selectProfile(const std::string&) ;
    void logout() ;
    OnlineProfile* getCurrentProfile() ;
    bool getProfileId(int&) ;
    bool getUniqueNick(std::string&) ;
    bool deleteProfile() ;
    bool getProfileInformation(int, ProfileInformation&) ;
    bool setProfileInformation(const ProfileInformation&) ;
    bool isLoggedIn() ;
    bool update() ;
    bool requestNickSuggestions(const std::string&) ;
    bool getNickSuggestions(std::vector<std::string>&) ;
    bool validateProfileName(const std::string&, std::string&) ;
    bool hasPendingTransition(std::string&) ;
    void setPendingTransition(bool, const std::string&) ;
private:
    friend struct ProfileManagerFixture;
     
     
    void        reportError(const std::string& message, bool asLocalizationId);
    std::string lastErrorString();
    void        setCurrentProfile(const std::string& email, const std::string& password,
                                  int profileId, const std::string& uniqueNick);
    void        fetchProfileList(std::vector<OnlineProfileEntry>& entries);
    void        installErrorCallback();
    bool        createStatsPlayer(int profileId, const std::string& country, const std::string& nick);

    int m_refCount;                            
    OnlineProfile* m_currentProfile;           
    void* m_connection;                        
    std::vector<std::string> m_nickSuggestions;  
    bool m_pendingTransition;                  
    std::string m_pendingTransitionString;      
};

} }
#endif
#endif
