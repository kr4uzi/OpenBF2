// [TEMP] [CHOSEN, not recovered] Independent x87 instruction cases for AI tick expressions.
#include "../../BF2/AI/AIDLL/AI/AIUtils/MediumArithmetic.h"
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <initializer_list>
#include <sys/wait.h>
#include <unistd.h>
using namespace dice::hfe;
namespace t=dice::hfe::ai::tick_arithmetic;
namespace m=dice::hfe::ai::medium_arithmetic;
static unsigned checks;
template<class A,class B> static void equal(const char* address,A a,B b)
{
    ++checks;
    const long double x=static_cast<long double>(a),y=static_cast<long double>(b);
    if (x==y || (std::isnan(x)&&std::isnan(y))) return;
    std::fprintf(stderr,"AI tick arithmetic at ELF %s: actual %.21Lg expected %.21Lg\n",address,x,y);
    std::fflush(stderr); std::abort();
}
#if defined(__x86_64__)
// ELF 002AA311..002AA33A / 002ABC31..002ABC51 / 002B0008..002B002A.
static long double dot(const Vec3& a,const Vec3& b)
{
    long double r;
    __asm__ volatile("flds 4(%1); fmuls 4(%2); flds 0(%1); fmuls 0(%2); faddp; "
                     "flds 8(%1); fmuls 8(%2); faddp; fstpt %0"
        : "=m"(r) : "r"(&a),"r"(&b) : "st","st(1)");
    return r;
}
// ELF 002AA102..002AA170: binary32 stores at each accumulating stage.
static float yaw(const Vec3& a,const Vec3& b)
{
    float r;
    __asm__ volatile("flds 0(%1); fmuls 0(%2); fstps %0; flds 4(%1); fmuls 4(%2); "
                     "fadds %0; fstps %0; flds 8(%1); fmuls 8(%2); fadds %0; fstps %0"
        : "=m"(r) : "r"(&a),"r"(&b) : "st");
    return r;
}
// ELF 002B59A0..002B59F2: live differences times one live reciprocal.
static Vec3 acceleration(const Vec3& a,const Vec3& b,float dt)
{
    Vec3 r; const float one=1;
    __asm__ volatile("flds %3; fdivs %4; flds 0(%1); fsubs 0(%2); fmul %%st(1); fstps 0(%0); "
                     "flds 4(%1); fsubs 4(%2); fmul %%st(1); fstps 4(%0); "
                     "flds 8(%1); fsubs 8(%2); fmulp; fstps 8(%0)"
        : : "r"(&r),"r"(&a),"r"(&b),"m"(one),"m"(dt) : "memory","st","st(1)");
    return r;
}
// ELF 002BA71D..002BA78A / 002BC670..002BC6DD: differences store without popping.
static float delta(const Vec2& a,const Vec2& b,Vec2& out)
{
    long double sum; float r;
    __asm__ volatile("flds 0(%2); fsubs 0(%3); fsts 0(%4); fmul %%st(0); "
                     "flds 4(%2); fsubs 4(%3); fsts 4(%4); fmul %%st(0); faddp; "
                     "fstpt %1; fldt %1; fsqrt; fstps %0"
        : "=m"(r),"=m"(sum) : "r"(&a),"r"(&b),"r"(&out) : "memory","st","st(1)");
    if (std::isnan(r)) r=::sqrtf(static_cast<float>(sum));
    return r;
}
// ELF 002AA28A..002AA2E5: turn's first product spills; both comparisons remain live.
static float pivot(const Vec2& n,const Vec2& f,const Vec2& d,float& alignment)
{
    float x; long double turn,along;
    __asm__ volatile("flds 0(%3); fmuls 0(%5); fstps %0; flds 4(%3); fmuls 4(%5); "
                     "fadds %0; fstpt %1; flds 4(%4); fmuls 4(%5); "
                     "flds 0(%4); fmuls 0(%5); faddp; fstpt %2"
        : "=m"(x),"=m"(turn),"=m"(along) : "r"(&n),"r"(&f),"r"(&d) : "st","st(1)");
    alignment=static_cast<float>(along);
    if (0>=along) turn=turn>0 ? 1 : 0>turn ? -1 : 0;
    return static_cast<float>(turn);
}
// ELF 002AA847..002AA84F / 002AADBC..002AADCA.
static float logArgument(long double v)
{
    float r;const float nine=9,one=1;
    __asm__ volatile("fldt %1; fmuls %2; fadds %3; fstps %0"
        : "=m"(r) : "m"(v),"m"(nine),"m"(one) : "st");
    return r;
}
// ELF 002BA974..002BA98F: the scaled forward dot only stores after both products.
static float scaled(float dot,float up,float scale)
{
    float r;const float minimum=.2f;
    __asm__ volatile("flds %4; flds %1; fucomi %%st(1); fcmovb %%st(1),%%st; "
                     "fstp %%st(1); fmuls %2; fmuls %3; fstps %0"
        : "=m"(r) : "m"(dot),"m"(up),"m"(scale),"m"(minimum) : "cc","st","st(1)");
    return r;
}
static std::uint32_t state=0x93281ab3;
static float sample(unsigned i)
{
    const float edges[]={0,-0.0f,1,-1,.2f,1e-05f,1e-20f,16777216,1.00000011920928955078125f,
        std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN()};
    if (i<sizeof(edges)/sizeof(*edges)) return edges[i];
    state=1664525*state+1013904223;
    return static_cast<float>(static_cast<std::int32_t>(state))/65536.0f;
}
static void run(unsigned block)
{
    for (int mode : {FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO}) {
        std::fesetround(mode);
        for (unsigned i=0;i<12000;++i) {
            const Vec3 a={sample(i),sample(i+1),sample(i+2)},b={sample(i+3),sample(i+4),sample(i+5)};
            if (block==0) {
                equal("002AA33A/002ABC49/002B0020",t::forward(a,b),dot(a,b));
                equal("002AA170",t::boatYaw(a,b),yaw(a,b));
                const Vec3 actual=t::acceleration(a,b,.03f),expected=acceleration(a,b,.03f);
                equal("002B59E4",actual.x,expected.x);equal("002B59EC",actual.y,expected.y);
                equal("002B59F2",actual.z,expected.z);
            } else if (block==1) {
                const Vec2 n={a.x,a.z},f={b.x,b.z},d={a.y,b.y};float aa,ea;
                equal("002AA2E5",t::boatPivot(n,f,d,aa),pivot(n,f,d,ea));
                equal("002AA2C7",aa,ea);
                const long double live=dot(a,b);
                equal("002AA84F/002AADCA",t::logArgument(live),logArgument(live));
                const Vec3 unit={1,0,0};
                equal("002B8F18/002B5D83",t::aimError(unit,unit),-1.570796371f);
            } else {
                const Vec2 p={a.x,a.z},q={b.x,b.z};Vec2 actual,expected;
                equal("002BA76D/002BC6C0",m::delta(p,q,actual),delta(p,q,expected));
                equal("002BA735",actual.x,expected.x);equal("002BA73D",actual.y,expected.y);
                // Use a finite dot here: the x87 minimum selection has a distinct unordered arm.
                const float dotValue=std::isfinite(a.x) ? a.x : .5f;
                equal("002BA98F/002BB8CB",m::scaledSpeed(dotValue,b.y,.6f),scaled(dotValue,b.y,.6f));
            }
        }
    }
    std::printf("AI tick arithmetic block %u: %u checks passed\n",block,checks);std::fflush(stdout);
}
#endif
int main()
{
#if !defined(__x86_64__)
    return 77;
#else
    unsigned failed=0;
    for (unsigned block=0;block<3;++block) {
        const pid_t child=fork();
        if (child<0) { std::perror("AI tick arithmetic fork");++failed;continue; }
        if (!child) { run(block);std::_Exit(0); }
        int status=0;pid_t waited;
        do { waited=waitpid(child,&status,0); } while (waited<0&&errno==EINTR);
        if (waited!=child || !WIFEXITED(status) || WEXITSTATUS(status)) ++failed;
    }
    if (failed) return 1;
    std::puts("AI tick arithmetic: all independent blocks passed");
#endif
}
