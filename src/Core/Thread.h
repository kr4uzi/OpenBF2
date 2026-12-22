#line 1 "Core/Thread.h"
 
 

#ifndef CORE_THREAD_H            
#define CORE_THREAD_H

namespace dice {
namespace hfe {

 
 
 
 

class Thread
{
public:
     
     
    
#ifndef ENUMDEF_Priority
#define ENUMDEF_Priority
enum Priority
    {
        Priority_Idle         = 0,    
        Priority_BelowNormal  = 1,    
        Priority_Normal       = 2,    
        Priority_AboveNormal  = 3,    
        Priority_TimeCritical = 4     
    };
#endif

     
     

    Thread();
    virtual ~Thread();

     
    virtual void run() = 0;                          

     
     
    bool start(const char* name, Priority);
     
     
     
    bool stop();

private:
     
    struct Impl;
    Impl* m_impl;                                    
};

}  
}  

#endif  
