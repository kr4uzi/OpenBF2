/* RECON: partial 33:4481 */ #line 1 "IO/BitStream.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../Platform/NumericPolicyCheck.h"
#endif

 

#include "BitStream.h"
#include "NormalVectorArithmetic.h"
#include "QuaternionCodecArithmetic.h"
#include "VectorCodecArithmetic.h"
#include "../Platform/X87Compat.h"
#include <cfenv>
#include <cstdint>
#include <math.h>        
#include <cstring>       
#include "../Core/Debug.h"    

namespace dice {
namespace hfe {
namespace io {

namespace {
float peUnsigned(unsigned value)
/* RECON: unverified */ {
     
     
    return value > 0x7fffffffU
        ? (((static_cast<int>(value)))+((4294967296.0)))
        : (value);
}
 
 
 
 
float peQuotient(unsigned integer, unsigned mask)
/* RECON: unverified */ {
#if defined(BF2X87_CLIENT_FLOAT)
    if (mask > 0x00ffffffU && integer != 0) {
        uint64_t numerator = integer;
        unsigned exponent = 127;
        while (numerator < mask) { numerator <<= 1; --exponent; }
        numerator <<= 23;
        uint64_t significand = numerator / mask;
        const uint64_t remainder = numerator % mask;
        if (remainder != 0) {
            const int direction = std::fegetround();
            if (direction == FE_UPWARD || (direction == FE_TONEAREST &&
                (remainder * 2 > mask || (remainder * 2 == mask && (significand & 1)))))
                ++significand;
            feraiseexcept(FE_INEXACT);
        }
        if (significand == 0x01000000U) { significand >>= 1; ++exponent; }
        const uint32_t bits = (exponent << 23) | (static_cast<uint32_t>(significand) & 0x007fffffU);
        float result;
        std::memcpy(&result, &bits, sizeof result);
        return result;
    }
#endif
    return ((peUnsigned(integer))/(peUnsigned(mask)));
}
 
float decodePEComponent(BitStream& stream, int bits, bool snap)
/* RECON: unverified */ {
    
    const unsigned mask = bits == 32 ? 0xffffffffU : (1U << (unsigned(bits) & 31)) - 1U;
    float value;
    if (bits == 32) {
        float raw = 0;
        stream.readBits(&raw, 32);
#if defined(_MSC_VER) && !defined(BF2X87_CLIENT_FLOAT) && !defined(BF2X87_SOFT_EXTENDED)
         
         
        volatile float loaded = (raw);
        value = loaded;
#else
        value = (raw);
#endif
    } else {
        unsigned integer = 0;
        stream.readBits(&integer, bits);
         
         
        const __typeof__(peQuotient(integer, mask)) ratio = peQuotient(integer, mask);
        value = ((((ratio)+(ratio)))-((1)));
    }
    if (snap) {
         
         
        const __typeof__((((2))/(peUnsigned(mask)))) quantum = (((2))/(peUnsigned(mask)));
#if DEDICATED && !defined(_MSC_VER)
         
#endif
        if (((quantum)>=(fabsf(value)))) value = (0);
    }
    return value;
}
}  

 
 
void BitStream::init(unsigned char* buf, unsigned int sizeBytes)
{
    m_buffer    = buf;
    m_sizeBytes = sizeBytes;
    m_bitLimit  = 0;

    clear();
}

 
BitStream::BitStream(unsigned char* buf, unsigned int sizeBytes)
{
    float* cv = m_compressionVector;
    cv[0] = 0.0f;
    cv[1] = 0.0f;
    cv[2] = 0.0f;
    m_ownsBuffer = false;
    init(buf, sizeBytes);
}

 
BitStream::BitStream(unsigned int sizeBytes)
/* RECON: different 33:19906 33:25436 */ {
    m_compressionVector[0] = 0.0f;       
    m_compressionVector[1] = 0.0f;
    m_compressionVector[2] = 0.0f;

    m_buffer     = new unsigned char[sizeBytes];    
    m_sizeBytes  = sizeBytes;                       
    m_ownsBuffer = true;                            

    init(m_buffer, sizeBytes);
}

 
BitStream::~BitStream()
{
    if (m_ownsBuffer)
    {
        if (m_buffer)
            delete[] m_buffer;           
    }
}

 
 
 
bool BitStream::setPosition(BSPosition& position)
/* RECON: different 33:37681 */ {
    if (position.m_position > m_highWaterBits)           
        return false;

    if (m_readWriteSwitch == 1)                          
        m_readBitPos = position.m_position;              
    else
        m_bitPos = position.m_position;                  

    m_readWriteSwitch = position.m_readWriteSwitch;      
    return true;
}

 
 
bool BitStream::setWritePosition(BSPosition& position)
/* RECON: different 33:67796 */ {
    m_canResetWritePosition = true;                      

    if (m_readWriteSwitch == 1)                          
    {
        m_readWriteSwitch2 = 1;                          
        m_writePosition = m_readBitPos;                  
    }
    else                                                
    {
        m_readWriteSwitch2 = m_readWriteSwitch;          
        m_writePosition = m_bitPos;                      
    }

    return setPosition(position);                        
}

 
void BitStream::resetWritePosition()
/* RECON: unverified */ {
    if (!m_canResetWritePosition)                        
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
            << "Call to resetWritePosition without prior call to setPosition";
        return;
    }
    m_canResetWritePosition = false;
#if defined(_WIN32)
    setPosition(*reinterpret_cast<BSPosition*>(&m_dword24));    
#else
     
     
    BSPosition saved={};
    saved.m_position = m_writePosition;
    saved.m_readWriteSwitch = m_readWriteSwitch2;
    setPosition(saved);
#endif
}

 
 
bool BitStream::setData(unsigned char* src, unsigned int n)
{
    if (!m_buffer)                     
        return false;
    if (n > m_sizeBytes)               
        return false;

    clear();                           
    m_bitLimit = 0;                    
    std::memcpy(m_buffer, src, n);
    setBitSize(n * 8);                 
    return true;
}

bool BitStream::setBuffer(unsigned char* buf, unsigned int sizeBytes)
/* RECON: different 33:16107 */ {
    init(buf, sizeBytes);
    setBitSize(sizeBytes * 8);

    return true;                 
}

 

 
 
 
 
void BitStream::setCompressionVector(const Vec3& v)
/* RECON: different 33:28259 */ {
    m_compressionVector[0] = v.x;    
    m_compressionVector[1] = v.y;    
    m_compressionVector[2] = v.z;    
    m_hasCompressionVector = true;   
}

 

 
 
void BitStream::resetCompressionVector()
{
    float* cv = m_compressionVector;
    cv[0] = 0.0f;
    cv[1] = 0.0f;
    cv[2] = 0.0f;
    m_hasCompressionVector = false;
}


 
 

bool BitStream::writeBits(const void* src, unsigned int nbits) // [CHOSEN, not recovered] body form found by trying
{
     
     
    if (nbits == 0 || m_error)
        return false;

    if (m_bitPos + nbits > (m_sizeBytes << 3) || (m_bitLimit != 0 && m_bitPos + nbits > m_bitLimit))
    {
        setError(1);
        return false;
    }

    unsigned char*       firstPtr = m_buffer + (m_bitPos >> 3);
    unsigned char* const lastPtr  = m_buffer + ((m_bitPos + nbits - 1) >> 3);

     
     
    const unsigned char origLast = *lastPtr;
    const unsigned int startBit = m_bitPos & 7;
    const unsigned int rightShift = 8 - startBit;

    const unsigned char firstMask = (unsigned char)(0xFF >> rightShift);
    const unsigned char lastMask  = (unsigned char)~(0xFF >> ((8 - (m_bitPos + nbits)) & 7));

    const unsigned char* in = static_cast<const unsigned char*>(src);
     
    *firstPtr = (unsigned char)((firstMask & *firstPtr) | (*in << startBit));
    ++firstPtr;
    unsigned char prev = *in++;

     
     
    while (firstPtr <= lastPtr)
    {
        const unsigned char cur = *in++;
        *firstPtr = (unsigned char)((prev >> rightShift) | (cur << startBit));
        ++firstPtr;
        prev = cur;
    }

     
     
     
    *lastPtr = (unsigned char)((~lastMask & *lastPtr) | (origLast & lastMask));

    m_bitPos += nbits;
    if (m_bitPos > m_highWaterBits)
        m_highWaterBits = m_bitPos;

    return true;
}


 

bool BitStream::readBits(void* dst, unsigned int nbits)
{
     
    if (dst == 0)
        return false;
    if (nbits == 0)
        return false;

    if (m_readBitPos + nbits > m_highWaterBits)
    {
        m_error     = true;
        m_errorCode = 2;
        return false;
    }

    const unsigned char* in  = m_buffer + (m_readBitPos >> 3);
    unsigned char*       out = static_cast<unsigned char*>(dst);

    const unsigned int bitOffset = m_readBitPos & 7;
    const unsigned int upShift   = 8 - bitOffset;

    int           remaining = nbits;
    unsigned char prev      = *in++;

     
    while (remaining > 7)
    {
        const unsigned char cur = *in++;
        *out++ = (unsigned char)((prev >> bitOffset) | (cur << upShift));
        remaining -= 8;
        prev = cur;
    }

     
     
     
    if (remaining > 0)
    {
        const unsigned char cur = *in;
        const unsigned char v   = (unsigned char)((prev >> bitOffset) | (cur << upShift));
        *out = (unsigned char)(v & ((1u << remaining) - 1u));
    }

    m_readBitPos += nbits;
    return true;
}

 
 

void BitStream::writeCompressedVector(const Vec3& v, const Vec3& ref, float scale)
/* RECON: different 33:12228 */ {
    writeCompressedVectorWithTable(v, ref, scale, m_compressionVectorBitTable);
}

 
 
 
 
void BitStream::writeCompressedVectorWithTable(const Vec3& v, const Vec3& ref, float scale,
                                               const unsigned int* table)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__(vector_codec_arithmetic::values(v,ref,scale)) values = vector_codec_arithmetic::values(v,ref,scale);
    const float invScale=values.inverse,dx=values.delta.x,dy=values.delta.y,dz=values.delta.z;
    const float scaledLen=((values.length)*((invScale)));
#else
     
     
    const float invScale = 1.0f / scale;

