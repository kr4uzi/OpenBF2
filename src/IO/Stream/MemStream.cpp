#include "MemStream.h"
#include "../../Core/Debug.h"

#include <cstring>
#include <iostream>

namespace dice {
namespace hfe {
namespace io {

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

unsigned int MemStream::read(void* dest, unsigned int n)
/* recon:slot_33_13234 */ {
    if (!n)
        return 0;
    BF_ASSERT(m_buffer && dest != 0); // BF2_r.exe line 33

    const unsigned int count = m_position + n <= m_size ? n : m_size - m_position;

    memcpy(dest, m_buffer + m_position, count);
    m_position += count;
    return count;
} /* end:slot_33_13234 */

unsigned int MemStream::write(const void* src, unsigned int n)
/* recon:slot_33_32759 */ {
    if (!n)
        return 0;
    BF_ASSERT(m_buffer && src != 0); // BF2_r.exe line 50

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
} /* end:slot_33_32759 */

IStream* MemStream::clone() /* recon:slot_33_35612 */ { return 0; } /* end:slot_33_35612 */

int MemStream::skip(unsigned int n)
/* recon:slot_33_51570 */ {
    if (!getAvailableBytes())
        return 0;

    m_position += n;
    if (m_position > m_size)
        m_position = m_size;
    return 1;
} /* end:slot_33_51570 */

int MemStream::getAvailableBytes() /* recon:slot_33_23428 */ { return static_cast<int>(m_size - m_position); } /* end:slot_33_23428 */

bool MemStream::canRead()  /* recon:slot_33_56334 */ { return true; } /* end:slot_33_56334 */

bool MemStream::canWrite() /* recon:slot_33_14743 */ { return true; } /* end:slot_33_14743 */

int MemStream::seek(SeekOrigin origin, int offset)
/* recon:slot_33_54898 */ {
    unsigned int pos = m_position;
    if (!calcSeek(origin, offset, m_size, pos))
        return 0;

    m_position = pos;
    return 1;
} /* end:slot_33_54898 */

int MemStream::getSize()     /* recon:slot_33_37348 */ { return static_cast<int>(m_size); } /* end:slot_33_37348 */

int MemStream::getPosition() /* recon:slot_33_40022 */ { return static_cast<int>(m_position); } /* end:slot_33_40022 */

void MemStream::setSize(unsigned int n)
/* recon:slot_33_15635 */ {
    if (n > m_maxSize)
        setMaxSize(n);

    m_size = n;
    if (m_position > n)
        m_position = n;
} /* end:slot_33_15635 */

void         MemStream::setSizeLimit(unsigned int n) /* recon:slot_33_21355 */ { m_sizeLimit = n; } /* end:slot_33_21355 */

unsigned int MemStream::getSizeLimit()               /* recon:slot_33_19085 */ { return m_sizeLimit; } /* end:slot_33_19085 */

void MemStream::setMaxSize(unsigned int n)
/* recon:slot_33_35232 */ {
    BF_ASSERT(!m_buffer); // BF2_r.exe line 152
    m_buffer = new char[n];
    m_maxSize = n;
} /* end:slot_33_35232 */

unsigned int MemStream::getMaxSize() /* recon:slot_33_15562 */ { return m_maxSize; } /* end:slot_33_15562 */

void* MemStream::getPtr() /* recon:slot_33_54491 */ { return m_buffer; } /* end:slot_33_54491 */

void MemStream::clear()
/* recon:slot_33_56098 */ {
    m_size = 0;
    m_position = 0;
} /* end:slot_33_56098 */

IAsyncResult* MemStream::beginRead(void* dest, unsigned int offset, unsigned int n)
/* recon:slot_33_55296 */ {
    BF_ASSERT(m_buffer && dest != 0); // BF2_r.exe line 175
    memcpy(dest, m_buffer + offset, n);
    return new DummySyncResult<unsigned int>(n);
} /* end:slot_33_55296 */

unsigned int MemStream::endRead(IAsyncResult* result)
/* recon:slot_33_59636 */ {
    BF_ASSERT(result != 0); // BF2_r.exe line 186
    return static_cast<DummySyncResult<unsigned int>*>(result)->getValue();
} /* end:slot_33_59636 */

IAsyncResult* MemStream::beginWrite(const void* src, unsigned int offset, unsigned int n)
/* recon:slot_33_49311 */ {
    BF_ASSERT(m_buffer && src != 0); // BF2_r.exe line 193
    memcpy(m_buffer + offset, src, n);
    return new DummySyncResult<unsigned int>(n);
} /* end:slot_33_49311 */

unsigned int MemStream::endWrite(IAsyncResult* result)
/* recon:slot_33_46362 */ {
    BF_ASSERT(result != 0); // BF2_r.exe line 204
    return static_cast<DummySyncResult<unsigned int>*>(result)->getValue();
} /* end:slot_33_46362 */

} // namespace io
} // namespace hfe
} // namespace dice
