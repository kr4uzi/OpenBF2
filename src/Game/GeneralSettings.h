/* RECON: partial */ #line 1 "Game/GeneralSettings.h"
 
#ifndef GAME_GENERALSETTINGS_H
#define GAME_GENERALSETTINGS_H
#include <string>
#include <vector>
#include "../Core/IBase.h"
 
 
namespace dice { namespace hfe {

 
 
struct GeneralServerEntry {
    std::string name;       
    std::string address;    
    int queryPort;          
    int lastPlayed;         
};

 
 
struct GeneralSettingsRgba { int red, green, blue, alpha; };
struct GeneralSettingsRgb  { int red, green, blue; };

 
 
 
class IGeneralSettings : public IBase {
public:
    virtual std::string getFileName() = 0;
    virtual std::string getSettingsScript() = 0;
    virtual bool apply() = 0;                                        
    virtual void setDefaults() = 0;                                  
    virtual void setDefaultValues() = 0;                             
    virtual void cancel() = 0;                                       
    virtual std::string getSortKey() const = 0;
    virtual void setSortKey(std::string value) = 0;                  
    virtual int  getSortOrder() const = 0;                           
    virtual void setSortOrder(int value) = 0;
    virtual int  getNumRoundsPlayed() const = 0;                     
    virtual void setNumRoundsPlayed(int value) = 0;                  
    virtual std::string getServerFilter() const = 0;                 
    virtual void setServerFilter(std::string value) = 0;             
    virtual float getHUDTransparency() const = 0;                    
    virtual void setHUDTransparency(float value) = 0;                
    virtual GeneralSettingsRgba getCrosshairColor() const = 0;
    virtual void setCrosshairColor(int red, int green, int blue, int alpha) = 0;
    virtual GeneralSettingsRgb getBuddytagColor() const = 0;
    virtual void setBuddytagColor(int red, int green, int blue) = 0;  
    virtual GeneralSettingsRgb getSquadtagColor() const = 0;
    virtual void setSquadtagColor(int red, int green, int blue) = 0;
    virtual bool getMinimapRotate() const = 0;                       
    virtual void setMinimapRotate(bool value) = 0;                   
    virtual float getMinimapTransparency() const = 0;
    virtual void setMinimapTransparency(float value) = 0;            
    virtual bool getViewIntroMovie() const = 0;
    virtual void setViewIntroMovie(bool value) = 0;                  
    virtual bool getOutOfVoting() const = 0;
    virtual void setOutOfVoting(bool value) = 0;
    virtual std::string getBFTVSaveDirectory() const = 0;            
    virtual void setBFTVSaveDirectory(std::string value) = 0;        
    virtual bool getConfirmQuit() const = 0;
    virtual void setConfirmQuit(bool value) = 0;
    virtual float getMapIconAlphaTransparency() const = 0;           
    virtual void setMapIconAlphaTransparency(float value) = 0;       
    virtual bool getUseAdvancedServerBrowser() const = 0;            
    virtual void setUseAdvancedServerBrowser(bool value) = 0;        
    virtual bool getUseBots() const = 0;                             
    virtual void setUseBots(bool value) = 0;                         
    virtual int  getMaxBots() const = 0;                             
    virtual void setMaxBots(int value) = 0;                          
    virtual bool getMaxBotsIncludeHumans() const = 0;                
    virtual void setMaxBotsIncludeHumans(bool value) = 0;            
    virtual float getBotSkill() const = 0;                           
    virtual void setBotSkill(float value) = 0;                       
    virtual int  getLastAwardsCheckDate() const = 0;                 
    virtual void setLastAwardsCheckDate(int value) = 0;              
    virtual bool getAllowPunkBuster() const = 0;                     
    virtual void setAllowPunkBuster(bool value) = 0;                 
    virtual bool getItemSelectionReverseItems() const = 0;           
    virtual void setItemSelectionReverseItems(bool value) = 0;       
    virtual bool getAutoReload() const = 0;                          
    virtual void setAutoReload(bool value) = 0;                      
    virtual float getCoopBotRatio() const = 0;                       
    virtual void setCoopBotRatio(float value) = 0;                   
    virtual int  getCoopBotCount() const = 0;                        
    virtual void setCoopBotCount(int value) = 0;                     
    virtual bool getAutoReady() const = 0;                           
    virtual void setAutoReady(bool value) = 0;                       
    virtual int  getConnectionType() const = 0;
    virtual void setConnectionType(int value) = 0;
    virtual void setToggleFilters(int value) = 0;                    
    virtual bool getToggleFilter(int mask) const = 0;                
    virtual void setToggleFilter(int mask, bool on) = 0;
    virtual void setPlayedVOHelp(const std::string& name) = 0;       
    virtual bool checkPlayedVOHelp(const std::string& name) const = 0;  
    virtual void addFavouriteServer(const std::string& address, int queryPort,
                                    const std::string& name) = 0;    
    virtual int  getNumFavouriteServers() const = 0;
    virtual GeneralServerEntry* getFavouriteServer(unsigned int index) = 0;  
    virtual bool isFavouriteServer(const std::string& address, int queryPort) = 0;  
    virtual bool removeFavouriteServerEntry(unsigned int index) = 0;  
    virtual bool removeFavouriteServer(const std::string& address, int queryPort) = 0;
    virtual GeneralServerEntry* findFavouriteServer(const std::string& address, int queryPort) = 0;
    virtual void addServerHistory(const std::string& address, int queryPort,
                                  const std::string& name, int lastPlayed) = 0;
    virtual int  getServerHistoryCount() const = 0;                  
    virtual GeneralServerEntry* getServerHistory(unsigned int index) = 0;  
    virtual void sortServerHistory() = 0;                            
    virtual bool removeServerHistoryEntry(unsigned int index) = 0;   
    virtual bool removeServerHistory(const std::string& address, int queryPort) = 0;  
    virtual GeneralServerEntry* findServerHistory(const std::string& address, int queryPort) = 0;
    virtual void clearServerHistory() = 0;                           
    virtual void clearFavouriteServers() = 0;
    virtual bool getLCDDisplayModes() const = 0;                     
    virtual void setLCDDisplayModes(bool value) = 0;
     
};

#if !DEDICATED
struct GeneralSettingsFixture;
class GeneralSettings  : public IGeneralSettings {
public:
    GeneralSettings();                             
     
     
    ~GeneralSettings();                            
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;                        
    int getRef() ;                         
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    std::string getFileName() ;
    std::string getSettingsScript() ;
    bool apply() ;
    void setDefaults() ;
    void setDefaultValues() ;
    void cancel() ;                                                        

     
     
 
    std::string getSortKey() const         /* RECON: unverified */ { return m_sortKey; }            
    void  setSortKey(std::string value)    /* RECON: unverified */ { m_sortKey = value; }           
    int   getSortOrder() const             /* RECON: unverified */ { return m_sortOrder; }          
    void  setSortOrder(int value)          /* RECON: unverified */ { m_sortOrder = value; }         
    int   getNumRoundsPlayed() const       /* RECON: unverified */ { return m_numRoundsPlayed; }    
    void  setNumRoundsPlayed(int value)    /* RECON: unverified */ { m_numRoundsPlayed = value; }   
    std::string getServerFilter() const    /* RECON: unverified */ { return m_serverFilter; }       
    void  setServerFilter(std::string value)  /* RECON: unverified */ { m_serverFilter = value; }   
    float getHUDTransparency() const       /* RECON: unverified */ { return m_hudTransparency; }    
    void  setHUDTransparency(float value)  /* RECON: unverified */ { m_hudTransparency = value; }   
     
     
 