    const float dx = v.x - ref.x;
    const float dy = v.y - ref.y;
    const float dz = v.z - ref.z;

     
    const float scaledLen = sqrtf(dx*dx + dy*dy + dz*dz) * invScale;
#endif

    unsigned int selector = 0;
    if (m_relativeCompressionEnabled)
    {
         
        if      ((float)(1 << (table[3] - 1)) > scaledLen) selector = 3;
        else if ((float)(1 << (table[2] - 1)) > scaledLen) selector = 2;
        else if ((float)(1 << (table[1] - 1)) > scaledLen) selector = 1;
        else                                                                     selector = 0;
    }
     

    writeBits(&selector, 2);

    if (selector == 0)
    {
         
        writeBits(&v.x, 32);
        writeBits(&v.y, 32);
        writeBits(&v.z, 32);
        return;
    }

    const unsigned int width = table[selector];
    const float        d[3]  = { dx, dy, dz };

    for (int i = 0; i < 3; ++i)
    {
#if DEDICATED && !defined(_MSC_VER)
        int q=vector_codec_arithmetic::component(d[i],invScale);
#elif (defined(__APPLE__) || defined(BF2_NATIVE_X87))
        int q = ((int)(d[i] * invScale));
#else
        int q = (int)(d[i] * invScale);           
#endif
        unsigned int sign = 0;
#if DEDICATED && !defined(_MSC_VER)
        if (q < 0) { sign = 1; q = ((int)(-static_cast<int64_t>(q))); }
#else
        if (q < 0) { sign = 1; q = -q; }
#endif
         
        writeBits(&sign, 1);
        writeBits(&q, width - 1);
    }
}

Vec3 BitStream::readCompressedVector(const Vec3& ref, float scale)
/* RECON: different 33:41629 */ {
    return readCompressedVectorWithTable(ref, scale, m_compressionVectorBitTable);
}

Vec3 BitStream::readCompressedVectorWithTable(const Vec3& ref, float scale,
                                              const unsigned int* table)
/* RECON: unverified */ {
    Vec3 out;
    out.x = 0.0f; out.y = 0.0f; out.z = 0.0f;

    unsigned int selector = 0;
    readBits(&selector, 2);

    if (selector == 0)
    {
         
         
        readBits(&out.x, 32);
        readBits(&out.y, 32);
        readBits(&out.z, 32);
        return out;
    }

    const unsigned int width = table[selector];

    float q[3];
    for (int i = 0; i < 3; ++i)
    {
        unsigned int sign = 0;
        readBits(&sign, 1);
        int mag = 0;
        readBits(&mag, width - 1);        
        q[i] = (float)(sign ? -mag : mag);
    }

     
     
    out.x = q[0] * scale + ref.x;
    out.y = q[1] * scale + ref.y;
    out.z = q[2] * scale + ref.z;
    return out;
}

 

void BitStream::writeHighCompressedVector(const Vec3& v, const Vec3& ref, float scale)
/* RECON: different 33:21113 */ {
    writeCompressedVectorWithTable(v, ref, scale, m_highCompressionVectorBitTable);
}

namespace {

inline Vec3 compressionDelta(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    Vec3 result(self.x - rhs.x, self.y - rhs.y, self.z - rhs.z);
    return result;
}

inline void writeFloat(BitStream& stream, const float& value)
/* RECON: unverified */ {
    stream.writeBits(&value, 32);
}

inline void writeSignedBits(BitStream& stream, int value, unsigned int bits)
/* RECON: unverified */ {
    if (value < 0)
    {
        stream.writeUnsigned(1, 1);
        stream.writeUnsigned(-static_cast<unsigned int>(value), bits - 1);
    }
    else
    {
        stream.writeUnsigned(0, 1);
        stream.writeUnsigned(value, bits - 1);
    }
}

}

void BitStream::writeCompressedVector2(const Vec3& v, const Vec3& ref, float scale)
{
    unsigned int selector = 0;
    const float invScale = 1.0f / scale;
    const Vec3 delta = compressionDelta(v, ref);
    float len = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);


