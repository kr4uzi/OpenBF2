#ifndef IO_STREAM_ISTREAM_H
#define IO_STREAM_ISTREAM_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

enum SeekOrigin
{
    SEEKORIGIN_BEGIN   = 0,
    SEEKORIGIN_CURRENT = 1,
    SEEKORIGIN_END     = 2
};

class IStream : public IBase
{
public:
    virtual unsigned int read(void* buffer, unsigned int size) = 0;
    virtual unsigned int write(const void* buffer, unsigned int size) = 0;

    virtual int skip(unsigned int offset) = 0;

    virtual int getAvailableBytes() = 0;

    virtual IStream* clone() = 0;

    virtual bool canRead() = 0;
    virtual bool canWrite() = 0;

    virtual void flushWrite() {}
};

class INonlinearStream : public IStream
{
public:
    virtual int seek(SeekOrigin origin, int offset) = 0;
    virtual int getPosition() = 0;
    virtual int getSize() = 0;
};

bool calcSeek(SeekOrigin origin, int offset, unsigned int size, unsigned int& pos);

} // namespace io
} // namespace hfe
} // namespace dice

#endif
