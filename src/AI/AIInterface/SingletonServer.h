#line 1 "AI/AIInterface/SingletonServer.h"
 
 
 

#ifndef AI_AIINTERFACE_SINGLETONSERVER_H
#define AI_AIINTERFACE_SINGLETONSERVER_H

namespace dice {
namespace hfe {
namespace ai {

class IAIEventCourier;

class ISingletonServerUpdater
{
public:
    ISingletonServerUpdater();
    virtual ~ISingletonServerUpdater();
    virtual void update() = 0;
};

class BFSingletonServer
{
public:
    static void updateStaticMethods();
    static void updateStaticMethodsInternal();
    static void clearAllStaticMethods();

    static void*              m_iaiObjectUtils;
    static void*              m_iDebugRenderer;
    static void*              m_iDPAIObjectCreator;
    static void*              m_iInformationFactory;
    static IAIEventCourier*   m_iaiEventCourier;
    static void*              m_iaiPlayerCourier;
};

 
 
class RenderSingletonServer
{
public:
    static void updateStaticMethods();

    static void* m_BFDebugLineDrawer;              
    static void* m_BFDebugCircleDrawer;            
    static void* m_debugTextWriter;              
    static void* m_debugRenderer;                
    static void* m_iDebugRenderer;               
};

class BFSingletonServerUpdater : public ISingletonServerUpdater
{
public:
    BFSingletonServerUpdater();
    virtual ~BFSingletonServerUpdater();
    virtual void update();
};

}  
}  
}  

#endif  