    if (1.1920928955078125e-07f > len)
    {
        writeUnsigned(7, 3);
        return;
    }

    len *= invScale;

    if      ((float)(1 << (m_compressionVectorBitTable2[6] - 1)) > len) selector = 6;
    else if ((float)(1 << (m_compressionVectorBitTable2[5] - 1)) > len) selector = 5;
    else if ((float)(1 << (m_compressionVectorBitTable2[4] - 1)) > len) selector = 4;
    else if ((float)(1 << (m_compressionVectorBitTable2[3] - 1)) > len) selector = 3;
    else if ((float)(1 << (m_compressionVectorBitTable2[2] - 1)) > len) selector = 2;
    else if ((float)(1 << (m_compressionVectorBitTable2[1] - 1)) > len) selector = 1;

    writeUnsigned(selector, 3);

    if (selector != 0)
    {
        const unsigned int width = m_compressionVectorBitTable2[selector];
        writeSignedBits(*this, (int)(delta.x * invScale), width);
        writeSignedBits(*this, (int)(delta.y * invScale), width);
        writeSignedBits(*this, (int)(delta.z * invScale), width);
    }
    else
    {
        writeFloat(*this, v.x);
        writeFloat(*this, v.y);
        writeFloat(*this, v.z);
    }
}

Vec3 BitStream::readHighCompressedVector(const Vec3& ref, float scale)
/* RECON: different 33:20770 */ {
    return readCompressedVectorWithTable(ref, scale, m_highCompressionVectorBitTable);
}

