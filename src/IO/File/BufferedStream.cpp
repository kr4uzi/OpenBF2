/* RECON: partial 33:4659 */ #line 1 "IO/File/BufferedStream.cpp"
#include <iostream>
#include "BufferedStream.h"
#include "../../Core/Ids.h"
#include "../../Core/Debug.h"
#include <cstring>

namespace dice { namespace hfe { namespace io {

BufferedStream::Buffer::Buffer() : capacity(0x10000), size(0), position(0), bytes(0) {}
BufferedStream::Buffer::~Buffer() { delete[] bytes; }
void BufferedStream::Buffer::allocate()
{
    if (!bytes) bytes = new char[capacity];
}
BufferedStream::BufferedStream() : m_refCount(1) {}
BufferedStream::~BufferedStream()
{
    BufferedStream::flushWrite();
     
}
unsigned int BufferedStream::read(void* destination, unsigned int size)
/* RECON: different 33:49149 */ {
    flushWrite();
    m_read.allocate();
    unsigned int copied = 0;
    if (m_read.position < m_read.size)
    {
        copied = m_read.size - m_read.position;
        if (copied >= size)
        {
            std::memcpy(destination, m_read.bytes + m_read.position, size);
            m_read.position += size;
            return size;
        }
        std::memcpy(destination, m_read.bytes + m_read.position, copied);
        destination = static_cast<char*>(destination) + copied;
        size -= copied;
    }
    if (size >= m_read.capacity)
    {
        m_read.size = 0;
        m_read.position = 0;
        return copied + m_stream->read(destination, size);
    }
    m_read.size = m_stream->read(m_read.bytes, m_read.capacity);
    m_read.position = size <= m_read.size ? size : m_read.size;
    std::memcpy(destination, m_read.bytes, m_read.position);
    return copied + m_read.position;
}
unsigned int BufferedStream::write(const void* source, unsigned int size)
/* RECON: different 33:46704 */ {
    m_write.allocate();
    if (size >= m_write.capacity)
    {
        flushWrite();
        return m_stream->write(source, size);
    }
    if (m_write.capacity < size + m_write.size) flushWrite();
    std::memcpy(m_write.bytes + m_write.size, source, size);
    m_write.size += size;
    return size;
}
int BufferedStream::skip(unsigned int size)
/* RECON: different 33:37666 */ {
    flushWrite();
    const unsigned int available = m_read.size - m_read.position;
    if (available > size)
    {
        m_read.position += size;
    }
    else
    {
        m_read.position = 0;
        m_read.size = 0;
        if (!m_stream->skip(size - available)) return 0;
    }
    return 1;
}
int BufferedStream::getAvailableBytes()
/* RECON: different 33:66631 */ {
    flushWrite();
    return m_read.size + m_stream->getAvailableBytes() - m_read.position;
}
IStream* BufferedStream::clone()
{
    Debug(DebugTypeError, "IO/File/BufferedStream.cpp", 146, "")
        << "BufferedStream doesn't support cloning yet";
    return 0;  
}
bool BufferedStream::canRead() /* RECON: different 33:21124 */ { return m_stream->canRead(); }
bool BufferedStream::canWrite() /* RECON: different 33:22227 */ { return m_stream->canWrite(); }
void BufferedStream::setStream(IStream* stream)
/* RECON: different 33:24968 */ {
    flushWrite();
    m_stream.assignQueriedInterface<IStream>(0, 0);
    m_stream.assignQueriedInterface(stream, stream);
     
    m_nonlinear.assignQueriedInterface<INonlinearStream>(0, 0);
    if (stream)
    {
        INonlinearStream* nonlinear = static_cast<INonlinearStream*>(stream->queryInterface(IID_INonlinearStream));
        m_nonlinear.assignQueriedInterface(nonlinear, nonlinear);
    }
    m_async.assignQueriedInterface<IAsyncStream>(0, 0);
    if (stream)
    {
        IAsyncStream* async = static_cast<IAsyncStream*>(stream->queryInterface(IID_IAsyncStream));
        m_async.assignQueriedInterface(async, async);
    }
}
IStream* BufferedStream::getStream() { return m_stream.get(); }
void BufferedStream::setBufferSize(unsigned int size)
{
     
    m_read.capacity = size;
    m_write.capacity = size;
}
unsigned int BufferedStream::getBufferSize() { return m_read.capacity; }
int BufferedStream::seek(SeekOrigin origin, int offset)
{
    flushWrite();
    if (!m_nonlinear.get()) return 0;
    if (origin == SEEKORIGIN_CURRENT)
    {
        if (offset == 0) return 1;
        unsigned int position = getPosition();
        const unsigned int size = getSize();
        if (!calcSeek(origin, offset, size, position)) return 0;
        if (offset < 0)
        {
            const int bufferedPosition = static_cast<int>(m_read.position + offset);
            if (bufferedPosition >= 0)
            {
                m_read.position = bufferedPosition;
                return 1;
            }
            m_read.size = 0;
            return static_cast<unsigned char>(m_nonlinear->seek(SEEKORIGIN_CURRENT, bufferedPosition));
        }
        return static_cast<unsigned char>(skip(offset));
    }
    if (origin == SEEKORIGIN_BEGIN)
    {
        const unsigned int position = getPosition();
        if (static_cast<unsigned int>(offset) == position) return 1;
        if (static_cast<unsigned int>(offset) > position)
        {
            offset -= position;
            return static_cast<unsigned char>(skip(offset));
        }
    }
    m_read.size = 0;
    return static_cast<unsigned char>(m_nonlinear->seek(origin, offset));
}
int BufferedStream::getPosition()
{
    flushWrite();
    return m_nonlinear.get() ? m_nonlinear->getPosition() - m_read.size + m_read.position : 0;
}
int BufferedStream::getSize()
{
    flushWrite();
    return m_nonlinear.get() ? m_nonlinear->getSize() : 0;
}
IAsyncResult* BufferedStream::beginRead(void* dest, unsigned int offset, unsigned int size)
{ return m_async.get() ? m_async->beginRead(dest, offset, size) : 0; }
unsigned int BufferedStream::endRead(IAsyncResult* result)
{ return m_async.get() ? m_async->endRead(result) : 0; }
IAsyncResult* BufferedStream::beginWrite(const void* src, unsigned int offset, unsigned int size)
{ return m_async.get() ? m_async->beginWrite(src, offset, size) : 0; }
unsigned int BufferedStream::endWrite(IAsyncResult* result)
{
     
    return m_async.get() ? m_async->endRead(result) : 0;
}
void BufferedStream::flushWrite()
{
    if (m_write.size)
    {
        m_stream->write(m_write.bytes, m_write.size);  
        m_write.size = 0;
    }
}
void BufferedStream::addRef() { ++m_refCount; }
int BufferedStream::getRef() { return m_refCount; }
int BufferedStream::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (!count) delete this;
    return count;
}
void* BufferedStream::queryInterface(unsigned int iid) const
/* RECON: different 33:20148 */ {
    if (iid == IID_IBase || iid == IID_IStream || iid == IID_IBufferedStream)
        return static_cast<IBufferedStream*>(const_cast<BufferedStream*>(this));
    if (iid == IID_INonlinearStream) return static_cast<INonlinearStream*>(const_cast<BufferedStream*>(this));
    if (iid == IID_IAsyncStream) return static_cast<IAsyncStream*>(const_cast<BufferedStream*>(this));
    return 0;
}
static int stub_28(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_28(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_28(a); } return x+y+z; } IBase* BufferedStream::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    BufferedStream* object = new BufferedStream;
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}

} } }
