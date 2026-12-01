// [TEMP] [CHOSEN, not recovered] Numeric boundary fixture; links the real codec.
// No network, game content, or alternate production bodies.
#include "../BF2/IO/BitStream.h"
#include "../BF2/Platform/X87Compat.h"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#pragma STDC FENV_ACCESS ON
namespace {
unsigned checks;
void check(bool condition, int line)
{
    ++checks;
    if (!condition) { std::fprintf(stderr, "macos_bitstream_numeric.cpp:%d failed\n", line); std::exit(1); }
}
#define CHECK(x) check((x), __LINE__)

struct DecoderCase {
    const char* name;
    int kind, width; // normal, four-component quaternion, three-component quaternion
    std::uint32_t payload[4]; // wire integers, or raw float bits at width 32
};
const DecoderCase decoderCases[] = {
    {"normal negative Y", 0, 8, {63,191}},
    {"normal positive X", 0, 8, {127,191}},
    {"normal zero elevation", 0, 12, {4095,2047}},
    {"quaternion identity", 1, 8, {255,127,127,127}},
    {"quaternion asymmetric", 1, 8, {83,201,17,151}},
    {"quaternion raw", 1, 32, {0x3f333333,0x3e4ccccd,0xbf000000,0x3e99999a}},
    {"quaternion unsigned width", 1, 31, {0x5fffffff,0x3fffffff,0x12345678,0x7ffffffe}},
    {"three-component negative root", 2, 8, {164,7,142,1}},
    {"three-component 12 bits", 2, 12, {3130,613,1098,0}},
    {"three-component cancellation", 2, 32, {0x3f3504f3,0x3f3504f3,0x38d1b717,1}},
    {"three-component signed overshoot", 2, 8, {0,0,255,1}},
    {"three-component zero snap", 2, 8, {127,128,129,0}},
    {"three-component unordered clamp", 2, 32, {0x7fc12345,0,0,1}}
};

// Fixed binary32 stores from instruction replays at ELF PC64, ELF PC24,
// dedicated PE PC53 and PE PC24, respectively. The ELF negative-Y, identity
// and negative-root cases also match the captured retail-reference corpus.
// ELF: 0x8430C70, 0x8431D60, 0x84326F0. Dedicated PE: 0x6626B0,
// 0x662420 -> 0x5E0B90, 0x662700. BF2.exe: 0x6B7270 -> 0x62EBC0;
// no normal/three-component decoder body was found in that client image.
const std::uint32_t expected[4][13][4] = {
    {
        {0xbc976067,0xbf7ff391,0x3bc9d84e,0},
        {0x3f7ffec2,0,0x3bc9d84e,0},
        {0x80000000,0x80000000,0x3f800000,0},
        {0xbb807fbe,0xbb807fbe,0xbb807fbe,0x3f7ffe7d},
        {0x3f0491cc,0xbf474e21,0x3e298b73,0xbea086be},
        {0x3e5b9193,0xbf093afc,0x3ea4ad2f,0x3f401f60},
        {0,0xbf09ffe8,0x3f40db4c,0x3ec0db4c},
        {0x3e929294,0xbf71f1f2,0x3de8e8f0,0xbddf7073},
        {0x3f075876,0xbf335b36,0xbeed6ed6,0x3df74373},
        {0x3f3504f3,0x3f3504f3,0x38d1b717,0xb9233760},
        {0xbf800000,0xbf800000,0x3f800000,0},
        {0,0,0x3c40c100,0x3f7ffb77},
        {0x7fc12345,0,0,0}
    }, {
        {0xbc9760a7,0xbf7ff391,0x3bc9d84e,0},
        {0x3f7ffec2,0,0x3bc9d84e,0},
        {0x80000000,0x80000000,0x3f800000,0},
        {0xbb807fbe,0xbb807fbe,0xbb807fbe,0x3f7ffe7e},
        {0x3f0491cc,0xbf474e21,0x3e298b73,0xbea086be},
        {0x3e5b9193,0xbf093afc,0x3ea4ad2f,0x3f401f61},
        {0,0xbf09ffe8,0x3f40db4c,0x3ec0db4c},
        {0x3e929294,0xbf71f1f2,0x3de8e8f0,0xbddf7089},
        {0x3f075876,0xbf335b36,0xbeed6ed6,0x3df74376},
        {0x3f3504f3,0x3f3504f3,0x38d1b717,0xb9800000},
        {0xbf800000,0xbf800000,0x3f800000,0},
        {0,0,0x3c40c100,0x3f7ffb77},
        {0x7fc12345,0,0,0}
    }, {
        {0xbc976067,0xbf7ff391,0x3bc9d903,0},
        {0x3f7ffec2,0,0x3bc9d903,0},
        {0x80000000,0x80000000,0x3f800000,0},
        {0xbb807fbf,0xbb807fbf,0xbb807fbf,0x3f7ffe7d},
        {0x3f0491cc,0xbf474e21,0x3e298b71,0xbea086bf},
        {0x3e5b9193,0xbf093afc,0x3ea4ad2f,0x3f401f60},
        {0xafc0db4c,0xbf09ffe8,0x3f40db4c,0x3ec0db4c},
        {0x3e929293,0xbf71f1f2,0x3de8e8e9,0xbddf7085},
        {0x3f075876,0xbf335b36,0xbeed6ed7,0x3df74365},
        {0x3f3504f3,0x3f3504f3,0x38d1b717,0xb9233760},
        {0xbf800000,0xbf800000,0x3f800000,0},
        {0,0,0x3c40c0c1,0x3f7ffb77},
        {0x7fc12345,0,0,0}
    }, {
        {0xbc9760a7,0xbf7ff391,0x3bc9d84e,0},
        {0x3f7ffec2,0,0x3bc9d84e,0},
        {0x80000000,0x80000000,0x3f800000,0},
        {0xbb807fbe,0xbb807fbe,0xbb807fbe,0x3f7ffe7e},
        {0x3f0491cc,0xbf474e21,0x3e298b74,0xbea086be},
        {0x3e5b9193,0xbf093afc,0x3ea4ad2f,0x3f401f61},
        {0,0xbf09ffe8,0x3f40db4c,0x3ec0db4c},
        {0x3e929294,0xbf71f1f2,0x3de8e8f0,0xbddf7089},
        {0x3f075876,0xbf335b36,0xbeed6ed6,0x3df74376},
        {0x3f3504f3,0x3f3504f3,0x38d1b717,0xb9800000},
        {0xbf800000,0xbf800000,0x3f800000,0},
        {0,0,0x3c40c100,0x3f7ffb77},
        {0x7fc12345,0,0,0}
    }
};

void checkDecoders(unsigned arm)
{
    using namespace dice::hfe;
    for (unsigned i = 0; i < sizeof(decoderCases) / sizeof(*decoderCases); ++i) {
        const DecoderCase& sample = decoderCases[i];
        unsigned char buffer[32] = {};
        io::BitStream stream(buffer, sizeof buffer);
        if (sample.kind == 2) CHECK(stream.writeBits(&sample.payload[3], 1));
        const unsigned count = sample.kind == 0 ? 2 : sample.kind == 1 ? 4 : 3;
        for (unsigned c = 0; c < count; ++c) CHECK(stream.writeBits(&sample.payload[c], sample.width));
        float actual[4];
        std::feclearexcept(FE_ALL_EXCEPT);
        if (sample.kind == 0) {
            const Vec3 v = stream.readNormalVector(sample.width);
            actual[0] = v.x; actual[1] = v.y; actual[2] = v.z;
        } else {
            const Quat q = sample.kind == 1 ? stream.readUnitQuaternion(sample.width)
                                           : stream.readUnitQuaternion3Comp(sample.width);
            actual[0] = q.x; actual[1] = q.y; actual[2] = q.z; actual[3] = q.w;
        }
        for (unsigned c = 0; c < (sample.kind == 0 ? 3u : 4u); ++c) {
            std::uint32_t bits;
            std::memcpy(&bits, &actual[c], sizeof bits);
            if (bits != expected[arm][i][c])
                std::fprintf(stderr, "%s arm %u component %u: got %08x expected %08x\n",
                             sample.name, arm, c, bits, expected[arm][i][c]);
            CHECK(bits == expected[arm][i][c]);
        }
        CHECK(!stream.m_error);
        CHECK(stream.m_readBitPos == stream.getWriteBitPosition());
        if (i == 12) CHECK(bool(std::fetestexcept(FE_INVALID)) == (arm >= 2));
    }
}

#if defined(BF2X87_NATIVE_EXTENDED)
struct ScopedPrecision {
    unsigned short saved;
    explicit ScopedPrecision(unsigned short precision) {
        asm volatile("fnstcw %0" : "=m"(saved));
        const unsigned short word = static_cast<unsigned short>((saved & ~0x300) | precision);
        asm volatile("fldcw %0" : : "m"(word));
    }
    ~ScopedPrecision() { asm volatile("fldcw %0" : : "m"(saved)); }
};
#endif

void checkSquareRoot()
{
#if defined(BF2X87_SOFT_EXTENDED)
    // sqrt(2)'s 64-bit significand, independently of the host long-double format.
    const auto exact = bf2x87::div(bf2x87::wide(0xb504f333f9de6484ULL),
                                   bf2x87::wide(0x8000000000000000ULL));
    CHECK(bf2x87::squareRoot(bf2x87::wide(2)) == exact);
    CHECK(bf2x87::squareRoot(bf2x87::wide(4)) == bf2x87::wide(2));
    const float negativeZero = bf2x87::store(bf2x87::squareRoot(bf2x87::wide(-0.0f)));
    CHECK(negativeZero == 0.0f && std::signbit(negativeZero));
    const auto infinity = bf2x87::wide(std::numeric_limits<float>::infinity());
    CHECK(bf2x87::squareRoot(infinity) == infinity);
    std::feclearexcept(FE_ALL_EXCEPT);
    CHECK(bf2x87::isNaN(bf2x87::squareRoot(bf2x87::wide(-1))));
    CHECK(std::fetestexcept(FE_INVALID));
    std::feclearexcept(FE_ALL_EXCEPT);
    CHECK(bf2x87::isNaN(bf2x87::squareRoot(
        bf2x87::wide(std::numeric_limits<float>::quiet_NaN()))));
    CHECK(!std::fetestexcept(FE_INVALID));
#if defined(__x86_64__)
    // Exercise every rounding direction, odd/negative exponents and significands
    // against hardware FSQRT at PC64. No engine services or devices are involved.
    const int savedRound = std::fegetround();
    unsigned short saved;
    asm volatile("fnstcw %0" : "=m"(saved));
    std::uint64_t state = 0x82503cadabdecafeULL;
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        CHECK(std::fesetround(mode) == 0);
        unsigned short word;
        asm volatile("fnstcw %0" : "=m"(word));
        word |= 0x300;
        asm volatile("fldcw %0" : : "m"(word));
        for (unsigned i = 0; i < 1024; ++i) {
            state = state * 6364136223846793005ULL + 1;
            const long double operand = std::ldexp(static_cast<long double>(state | (1ULL << 63)),
                                                   static_cast<int>(i % 1024) - 575);
            long double hardware;
            asm volatile("fldt %1; fsqrt; fstpt %0" : "=m"(hardware) : "m"(operand) : "st");
            CHECK(bf2x87::squareRoot(bf2x87::wide(operand)) == bf2x87::wide(hardware));
        }
    }
    CHECK(std::fesetround(savedRound) == 0);
    asm volatile("fldcw %0" : : "m"(saved));
#endif
#endif
}
}
int main()
{
#if defined(BF2_TEST_BITSTREAM_PE) && defined(BF2X87_SOFT_EXTENDED)
    // The software arm models PC64, not the dedicated PE's PC53 control word.
    std::puts("PE PC53 check requires native x87 or MSVC binary64; skipped");
    return 77;
#endif
    using namespace dice::hfe;
    unsigned char storage[128] = {};
    io::BitStream stream(storage, sizeof storage);
    Quat q;
    q.w = 1; q.x = 0; q.y = 0.5f; q.z = -0.5f;
    stream.writeUnitQuaternion(q, 8);
    CHECK(stream.getWriteBitPosition() == 32);
    CHECK(storage[0] == 255 && storage[1] == 127 && storage[2] == 191 && storage[3] == 63);
    CHECK(!stream.m_error);

    // The wire width masks the invalid dword's high bit; NaN is not rejected
    // by these shipped codecs. Preserve that behavior rather than adding a guard.
    q.x = std::numeric_limits<float>::quiet_NaN();
    std::feclearexcept(FE_ALL_EXCEPT);
    stream.clear(); stream.writeUnitQuaternion(q, 8);
    CHECK(storage[1] == 0 && !stream.m_error);
    CHECK(std::fetestexcept(FE_INVALID));
    stream.clear(); stream.writeUnitQuaternion3Comp(q, 8);
    unsigned sign = 99, component = 99;
    CHECK(stream.readBits(&sign, 1) && sign == 0);
    CHECK(stream.readBits(&component, 8) && component == 0);

    // Width 32 bypasses conversion and keeps the raw NaN payload.
    stream.clear(); stream.writeUnitQuaternion(q, 32);
    float raw[4] = {};
    CHECK(stream.readBits(raw, 128));
    CHECK(raw[0] == 1 && std::isnan(raw[1]) && raw[2] == 0.5f && raw[3] == -0.5f);

    // Truncated/malformed payloads still take the codec's read-overrun path.
    stream.clear();
    CHECK(!stream.readBits(raw, 1) && stream.m_error && stream.m_errorCode == 2);
    stream.clear();
    CHECK(!stream.writeBits(raw, sizeof(storage) * 8 + 1) && stream.m_error && stream.m_errorCode == 1);

    checkSquareRoot();
#if !DEDICATED || defined(BF2_TEST_BITSTREAM_PE) || defined(_MSC_VER)
#if defined(BF2X87_NATIVE_EXTENDED)
    { ScopedPrecision pc53(0x200); checkDecoders(2); }
    { ScopedPrecision pc24(0x000); checkDecoders(3); }
#elif defined(BF2X87_CLIENT_FLOAT)
    checkDecoders(3);
#else
    checkDecoders(2);
#endif
#elif defined(BF2X87_NATIVE_EXTENDED)
    { ScopedPrecision pc64(0x300); checkDecoders(0); }
    { ScopedPrecision pc24(0x000); checkDecoders(1); }
#elif defined(BF2X87_CLIENT_FLOAT)
    checkDecoders(1);
#else
    checkDecoders(0);
#endif
    std::printf("production BitStream numeric boundaries: %u checks passed\n", checks);
}