namespace { // [CHOSEN, not recovered] file-local place of the helpers

inline Vec3 readRawVector(BitStream& stream) // [CHOSEN, not recovered] helper name and signature guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] helper body form guessed
    Vec3 value; // [CHOSEN, not recovered] local name and form guessed
    stream.readBits(&value.x, 32); // [CHOSEN, not recovered] statement form inside helper guessed
    stream.readBits(&value.y, 32); // [CHOSEN, not recovered] statement form inside helper guessed
    stream.readBits(&value.z, 32); // [CHOSEN, not recovered] statement form inside helper guessed
    return value; // [CHOSEN, not recovered] return form inside helper guessed
} // [CHOSEN, not recovered] helper body form guessed

inline void readSignedBits(BitStream& stream, float& value, unsigned int bits) // [CHOSEN, not recovered] helper name and signature guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] helper body form guessed
    const int integer = stream.readUnsigned(1) == 1 ? -static_cast<int>(stream.readUnsigned(bits - 1)) // [CHOSEN, not recovered] form follows header readSigned
                                                    : static_cast<int>(stream.readUnsigned(bits - 1)); // [CHOSEN, not recovered] form follows header readSigned
    value = (float)integer; // [CHOSEN, not recovered] statement form inside helper guessed
} // [CHOSEN, not recovered] helper body form guessed

} // [CHOSEN, not recovered] file-local place of the helpers



void BitStream::writeNormalVector(const Vec3& v, int nbits)
/* RECON: different 33:65765 */ {
    const float azimuth = atan2f(v.y, v.x);



    float z = v.z;
    if (z >  1.0f) z =  1.0f;
    if (z < -1.0f) z = -1.0f;
    const float elevation = acosf(z);


    if (fabsf(azimuth) > 3.1415927410125732f || fabsf(elevation) > 3.1415927410125732f)
    {
        m_error     = true;
        m_errorCode = 4;
        return;
    }

    writeNormalAngle(azimuth,   nbits);
    writeNormalAngle(elevation, nbits);
}

 
void BitStream::writeNormalAngle(float angle, int nbits)
/* RECON: unverified */ {
    const float normalised = angle / 3.1415927410125732f;    

     
     
     
    if (nbits == 32)
    {
        writeBits(&normalised, 32);
        return;
    }

    float unit = (normalised + 1.0f) * 0.5f;                 
    if (unit < 0.0f) unit = 0.0f;                            

     
    const unsigned int max = (1u << nbits) - 1u;
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
    unsigned int q = static_cast<unsigned int>(((int)(unit * (float)max)));
#else
    unsigned int q = (unsigned int)(unit * (float)max);
#endif
    writeBits(&q, nbits);
}

#if DEDICATED && !defined(_MSC_VER)
namespace {
 
float decodeNormalAngle(BitStream& stream,int nbits,bool reloadRemap)
/* RECON: unverified */ {
     
    
    float value;
    if (nbits == 32) {
        float raw=0.0f;
        stream.readBits(&raw,32);
        value=(raw);
    } else {
        unsigned int integer=0;
        stream.readBits(&integer,nbits);
        const unsigned int mask=(1U<<(unsigned(nbits)&31))-1U;
         
         
         
        const float fraction=((float)((((integer))/((mask)))));  
        value=(((((fraction))+((fraction))))-((1)));
    }
    const unsigned int mask=nbits==32 ? 0xffffffffU : (1U<<(unsigned(nbits)&31))-1U;
     
     
    const float tested=((float)(value));  
    if ((((((2))/((mask))))>=(fabsf((tested))))) value=(0);
    else if (reloadRemap) value=(tested);  
    return ((float)(((value)*((3.1415927410125732f)))));  
}
}
#endif

