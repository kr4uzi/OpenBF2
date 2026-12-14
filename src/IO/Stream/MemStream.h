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
    virtual bool isCompleted() = 0;
    virtual bool wait(int) = 0;
};

template <typename T>
class DummySyncResult : public IAsyncResult
{
public:
    explicit DummySyncResult(const T& value) : m_refCount(1), m_value(value) {}

    virtual void addRef()  { ++m_refCount; }
    virtual int  getRef()  { return m_refCount; }
    virtual int  release()
    {
        int remaining = m_refCount;
        --remaining;
        m_refCount = remaining;
        if (remaining == 0)
            delete this;
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const
    {
        if (iid == IID_IBase)
            return const_cast<DummySyncResult*>(this);
        if (iid == IID_IAsyncResult)
            return const_cast<DummySyncResult*>(this);
        return 0;
    }

    virtual bool isCompleted() { return true; }
    virtual bool wait(int)     { return true; }

    T getValue() const { return m_value; }

private:
    volatile int m_refCount;
    T   m_value;
};

class IAsyncStream : public IStream
{
public:
    virtual IAsyncResult* beginRead(void* dest, unsigned int offset,
                                    unsigned int n) = 0;
    virtual unsigned int  endRead(IAsyncResult*) = 0;
    virtual IAsyncResult* beginWrite(const void* src, unsigned int offset,
                                     unsigned int n) = 0;
    virtual unsigned int  endWrite(IAsyncResult*) = 0;
};

class IMemMapStream : public INonlinearStream
{
public:
    virtual void* getPtr() = 0;
};

class IMemStream : public IMemMapStream
{
public:
    virtual void         setSize(unsigned int) = 0;
    virtual void         clear() = 0;
    virtual void         setSizeLimit(unsigned int) = 0;
    virtual unsigned int getSizeLimit() = 0;
};

class MemStream : public ::dice::hfe::io::IMemStream, public ::dice::hfe::io::IAsyncStream
{
public:
    MemStream();
    void setMaxSize(unsigned int n);
    unsigned int getMaxSize();
    static IBase* create(unsigned int iid, IBase* outer);
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int read(void*, unsigned int);
    virtual unsigned int write(void const*, unsigned int);
    virtual int skip(unsigned int);
    virtual int getAvailableBytes();
    virtual IStream* clone();
    virtual bool canRead();
    virtual bool canWrite();
    virtual int seek(dice::hfe::io::SeekOrigin, int);
    virtual int getPosition();
    virtual int getSize();
    virtual void* getPtr();
    virtual void setSize(unsigned int);
    virtual void clear();
    virtual void setSizeLimit(unsigned int);
    virtual unsigned int getSizeLimit();
    virtual ~MemStream();
    virtual IAsyncResult* beginRead(void*, unsigned int, unsigned int);
    virtual unsigned int endRead(dice::hfe::io::IAsyncResult*);
    virtual IAsyncResult* beginWrite(void const*, unsigned int, unsigned int);
    virtual unsigned int endWrite(dice::hfe::io::IAsyncResult*);
private:
    volatile int m_refCount;
    char* m_buffer;
    unsigned int m_size;
    unsigned int m_maxSize;
    unsigned int m_position;
    unsigned int m_sizeLimit;
};
typedef char check_sizeof_MemStream[(sizeof(MemStream) == 32) ? 1 : -1];

inline void MemStream::addRef() { ++m_refCount; }

inline int  MemStream::getRef() { return m_refCount; }

inline int MemStream::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

inline void* MemStream::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IMemStream*>(const_cast<MemStream*>(this));
    if (iid == IID_IStream)
        return static_cast<IMemStream*>(const_cast<MemStream*>(this));
    if (iid == IID_INonlinearStream)
        return static_cast<IMemStream*>(const_cast<MemStream*>(this));
    if (iid == IID_IMemMapStream)
        return static_cast<IMemStream*>(const_cast<MemStream*>(this));
    if (iid == IID_IMemStream)
        return static_cast<IMemStream*>(const_cast<MemStream*>(this));
    if (iid == IID_IAsyncStream)
        return static_cast<IAsyncStream*>(const_cast<MemStream*>(this));
    return 0;
}

} // namespace io
} // namespace hfe
} // namespace dice

#endif
