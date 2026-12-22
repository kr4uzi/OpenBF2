/* RECON: partial */ #line 1 "Core/Modules.h"
 
 

#ifndef CORE_MODULES_H           
#define CORE_MODULES_H

#include <vector>

#include "IModule.h"             
#include "../Game/IEventListener.h"    

namespace dice {
namespace hfe {

 
 
 
#define BF2_MODULE(name)                                                \
    class name : public IModule                                         \
    {                                                                   \
    public:                                                             \
        name() : m_refCount(1) {}           \
        virtual void  addRef();                                         \
        virtual int   getRef();                                         \
        virtual int   release();                                        \
        virtual void* queryInterface(unsigned int) const;               \
        virtual void  getClassList(std::vector<ClassRegInfo>&);         \
        virtual void  getSingletonList(std::vector<SingletonRegInfo>&); \
        virtual bool  init();                                           \
        virtual bool  close();                                          \
    private:                                                            \
        int m_refCount;                   \
    }

 
 
#define BF2_MODULE_EV(name)                                             \
    class name : public IModule, public IEventListener                  \
    {                                                                   \
    public:                                                             \
        name() : m_refCount(1) {}           \
        virtual void  addRef();                                         \
        virtual int   getRef();                                         \
        virtual int   release();                                        \
        virtual void* queryInterface(unsigned int) const;               \
        virtual void  getClassList(std::vector<ClassRegInfo>&);         \
        virtual void  getSingletonList(std::vector<SingletonRegInfo>&); \
        virtual bool  init();                                           \
        virtual bool  close();                                          \
        virtual void  handleEvent(EventCategory, unsigned int, EventNode*, void*); \
    private:                                                            \
        int m_refCount;                   \
    }

 
BF2_MODULE(ModuleBF2);
 
 
 
class ModuleGame : public IModule, public IEventListener
{
public:
     
    ModuleGame() : m_refCount(1) /* RECON: unverified */ {}
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual void  getClassList(std::vector<ClassRegInfo>&);
    virtual void  getSingletonList(std::vector<SingletonRegInfo>&);
    virtual bool  init();
    virtual bool  close();
    virtual void  handleEvent(EventCategory, unsigned int, EventNode*, void*);
private:
    int  m_refCount;             
     
     
    bool m_appActive;
};
BF2_MODULE(ModuleGameLogic);
BF2_MODULE(ModuleNetworkables);
BF2_MODULE(MathModule);
BF2_MODULE(BfSoundModule);
BF2_MODULE(SpawnSystemModule);

namespace io             { BF2_MODULE(ModuleIO); BF2_MODULE(FileModule); BF2_MODULE(NetworkModule);
                           BF2_MODULE(InputDX8Module); }
namespace console        { BF2_MODULE(ModuleConsole); }
namespace tool           { BF2_MODULE(ModuleToolObject); }
namespace animationTools { BF2_MODULE_EV(AnimModule); }    
namespace ai {
 
 
class AIInterfaceModule : public IModule
{
public:
     
     
    AIInterfaceModule() : m_refCount(1), m_needsConsoleRegister(true) /* RECON: unverified */ {}
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual void  getClassList(std::vector<ClassRegInfo>&);
    virtual void  getSingletonList(std::vector<SingletonRegInfo>&);
    virtual bool  init();
    virtual bool  close();
     
    virtual bool  reset();

    bool initAIConnection();
    bool closeAIConnection();
private:
    int  m_refCount;                 
    int  m_field08;                  
    bool m_needsConsoleRegister;     
};
}

namespace world {
BF2_MODULE(Module);               
BF2_MODULE(ObjectModule);
BF2_MODULE(ObjTemplPortalModule);
BF2_MODULE(ObjTemplBaseModule);
BF2_MODULE(PhysicsModule);
BF2_MODULE(BFMaterialSystemModule);
BF2_MODULE(ScoreSystemModule);
BF2_MODULE(HudCompModule);
BF2_MODULE(GameLogicCompModule);
BF2_MODULE(GameLogicObjTemplBaseModule);
BF2_MODULE(GameLogicObjTemplFxModule);
BF2_MODULE(GameLogicObjTemplVehicleModule);
BF2_MODULE(GameLogicObjTemplBFModule);
}  

}  
}  

#endif  