Vec3 BitStream::readNormalVector(int nbits)
/* RECON: different 33:35726 */ {
#if DEDICATED && (defined(_MSC_VER) || defined(BF2_TEST_BITSTREAM_PE))
    
     
     
    const float azimuth = ((float)(((decodePEComponent(*this, nbits, true))*((3.1415927410125732f)))));
    const __typeof__(((decodePEComponent(*this, nbits, true))*((3.1415927410125732f)))) elevation = ((decodePEComponent(*this, nbits, true))*((3.1415927410125732f)));
    Vec3 out;
#if defined(_MSC_VER) && defined(_M_IX86)
    const double angle = elevation;
    float x, y, z;
    __asm {
        fld angle
        fld st(0)
        fsin
        fld azimuth
        fcos
        fmul st(0), st(1)
        fstp x
        fld azimuth
        fsin
        fmul st(0), st(1)
        fstp y
        fstp st(0)
        fcos
        fstp z
    }
    out.x = x; out.y = y; out.z = z;
#else
#if defined(BF2X87_NATIVE_EXTENDED) && (defined(__i386__) || defined(__x86_64__))
     
     
    long double sine, azimuthCosine, azimuthSine, elevationCosine;
    const long double angle = elevation, azimuthAngle = azimuth;
    __asm__ volatile("fsin" : "=t"(sine) : "0"(angle));
    __asm__ volatile("fcos" : "=t"(azimuthCosine) : "0"(azimuthAngle));
    out.x = ((float)(((azimuthCosine)*(sine))));
    __asm__ volatile("fsin" : "=t"(azimuthSine) : "0"(azimuthAngle));
    out.y = ((float)(((azimuthSine)*(sine))));
    __asm__ volatile("fcos" : "=t"(elevationCosine) : "0"(angle));
    out.z = ((float)(elevationCosine));
#else
     
     
    const __typeof__(std::sin(static_cast<long double>(elevation))) sine = std::sin(static_cast<long double>(elevation));
    out.x = ((float)((((std::cos(static_cast<long double>(azimuth))))*((sine)))));
    out.y = ((float)((((std::sin(static_cast<long double>(azimuth))))*((sine)))));
    out.z = ((float)((std::cos(static_cast<long double>(elevation)))));
#endif
#endif
    return out;
#elif DEDICATED && !defined(_MSC_VER)
    const float azimuth=decodeNormalAngle(*this,nbits,false);
    const float elevation=decodeNormalAngle(*this,nbits,true);
    return normal_vector_arithmetic::decode(azimuth, elevation);
#else
     
    const volatile float azimuth   = readNormalAngle(nbits);
    const volatile float elevation = readNormalAngle(nbits);

     
    Vec3 out;
#if defined(_M_X64)
     
     
    out.x = static_cast<float>(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cos
#endif
(static_cast<double>(azimuth))) *
            static_cast<float>(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sin
#endif
(static_cast<double>(elevation)));
    out.y = static_cast<float>(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sin
#endif
(static_cast<double>(azimuth))) *
            static_cast<float>(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sin
#endif
(static_cast<double>(elevation)));
    out.z = static_cast<float>(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cos
#endif
(static_cast<double>(elevation)));
#else
    out.x =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cosf
#endif
(azimuth) *
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(elevation);
    out.y =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(azimuth) *
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(elevation);
    out.z =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cosf
#endif
(elevation);
#endif
    return out;
#endif
}

Vec3 BitStream::readCompressedVector2(const Vec3& ref, float scale) // [CHOSEN, not recovered] place in file chosen for registers
/* RECON: different 33:53433 */ {
    const unsigned int selector = readUnsigned(3); // [CHOSEN, not recovered] local name and const guessed
    Vec3 delta; // [CHOSEN, not recovered] local name guessed

    if (selector != 0) // [CHOSEN, not recovered] nested form guessed from registers
    { // [CHOSEN, not recovered] nested form guessed from registers
        if (selector == 7) // [CHOSEN, not recovered] early return form guessed
            return ref;

        const unsigned int width = m_compressionVectorBitTable2[selector]; // [CHOSEN, not recovered] local name and const guessed
        readSignedBits(*this, delta.x, width); // [CHOSEN, not recovered] call of invented helper
        readSignedBits(*this, delta.y, width); // [CHOSEN, not recovered] call of invented helper
        readSignedBits(*this, delta.z, width); // [CHOSEN, not recovered] call of invented helper

        float* component = &delta.x; // [CHOSEN, not recovered] pointer access guessed from store order
        component[0] = scale * component[0] + ref.x; // [CHOSEN, not recovered] statement form guessed
        component[1] = scale * component[1] + ref.y; // [CHOSEN, not recovered] statement form guessed
        component[2] = scale * component[2] + ref.z; // [CHOSEN, not recovered] statement form guessed
        return delta;
    } // [CHOSEN, not recovered] nested form guessed from registers

    return readRawVector(*this); // [CHOSEN, not recovered] call of invented helper
}