    GeneralSettingsRgba getCrosshairColor() const                           
    /* RECON: unverified */ { GeneralSettingsRgba c = { m_crosshairColor[0], m_crosshairColor[1], m_crosshairColor[2], m_crosshairColor[3] }; return c; }
 
    void  setCrosshairColor(int red, int green, int blue, int alpha)        
    /* RECON: unverified */ { m_crosshairColor[0] = red; m_crosshairColor[1] = green; m_crosshairColor[2] = blue; m_crosshairColor[3] = alpha; }
     
    GeneralSettingsRgb getBuddytagColor() const                             
    /* RECON: unverified */ { GeneralSettingsRgb c = { m_buddytagColor[0], m_buddytagColor[1], m_buddytagColor[2] }; return c; }
 
    void  setBuddytagColor(int red, int green, int blue)                    
    /* RECON: unverified */ { m_buddytagColor[0] = red; m_buddytagColor[1] = green; m_buddytagColor[2] = blue; }
    GeneralSettingsRgb getSquadtagColor() const                             
    /* RECON: unverified */ { GeneralSettingsRgb c = { m_squadtagColor[0], m_squadtagColor[1], m_squadtagColor[2] }; return c; }
 
    void  setSquadtagColor(int red, int green, int blue)                    
    /* RECON: unverified */ { m_squadtagColor[0] = red; m_squadtagColor[1] = green; m_squadtagColor[2] = blue; }
    bool  getMinimapRotate() const         /* RECON: unverified */ { return m_minimapRotate; }      
    void  setMinimapRotate(bool value)     /* RECON: unverified */ { m_minimapRotate = value; }     
 
