/* RECON: partial */ #line 1 "Core/Module.h"
 
 

#ifndef CORE_MODULE_H                
#define CORE_MODULE_H

#include "IModule.h"                  

#include <vector>

namespace dice {
namespace hfe {

 
class Module : public IModule
{
public:
     
    Module() : m_refCount(1) /* RECON: unverified */ {}                                  

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual void getClassList(std::vector<ClassRegInfo>&);
    virtual void getSingletonList(std::vector<SingletonRegInfo>&);

     
    virtual bool init();
     
    virtual bool close();

private:
     
      int m_refCount;          
};

#if !DEDICATED
 
 
 
void drawMemoryInfo();
 
void __fastcall enableMemoryInfo(bool enabled);
#endif

}  
}  

#endif  
