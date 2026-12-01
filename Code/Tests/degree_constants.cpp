// [TEMP] [CHOSEN, not recovered] Device-free checks of the production math constants and
// Aimer constructor, plus UAV turn-rate arithmetic. Unused engine methods are discarded at
// link time; no services are mocked. Retire when these cases enter the retail reference suite.
#pragma STDC FENV_ACCESS ON
#include "../BF2/RendDX9/RendDX9Math.h"
#include "../BF2/AI/AIDLL/AI/AIBotActionPlan/Aimer.h"
#include "../BF2/Game/Objects/Game/UAVVehicleMath.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
int checks;
bool checkBits(float value, std::uint32_t expected, const char* name)
{
    ++checks;
    std::uint32_t actual;
    std::memcpy(&actual, &value, sizeof(actual));
    if (actual == expected)
        return true;
    std::fprintf(stderr, "%s: got 0x%08x, expected 0x%08x\n", name,
                 static_cast<unsigned int>(actual), static_cast<unsigned int>(expected));
    return false;
}

struct BankCase {
    float argument;
    std::uint32_t pe24, pe53, elf64;
};

// Fixed stores from the inspected PE multiply/multiply and ELF multiply/divide sequences.
// PE: BF2.exe 0x5C5EC8..0x5C5EDC and dedicated 0x564AB8..0x564ACC, _CIasin on st0.
// ELF: 0x081CD531..0x081CD551, binary32 asinf return followed by extended arithmetic.
// These are device-free arithmetic fixtures, not captures from a running retail game.
const BankCase bankCases[] = {
    { 0.0f,        0x80000000u, 0x80000000u, 0x80000000u },
    {-0.0f,        0x00000000u, 0x00000000u, 0x00000000u },
    { 0.1f,        0xC04151C6u, 0xC04151C6u, 0xC04151C6u },
    {-0.1f,        0x404151C6u, 0x404151C6u, 0x404151C6u },
    { 0.25f,       0xC0F3D4F0u, 0xC0F3D4F0u, 0xC0F3D4EEu },
    { 0.5f,        0xC17CA1AFu, 0xC17CA1AFu, 0xC17CA1AFu },
    { 0.9f,        0xC20711D1u, 0xC20711D2u, 0xC20711D1u },
    { 1.0f,        0xC23D7943u, 0xC23D7943u, 0xC23D7942u },
    {-1.0f,        0x423D7943u, 0x423D7943u, 0x423D7942u },
    { 0.70710677f, 0xC1BD7943u, 0xC1BD7943u, 0xC1BD7943u }
};

bool checkTurnRates(bool singlePrecision, bool elf)
{
    bool ok = true;
    for (const BankCase& sample : bankCases) {
        volatile float argument = sample.argument;
        const float actual = elf ? dice::hfe::world::uavmath::turnRateELF(argument)
                                 : dice::hfe::world::uavmath::turnRatePE(argument);
        const std::uint32_t expected = elf ? sample.elf64
            : singlePrecision ? sample.pe24 : sample.pe53;
        char name[96];
        std::snprintf(name, sizeof(name), "UAV %s bank %.9g", elf ? "ELF PC64"
            : singlePrecision ? "PE PC24" : "PE PC53/64", sample.argument);
        ok = checkBits(actual, expected, name) && ok;
    }
    return ok;
}

#if defined(BF2X87_NATIVE_EXTENDED)
// [TEMP] Dedicated/AI and opt-in clients retain this native x87 arm. Also exercise PC24
// as a processor reference for the default binary32 client check.
// Restore the caller's control word after each set, as the other numeric checks do.
struct ScopedPrecision {
    unsigned short saved;
    explicit ScopedPrecision(unsigned short precision)
    {
        asm volatile("fnstcw %0" : "=m"(saved));
        const unsigned short control = static_cast<unsigned short>((saved & ~0x300) | precision);
        asm volatile("fldcw %0" : : "m"(control));
    }
    ~ScopedPrecision() { asm volatile("fldcw %0" : : "m"(saved)); }
};
#endif
}

int main()
{
    static_assert(sizeof(float) == sizeof(std::uint32_t) && std::numeric_limits<float>::is_iec559,
                  "Retail constants require IEEE binary32");
    const dice::hfe::ai::Aimer aimer;
    bool ok = checkBits(dice::hfe::rendmath::kDegreesToRadians, 0x3C8EFA35u,
                        "RendDX9 degrees to radians");
    ok = checkBits(dice::hfe::rendmath::kRadiansToDegrees, 0x42652EE0u,
                   "RendDX9 radians to degrees") && ok;
    ok = checkBits(aimer.m_angleStep, 0x3C8EFA35u, "Aimer angle step") && ok;
    ok = checkBits(dice::hfe::world::uavmath::kRadiansToDegrees, 0x42652EE0u,
                   "UAV radians to degrees") && ok;
    ok = checkBits(dice::hfe::world::uavmath::kTurnRateReciprocal, 0xBF06BCA2u,
                   "UAV PE turn-rate reciprocal") && ok;
    ok = checkBits(dice::hfe::world::uavmath::kTurnRateDivisor, 0xBFF33333u,
                   "UAV ELF turn-rate divisor") && ok;
#if defined(BF2X87_CLIENT_FLOAT)
    ok = checkTurnRates(true, false) && ok;
#elif defined(BF2X87_NATIVE_EXTENDED)
    {
        ScopedPrecision pc24(0x000);
        ok = checkTurnRates(true, false) && ok;
    }
    {
        ScopedPrecision pc53(0x200);
        ok = checkTurnRates(false, false) && ok;
    }
    {
        ScopedPrecision pc64(0x300);
        ok = checkTurnRates(false, false) && ok;
        ok = checkTurnRates(false, true) && ok;
    }
#else
    ok = checkTurnRates(false, false) && ok;
    ok = checkTurnRates(false, true) && ok;
#endif
    if (ok)
        std::printf("degree constants and UAV turn rates: %d checks passed\n", checks);
    return ok ? 0 : 1;
}