float BitStream::readNormalAngle(int nbits)
/* RECON: unverified */ {
    float value;

    if (nbits == 32)
    {
        value = 0.0f;
        readBits(&value, 32);                  
    }
    else
    {
        const unsigned int max = (1u << nbits) - 1u;
        unsigned int q = 0;
        readBits(&q, nbits);
         
         
        value = ((float)q / (float)max) * 2.0f - 1.0f;
    }

     
    const unsigned int maxForQuantum = (nbits == 32) ? 0xFFFFFFFFu : ((1u << nbits) - 1u);
    const float quantum = 2.0f / (float)maxForQuantum;
    if (quantum >= fabsf(value))
        value = 0.0f;

    return value * 3.1415927410125732f;
}

 
 

void BitStream::writeUnitQuaternion3Comp(const Quat& q, int nbits)
/* RECON: different 33:11726 */ {
    Quat v = q;

     
     
    if (fabsf(v.x) > 1.0f || fabsf(v.y) > 1.0f || fabsf(v.z) > 1.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        quaternion_codec_arithmetic::normalize(v,true);
#else
         
        const float len = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z + v.w*v.w);
        if (len < 1.1920928955078125e-07f)           
        {
            v.x = 0.0f; v.y = 0.0f; v.z = 0.0f; v.w = 1.0f;    
        }
        else
        {
            v.x /= len; v.y /= len; v.z /= len; v.w /= len;
        }
#endif
    }

    const unsigned int sign = (v.w < 0.0f) ? 1u : 0u;    
    writeBits(&sign, 1);

    writeQuatComponent(v.x, nbits);
    writeQuatComponent(v.y, nbits);
    writeQuatComponent(v.z, nbits);
}

 
 
 
void BitStream::writeQuatComponent(float v, int nbits)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    if (nbits == 32) {
        const float raw=quaternion_codec_arithmetic::load(v);
        writeBits(&raw,32);
    } else {
        const unsigned int integer=quaternion_codec_arithmetic::encode(v,nbits);
        writeBits(&integer,nbits);
    }
#else
    if (nbits == 32) { writeBits(&v, 32); return; }      

    float unit = (v + 1.0f) * 0.5f;
    if (unit < 0.0f) unit = 0.0f;

    const unsigned int max = (1u << nbits) - 1u;
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
    unsigned int qv = static_cast<unsigned int>(((int)(unit * (float)max)));
#else
    unsigned int qv = (unsigned int)(unit * (float)max);    
#endif
    writeBits(&qv, nbits);
#endif
}

Quat BitStream::readUnitQuaternion3Comp(int nbits)
/* RECON: different 33:50892 */ {
     
     
    Quat out;
    out.x = 0.0f; out.y = 0.0f; out.z = 0.0f; out.w = 1.0f;

    unsigned int sign = 0;
    readBits(&sign, 1);                  

    out.x = readQuatComponent(nbits);
    out.y = readQuatComponent(nbits);
#if DEDICATED && (defined(_MSC_VER) || defined(BF2_TEST_BITSTREAM_PE))
    
    const __typeof__(decodePEComponent(*this, nbits, true)) z = decodePEComponent(*this, nbits, true);
     
     
    __typeof__((((((((out.x))*((out.x))))+(((z)*(z)))))+((((out.y))*((out.y)))))) sum = (((((((out.x))*((out.x))))+(((z)*(z)))))+((((out.y))*((out.y)))));
#if !defined(_MSC_VER)
    compare(sum, (1));
#endif
    if (!((sum)<((1)))) sum = (1);
    __typeof__(sqrtf((((1))-(sum)))) missing = sqrtf((((1))-(sum)));
     
    if (sign == 1 && ((missing)>((0)))) missing = -missing;
    out.z = ((float)(z));        
    out.w = ((float)(missing));  
#else
    out.z = readQuatComponent(nbits);

#if DEDICATED && !defined(_MSC_VER)
     
     
     
    
    float sum=(((((((out.x))*((out.x))))+((((out.y))*((out.y))))))+((((out.z))*((out.z)))));
    if (!(((1))>(sum))) sum=(1);
    const float missing=sqrtf((((1))-(sum)));  
    out.w=((float)(missing));  
    if (sign && ((missing)>((0)))) out.w=((float)(-missing));  
#else
    float s = out.x*out.x + out.y*out.y + out.z*out.z;

     
     
    if (1.0f <= s) s = 1.0f;

    out.w = sqrtf(1.0f - s);
    if (sign) out.w = -out.w;
#endif
#endif
    return out;
}

