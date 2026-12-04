// [TEMP] [CHOSEN, not recovered] Numeric Math image checks; no engine services.
#include "../BF2/Math/Mat4.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace dice::hfe;
namespace {
unsigned bits(float x) { unsigned u; std::memcpy(&u,&x,4); return u; }
bool equal(const Vec3& a,const Vec3& b)
{ return bits(a.x)==bits(b.x) && bits(a.y)==bits(b.y) && bits(a.z)==bits(b.z); }
#if !defined(_MSC_VER) && (defined(__i386__) || defined(__x86_64__))
// ELF 083B9852..083B9878 / libaidll.so 0049C2A6..0049C2CF.
long double length(const Vec3& v)
{
    long double result;
    __asm__ volatile("flds (%1); fmul %%st(0); flds 4(%1); fmul %%st(0); faddp; "
        "flds 8(%1); fmul %%st(0); faddp; fstpt %0" : "=m"(result) : "r"(&v) : "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
// ELF 083B9996..083B99FF / libaidll.so 0049C3E8..0049C436.
long double cross(Vec3& out,const Vec3& a,const Vec3& b)
{
    long double x,y,z;
    __asm__ volatile("flds 4(%1); fmuls 8(%2); flds 8(%1); fmuls 4(%2); fsubrp; fstpt %0"
        : "=m"(x) : "r"(&a),"r"(&b) : "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    __asm__ volatile("flds 8(%1); fmuls (%2); flds (%1); fmuls 8(%2); fsubrp; fstpt %0"
        : "=m"(y) : "r"(&a),"r"(&b) : "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    __asm__ volatile("flds (%1); fmuls 4(%2); flds 4(%1); fmuls (%2); fsubrp; fstpt %0"
        : "=m"(z) : "r"(&a),"r"(&b) : "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    out={static_cast<float>(x),static_cast<float>(y),static_cast<float>(z)};
    return (x*x+y*y)+z*z;
}
bool normalize(Vec3& v,long double sq,bool liveDifference,bool ai)
{
    // Server 083B9878..083B98A3 stores sq-1; AI 0049C2D1..0049C2F3
    // instead stores sq for the magnitude test. The up rebuild keeps both live.
    long double d=sq-1;
    if (!ai && !liveDifference) d=static_cast<float>(d);
    if (std::fabs(d)<0x1p-23L) return true;
    const long double tested=ai && !liveDifference ? static_cast<float>(sq) : sq;
    if (std::fabs(tested)<0x1p-23L) return false;
    long double inverse;
    __asm__ volatile("fldt %1; fsqrt; fld1; fdivp; fstpt %0"
        : "=m"(inverse) : "m"(sq) : "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    v={static_cast<float>(v.x*inverse),static_cast<float>(v.y*inverse),static_cast<float>(v.z*inverse)};
    return true;
}
int basis(Vec3& right,Vec3& forward,Vec3& up,bool ai)
{
    if (!normalize(forward,length(forward),false,ai)) { forward={0,0,0}; return -20003; }
    if (!normalize(up,length(up),false,ai)) { up={0,0,0}; return -20003; }
    if (!normalize(right,cross(right,forward,up),false,ai)) { right={0,0,0}; return -20003; }
    if (!normalize(up,cross(up,right,forward),true,ai)) up={0,0,0};
    if (!normalize(forward,cross(forward,up,right),false,ai)) { forward={0,0,0}; return -20003; }
    for (Vec3* v : {&right,&forward,&up}) {
        if (std::fabs(v->x)<0x1p-23f) v->x=0;
        if (std::fabs(v->y)<0x1p-23f) v->y=0;
        if (std::fabs(v->z)<0x1p-23f) v->z=0;
    }
    return 0;
}
#endif
}
int main()
{
    int failures=0;
#if !defined(_MSC_VER) && (defined(__i386__) || defined(__x86_64__))
    unsigned short old,extended;
    __asm__ volatile("fnstcw %0":"=m"(old)); extended=(old&~0x300u)|0x300u;
    __asm__ volatile("fldcw %0"::"m"(extended));
    unsigned state=0x4a7923u,divergent=0;
    auto sample=[&]() {
        state=state*1664525u+1013904223u;
        const unsigned u=(state&0x807fffffu)|((120+(state>>24)%12)<<23);
        float x; std::memcpy(&x,&u,4); return x;
    };
    for (int i=0;i<10000;++i) {
        Vec3 f{sample(),sample(),sample()},u{sample(),sample(),sample()},r{};
        // sq=2^-23-2^-48+2^-72: the server's live magnitude is below
        // epsilon, while AI's FSTS rounds it to epsilon and normalizes.
        if (i==0) { f={0x1p-12f,0x1.fffffep-13f,0x1p-24f}; u={0,0,1}; }
        Vec3 sf=f,su=u,sr{},af=f,au=u,ar{};
        const int server=basis(sr,sf,su,false),ai=basis(ar,af,au,true);
        divergent+=!equal(sr,ar) || !equal(sf,af) || !equal(su,au) || server!=ai;
        const int actual=r.makeOrthonormalBasis(f,u);
#if defined(BF2_IMAGE_AIDLL)
        if (actual!=ai || !equal(r,ar) || !equal(f,af) || !equal(u,au)) ++failures;
#else
        if (actual!=server || !equal(r,sr) || !equal(f,sf) || !equal(u,su)) ++failures;
#endif
        // Engine ELF 083B5D7C..083B5FA0: full matrix products spill only at outputs.
        Mat4 left,right,product;
        for (int k=0;k<16;++k) { left.m[k]=sample(); right.m[k]=sample(); }
        product.fullMult(left,right);
        for (int column=0;column<4;++column) for (int row=0;row<4;++row) {
            const float* a=&left.m[row*4];
            const float* b=&right.m[column];
            float expected;
            __asm__ volatile("flds 4(%1); fmuls 16(%2); flds (%1); fmuls (%2); faddp; flds 8(%1); fmuls 32(%2); faddp; flds 12(%1); fmuls 48(%2); faddp; fstps %0"
                : "=m"(expected) : "r"(a),"r"(b) : "st","st(1)");
            if (bits(product.m[row*4+column])!=bits(expected)) ++failures;
        }
    }
    if (!divergent) ++failures;
    // ELF 083B5951..083B596F / libaidll.so 00499277..00499297: inverse translation.
    Mat4 source=Mat4::getIdentity(),out;
    source.m[0]=2; source.m[12]=3;
    out.setInverse(source);
    if (out.m[0]!=2 || out.m[12]!=-6 || out.m[15]!=1) ++failures;
    // ELF 083B6120/083B61C0: zero degrees still writes the full identity matrix.
    setRotateXDeg(out,0);
    for (int k=0;k<16;++k) if (out.m[k]!=(k%5==0 ? 1 : 0)) ++failures;
    setRotateYDeg(out,0);
    for (int k=0;k<16;++k) if (out.m[k]!=(k%5==0 ? 1 : 0)) ++failures;
    __asm__ volatile("fldcw %0"::"m"(old));
    std::printf("Math image checks: %d failures; %u image-distinguishing cases\n",failures,divergent);
#else
    std::fprintf(stderr,"Math image checks require an x87 instruction oracle\n");
    return 77;
#endif
    return failures!=0;
}
