/* RECON: partial 33:4657 */ #line 1 "IO/Stream/AsyncMultiStreamer.cpp"
 
 

#include "AsyncMultiStreamer.h"
#include "../../Core/Ids.h"                 

namespace dice {
namespace hfe {
namespace io {

 
AsyncMultiStream::AsyncMultiStream(IAsyncStream* stream)
    : m_refCount(1), m_stream(stream), m_started(false), m_current(-1)
/* RECON: different 33:29550 33:52718 */ {
}

 
 
AsyncMultiStream::~AsyncMultiStream() /* RECON: different 33:14276 33:58030 33:67146 */ {}

 
AsyncMultiStream::Entry::Entry()
    : buffer(0), offset(0), size(0), bytesTransferred(0)
{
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
/* RECON: different 33:66429 */ {
    if (iid == IID_IBase || iid == IID_IAsyncResult || iid == IID_IAsyncMultiStream)
        return const_cast<AsyncMultiStream*>(this);
    return 0;
}

 
bool AsyncMultiStream::isCompleted() /* RECON: different 33:17174 */ { return m_started && m_current == -1; }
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
/* RECON: different 33:63609 */ {
    if (m_started)
        return -1;
    Entry entry;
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
/* RECON: different 33:52647 */ {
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
            if (m_current >= static_cast<int>(m_entries.size()))
                m_current = -1;
            else
                start(m_current);
        }
    }
}

 
bool AsyncMultiStream::start(int index)
/* RECON: different 33:66181 */ {
    Entry& entry = m_entries[index];
    IAsyncResult* result;
    if (entry.read)
        result = m_stream->beginRead(entry.buffer, entry.offset, entry.size);
    else
        result = m_stream->beginWrite(entry.buffer, entry.offset, entry.size);
    entry.result.assignQueriedInterface(result, static_cast<IAsyncResult*>(0));
    if (!entry.result)
    {
        m_current = -1;
        return false;
    }
    m_current = index;
    update();
    return true;
}

 

 
 
AsyncMultiStreamer::AsyncMultiStreamer()
    : m_refCount(1)              
/* RECON: unverified */ {
}

 
 
 
AsyncMultiStreamer::~AsyncMultiStreamer()
/* RECON: different 33:14865 33:52980 33:61805 */ {
     
     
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
    const int count = m_refCount - 1;
    const bool dead = (m_refCount == 1);
    m_refCount = count;

    if (dead)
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

 

 
IAsyncMultiStream* AsyncMultiStreamer::beginMultiStream(IAsyncStream* stream)
{
    AsyncMultiStream* created = new AsyncMultiStream(stream);
    m_streams.push_back(created);                                
    return created;
}

 
bool AsyncMultiStreamer::endMultiStream(IAsyncMultiStream* stream)
/* RECON: different 33:49445 */ {
    for (std::list<AsyncMultiStream*>::iterator it = m_streams.begin(); it != m_streams.end(); ++it)
    {
        if (*it == stream)
        {
            m_streams.erase(it);         
            break;
        }
    }

    return false;                        
}

 
void AsyncMultiStreamer::update()
/* RECON: different 33:12023 */ {
    for (std::list<AsyncMultiStream*>::iterator it = m_streams.begin(); it != m_streams.end(); ++it)
        (*it)->update();                 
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
