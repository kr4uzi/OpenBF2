/* RECON: partial */ #line 1 "IO/BitStream.h"
 
 
 
 

#ifndef IO_NETWORK_BITSTREAM_H      
#define IO_NETWORK_BITSTREAM_H

 
 
 
#include "../Math/Vec3.h"
#include <vector>
#include <string>
#include "../Math/Quat.h"

namespace dice {
namespace hfe {
namespace io {

 
 
enum BitStreamError { BSNoError = 0 };
struct BSPosition
{
     
    int          m_unknown00;          
    unsigned int m_position;           
    int          m_unknown08;          
    int          m_readWriteSwitch;    

    void set(unsigned int position, int readWriteSwitch)
    /* RECON: unverified */ {
        m_readWriteSwitch = readWriteSwitch;
        m_position = position;
    }
};

 
 
class BitStream
{
public:
    int getErrorStatus() const /* RECON: unverified */ { return m_errorCode; }
    unsigned int readUnsigned(unsigned int bits)
    /* RECON: unverified */ {
        unsigned int value = 0;
        readBits(&value, bits);
        return value;
    }

    bool readBool()
    /* RECON: unverified */ {
        return readUnsigned(1) == 1;
    }

    void readSigned(int& value)
    /* RECON: unverified */ {
        value = readUnsigned(1) == 1 ? -static_cast<int>(readUnsigned(31))
                                     : static_cast<int>(readUnsigned(31));
    }

    template <class T>
    void readValue(T& value, unsigned int bits)
    /* RECON: unverified */ {
        readBits(&value, bits);
    }

    void readShort(unsigned short& value)
    /* RECON: unverified */ {
        value = static_cast<unsigned short>(readUnsigned(16));
    }

    void readVector(Vec3& out)
    /* RECON: unverified */ {
        Vec3 value;
        value.x = 0.0f;
        value.y = 0.0f;
        value.z = 0.0f;
        readBits(&value.x, 32);
        readBits(&value.y, 32);
        readBits(&value.z, 32);
        out = value;
    }

