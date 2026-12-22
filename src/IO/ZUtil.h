#line 1 "IO/ZUtil.h"
 
#ifndef IO_ZUTIL_H
#define IO_ZUTIL_H

struct z_stream_s;  

namespace dice { namespace hfe { namespace io {
class IStream;

 
 
class ZReader
{
public:
    ZReader();
    ~ZReader();
    bool open(IStream* stream);                   
    void close();                                 
    bool fill_zinput();                           
    unsigned int read(void* buffer, unsigned int size);
    bool eof() const;                             

private:
    bool m_eof;                                   
    bool m_byte1;                                 
    bool m_inputExhausted;                        
    z_stream_s* m_zstream;                        
    IStream* m_stream;                            
    unsigned int m_bufferSize;                    
    unsigned char* m_buffer;                      
};

 
class ZWriter
{
public:
    ZWriter();
    ~ZWriter();
    bool open(IStream* stream);                   
    void close();                                 
    unsigned int write(const void* buffer, unsigned int size);
    void flushData();                             

private:
    z_stream_s* m_zstream;                        
    IStream* m_stream;                            
    unsigned int m_bufferSize;                    
    unsigned char* m_buffer;                      
};

} } }
#endif
