#line 1 "Game/GeneralSettings.h"
 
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

     
     
 
    std::string getSortKey() const         { return m_sortKey; }            
    void  setSortKey(std::string value)    { m_sortKey = value; }           
    int   getSortOrder() const             { return m_sortOrder; }          
    void  setSortOrder(int value)          { m_sortOrder = value; }         
    int   getNumRoundsPlayed() const       { return m_numRoundsPlayed; }    
    void  setNumRoundsPlayed(int value)    { m_numRoundsPlayed = value; }   
    std::string getServerFilter() const    { return m_serverFilter; }       
    void  setServerFilter(std::string value)  { m_serverFilter = value; }   
    float getHUDTransparency() const       { return m_hudTransparency; }    
    void  setHUDTransparency(float value)  { m_hudTransparency = value; }   
     
     
 
    GeneralSettingsRgba getCrosshairColor() const                           
    { GeneralSettingsRgba c = { m_crosshairColor[0], m_crosshairColor[1], m_crosshairColor[2], m_crosshairColor[3] }; return c; }
 
    void  setCrosshairColor(int red, int green, int blue, int alpha)        
    { m_crosshairColor[0] = red; m_crosshairColor[1] = green; m_crosshairColor[2] = blue; m_crosshairColor[3] = alpha; }
     
    GeneralSettingsRgb getBuddytagColor() const                             
    { GeneralSettingsRgb c = { m_buddytagColor[0], m_buddytagColor[1], m_buddytagColor[2] }; return c; }
 
    void  setBuddytagColor(int red, int green, int blue)                    
    { m_buddytagColor[0] = red; m_buddytagColor[1] = green; m_buddytagColor[2] = blue; }
    GeneralSettingsRgb getSquadtagColor() const                             
    { GeneralSettingsRgb c = { m_squadtagColor[0], m_squadtagColor[1], m_squadtagColor[2] }; return c; }
 
    void  setSquadtagColor(int red, int green, int blue)                    
    { m_squadtagColor[0] = red; m_squadtagColor[1] = green; m_squadtagColor[2] = blue; }
    bool  getMinimapRotate() const         { return m_minimapRotate; }      
    void  setMinimapRotate(bool value)     { m_minimapRotate = value; }     
 
    float getMinimapTransparency() const   { return m_minimapTransparency; }  
    void  setMinimapTransparency(float value)  { m_minimapTransparency = value; }  
     
 
    bool  getViewIntroMovie() const        { return m_viewIntroMovie; }     
 
    void  setViewIntroMovie(bool value)    { m_viewIntroMovie = value; }    
 
    bool  getOutOfVoting() const           { return m_outOfVoting; }        
 
    void  setOutOfVoting(bool value)       { m_outOfVoting = value; }       
    std::string getBFTVSaveDirectory() const  { return m_bftvSaveDirectory; }  
    void  setBFTVSaveDirectory(std::string value)  { m_bftvSaveDirectory = value; }  
 
    bool  getConfirmQuit() const           { return m_confirmQuit; }        
 
    void  setConfirmQuit(bool value)       { m_confirmQuit = value; }       
    float getMapIconAlphaTransparency() const  { return m_mapIconAlphaTransparency; }  
    void  setMapIconAlphaTransparency(float value)  { m_mapIconAlphaTransparency = value; }  
 
    bool  getUseAdvancedServerBrowser() const  { return m_useAdvancedServerBrowser; }  
 
    void  setUseAdvancedServerBrowser(bool value)  { m_useAdvancedServerBrowser = value; }  
     
 
    bool  getUseBots() const               { return m_useBots; }            
 
    void  setUseBots(bool value)           { m_useBots = value; }           
    int   getMaxBots() const               { return m_maxBots; }            
     
    void  setMaxBots(int value) ;                                           
 
    bool  getMaxBotsIncludeHumans() const  { return m_maxBotsIncludeHumans; }  
    void  setMaxBotsIncludeHumans(bool value)  { m_maxBotsIncludeHumans = value; }  
 
    float getBotSkill() const              { return m_botSkill; }           
    void  setBotSkill(float value)         { m_botSkill = value; }          
     
     
    int   getLastAwardsCheckDate() const   { return m_lastAwardsCheckDate; }  
 
    void  setLastAwardsCheckDate(int value)  { m_lastAwardsCheckDate = value; }  
    bool  getAllowPunkBuster() const       { return m_allowPunkBuster; }    
    void  setAllowPunkBuster(bool value)   { m_allowPunkBuster = value; }   
 
    bool  getItemSelectionReverseItems() const  { return m_itemSelectionReverseItems; }  
 
    void  setItemSelectionReverseItems(bool value)  { m_itemSelectionReverseItems = value; }  
 
    bool  getAutoReload() const            { return m_autoReload; }         
 
    void  setAutoReload(bool value)        { m_autoReload = value; }        
     
 
    float getCoopBotRatio() const          { return m_coopBotRatio; }       
 
    void  setCoopBotRatio(float value)     { m_coopBotRatio = value; }      
    int   getCoopBotCount() const          { return m_coopBotCount; }       
    void  setCoopBotCount(int value) ;                                      
     
    bool  getAutoReady() const ;                                            
 
    void  setAutoReady(bool value)         { m_autoReady = value; }         
     
     
     
    int   getConnectionType() const        { return m_connectionType; }     
    void  setConnectionType(int value)     { m_connectionType = value; }    
     
     
     
    void  setToggleFilters(int value)      { m_toggleFilters = value; }     
 
    bool  getToggleFilter(int mask) const  { return (mask & m_toggleFilters) != 0; }  
 
    void  setToggleFilter(int mask, bool on)                                
    { if (on) m_toggleFilters |= mask; else m_toggleFilters &= ~mask; }
     
    void  setPlayedVOHelp(const std::string& name) ;                        
    bool  checkPlayedVOHelp(const std::string& name) const ;                

     
    void  addFavouriteServer(const std::string& address, int queryPort,
                             const std::string& name) ;                    
 
    int   getNumFavouriteServers() const  { return static_cast<int>(m_favouriteServers.size()); }  
     
     
 
    GeneralServerEntry* getFavouriteServer(unsigned int index)  { return m_favouriteServers.data() + index; }  
    bool  isFavouriteServer(const std::string& address, int queryPort) ;   
    bool  removeFavouriteServerEntry(unsigned int index) ;                  
    bool  removeFavouriteServer(const std::string& address, int queryPort) ;  
    GeneralServerEntry* findFavouriteServer(const std::string& address, int queryPort) ;  
    void  addServerHistory(const std::string& address, int queryPort,
                           const std::string& name, int lastPlayed) ;      
 
    int   getServerHistoryCount() const  { return static_cast<int>(m_serverHistory.size()); }  
 
    GeneralServerEntry* getServerHistory(unsigned int index)  { return m_serverHistory.data() + index; }  
    void  sortServerHistory() ;                                             
    bool  removeServerHistoryEntry(unsigned int index) ;                    
    bool  removeServerHistory(const std::string& address, int queryPort) ;  
    GeneralServerEntry* findServerHistory(const std::string& address, int queryPort) ;  
    void  clearServerHistory() ;                                            
    void  clearFavouriteServers() ;                                         
     
    bool  getLCDDisplayModes() const       { return m_lcdDisplayModes; }    
 
    void  setLCDDisplayModes(bool value)   { m_lcdDisplayModes = value; }   

     
     
    bool getShowTutorialMessages() const { return m_showTutorialMessages; }
    void setShowTutorialMessages(bool value) { m_showTutorialMessages = value; }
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
