#line 1 "Menu/HudInformationAdapter.h"
 
 
#ifndef MENU_HUDINFORMATIONADAPTER_H
#define MENU_HUDINFORMATIONADAPTER_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include "../Game/IEventListener.h"
#include <string>
namespace dice { namespace meme { class System; } }
namespace dice { namespace hfe { namespace hud {
 
class IHudInformationAdapter {
public:
    virtual void setSystem(meme::System*) = 0;                      
    virtual bool registerData() = 0;                               
    virtual bool registerFunctions() = 0;                          
    virtual bool setBool(std::string, bool) = 0;                   
    virtual bool getBool(std::string) = 0;                          
    virtual bool setInt(std::string, int) = 0;                     
    virtual int getInt(std::string) = 0;                            
    virtual bool setString(std::string, std::string) = 0;           
    virtual bool setWideString(std::string, std::wstring) = 0;      
    virtual float getFloat(std::string) = 0;                        
    virtual bool setFloat(std::string, float) = 0;                 
};
class HudInformationAdapter : public IHudInformationAdapter, public IEventListener {
public:
    HudInformationAdapter();
    ~HudInformationAdapter();  
    void setSystem(meme::System*) ;
    bool registerData() ;
    bool registerFunctions() ;
    bool setBool(std::string, bool) ;
    bool getBool(std::string) ;
    bool setInt(std::string, int) ;
    int getInt(std::string) ;
    bool setString(std::string, std::string) ;
    bool setWideString(std::string, std::wstring) ;
    float getFloat(std::string) ;
    bool setFloat(std::string, float) ;
    void handleEvent(EventCategory, unsigned int, EventNode*, void*) ;
     
    void setMapZoom(int);
    int getMapZoom();  
    void setMapStatic(bool);  
    void setCloseToMine(bool);  
    void setDisplayTickets(bool);  
    void setTeam(int team);   
    void setHudMode(int mode);  
    void setSelectedTeam(int team);  
    bool setSelectedKit(int kit);  
    bool setKitIconCount(int count);  
    void updateVictory();  
    void setField014(int value);  
private:
    meme::System* m_system;  
    int m_mapZoom;           
    int m_field010;          
    int m_field014;          
    int m_field018;          
};
} } }
#endif
#endif
