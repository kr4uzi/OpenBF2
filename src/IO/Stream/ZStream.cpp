/* RECON: partial 33:4694 */ #line 1 "IO/Stream/ZStream.cpp"
 
 
#include "ZStream.h"
#include "../ZUtil.h"
#include "../../Core/Ids.h"
#include <new>

namespace dice { namespace hfe { namespace io {

 
 
 
ZStream::ZStream(IStream* source, ZStreamMode mode)
    : m_refCount(1), m_mode(mode), m_source(source), m_reader(0), m_writer(0)
/* RECON: different 33:22476 33:34686 */ {
    m_source->addRef();
    if (m_mode == 1) {
        m_reader = new ZReader;
        if (m_reader && !m_reader->open(m_source)) {
            delete m_reader;
            m_reader = 0;
        }
    } else {
        m_writer = new ZWriter;
        if (m_writer && !m_writer->open(m_source)) {
            delete m_writer;
            m_writer = 0;
        }
    }
}

 
 
ZStream::~ZStream()
/* RECON: different 33:15639 33:39949 33:44184 */ {
    if (m_writer) {
        m_writer->close();
        delete m_writer;
    }
    if (m_reader) {
        m_reader->close();
        delete m_reader;
    }
    m_source->release();
}

void ZStream::addRef() { ++m_refCount; }
int ZStream::getRef() { return m_refCount; }

 
int ZStream::release()
{
    int references = m_refCount; --references; m_refCount = references;
    if (!references)
        delete this;
    return references;
}

 
void* ZStream::queryInterface(unsigned int iid) const
/* RECON: different 33:36635 */ {
    if (iid == IID_IBase || iid == IID_IStream)
        return const_cast<ZStream*>(this);
    return 0;
}

unsigned int ZStream::read(void* buffer, unsigned int size)
{
    if (m_reader)
        return m_reader->read(buffer, size);
    return 0;
}

unsigned int ZStream::write(const void* buffer, unsigned int size)
{
    if (m_writer)
        return m_writer->write(buffer, size);
    return 0;
}

 
int ZStream::skip(unsigned int count)
/* RECON: different 33:25071 */ {
    static unsigned char skipBuf[512];
    unsigned int remaining = count;
    if (!remaining)
        return 1;
    for (;;) {
        const unsigned int chunk = remaining < 512 ? remaining : 512;
        const unsigned int got = read(skipBuf, chunk);
        if (!got)
            return 0;
        remaining -= got;
        if (!remaining)
            return 1;
    }
}

 
int ZStream::getAvailableBytes()
/* RECON: different 33:66325 */ {
    if (!m_reader)
        return 0;
    return m_reader->eof() ? 0 : 1;
}

IStream* ZStream::clone() /* RECON: different 33:18811 */ { return 0; }
bool ZStream::canRead() { return m_reader != 0; }
bool ZStream::canWrite() { return m_writer != 0; }

} } }
