/* RECON: partial */ #line 1 "IO/Stream/IStream.h"
 
#ifndef IO_STREAM_ISTREAM_H      
#define IO_STREAM_ISTREAM_H

#include <string>
#include <vector>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

 
 
 

#ifndef ENUMDEF_SeekOrigin
#define ENUMDEF_SeekOrigin
enum SeekOrigin
{
    SEEKORIGIN_BEGIN   = 0,
    SEEKORIGIN_CURRENT = 1,
    SEEKORIGIN_END     = 2
};
#endif


class IStream : public IBase
{
public:
     
     

    virtual unsigned int read(void* buffer, unsigned int size)         = 0;    
    virtual unsigned int write(const void* buffer, unsigned int size)  = 0;    

     
    virtual int skip(unsigned int offset)                              = 0;    

    virtual int getAvailableBytes()                                    = 0;    

     
    virtual IStream* clone()                                           = 0;    

     
    virtual bool canRead()                                             = 0;    
    virtual bool canWrite()                                            = 0;    

     
    virtual void flushWrite() {}                                               

};

 
 
 
class INonlinearStream : public IStream
{
public:
    virtual int seek(SeekOrigin origin, int offset)                    = 0;    
    virtual int getPosition()                                          = 0;    
    virtual int getSize()                                              = 0;    

};

 
 
bool calcSeek(SeekOrigin origin, int offset, unsigned int size, unsigned int& pos);

 
template <typename T>
inline void write(IStream* stream, T value)
/* RECON: unverified */ {
    stream->write(&value, sizeof(T));
}

template <typename T>
inline void write(IStream* stream, const std::vector<T>& values)
/* RECON: unverified */ {
    const unsigned int count = static_cast<unsigned int>(values.size());
    write(stream, count);
    stream->write(&values[0], count * sizeof(T));
}

bool read(IStream* stream, std::string& out);

namespace unused_inline {
inline bool readInline(IStream* stream, std::string& out)
/* RECON: unverified */ {
    int length = 0;
    stream->read(&length, 4);  

    if (length <= 0)
    {
        out.clear();
        return true;
    }

     
     
    std::vector<char> bytes(static_cast<std::size_t>(length), 0);
    const unsigned int count = stream->read(&bytes[0], static_cast<unsigned int>(length));
    if (count == static_cast<unsigned int>(length))
    {
        out.assign(&bytes[0], count);  
        return true;
    }

    out.clear();
    return false;
}
}

}  
}  
}  

#endif  
