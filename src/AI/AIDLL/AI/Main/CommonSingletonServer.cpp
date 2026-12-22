/* RECON: partial 33:4338 */ #line 1 "AI/AIDLL/AI/Main/CommonSingletonServer.cpp"
 
 
 

#include "CommonSingletonServer.h"

#include <string>

#include "../../../../Core/ClassManager.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
ISingletonServerUpdater::ISingletonServerUpdater()
{
}

 
 
 
ISingletonServerUpdater::~ISingletonServerUpdater()
{
}

 
void* CommonSingletonServer::m_iAimerHelper                        = 0;
void* CommonSingletonServer::m_iBFTimer                            = 0;
void* CommonSingletonServer::m_iaiInformationCourier               = 0;
void* CommonSingletonServer::m_iaiInformationEnvironmentModifiers  = 0;
void* CommonSingletonServer::m_iaiPathfindingCourier               = 0;
void* CommonSingletonServer::m_iaiTerrain                          = 0;
void* CommonSingletonServer::m_iaiGame                             = 0;
void* CommonSingletonServer::m_iaiGameEffector                     = 0;
void* CommonSingletonServer::m_iaiObjectEnvironment                = 0;
void* CommonSingletonServer::m_iaiPhysics                          = 0;
void* CommonSingletonServer::m_iDPManager                          = 0;
void* CommonSingletonServer::m_iDPStaticCreator                    = 0;
void* CommonSingletonServer::m_iDPAIObjectCreator                  = 0;
void* CommonSingletonServer::m_iaiSettings                         = 0;
void* CommonSingletonServer::m_iaiSettingsModifier                 = 0;
void* CommonSingletonServer::m_iAICollisionHandler                 = 0;
void* CommonSingletonServer::m_iBFCollisionHandler                 = 0;
void* CommonSingletonServer::m_iKitTemplateManager                 = 0;
void* CommonSingletonServer::m_iaiPlayerFactory                    = 0;
void* CommonSingletonServer::m_iInformationFactory                 = 0;
void* CommonSingletonServer::m_iMapRenderer                        = 0;
void* CommonSingletonServer::m_iDebugRenderer                      = 0;
void* CommonSingletonServer::m_iBFModuleCourier                    = 0;
void* CommonSingletonServer::m_iBFCommander                        = 0;
void* CommonSingletonServer::m_iBFSquad                            = 0;
void* CommonSingletonServer::m_iBFRadioComm                        = 0;
void* CommonSingletonServer::m_iBFGraphCreator                     = 0;
void* CommonSingletonServer::m_iAIMineManager                      = 0;

 
 
 
void CommonSingletonServer::updateStaticMethods()
{
}

 
 
 
void CommonSingletonServer::updateStaticMethodsInternal()
/* RECON: different 33:44925 */ {
    m_iAimerHelper                       = classManager->getSimpleSingleton("AimerHelper");
    m_iBFTimer                           = classManager->getSimpleSingleton("IBFTimer");
    m_iaiInformationCourier              = classManager->getSimpleSingleton("IAIInformationCourier");
    m_iaiInformationEnvironmentModifiers = classManager->getSimpleSingleton("IAIInformationEnvironmentModifiers");
    m_iaiPathfindingCourier              = classManager->getSimpleSingleton("IAIPathfindingCourier");
    m_iaiTerrain                         = classManager->getSimpleSingleton("IAITerrain");
    m_iaiGame                            = classManager->getSimpleSingleton("IAIGame");
    m_iaiGameEffector                    = classManager->getSimpleSingleton("IAIGameEffector");
    m_iaiObjectEnvironment               = classManager->getSimpleSingleton("IAIObjectEnvironment");
    m_iaiPhysics                         = classManager->getSimpleSingleton("IAIPhysics");
    m_iDPManager                         = classManager->getSimpleSingleton("IDPManager");
    m_iDPStaticCreator                   = classManager->getSimpleSingleton("IDPStaticCreator");
    m_iDPAIObjectCreator                 = classManager->getSimpleSingleton("IDPAIObjectCreator");
    m_iaiSettings                        = classManager->getSimpleSingleton("IAISettings");
    m_iaiSettingsModifier                = classManager->getSimpleSingleton("IAISettingsModifier");
    m_iAICollisionHandler                = classManager->getSimpleSingleton("IAICollisionHandler");
    m_iBFCollisionHandler                = classManager->getSimpleSingleton("IBFCollisionHandler");
    m_iKitTemplateManager                = classManager->getSimpleSingleton("IKitTemplateManager");
    m_iaiPlayerFactory                   = classManager->getSimpleSingleton("IAIPlayerFactory");
    m_iInformationFactory                = classManager->getSimpleSingleton("IInformationFactory");
    m_iMapRenderer                       = classManager->getSimpleSingleton("IMapRenderer");
    m_iDebugRenderer                     = classManager->getSimpleSingleton("IDebugRenderer");
    m_iBFModuleCourier                   = classManager->getSimpleSingleton("IBFModuleCourier");
    m_iBFCommander                       = classManager->getSimpleSingleton("IBFCommander");
    m_iBFSquad                           = classManager->getSimpleSingleton("IBFSquad");
    m_iBFRadioComm                       = classManager->getSimpleSingleton("IBFRadioComm");
    m_iBFGraphCreator                    = classManager->getSimpleSingleton("IBFGraphCreator");
    m_iAIMineManager                     = classManager->getSimpleSingleton("IAIMineManager");
}

 
 
void CommonSingletonServer::clearAllStaticMethods()
/* RECON: different 33:57189 */ {
    m_iAimerHelper                       = 0;
    m_iBFTimer                           = 0;
    m_iaiInformationCourier              = 0;
    m_iaiInformationEnvironmentModifiers = 0;
    m_iaiPathfindingCourier              = 0;
    m_iaiTerrain                         = 0;
    m_iaiGame                            = 0;
    m_iaiGameEffector                    = 0;
    m_iaiObjectEnvironment               = 0;
    m_iaiPhysics                         = 0;
    m_iDPManager                         = 0;
    m_iDPStaticCreator                   = 0;
    m_iDPAIObjectCreator                 = 0;
    m_iaiSettings                        = 0;
    m_iaiSettingsModifier                = 0;
    m_iAICollisionHandler                = 0;
    m_iBFCollisionHandler                = 0;
    m_iKitTemplateManager                = 0;
    m_iaiPlayerFactory                   = 0;
    m_iInformationFactory                = 0;
    m_iMapRenderer                       = 0;
    m_iDebugRenderer                     = 0;
    m_iBFModuleCourier                   = 0;
    m_iBFCommander                       = 0;
    m_iBFSquad                           = 0;
    m_iBFRadioComm                       = 0;
    m_iBFGraphCreator                    = 0;
    m_iAIMineManager                     = 0;
}

}  
}  
}  