    float getMinimapTransparency() const   /* RECON: unverified */ { return m_minimapTransparency; }  
    void  setMinimapTransparency(float value)  /* RECON: unverified */ { m_minimapTransparency = value; }  
     
 
    bool  getViewIntroMovie() const        /* RECON: unverified */ { return m_viewIntroMovie; }     
 
    void  setViewIntroMovie(bool value)    /* RECON: unverified */ { m_viewIntroMovie = value; }    
 
    bool  getOutOfVoting() const           /* RECON: unverified */ { return m_outOfVoting; }        
 
    void  setOutOfVoting(bool value)       /* RECON: unverified */ { m_outOfVoting = value; }       
    std::string getBFTVSaveDirectory() const  /* RECON: unverified */ { return m_bftvSaveDirectory; }  
    void  setBFTVSaveDirectory(std::string value)  /* RECON: unverified */ { m_bftvSaveDirectory = value; }  
 
    bool  getConfirmQuit() const           /* RECON: unverified */ { return m_confirmQuit; }        
 
    void  setConfirmQuit(bool value)       /* RECON: unverified */ { m_confirmQuit = value; }       
    float getMapIconAlphaTransparency() const  /* RECON: unverified */ { return m_mapIconAlphaTransparency; }  
    void  setMapIconAlphaTransparency(float value)  /* RECON: unverified */ { m_mapIconAlphaTransparency = value; }  
 
    bool  getUseAdvancedServerBrowser() const  /* RECON: unverified */ { return m_useAdvancedServerBrowser; }  
 
    void  setUseAdvancedServerBrowser(bool value)  /* RECON: unverified */ { m_useAdvancedServerBrowser = value; }  
     
 
    bool  getUseBots() const               /* RECON: unverified */ { return m_useBots; }            
 
    void  setUseBots(bool value)           /* RECON: unverified */ { m_useBots = value; }           
    int   getMaxBots() const               /* RECON: unverified */ { return m_maxBots; }            
     
    void  setMaxBots(int value) ;                                           
 
    bool  getMaxBotsIncludeHumans() const  /* RECON: unverified */ { return m_maxBotsIncludeHumans; }  
    void  setMaxBotsIncludeHumans(bool value)  /* RECON: unverified */ { m_maxBotsIncludeHumans = value; }  
 
    float getBotSkill() const              /* RECON: unverified */ { return m_botSkill; }           
    void  setBotSkill(float value)         /* RECON: unverified */ { m_botSkill = value; }          
     
     
    int   getLastAwardsCheckDate() const   /* RECON: unverified */ { return m_lastAwardsCheckDate; }  
 
    void  setLastAwardsCheckDate(int value)  /* RECON: unverified */ { m_lastAwardsCheckDate = value; }  
    bool  getAllowPunkBuster() const       /* RECON: unverified */ { return m_allowPunkBuster; }    
    void  setAllowPunkBuster(bool value)   /* RECON: unverified */ { m_allowPunkBuster = value; }   
 
    bool  getItemSelectionReverseItems() const  /* RECON: unverified */ { return m_itemSelectionReverseItems; }  
 
    void  setItemSelectionReverseItems(bool value)  /* RECON: unverified */ { m_itemSelectionReverseItems = value; }  
 
    bool  getAutoReload() const            /* RECON: unverified */ { return m_autoReload; }         
 
    void  setAutoReload(bool value)        /* RECON: unverified */ { m_autoReload = value; }        
     
 
    float getCoopBotRatio() const          /* RECON: unverified */ { return m_coopBotRatio; }       
 
    void  setCoopBotRatio(float value)     /* RECON: unverified */ { m_coopBotRatio = value; }      
    int   getCoopBotCount() const          /* RECON: unverified */ { return m_coopBotCount; }       
    void  setCoopBotCount(int value) ;                                      
     
