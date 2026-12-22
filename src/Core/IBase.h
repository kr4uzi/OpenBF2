/* RECON: partial */ #line 1 "Core/IBase.h"
 
 
 
 

#ifndef CORE_IBASE_H      
#define CORE_IBASE_H

namespace dice {
namespace hfe {

 
 

#ifndef BF2_HFE_IBASE_DEFINED
#define BF2_HFE_IBASE_DEFINED
class IBase
{
public:
    virtual void  addRef()                                = 0;    
    virtual int   getRef()                                = 0;    
    virtual int   release()                               = 0;    
    virtual void* queryInterface(unsigned int iid) const  = 0;    

protected:
     
     
     
     
    ~IBase() /* RECON: unverified */ {}
};
#endif

}  
}  

#endif  