float BitStream::readQuatComponent(int nbits)
/* RECON: unverified */ {
#if DEDICATED && (defined(_MSC_VER) || defined(BF2_TEST_BITSTREAM_PE))
    return ((float)(decodePEComponent(*this, nbits, true)));
#elif DEDICATED && !defined(_MSC_VER)
    
    float value;
    if (nbits == 32) {
        value=0.0f;
        readBits(&value,32);
        value=quaternion_codec_arithmetic::load(value);
    } else {
        unsigned int integer=0;
        readBits(&integer,nbits);
        value=quaternion_codec_arithmetic::decode(integer,nbits);
    }
     
     
    const unsigned int mask=nbits==32 ? 0xffffffffU : (1U<<(unsigned(nbits)&31))-1U;
    return (((((2))/((mask))))>=(fabsf((value)))) ? 0.0f : value;
#else
    float value;
    if (nbits == 32) { value = 0.0f; readBits(&value, 32); }
    else
    {
        const unsigned int max = (1u << nbits) - 1u;
        unsigned int qv = 0;
        readBits(&qv, nbits);
        value = ((float)qv / (float)max) * 2.0f - 1.0f;
    }

     
    const unsigned int maxForQuantum = (nbits == 32) ? 0xFFFFFFFFu : ((1u << nbits) - 1u);
    const float quantum = 2.0f / (float)maxForQuantum;
    if (quantum >= fabsf(value)) value = 0.0f;
    return value;
#endif
}

 
 
namespace {

 
 
void writeUnitQuatComponent(BitStream& s, float v, int nbits)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    if (nbits == 32) { const float raw=quaternion_codec_arithmetic::load(v);s.writeBits(&raw,32);return; }
#else
    if (nbits == 32) { s.writeBits(&v, 32); return; }         
#endif

#if DEDICATED && !defined(_MSC_VER)
    const unsigned int qv=quaternion_codec_arithmetic::encode(v,nbits);
#else
    float unit = (v + 1.0f) * 0.5f;                           
    if (unit < 0.0f)      unit = 0.0f;                         
    else if (unit > 1.0f) unit = 1.0f;

    const unsigned int max = (1u << nbits) - 1u;
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
    const unsigned int qv = static_cast<unsigned int>(((int)(unit * (float)max)));
#else
    const unsigned int qv = (unsigned int)(unit * (float)max);    
#endif
#endif
    s.writeBits(&qv, nbits);
}

float readUnitQuatComponent(BitStream& s, int nbits)
/* RECON: unverified */ {
#if !DEDICATED || defined(_MSC_VER) || defined(BF2_TEST_BITSTREAM_PE)
    return ((float)(decodePEComponent(s, nbits, false)));
#else
#if DEDICATED && !defined(_MSC_VER)
    if (nbits == 32) { float f=0;s.readBits(&f,32);return quaternion_codec_arithmetic::load(f); }
#else
    if (nbits == 32) { float f = 0.0f; s.readBits(&f, 32); return f; }
#endif

    const unsigned int max = (1u << nbits) - 1u;
    unsigned int qv = 0;
    s.readBits(&qv, nbits);
#if DEDICATED && !defined(_MSC_VER)
    return quaternion_codec_arithmetic::decode(qv,nbits);
#else
    return ((float)qv / (float)max) * 2.0f - 1.0f;            
#endif
#endif
}

}  

void BitStream::writeUnitQuaternion(const Quat& q, int nbits)
/* RECON: different 33:66773 */ {
     
    if (fabsf(q.x) > 1.0f || fabsf(q.y) > 1.0f || fabsf(q.z) > 1.0f)
    {
        Quat v = q;
#if DEDICATED && !defined(_MSC_VER)
        quaternion_codec_arithmetic::normalize(v,true);
#else
         
        const float len = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z + v.w*v.w);
        if (len >= 1.1920928955078125e-07f)           
        {
            v.w /= len; v.x /= len; v.y /= len; v.z /= len;
        }
        else
        {
            v.x = 0.0f; v.y = 0.0f; v.z = 0.0f; v.w = 1.0f;    
        }
#endif
        writeUnitQuatComponent(*this, v.w, nbits);    
        writeUnitQuatComponent(*this, v.x, nbits);
        writeUnitQuatComponent(*this, v.y, nbits);
        writeUnitQuatComponent(*this, v.z, nbits);
        return;
    }

     
    writeUnitQuatComponent(*this, q.w, nbits);        
    writeUnitQuatComponent(*this, q.x, nbits);
    writeUnitQuatComponent(*this, q.y, nbits);
    writeUnitQuatComponent(*this, q.z, nbits);
}

