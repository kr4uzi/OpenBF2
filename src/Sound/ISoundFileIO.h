/* RECON: partial */ #line 1 "Sound/ISoundFileIO.h"
 

 
 
 


#ifndef SOUND_ISOUNDFILEIO_H      
#define SOUND_ISOUNDFILEIO_H

namespace dice {
namespace hfe {

class ISoundFileIO
{
public:
    virtual void* open(const char* name) = 0;                             
    virtual int   close(void* handle) = 0;                                
    virtual int   seek(void* handle, int offset, int origin) = 0;         
    virtual int   read(void* handle, void* buffer, int bytes) = 0;        

protected:
    ~ISoundFileIO() /* RECON: unverified */ {}
};

}  
}  

#endif  
