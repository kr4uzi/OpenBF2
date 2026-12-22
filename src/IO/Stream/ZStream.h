#line 1 "IO/Stream/ZStream.h"
 
#ifndef IO_STREAM_ZSTREAM_H
#define IO_STREAM_ZSTREAM_H
#include "IStream.h"

namespace dice { namespace hfe { namespace io {
class ZReader;
class ZWriter;

class ZStream : public IStream
{
public:
     
     
    
#ifndef ENUMDEF_ZStreamMode
#define ENUMDEF_ZStreamMode
enum ZStreamMode { ZSTREAMMODE_WRITE = 0, ZSTREAMMODE_READ = 1 };
#endif


    ZStream(IStream* source, ZStreamMode mode);
    virtual ~ZStream();                                    

    virtual void addRef();
    virtual int getRef();
    virtual int release();                                 
    virtual void* queryInterface(unsigned int iid) const;  
    virtual unsigned int read(void* buffer, unsigned int size);          
    virtual unsigned int write(const void* buffer, unsigned int size);   
    virtual int skip(unsigned int count);                  
    virtual int getAvailableBytes();                       
    virtual IStream* clone();                              
    virtual bool canRead();                                
    virtual bool canWrite();                               

private:
    volatile int m_refCount;                                        
    ZStreamMode m_mode;                                    
    IStream* m_source;                                     
    ZReader* m_reader;                                     
    ZWriter* m_writer;                                     
};

} } }
#endif