    bool  getAutoReady() const ;                                            
 
    void  setAutoReady(bool value)         /* RECON: unverified */ { m_autoReady = value; }         
     
     
     
    int   getConnectionType() const        /* RECON: unverified */ { return m_connectionType; }     
    void  setConnectionType(int value)     /* RECON: unverified */ { m_connectionType = value; }    
     
     
     
    void  setToggleFilters(int value)      /* RECON: unverified */ { m_toggleFilters = value; }     
 
    bool  getToggleFilter(int mask) const  /* RECON: unverified */ { return (mask & m_toggleFilters) != 0; }  
 
    void  setToggleFilter(int mask, bool on)                                
    /* RECON: unverified */ { if (on) m_toggleFilters |= mask; else m_toggleFilters &= ~mask; }
     
    void  setPlayedVOHelp(const std::string& name) ;                        
    bool  checkPlayedVOHelp(const std::string& name) const ;                

     
    void  addFavouriteServer(const std::string& address, int queryPort,
                             const std::string& name) ;                    
 
    int   getNumFavouriteServers() const  /* RECON: unverified */ { return static_cast<int>(m_favouriteServers.size()); }  
     
     
 
    GeneralServerEntry* getFavouriteServer(unsigned int index)  /* RECON: unverified */ { return m_favouriteServers.data() + index; }  
    bool  isFavouriteServer(const std::string& address, int queryPort) ;   
    bool  removeFavouriteServerEntry(unsigned int index) ;                  
    bool  removeFavouriteServer(const std::string& address, int queryPort) ;  
    GeneralServerEntry* findFavouriteServer(const std::string& address, int queryPort) ;  
    void  addServerHistory(const std::string& address, int queryPort,
                           const std::string& name, int lastPlayed) ;      
 
    int   getServerHistoryCount() const  /* RECON: unverified */ { return static_cast<int>(m_serverHistory.size()); }  
 
    GeneralServerEntry* getServerHistory(unsigned int index)  /* RECON: unverified */ { return m_serverHistory.data() + index; }  
    void  sortServerHistory() ;                                             
    bool  removeServerHistoryEntry(unsigned int index) ;                    
    bool  removeServerHistory(const std::string& address, int queryPort) ;  
    GeneralServerEntry* findServerHistory(const std::string& address, int queryPort) ;  
    void  clearServerHistory() ;                                            
    void  clearFavouriteServers() ;                                         
     
    bool  getLCDDisplayModes() const       /* RECON: unverified */ { return m_lcdDisplayModes; }    
 
    void  setLCDDisplayModes(bool value)   /* RECON: unverified */ { m_lcdDisplayModes = value; }   

     
     
    bool getShowTutorialMessages() const /* RECON: unverified */ { return m_showTutorialMessages; }
    void setShowTutorialMessages(bool value) /* RECON: unverified */ { m_showTutorialMessages = value; }
private:
    friend struct GeneralSettingsFixture;
    int m_refCount;                                
    std::string m_sortKey;                         
    int m_sortOrder;                               
    int m_numRoundsPlayed;                         
    std::string m_serverFilter;                    
    float m_hudTransparency;                       
    int m_crosshairColor[4];                       
    int m_buddytagColor[3];                        
    int m_squadtagColor[3];                        
    bool m_minimapRotate;                          
    float m_minimapTransparency;                   
    float m_mapIconAlphaTransparency;              
    bool m_viewIntroMovie;                         
    bool m_outOfVoting;                            
    std::string m_bftvSaveDirectory;               
    bool m_confirmQuit;                            
    bool m_useAdvancedServerBrowser;               
    bool m_useBots;                                
    int m_maxBots;                                 
    bool m_maxBotsIncludeHumans;                   
    float m_botSkill;                              
    int m_lastAwardsCheckDate;                     
    bool m_allowPunkBuster;                        
    bool m_itemSelectionReverseItems;              
    bool m_autoReload;                             
    float m_coopBotRatio;                          
    int m_coopBotCount;                            
    int m_connectionType;                          
    std::vector<std::string> m_playedVOHelp;       
    std::vector<GeneralServerEntry> m_favouriteServers;  
    std::vector<GeneralServerEntry> m_serverHistory;     
    int m_toggleFilters;                           
    bool m_autoReady;                              
    bool m_lcdDisplayModes;                        
     
    bool m_showTutorialMessages;
};

#endif  
} }
#endif
