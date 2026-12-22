/* RECON: partial */ #line 1 "IO/Stream/AsyncMultiStreamer.h"
 
 
 
 
 
 

#ifndef IO_STREAM_ASYNCMULTISTREAMER_H           
#define IO_STREAM_ASYNCMULTISTREAMER_H

#include <list>
#include <vector>

#include "../../Core/IBase.h"
#include "../../Core/SmartPtr.h"
#include "MemStream.h"

namespace dice {
namespace hfe {
namespace io {

 
class IAsyncMultiStream : public IAsyncResult
{
public:
    virtual bool start() = 0;
    virtual int addRead(void*, unsigned int offset, unsigned int size) = 0;
    virtual int addWrite(const void*, unsigned int offset, unsigned int size) = 0;
    virtual int getNumOps() = 0;
    virtual bool isOpCompleted(int) = 0;
    virtual unsigned int getBytesTransferred(int) = 0;
protected:
    ~IAsyncMultiStream() /* RECON: unverified */ {}
};

 
class AsyncMultiStream : public IAsyncMultiStream
{
public:
    explicit AsyncMultiStream(IAsyncStream* stream);
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual bool isCompleted();
    virtual bool wait(int);
    virtual bool start();
    virtual int addRead(void*, unsigned int offset, unsigned int size);
    virtual int addWrite(const void*, unsigned int offset, unsigned int size);
    virtual int getNumOps();
    virtual bool isOpCompleted(int);
    virtual unsigned int getBytesTransferred(int);
    virtual ~AsyncMultiStream();
    void update();

private:
    struct Entry
    {
        Entry();
        SmartPtr<IAsyncResult> result;   
        void* buffer;                   
        unsigned int offset;            
        unsigned int size;              
        unsigned int bytesTransferred;  
        bool read;                      
    };                                  
    bool start(int index);

    volatile int m_refCount;                      
    std::vector<Entry> m_entries;        
    SmartPtr<IAsyncStream> m_stream;     
    bool m_started;                      
    int m_current;                       
};

 
 
class IAsyncMultiStreamer : public IBase
{
public:
    virtual IAsyncMultiStream* beginMultiStream(IAsyncStream* stream)      = 0;    
    virtual bool               endMultiStream(IAsyncMultiStream* stream)   = 0;    
    virtual void               update()                                    = 0;    

    virtual ~IAsyncMultiStreamer() /* RECON: unverified */ {}                                              
};

 
class AsyncMultiStreamer : public IAsyncMultiStreamer
{
public:
     
    AsyncMultiStreamer();                                        

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;        

     
    virtual IAsyncMultiStream* beginMultiStream(IAsyncStream* stream);
    virtual bool               endMultiStream(IAsyncMultiStream* stream);
    virtual void               update();

     
    virtual ~AsyncMultiStreamer();

     
    static IBase* create(unsigned int iid, IBase* outer);        

private:
      volatile int                            m_refCount;
      std::list<AsyncMultiStream*>   m_streams;
};

}  
}  
}  

#endif  
