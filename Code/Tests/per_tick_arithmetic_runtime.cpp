// [TEMP] [CHOSEN, not recovered] Numeric-only image checks; no engine services or game entry point.
#include "../BF2/Math/Mat4.h"
#include "../BF2/Physics/DragArithmetic.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

using namespace dice::hfe;
namespace {
int failures;
void check(bool value,const char* name)
{ if (!value) { if (failures<10) std::fprintf(stderr,"FAIL %s\n",name); ++failures; } }
unsigned bits(float x) { unsigned n; std::memcpy(&n,&x,4); return n; }
bool same(float a,float b) { return bits(a)==bits(b); }

#if !defined(_MSC_VER) && (defined(__i386__) || defined(__x86_64__))
// ELF 0x083B75DC..0x083B75F2 and 0x083B6008..0x083B6022.
// Verbatim x87 product association, with the affine translation added before narrowing.
float dot(const float* a,const float* b,bool affine)
{
    float result;
    if (affine) {
        __asm__ volatile("flds 16(%2); fmuls 4(%1); flds (%2); fmuls (%1); faddp; "
            "flds 32(%2); fmuls 8(%1); faddp; fadds 48(%2); fstps %0"
            : "=m"(result) : "r"(a),"r"(b) : "st");
    } else {
        __asm__ volatile("flds 16(%2); fmuls 4(%1); flds (%2); fmuls (%1); faddp; "
            "flds 32(%2); fmuls 8(%1); faddp; fstps %0"
            : "=m"(result) : "r"(a),"r"(b) : "st");
    }
    return result;
}
// ELF 0x0835F27B..0x0835F28D; denominator remains live for division even with a float test copy.
long double squared(const float* a)
{
    long double result;
    __asm__ volatile("flds 4(%1); fmul %%st(0); flds (%1); fmul %%st(0); faddp; "
        "flds 8(%1); fmul %%st(0); faddp; fstpt %0" : "=m"(result) : "r"(a) : "st");
    return result;
}
unsigned state=0x72bd531u;
float sample()
{
    state=state*1664525u+1013904223u;
    unsigned value=(state&0x807fffffu)|((115+(state>>24)%24)<<23);
    float x; std::memcpy(&x,&value,4); return x;
}
void matrixChecks()
{
    for (int iteration=0; iteration<10000; ++iteration) {
        Mat4 a,b,actual,expected;
        for (int i=0;i<16;++i) { a.m[i]=sample(); b.m[i]=sample(); actual.m[i]=expected.m[i]=sample(); }
        for (int alias=0; alias<3; ++alias) {
            Mat4 left=a,right=b;
            if (alias==1) actual=expected=left;
            if (alias==2) actual=expected=right;
            const Mat4& l=alias==1 ? expected : left;
            const Mat4& r=alias==2 ? expected : right;
            for (int col=0;col<3;++col)
                for (int row=0;row<3;++row) expected.m[row*4+col]=dot(l.m+row*4,r.m+col,false);
            actual.rotMult(alias==1 ? actual : left,alias==2 ? actual : right);
            for (int i=0;i<16;++i) check(same(actual.m[i],expected.m[i]),"ELF rotational multiply, including aliases");
        }
        actual=a; expected=a;
        for (int col=0;col<3;++col)
            for (int row=0;row<4;++row) expected.m[row*4+col]=dot(a.m+row*4,b.m+col,row==3);
        expected.m[3]=expected.m[7]=expected.m[11]=0; expected.m[15]=1;
        actual.mult(a,b);
        for (int i=0;i<16;++i) check(same(actual.m[i],expected.m[i]),"ELF affine multiply");
        // ELF 0x083B5914..0x083B59BA: retain rotation loads, then reload translation per store.
        for (int alias=0;alias<2;++alias) {
            actual=a; expected=a;
            const Mat4& src=alias ? expected : a;
            const float a00=src.m[0]; expected.m[0]=a00;
            const float a10=src.m[4]; expected.m[1]=a10;
            const float a20=src.m[8]; expected.m[2]=a20;
            const float a01=src.m[1]; expected.m[4]=a01;
            const float a11=src.m[5]; expected.m[5]=a11;
            const float a21=src.m[9]; expected.m[6]=a21;
            const float a02=src.m[2]; expected.m[8]=a02;
            const float a12=src.m[6]; expected.m[9]=a12;
            const float a22=src.m[10]; expected.m[10]=a22;
            for (int row=0;row<3;++row) {
                const float lanes[3][3]={{a00,a01,a02},{a10,a11,a12},{a20,a21,a22}};
                float column[9]={}; column[0]=src.m[12]; column[4]=src.m[13]; column[8]=src.m[14];
                expected.m[12+row]=-dot(lanes[row],column,false);
            }
            expected.m[3]=expected.m[7]=expected.m[11]=0; expected.m[15]=1;
            actual.setInverse(alias ? actual : a);
            for (int i=0;i<16;++i) check(same(actual.m[i],expected.m[i]),"ELF inverse, including alias");
        }
    }
}
void projectionChecks()
{
    using namespace dice::hfe::world::drag_arithmetic;
    for (int iteration=0;iteration<10000;++iteration) {
        const float axis[3]={sample(),sample(),sample()};
        const Vec3 v{sample(),sample(),sample()};
        const long double denom=::squared(axis);
        const long double numerator=static_cast<long double>(v.y)*axis[1]+static_cast<long double>(v.x)*axis[0]
            +static_cast<long double>(v.z)*axis[2];
        for (bool stored : {false,true}) {
            const long double tested=stored ? static_cast<float>(denom) : denom;
            const auto p=project(v,axis,stored);
            const bool nonzero=std::fabs(tested)>0.00000011920929f;
            const long double k=nonzero ? numerator/denom : 0;
            check(same(p.x,nonzero ? static_cast<float>(axis[0]*k) : 0),"ELF projected X");
            check(same(p.y,nonzero ? static_cast<float>(axis[1]*k) : 0),"ELF projected Y");
            check(same(p.z,nonzero ? static_cast<float>(axis[2]*k) : 0),"ELF projected Z");
        }
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float unorderedAxis[3]={nan,0,0};
    const auto unorderedProjection=project({1,2,3},unorderedAxis,true);
    check(std::isnan(unorderedProjection.x) && std::isnan(unorderedProjection.y)
        && std::isnan(unorderedProjection.z),"ELF unordered axis-length JB enters projection");
    check(clipped(-1,bf2x87::wide(nan))!=clipped(-1,bf2x87::wide(nan)),"ELF negative-speed unordered drag select");
    check(clipped(1,bf2x87::wide(nan))==1,"ELF nonnegative-speed unordered drag select");
    check(clipped(-2,bf2x87::wide(-1))==-1 && clipped(2,bf2x87::wide(1))==1,"ELF drag selects");
}
#endif
}
int main()
{
#if !defined(_MSC_VER) && (defined(__i386__) || defined(__x86_64__))
    unsigned short previous,extended;
    __asm__ volatile("fnstcw %0":"=m"(previous)); extended=(previous&~0x300u)|0x300u;
    __asm__ volatile("fldcw %0"::"m"(extended));
    matrixChecks(); projectionChecks();
    __asm__ volatile("fldcw %0"::"m"(previous));
#else
    std::puts("x87 differential checks unavailable on this architecture");
#endif
    // ELF 0x083B9840: first normalization failure zeros forward and leaves up untouched.
    Vec3 right{7,8,9},forward{0,0,0},up{0,1,0};
    check(right.makeOrthonormalBasis(forward,up)==-20003 && right.x==7 && forward.x==0 && up.y==1,
        "ELF basis early failure");
    // ELF 0x083B6CBC..0x083B6F88: unit Z selects the Y hint and produces an identity at zero degrees.
    Mat4 rotation=Mat4::getIdentity();
    setRotateAboutLine(rotation,0,{0,0,1});
    for (int i=0;i<16;++i) check(rotation.m[i]==Mat4::getIdentity().m[i],"ELF line rotation at zero degrees");
    std::printf("per-tick numeric checks: %d failures\n",failures);
    return failures!=0;
}
