// [TEMP] [CHOSEN, not recovered] Collision numeric subsets; no engine services.
#include "../BF2/Physics/ResponseArithmetic.h"
#include "../BF2/Physics/EngineArithmetic.h"
#include "../BF2/Physics/WingArithmetic.h"
#include "response_curve_oracle.h"
#include <cstdio>
#include <cstring>
#include <limits>
#include <initializer_list>
#if DEDICATED && !defined(_MSC_VER)
using namespace dice::hfe;
using namespace dice::hfe::world::response_arithmetic;
namespace {
int failures;
unsigned bits(float f) { unsigned u; std::memcpy(&u,&f,4); return u; }
void check(bool ok,const char* name)
{ if (!ok) { if (failures<10) std::fprintf(stderr,"FAIL %s\n",name); ++failures; } }
bool same(long double a,Real b)
{ return (a==b && (a!=0 || std::signbit(a)==std::signbit(b))) || (std::isnan(a) && bf2x87::isNaN(b)); }
// [TEMP] A supplied zero answer isolates the caller arithmetic, not ASINF fidelity.
Real zeroAsin(float value) { check(value==0.5f,"ELF ASINF float argument"); return wide(0); }
}
int main()
{
#if !defined(_MSC_VER) && (defined(__i386__) || defined(__x86_64__))
    unsigned short old,extended;
    __asm__ volatile("fnstcw %0":"=m"(old)); extended=(old&~0x300u)|0x300u;
    __asm__ volatile("fldcw %0"::"m"(extended));
    unsigned state=0x836b090u;
    auto sample=[&]() { state=state*1664525u+1013904223u;
        const unsigned u=(state&0x807fffffu)|((119+(state>>24)%14)<<23);
        float f; std::memcpy(&f,&u,4); return f; };
    for (int i=0;i<100000;++i) {
        float a[7]={sample(),std::fabs(sample()),std::fabs(sample()),1,0,-1,-0.0f};
        check(same(frictionOracle(a),frictionCurveExtended(a[0],a[1],a[2])),"ELF complete friction curve");
        a[0]=sample();a[1]=sample();a[2]=std::fabs(sample());a[3]=std::fabs(sample());a[4]=std::fabs(sample());
        const long double expected=wheelOracle(a);
        const Real actual=wheelSpeedExtended(a[0],wide(a[1]),a[2],a[3],a[4]);
        if (!same(expected,actual) && failures<3)
            std::fprintf(stderr,"wheel (%a,%a,%a,%a,%a): ELF %La native %La\n",a[0],a[1],a[2],a[3],a[4],expected,static_cast<long double>(actual));
        check(same(expected,actual),"ELF complete wheel integration");
        // Verbatim x87 arithmetic from ELF 082A3041..082A3050, before clamp.
        const float previous=sample(),input=sample(),dt=sample(),scale=2.5f;
        long double accumulated;
        __asm__ volatile("flds %1; fmuls %2; fmuls %3; fadds %4; fstpt %0"
            : "=m"(accumulated) : "m"(input),"m"(scale),"m"(dt),"m"(previous) : "st");
        if (accumulated < -1) accumulated=-1;
        else if (accumulated > 1) accumulated=1;
        check(same(accumulated,world::engine_arithmetic::accumulatedInput(previous,input,dt)),"ELF live accumulated input");
    }
    for (float slip : {0.0f,-0.0f,1.0f,-1.0f,std::numeric_limits<float>::quiet_NaN()}) {
        float a[7]={slip,0.1f,0.7f,1,0,-1,-0.0f};
        check(same(frictionOracle(a),frictionCurveExtended(a[0],a[1],a[2])),"ELF friction selects");
        a[3]=0;a[4]=0;
        check(same(wheelOracle(a),wheelSpeedExtended(a[0],wide(a[1]),a[2],a[3],a[4])),"ELF wheel unordered selects");
    }
    __asm__ volatile("fldcw %0"::"m"(old));
#endif
    // ELF 08366B11..08366B9F: transformed offset remains live through subtraction.
    Mat4 m{};m.m[0]=0x1.000002p0f;m.m[4]=-1;m.m[5]=m.m[10]=m.m[15]=1;
    const Vec3 v{0x1.fffffep-1f,1,0};
    const Vector r=rotate(m,v);
    check(bits(store(r.x))==0x337ffffeu,"ELF live collision transform");
    // ELF 08368FB5..08368FEC explicitly spills the same first tree vertex's X products.
    check(store(firstTreeVertex(m,v).x)==0,"ELF first tree vertex X spills");
    // ELF 0836B56E..0836B5A8: rounded epsilon test rejects a live denominator just above epsilon.
    const Vector axis{wide(0x1p-12f),wide(0x1p-12f),wide(0x1p-24f)};
    const Vector projected=projectOn(axis,axis);
    check(projected.x==wide(0) && projected.y==wide(0) && projected.z==wide(0),
        "ELF projection denominator test spills");
    check(projectOn(axis,axis,false).x==axis.x,"live projection denominator distinction");
    // ELF 08367E34..08367E61: the maximum share is the live 1-minimum, not its rounded copy.
    const Real high=sub(wide(1),wide(0.2f));
    check(clampedShare(0.95f,0.2f)==high && high!=wide(store(high)),"ELF live share clamp");
    // ELF 0836B440..0836B482: unit up removes all vertical gravity from the plane.
    check(store(slopeTorqueExtended({0,1,0},{1,0,0},2,3,wide(-9)))==0,"ELF slope on a level plane");
    check(store(slopeTorqueExtended({0,0,1},{0,1,0},2,3,wide(-9)))==-54,"ELF slope vertical component");
    float samples[102]={};samples[33]=1;samples[34]=2;
    // ELF 082A5EFD..082A5F47: live (1/3)*100 gives fraction 1/3, not the float coordinate's fraction.
    check(bits(store(world::engine_arithmetic::gearCurve(1,3,samples)))==0x3faaaaabu,"ELF live gear interpolation");
    // ELF 082A5F9A..082A5FD4: exact binary32 1/3 times 100, live fraction, torque one.
    check(bits(store(world::engine_arithmetic::torqueCurve(0x1.555556p-2f,samples,1)))==0x3faaaab3u,"ELF live torque interpolation");
    check(store(frictionCurveExtended(0.05f,0.1f,0.7f))==0.5f,"ELF rising friction");
    // ELF 082A0651..082A0659: neutral rejects positive throttle; forward retains it.
    check(world::engine_arithmetic::carTorqueFactor(0,0.5f,1,0.5f)==0 &&
        world::engine_arithmetic::carTorqueFactor(1,0.5f,1,0.5f)==0.25f,"ELF neutral and forward clutch selection");
    // ELF 082ABB8F..082ABBA8: Y/X cancellation precedes Z.
    check(world::wing_arithmetic::storedDirectionDot({1e20f,-1e20f,1},{1,1,1})==wide(1),"ELF lift Y/X/Z dot");
    // ELF 082ABB30..082ABB3D consumes the supplied ASINF answer live.
    check(world::wing_arithmetic::lift({1,0,0},{0.5f,0,0},1,zeroAsin)==mul(wide(0.125f),wide(0.0024999999f)),"ELF lift supplied ASINF answer");
    // ELF 082A1703..082A1723 returns 1-height/zeroAt without a float store.
    const Real density=world::engine_arithmetic::airDensity(1,wide(3));
    check(density==sub(wide(1),div(wide(1),wide(3))) && density!=wide(store(density)),"ELF live density return");
    std::printf("collision numeric checks: %d failures\n",failures);
    return failures!=0;
}
#else
int main() { std::fputs("collision instruction checks require the native dedicated image\n",stderr); return 77; }
#endif
