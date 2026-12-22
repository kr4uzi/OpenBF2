/* RECON: partial */ #line 1 "Menu/ClientConsoleModules.h"
 
#ifndef MENU_CLIENTCONSOLEMODULES_H
#define MENU_CLIENTCONSOLEMODULES_H
#include "../Core/IModule.h"
#if !DEDICATED
namespace dice { namespace hfe { namespace hud {

class HudConsoleModule : public IModule {
public:
    HudConsoleModule() : m_refCount(1) /* RECON: unverified */ {}  
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    void getClassList(std::vector<ClassRegInfo>&) ;         
    void getSingletonList(std::vector<SingletonRegInfo>&) ; 
    bool init() ;                                         
    bool close() ;                                        
private:
    int m_refCount;
};

class ProfileConsoleModule : public IModule {
public:
    ProfileConsoleModule() : m_refCount(1) /* RECON: unverified */ {}  
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    void getClassList(std::vector<ClassRegInfo>&) ;         
    void getSingletonList(std::vector<SingletonRegInfo>&) ; 
    bool init() ;
    bool close() ;
private:
    int m_refCount;
};

} } }
#endif
#endif
