/* RECON: partial 33:4657 */ #line 1 "IO/Stream/AsyncMultiStreamer.cpp"
 
 

#include <algorithm>
#include "AsyncMultiStreamer.h"
#include "../../Core/Ids.h"                 

namespace dice {
namespace hfe {
namespace io {

 
AsyncMultiStreamer::~AsyncMultiStreamer()
{
     
     
}

 
 
IAsyncMultiStream* AsyncMultiStreamer::beginMultiStream(IAsyncStream* stream)
{
    AsyncMultiStream* created = new AsyncMultiStream(stream);
    m_streams.push_back(created);                                
    return created;
}

 
bool AsyncMultiStreamer::endMultiStream(IAsyncMultiStream* stream)
{
    {
        std::list<AsyncMultiStream*>::iterator it =
            std::find(m_streams.begin(), m_streams.end(), stream);
        if (it != m_streams.end())
        {
            m_streams.erase(it);         
        }
    }

    return false;                        
}

 
void AsyncMultiStreamer::update()
/* RECON: different 33:12023 */ {
    for (std::list<AsyncMultiStream*>::iterator it = m_streams.begin(); it != m_streams.end(); ++it)
        (*it)->update();                 
}
AsyncMultiStream::AsyncMultiStream(IAsyncStream* stream)
    : m_refCount(1), m_stream(stream), m_started(false), m_current(-1)
/* RECON: different 33:29550 33:52718 */ {
}
AsyncMultiStream::~AsyncMultiStream() {}
bool AsyncMultiStream::isCompleted()
{
    if (!m_started)
        return false;
    return m_current == -1;
}

 
bool AsyncMultiStream::wait(int) { return false; }
bool AsyncMultiStream::start()
{
    if (m_entries.empty())
        return false;
    start(0);
    m_started = true;
    return true;
}

 
int AsyncMultiStream::addRead(void* buffer, unsigned int offset, unsigned int size)
{
    if (m_started)
        return -1;
    Entry entry;
    entry.read = true;
    entry.buffer = buffer;
    entry.offset = offset;
    entry.size = size;
    m_entries.push_back(entry);
    return static_cast<int>(m_entries.size()) - 1;
}

 
int AsyncMultiStream::addWrite(const void* buffer, unsigned int offset, unsigned int size)
{
    if (m_started)
        return -1;
    Entry entry;
    char debugBuf[336];
    (void)debugBuf;
    entry.read = false;
    entry.buffer = const_cast<void*>(buffer);
    entry.offset = offset;
    entry.size = size;
    m_entries.push_back(entry);
    return static_cast<int>(m_entries.size()) - 1;
}

 
int AsyncMultiStream::getNumOps() { return static_cast<int>(m_entries.size()); }

 
bool AsyncMultiStream::isOpCompleted(int index) { return m_entries[index].result->isCompleted(); }
unsigned int AsyncMultiStream::getBytesTransferred(int index)
{
    return m_entries[index].bytesTransferred;
}
void AsyncMultiStream::update()
{
    char debugBuf[336];
    (void)debugBuf;
    if (m_current != -1)
    {
        Entry& entry = m_entries[m_current];
        if (entry.result->isCompleted())
        {
            if (entry.read)
                entry.bytesTransferred = m_stream->endRead(entry.result);
            else
                entry.bytesTransferred = m_stream->endWrite(entry.result);
            ++m_current;
            if (static_cast<int>(m_entries.size()) > m_current)
                start(m_current);
            else
                m_current = -1;
        }
    }
}

 
bool AsyncMultiStream::start(int index)
{
    char debugBuf[336];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)debugBuf;
    Entry& entry = m_entries[index];
    if (entry.read)
        entry.result.replaceQueriedInterface(
            m_stream->beginRead(entry.buffer, entry.offset, entry.size),
            static_cast<IAsyncResult*>(0));
    else
        entry.result.replaceQueriedInterface(
            m_stream->beginWrite(entry.buffer, entry.offset, entry.size),
            static_cast<IAsyncResult*>(0));
    if (!entry.result)
    {
        m_current = -1;
        return false;
    }
    m_current = index;
    update();
    return true;
}

 
AsyncMultiStream::Entry::Entry()
    : buffer(0), offset(0), size(0), bytesTransferred(0)
{
}

 

 
 
AsyncMultiStreamer::AsyncMultiStreamer()
    : m_refCount(1)              
/* RECON: unverified */ {
}

 
 
 
void AsyncMultiStreamer::addRef()
{
    ++m_refCount;
}

 

 
int AsyncMultiStreamer::getRef()
{
    return m_refCount;
}


int AsyncMultiStreamer::release()
/* RECON: different 33:41059 */ {
    const int count = --m_refCount;

    if (count == 0)
        delete this;             

    return count;
}

 
void* AsyncMultiStreamer::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AsyncMultiStreamer*>(this);
    if (iid == IID_IAsyncMultiStreamer)
        return const_cast<AsyncMultiStreamer*>(this);
    return 0;
}

 
void AsyncMultiStream::addRef() { ++m_refCount; }

 

 
int AsyncMultiStream::getRef() { return m_refCount; }

 
int AsyncMultiStream::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (count == 0)
        delete this;
    return count;
}

 
void* AsyncMultiStream::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AsyncMultiStream*>(this);
    if (iid == IID_IAsyncResult)
        return const_cast<AsyncMultiStream*>(this);
    return (iid == IID_IAsyncMultiStream) ? const_cast<AsyncMultiStream*>(this) : 0;
}

 
 
IBase* AsyncMultiStreamer::create(unsigned int iid, IBase* outer)    
/* RECON: unverified */ {
    if (outer != 0)
        return 0;

    AsyncMultiStreamer* self = new AsyncMultiStreamer();
    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();
    return static_cast<IBase*>(itf);
}

}  
}  
}  
