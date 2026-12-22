#line 1 "AI/AIDLL/AI/Main/CommonSingletonServer.h"
 
 
 

#ifndef AI_AIDLL_AI_MAIN_COMMONSINGLETONSERVER_H      
#define AI_AIDLL_AI_MAIN_COMMONSINGLETONSERVER_H

#include "../../../AIInterface/SingletonServer.h"     

namespace dice {
namespace hfe {
namespace ai {

 
 
 
class CommonSingletonServer
{
public:
     
     
     
    static void updateStaticMethods();               
    static void updateStaticMethodsInternal();
    static void clearAllStaticMethods();

    static void* m_iAimerHelper;                         
    static void* m_iBFTimer;                             
    static void* m_iaiInformationCourier;                
    static void* m_iaiInformationEnvironmentModifiers;   
                                                         
                                                         
    static void* m_iaiPathfindingCourier;                
    static void* m_iaiTerrain;                           
    static void* m_iaiGame;                              
    static void* m_iaiGameEffector;                      
    static void* m_iaiObjectEnvironment;                 
    static void* m_iaiPhysics;                           
    static void* m_iDPManager;                           
    static void* m_iDPStaticCreator;                     
    static void* m_iDPAIObjectCreator;                   
    static void* m_iaiSettings;                          
    static void* m_iaiSettingsModifier;                  
    static void* m_iAICollisionHandler;                  
    static void* m_iBFCollisionHandler;                  
    static void* m_iKitTemplateManager;                  
    static void* m_iaiPlayerFactory;                     
    static void* m_iInformationFactory;                  
    static void* m_iMapRenderer;                         
    static void* m_iDebugRenderer;                       
    static void* m_iBFModuleCourier;                     
    static void* m_iBFCommander;                         
    static void* m_iBFSquad;                             
    static void* m_iBFRadioComm;                         
    static void* m_iBFGraphCreator;                      
    static void* m_iAIMineManager;                       
};

 
class AISingletonServer
{
public:
     
     
     
     
     
    static void updateStaticMethods();

     
     
    static void updateStaticMethodsInternal();

     
    static void clearAllStaticMethods();

    static void* m_iaiInformationEnvironment;        
    static void* m_iaiStrategicEnvironment;          
    static void* m_iDPDynamicCreator;                
};

 
class AISingletonServerUpdater : public ISingletonServerUpdater
{
public:
    AISingletonServerUpdater();
    virtual ~AISingletonServerUpdater();             
    virtual void update();
};

}  
}  
}  

#endif  
