/* RECON: partial */ #line 1 "Game/Main/BF2ClientSeams.h"
 
 
 
 

#ifndef GAME_MAIN_BF2CLIENTSEAMS_H             
#define GAME_MAIN_BF2CLIENTSEAMS_H

#include "../../Core/BuildConfig.h"

#include <string>
#include <vector>

namespace renddx9abi { struct HostDisplayMode; }

namespace dice {
namespace hfe {

class IBase;
class BF2Engine;
class BF2Window;
class DemoRecorder;
namespace io { class GameInput; class PlayerInput; class IControlMap; }
namespace dx9rend { class IRenderer; }

 
class BF2Render
{
public:
    explicit BF2Render(BF2Engine* engine);            
    virtual ~BF2Render();                             
    virtual bool init();                              
    virtual bool rendererSlot0x14();                  
    virtual bool rendererSlot0x18();                  
     
     
    virtual void slot0x10();
    virtual void update(double frameTime);            
    virtual bool render(double frameTime, DemoRecorder* recorder);  
    virtual void beforeFrame();                       
     
    virtual unsigned int toggleFullscreen();
     
    virtual void listScreenModes();
    virtual int  getDisplayModeIndex() const;         
     
    virtual void setDisplayMode(int index);
    virtual IBase* getRenderView();                   
    virtual IBase* getPostProductionFrameWork();      

     
    BF2Window* getWindow() const /* RECON: unverified */ { return m_window; }
     
     
    dx9rend::IRenderer* getRenderer() const /* RECON: unverified */ { return m_renderer; }

private:
    void shutdown();

    BF2Engine* m_engine;                              
    BF2Window* m_window;                              
    void*      m_rendererDll;                         
    dx9rend::IRenderer* m_renderer;                   
    IBase*     m_postProductionFrameWork;             
    renddx9abi::HostDisplayMode* m_displayModeCarrier;  
    int        m_displayModeIndex;                    
};
#if defined(_M_IX86)

#endif

#if !DEDICATED
namespace hud {
class BF2HudManager;  
}  

 
 
class BF2VoipClient;

 
 
extern hud::BF2HudManager* hudManager;                
extern BF2VoipClient*      bf2VoipClient;             
extern BF2Render*          g_bf2Render;               
extern IBase*              g_geometryTemplateManager; 
extern IBase*              g_renderer;                
extern IBase*&             unresolvedGlobalA33C08;    
                                                      

 
 
extern IBase* g_hudInformationLayer;                  
extern IBase* g_distributedLightRenderer;             
extern IBase* g_localProfileManager;                  
extern IBase* g_profileManager;                       
extern IBase* g_rankManager;                          
extern IBase* g_clanManager;                          
extern IBase* g_newsManager;                          
extern IBase* g_autoPatch;                            
extern IBase* g_persistence;                          
extern IBase* g_menuTeamManager;                      
extern IBase* g_globalSettings;                       
extern IBase* g_videoSettings;                        
extern IBase* g_audioSettings;                        
extern IBase* g_controlSettings;                      
extern IBase* g_generalSettings;                      
extern IBase* g_hapticSettings;                       
extern IBase* g_gameServerSettings;                   
                                                      
                                                      
                                                      
                                                      
extern IBase* g_serverBrowserManager;                 
extern IBase* g_swiffHost;                            
extern IBase* g_demoLibrary;                          
extern IBase* g_serverLogoManager;                    

 
 
bool        modInfo_vslot0x30(IBase* modInfo, const std::string& modName);       
bool        unresolvedGlobalA33C08_vslot0x18();                                  

#endif  

}  
}  

#endif  
