#ifndef IO_NETWORK_BITSTREAM_H
#define IO_NETWORK_BITSTREAM_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace io {

enum BitStreamError { BSNoError = 0 };

class BitStream
{
public:
    BitStream(unsigned char* buf, unsigned int sizeBytes);
    ~BitStream();

    void setReadMode() { m_readWriteSwitch = 1; }
    void setBitSize(unsigned int nbits);
    unsigned int getWriteBitPosition() const { return m_bitPos; }
    unsigned int getBitPosition() const { return m_readWriteSwitch == 1 ? m_readBitPos : m_bitPos; }
    bool hasError() const { return m_error; }
    void clearError() { m_errorCode = 0; m_error = false; }
    void setError(int code) { m_error = true; m_errorCode = code; }
    int getErrorStatus() const { return m_errorCode; }

    bool skipBits(unsigned int);
    bool readBits(void* dst, unsigned int nbits);
    bool writeBits(const void* src, unsigned int nbits);

    unsigned int readUnsigned(unsigned int bits)
    {
        unsigned int value = 0;
        readBits(&value, bits);
        return value;
    }

    bool readBool()
    {
        return readUnsigned(1) == 1;
    }

    void readSigned(int& value)
    {
        value = readUnsigned(1) == 1 ? -static_cast<int>(readUnsigned(31))
                                     : static_cast<int>(readUnsigned(31));
    }

    void readShort(unsigned short& value)
    {
        value = static_cast<unsigned short>(readUnsigned(16));
    }

    void readString(std::string& out)
    {
        unsigned short n;
        readShort(n);
        if (!n)
            out.resize(0);
        else
        {
            std::vector<char> buffer(n);
            readBits(&buffer[0], 8u * n);
            out = std::string(&buffer[0], n);
        }
    }

    void writeUnsigned(unsigned int value, unsigned int bits)
    {
        writeBits(&value, bits);
    }

    void writeBool(bool value)
    {
        if (value)
            writeUnsigned(1, 1);
        else
            writeUnsigned(0, 1);
    }

    void writeSigned(int value)
    {
        if (value < 0)
        {
            writeUnsigned(1, 1);
            writeUnsigned(-static_cast<unsigned int>(value), 31);
        }
        else
        {
            writeUnsigned(0, 1);
            writeUnsigned(value, 31);
        }
    }

    void writeString(const std::string& value)
    {
        writeUnsigned(static_cast<unsigned short>(value.length()), 16);
        writeBits(value.c_str(), 8 * static_cast<unsigned short>(value.length()));
    }

private:
    unsigned char* m_buffer;
    unsigned int m_sizeBytes;
    unsigned int m_bitLimit;
    bool m_ownsBuffer;
    unsigned int m_readBitPos;
    unsigned int m_bitPos;
    unsigned int m_highWaterBits;
    bool m_error;
    int m_errorCode;
    int m_dword24;
    unsigned int m_writePosition;
    bool m_byte2C;
    int m_readWriteSwitch2;
    int m_readWriteSwitch;
    bool m_byte38;
    bool m_byte39;
    bool m_byte3A;
    bool m_byte3B;
    int m_dword3C;
    unsigned int m_positionCache;
    int m_dword44;
    int m_rwSwitchCache;
    unsigned int m_lengthCache;
    bool m_canResetWritePosition;
    float m_compressionVector[3];
    bool m_hasCompressionVector;
};

}
}
}

#endif
