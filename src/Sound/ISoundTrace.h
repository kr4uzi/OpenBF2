/* RECON: partial */ #line 1 "Sound/ISoundTrace.h"
 

 
 
 


#ifndef SOUND_ISOUNDTRACE_H      
#define SOUND_ISOUNDTRACE_H

namespace dice {
namespace hfe {

class ISoundTrace
{
public:
    virtual void error(const char* msg, const char* file, int line) = 0;          
    virtual void warning(const char* msg, const char* file, int line) = 0;        
    virtual void info(const char* msg, const char* file, int line) = 0;           
    virtual void assertFailed(const char* msg, const char* file, int line) = 0;   
    virtual void debug(const char* msg, const char* file, int line) = 0;          

protected:
    ~ISoundTrace() /* RECON: unverified */ {}
};

}  
}  

#endif  
