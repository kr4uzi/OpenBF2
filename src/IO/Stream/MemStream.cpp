/* RECON: partial 33:4677 */ #line 1 "IO/Stream/MemStream.cpp"
 

#include "MemStream.h"
#include "../../Core/Debug.h"

#include <cstring>       
#include <iostream>

 
 

namespace dice {
namespace hfe {
namespace io {

 
 
bool calcSeek(SeekOrigin origin, int offset, unsigned int size, unsigned int& pos)
{
    if (origin == SEEKORIGIN_BEGIN)
    {
        if (offset < 0 || static_cast<unsigned int>(offset) > size)
            return false;
        pos = static_cast<unsigned int>(offset);
        return true;
    }

    if (origin == SEEKORIGIN_CURRENT)
    {
        const int target = static_cast<int>(pos) + offset;
        if (target < 0 || static_cast<unsigned int>(target) > size)
            return false;
        pos = static_cast<unsigned int>(target);
        return true;
    }

    if (origin == SEEKORIGIN_END)
    {
        if (offset > 0)
            return false;
        if (static_cast<unsigned int>(-offset) > size)
            return false;
        pos = size - static_cast<unsigned int>(offset);      
        return true;
    }

    return false;
}

 
MemStream::MemStream()
    : m_refCount(1)      
    , m_buffer(0)        
    , m_size(0)          
    , m_maxSize(0)       
    , m_position(0)      
    , m_sizeLimit(0)     
{
}

 
 
MemStream::~MemStream()
{
    if (m_buffer)
        delete[] m_buffer;
}

 

void MemStream::addRef() { ++m_refCount; }
int  MemStream::getRef() { return m_refCount; }

 
int MemStream::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
void* MemStream::queryInterface(unsigned int iid) const
/* RECON: different 33:50373 */ {
    MemStream* self = const_cast<MemStream*>(this);

    if (iid == IID_IBase || iid == IID_IStream || iid == IID_INonlinearStream ||
        iid == IID_IMemMapStream || iid == IID_IMemStream)
        return static_cast<IMemStream*>(self);

    if (iid == IID_IAsyncStream)
        return static_cast<IAsyncStream*>(self);         

    return 0;
}

 

 
unsigned int MemStream::read(void* dest, unsigned int n)
/* RECON: different 33:13234 */ {
    if (!n)
        return 0;

    unsigned int count = m_size - m_position;
    if (m_position + n <= m_size)
        count = n;

    memcpy(dest, m_buffer + m_position, count);
    m_position += count;
    return count;
}



int MemStream::skip(unsigned int n)
{
    if (!getAvailableBytes())
        return 0;

    m_position += n;
    if (m_position > m_size)
        m_position = m_size;
    return 1;
}

unsigned int MemStream::write(const void* src, unsigned int n)
{
    BF_ASSERT(src);  // [CHOSEN, not recovered] assertion condition is guessed

    if (!n)
        return 0;

    if (m_sizeLimit && m_position + n > m_sizeLimit)
        return 0;

    if (m_position + n > m_maxSize)
    {
        if (m_maxSize < n)
            setMaxSize(m_maxSize + 2 * n);
        else
            setMaxSize(2 * m_maxSize);
    }

    memcpy(m_buffer + m_position, src, n);
    if (m_position + n > m_size)
        m_size = m_position + n;
    m_position += n;
    return n;
}

int MemStream::getAvailableBytes() { return static_cast<int>(m_size - m_position); }

 
IStream* MemStream::clone() { return 0; }

bool MemStream::canRead()  { return true; }
bool MemStream::canWrite() { return true; }

 

 
int MemStream::seek(SeekOrigin origin, int offset)
{
    unsigned int pos = m_position;
    if (!calcSeek(origin, offset, m_size, pos))
        return 0;

    m_position = pos;
    return 1;
}

int MemStream::getPosition() { return static_cast<int>(m_position); }
int MemStream::getSize()     { return static_cast<int>(m_size); }

 

void* MemStream::getPtr() { return m_buffer; }

 
void MemStream::setSize(unsigned int n)
{
    if (n > m_maxSize)
        setMaxSize(n);

    m_size = n;
    if (m_position > n)
        m_position = n;
}

void MemStream::clear()
{
    m_size = 0;
    m_position = 0;
}

void         MemStream::setSizeLimit(unsigned int n) { m_sizeLimit = n; }
unsigned int MemStream::getSizeLimit()               { return m_sizeLimit; }

 
 
void MemStream::setMaxSize(unsigned int n)
/* RECON: different 33:35232 */ {
    m_buffer = new char[n];
    m_maxSize = n;
}

unsigned int MemStream::getMaxSize() { return m_maxSize; }

 
 
 
 

IAsyncResult* MemStream::beginRead(void* dest, unsigned int offset, unsigned int n)
/* RECON: different 33:55296 */ {
    memcpy(dest, m_buffer + offset, n);
    return new DummySyncResult<unsigned int>(n);
}

 
 
unsigned int MemStream::endRead(IAsyncResult* result)
/* RECON: different 33:59636 */ {
    return static_cast<DummySyncResult<unsigned int>*>(result)->getValue();
}

IAsyncResult* MemStream::beginWrite(const void* src, unsigned int offset, unsigned int n)
/* RECON: different 33:49311 */ {
    memcpy(m_buffer + offset, src, n);
    return new DummySyncResult<unsigned int>(n);
}

 
unsigned int MemStream::endWrite(IAsyncResult* result)
/* RECON: different 33:46362 */ {
    return static_cast<DummySyncResult<unsigned int>*>(result)->getValue();
}

 
 
IBase* MemStream::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    MemStream* self = new MemStream();

    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();

    return static_cast<IBase*>(itf);
}

}  
}  
}  