    void readString(std::string& out)
    /* RECON: unverified */ {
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
    /* RECON: unverified */ {
        writeBits(&value, bits);
    }

    void writeBool(bool value)
    /* RECON: unverified */ {
        if (value)
            writeUnsigned(1, 1);
        else
            writeUnsigned(0, 1);
    }

    void writeSigned(int value)
    /* RECON: unverified */ {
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
    /* RECON: unverified */ {
        writeUnsigned(static_cast<unsigned short>(value.length()), 16);
        writeBits(value.c_str(), 8 * static_cast<unsigned short>(value.length()));
    }

     
     
    explicit BitStream(unsigned int sizeBytes);
    BitStream(unsigned char* buf, unsigned int sizeBytes);
    ~BitStream();

    void init(unsigned char* buf, unsigned int sizeBytes);
    bool setBuffer(unsigned char* buf, unsigned int sizeBytes);  
    void setBitSize(unsigned int nbits);
    bool setData(unsigned char* src, unsigned int n);         
    void clear();
    bool setPosition(BSPosition&);
     
     
    bool setWritePosition(BSPosition&);
     
     
     
    void resetWritePosition();
     
    bool skipBits(unsigned int);

    bool writeBits(const void* src, unsigned int nbits);      
    bool readBits(void* dst, unsigned int nbits);

     
     
    unsigned int getWriteBitPosition() const /* RECON: unverified */ { return m_bitPos; }

     
    unsigned char* getBuffer() const /* RECON: unverified */ { return m_buffer; }

     
    unsigned int getSizeBytes() const /* RECON: unverified */ { return m_sizeBytes; }

    void setCompressionVector(const Vec3&);
    void resetCompressionVector();

     
    void writeNormalVector( );            void readNormalVector( );
     
     
    void writeCompressedVector(const Vec3& v, const Vec3& ref, float scale);
    Vec3 readCompressedVector(const Vec3& ref, float scale);

private:
     
     
    void writeCompressedVectorWithTable(const Vec3& v, const Vec3& ref, float scale,
                                        const unsigned int* table);
    Vec3 readCompressedVectorWithTable(const Vec3& ref, float scale,
                                       const unsigned int* table);
public:
     
    void writeHighCompressedVector(const Vec3& v, const Vec3& ref, float scale);
    Vec3 readHighCompressedVector(const Vec3& ref, float scale);

     
     
    void writeCompressedVector2(const Vec3& v, const Vec3& ref, float scale);
    Vec3 readCompressedVector2(const Vec3& ref, float scale);
     
    void  writeNormalVector(const Vec3& v, int nbits);
    Vec3  readNormalVector(int nbits);
private:
     
     
    void  writeNormalAngle(float angle, int nbits);
    float readNormalAngle(int nbits);
    void  writeQuatComponent(float v, int nbits);
    float readQuatComponent(int nbits);
public:

     
    void writeUnitQuaternion(const Quat& q, int nbits);
    Quat readUnitQuaternion(int nbits);
     
    void writeUnitQuaternion3Comp(const Quat& q, int nbits);
    Quat readUnitQuaternion3Comp(int nbits);
     
    Vec3 shrinkNormalVector(const Vec3& v, int nbits);

     
    static bool m_relativeCompressionEnabled;

     
     
    static unsigned int m_compressionVectorBitTable[4];
    static unsigned int m_highCompressionVectorBitTable[4];
    static unsigned int m_compressionVectorBitTable2[7];

private:
      unsigned char* m_buffer;
      unsigned int   m_sizeBytes;       
public:
      unsigned int   m_bitLimit;        
     
     
      bool m_ownsBuffer;
      unsigned int   m_readBitPos;      
                                                  
      unsigned int   m_bitPos;          
      unsigned int   m_highWaterBits;   
                                                  
                                                  
                                                  
                                                  
                                                  
      bool           m_error;        
                                               
      int            m_errorCode;  
     
public:
      int            m_dword24;             
      unsigned int   m_writePosition;       
      bool           m_byte2C;              
      int            m_readWriteSwitch2;    
      int            m_readWriteSwitch;     
                                                      
                                                      
                                                      
                                                      
      bool           m_byte38;              
      bool           m_byte39;
      bool           m_byte3A;
      bool           m_byte3B;
      int            m_dword3C;
      unsigned int   m_positionCache;       
      int            m_dword44;
      int            m_rwSwitchCache;       
      unsigned int   m_lengthCache;         
      bool           m_canResetWritePosition;    
      float          m_compressionVector[3];
      bool           m_hasCompressionVector;

public:
     
     
     
     
    unsigned int getBitPosition() const /* RECON: unverified */ { return m_readWriteSwitch == 1 ? m_readBitPos : m_bitPos; }
    bool hasError() const /* RECON: unverified */ { return m_error; }
    void clearError() /* RECON: unverified */ { m_errorCode = 0; m_error = false; }

     
     
    unsigned int getRemainingBitCapacity() const
    /* RECON: unverified */ {
        if (m_readWriteSwitch == 1)
            return m_highWaterBits - m_readBitPos;
        const unsigned int limit = m_bitLimit ? m_bitLimit : m_sizeBytes * 8;
        return limit - m_bitPos;
    }

     
    void setReadMode() /* RECON: unverified */ { m_readWriteSwitch = 1; }

     
     
    void setWriteMode() /* RECON: unverified */ { m_readWriteSwitch = 0; }

     
     
    void resetPositions() /* RECON: unverified */ { m_readBitPos = 0; m_bitPos = 0; }

     
     
    bool        hasCompressionVector() const /* RECON: unverified */ { return m_hasCompressionVector; }    
    const Vec3& getCompressionVector() const
        /* RECON: unverified */ { return *reinterpret_cast<const Vec3*>(m_compressionVector); }            

     
     
    void setError(int code) /* RECON: unverified */ { m_error = true; m_errorCode = code; }
};

}  
}  
}  

#endif
