/* RECON: partial */ #line 1 "IO/Stream/MemStream.h"
 
 
 
 
 

#ifndef IO_STREAM_MEMSTREAM_H        
#define IO_STREAM_MEMSTREAM_H

#include "IStream.h"
#include "../../Core/Ids.h"          

namespace dice {
namespace hfe {
namespace io {

 
 
class IAsyncResult : public IBase
{
public:
    virtual bool isCompleted()                                          = 0;    
    virtual bool wait(int)                                              = 0;    

protected:
    ~IAsyncResult() /* RECON: unverified */ {}
};

 
 
template <typename T>
class DummySyncResult : public IAsyncResult
{
public:
    explicit DummySyncResult(const T& value) : m_refCount(1), m_value(value) /* RECON: unverified */ {}

    virtual void addRef()  /* RECON: different 33:36846 */ { ++m_refCount; }
    virtual int  getRef()  { return m_refCount; }
    virtual int  release()
    /* RECON: different 33:60300 */ {
        const int remaining = --m_refCount;
        if (remaining == 0)
            delete this;
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const
    /* RECON: different 33:26095 */ {
        if (iid == IID_IBase || iid == IID_IAsyncResult)
            return const_cast<DummySyncResult*>(this);
        return 0;
    }

    virtual bool isCompleted() { return true; }
    virtual bool wait(int)     { return true; }

    T getValue() const /* RECON: unverified */ { return m_value; }       

private:
    int m_refCount;
    T   m_value;
};

 
 
class IAsyncStream : public IStream
{
public:
     
    virtual IAsyncResult* beginRead(void* dest, unsigned int offset,
                                    unsigned int n)                     = 0;    
    virtual unsigned int  endRead(IAsyncResult*)                        = 0;    
    virtual IAsyncResult* beginWrite(const void* src, unsigned int offset,
                                     unsigned int n)                    = 0;    
    virtual unsigned int  endWrite(IAsyncResult*)                       = 0;    

protected:
    ~IAsyncStream() /* RECON: unverified */ {}
};

 
class IMemMapStream : public INonlinearStream
{
public:
    virtual void* getPtr()                                              = 0;    

protected:
    ~IMemMapStream() /* RECON: unverified */ {}
};

class IMemStream : public IMemMapStream
{
public:
    virtual void         setSize(unsigned int)                          = 0;    
    virtual void         clear()                                        = 0;    
    virtual void         setSizeLimit(unsigned int)                     = 0;    
    virtual unsigned int getSizeLimit()                                 = 0;    

protected:
    ~IMemStream() /* RECON: unverified */ {}
};

 
 
class MemStream : public IMemStream, public IAsyncStream
{
public:
    MemStream();
    virtual ~MemStream();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                         
    virtual void* queryInterface(unsigned int iid) const;            

     
    virtual unsigned int read(void* dest, unsigned int n);
    virtual unsigned int write(const void* src, unsigned int n);
    virtual int  skip(unsigned int n);
    virtual int  getAvailableBytes();                                
    virtual IStream* clone();                                        
    virtual bool canRead();                                          
    virtual bool canWrite();                                         
     
    virtual int  seek(SeekOrigin origin, int offset);                
    virtual int  getPosition();
    virtual int  getSize();

     
    virtual void* getPtr();
    virtual void         setSize(unsigned int n);
    virtual void         clear();                                    
    virtual void         setSizeLimit(unsigned int n);
    virtual unsigned int getSizeLimit();

     
    virtual IAsyncResult* beginRead(void* dest, unsigned int offset, unsigned int n);
    virtual unsigned int  endRead(IAsyncResult*);
    virtual IAsyncResult* beginWrite(const void* src, unsigned int offset, unsigned int n);
    virtual unsigned int  endWrite(IAsyncResult*);

     
    void         setMaxSize(unsigned int n);                         
    unsigned int getMaxSize();

    static IBase* create(unsigned int iid, IBase* outer);            

private:
    volatile int           m_refCount;      
    char*         m_buffer;        
    unsigned int  m_size;          
    unsigned int  m_maxSize;       
    unsigned int  m_position;      
    unsigned int  m_sizeLimit;     
};

}  
}  
}  

#endif  