Quat BitStream::readUnitQuaternion(int nbits)
/* RECON: different 33:63828 */ {
     
    Quat out;
    out.x = 0.0f; out.y = 0.0f; out.z = 0.0f; out.w = 1.0f;

    out.w = readUnitQuatComponent(*this, nbits);      
    out.x = readUnitQuatComponent(*this, nbits);
    out.y = readUnitQuatComponent(*this, nbits);
    out.z = readUnitQuatComponent(*this, nbits);

#if DEDICATED && !defined(_MSC_VER) && !defined(BF2_TEST_BITSTREAM_PE)
    quaternion_codec_arithmetic::normalize(out,false);
#else
    
     
     
    const __typeof__((((((((((out.x))*((out.x))))+((((out.y))*((out.y))))))+((((out.z))*((out.z))))))+((((out.w))*((out.w)))))) sum = (((((((((out.x))*((out.x))))+((((out.y))*((out.y))))))+((((out.z))*((out.z))))))+((((out.w))*((out.w)))));
    const __typeof__(sqrtf(sum)) length = sqrtf(sum);
#if DEDICATED && !defined(_MSC_VER)
    compare(length, (1.1920928955078125e-07f));
#endif
    if (!((length)<((1.1920928955078125e-07f)))) {
         
         
        const __typeof__((((1))/(length))) reciprocal = (((1))/(length));
        out.w = ((float)((((out.w))*(reciprocal))));
        out.x = ((float)((((out.x))*(reciprocal))));
        out.y = ((float)((((out.y))*(reciprocal))));
        out.z = ((float)((((out.z))*(reciprocal))));
    } else {
        out.x = 0.0f; out.y = 0.0f; out.z = 0.0f; out.w = 1.0f;
    }
#endif
    return out;
}

 
 
Vec3 BitStream::shrinkNormalVector(const Vec3& v, int nbits)
/* RECON: different 33:24841 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float azimuth = normal_vector_arithmetic::shrinkAngle(atan2f(v.y,v.x), nbits);  
    float z = v.z;
    if (z < -1.0f) z = -1.0f;
    else if (z > 1.0f) z = 1.0f;
    const float elevation = normal_vector_arithmetic::shrinkAngle(acosf(z), nbits);  
    return normal_vector_arithmetic::decode(azimuth, elevation);
#else
    const float PI = 3.1415927410125732f;
    const int   max = (nbits != 32) ? ((1 << nbits) - 1) : -1;    

     
     
    auto shrinkAngle = [&](float normalised) -> float
    {
        if (normalised < -1.0f)      normalised = -1.0f;
        else if (normalised > 1.0f)  normalised =  1.0f;
        float unit = (normalised + 1.0f) * 0.5f;
        if (unit < 0.0f)      unit = 0.0f;
        else if (unit > 1.0f) unit = 1.0f;
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
        const float q = static_cast<float>(((int)(unit * (float)max))) / (float)max;
#else
        const float q = (float)((int)(unit * (float)max)) / (float)max;    
#endif
        return PI * (q + q - 1.0f);
    };

    const float azimuth = shrinkAngle(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libAtan2fStored
#else
atan2f
#endif
(v.y, v.x) / PI);

    float z = v.z;                                     
    if (z < -1.0f)      z = -1.0f;
    else if (z > 1.0f)  z =  1.0f;
    const float elevation = shrinkAngle(
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libAcosfStored
#else
acosf
#endif
(z) / PI);

    Vec3 out;
    out.x =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cosf
#endif
(azimuth) *
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(elevation);
    out.y =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(azimuth) *
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libSinfStored
#else
sinf
#endif
(elevation);
    out.z =
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libCosfStored
#else
cosf
#endif
(elevation);
    return out;
#endif
}

 

bool BitStream::m_relativeCompressionEnabled = true;

unsigned int BitStream::m_compressionVectorBitTable[4]     = { 32, 20, 16, 12 };
unsigned int BitStream::m_highCompressionVectorBitTable[4] = { 32, 12, 10,  8 };
unsigned int BitStream::m_compressionVectorBitTable2[7]    = { 28, 24, 20, 16, 12, 10, 8 };


 
void BitStream::setBitSize(unsigned int size)
{
    if (size > (m_sizeBytes << 3))
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.cpp", 346) << "Invalid size set";
        return;
    }
    m_highWaterBits = size;
}


 
 
bool BitStream::skipBits(unsigned int bits)
{
    if (bits == 0)
        return false;

    if (m_readWriteSwitch == 1)                  
    {
        if (m_readBitPos + bits > m_highWaterBits)
        {
            m_error     = true;
            m_errorCode = 2;                     
            return false;
        }
        m_readBitPos += bits;
        return true;
    }

    if (m_bitPos + bits > (m_sizeBytes << 3) || (m_bitLimit != 0 && m_bitPos + bits > m_bitLimit))
    {
        m_error     = true;
        m_errorCode = 1;                         
        return false;
    }

    m_bitPos += bits;
    if (m_bitPos > m_highWaterBits)
        m_highWaterBits = m_bitPos;

    return true;
}


 
void BitStream::clear()
/* RECON: different 33:49612 */ {
    m_readBitPos     = 0;        
    m_bitPos         = 0;        
    m_highWaterBits  = 0;        
    m_error          = false;    
    m_errorCode      = 0;        

    m_compressionVector[0] = 0.0f;    
    m_compressionVector[1] = 0.0f;    
    m_compressionVector[2] = 0.0f;    
    m_hasCompressionVector = false;   

     
    m_readWriteSwitch       = 0;      
    m_byte38                = false;  
    m_canResetWritePosition = false;  
    m_dword24               = 0;      
    m_writePosition         = 0;      
    m_byte2C                = false;  
}

}  
}  
}  
