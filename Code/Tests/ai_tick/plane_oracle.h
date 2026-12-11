// [TEMP] [CHOSEN, not recovered] Independent transcriptions of the cited ELF stores.
// Included after the fixture's equal/sample helpers.
#include "../../BF2/AI/AIDLL/AI/AIUtils/PlaneArithmetic.h"
static long double planeRoot(long double sum)
{
    long double result;
    __asm__ volatile("fldt %1; fsqrt; fstpt %0" : "=m"(result) : "m"(sum) : "st");
    return std::isnan(result) ? static_cast<long double>(::sqrtf(static_cast<float>(sum))) : result;
}
static void planeCases()
{
    namespace p = dice::hfe::ai::plane_arithmetic;
    auto clamp = [](long double x, long double lo, long double hi) {
        return lo > x ? lo : x > hi ? hi : x;
    };
    unsigned earlyStoresDiffer = 0;
    for (int mode : {FE_TONEAREST}) {
        std::fesetround(mode);
        for (unsigned i = 0; i < 4000; ++i) {
            const Vec3 a = {sample(i), sample(i+1), sample(i+2)};
            const Vec3 b = {sample(i+3), sample(i+4), sample(i+5)};
            // 002CE900..002CEA0A: two products and a subtraction per component.
            const Vec3 actualCross = p::cross(a,b);
            volatile long double cx = static_cast<long double>(a.y)*b.z;
            cx = cx-static_cast<long double>(a.z)*b.y;
            // 002CDDEA..002CDDF8: comparison consumes the live sample before FSTPS.
            const long double selected=cx>static_cast<long double>(a.x) ? a.x : static_cast<long double>(cx);
            equal("002CDDF8",p::sampledAltitude(a.x,cx),static_cast<float>(selected));
            volatile long double cy = static_cast<long double>(a.z)*b.x;
            cy = cy-static_cast<long double>(a.x)*b.z;
            volatile long double cz = static_cast<long double>(a.x)*b.y;
            cz = cz-static_cast<long double>(a.y)*b.x;
            equal("002CE9B5",actualCross.x,static_cast<float>(cx));
            equal("002CEA0A",actualCross.y,static_cast<float>(cy));
            equal("002CE9E4",actualCross.z,static_cast<float>(cz));
            Vec2 actualNormal={a.x,a.y}; p::normalize2(actualNormal);
            Vec2 expectedNormal={a.x,a.y};
            volatile long double normalSum=static_cast<long double>(a.x)*a.x;
            normalSum=normalSum+static_cast<long double>(a.y)*a.y;
            volatile long double normalUnit=normalSum-1.0L;
            if (!(static_cast<long double>(1.1920929e-07f)>std::fabs(normalUnit))) {
                if (static_cast<long double>(1.4210855e-14f)>std::fabs(static_cast<float>(normalSum)))
                    expectedNormal={0,0};
                else {
                    volatile long double inverse=1.0L/planeRoot(normalSum);
                    expectedNormal={static_cast<float>(a.x*inverse),static_cast<float>(a.y*inverse)};
                }
            }
            equal("002C28D3/002C287F/002C2731",actualNormal.x,expectedNormal.x);
            equal("002C28D5/002C2881/002C2733",actualNormal.y,expectedNormal.y);
            volatile long double heightError=static_cast<long double>(a.y)-cx;
            volatile long double raised=heightError+static_cast<long double>(a.z);
            float storedError;
            equal("002C1574",p::raisedTarget(a.y,cx,a.z,b.y,storedError),
                static_cast<float>(raised>b.y ? raised : static_cast<long double>(b.y)));
            equal("002C155F",storedError,static_cast<float>(heightError));
            volatile long double worldSum=static_cast<long double>(a.x)*a.x;
            worldSum=worldSum+static_cast<long double>(a.y)*a.y;
            worldSum=worldSum+static_cast<long double>(a.z)*a.z;
            volatile long double numerator=static_cast<long double>(b.y)-a.y;
            const float storedNumerator=static_cast<float>(numerator);
            volatile long double slope=static_cast<long double>(storedNumerator)/planeRoot(worldSum);
            equal("002C1847/002C27D4",p::perpendicularSlope(b.y,a),static_cast<float>(slope));
            volatile long double square=static_cast<long double>(a.x)*a.x;
            const long double squareSign=a.x>0 ? 1.0L : a.x<0 ? -1.0L : 0.0L;
            square=square*squareSign;
            equal("002C1D6F/002C1D9F",p::signedSquare(a.x),static_cast<float>(square));
            // 002CE747..002CE7B8 / 002CE8B0..002CE8D5: different zero-test widths.
            for (bool storedZero : {false,true}) {
                Vec3 actual = a; p::normalize(actual,storedZero);
                Vec3 expected = a;
                volatile long double sum = static_cast<long double>(a.x)*a.x;
                sum = sum+static_cast<long double>(a.y)*a.y;
                sum = sum+static_cast<long double>(a.z)*a.z;
                volatile long double unit = sum-1.0L;
                if (!(static_cast<long double>(1.1920929e-07f)>std::fabs(unit))) {
                    const long double zero = storedZero ? static_cast<long double>(static_cast<float>(sum)) : sum;
                    if (static_cast<long double>(1.1920929e-07f)>std::fabs(zero)) expected={0,0,0};
                    else {
                        volatile long double inv=1.0L/planeRoot(sum);
                        expected={static_cast<float>(a.x*inv),static_cast<float>(a.y*inv),static_cast<float>(a.z*inv)};
                    }
                }
                equal("002CF97F/002CF8FA",actual.x,expected.x);
                equal("002CF98D/002CF908",actual.y,expected.y);
                equal("002CF992/002CF90D",actual.z,expected.z);
            }
            Mat4 matrix={{a.x,b.y,b.z,0, a.y,b.z,b.x,0, a.z,b.x,b.y,0, 0,0,0,1}};
            const Vec3 rotation=p::rotation(matrix,b);
            volatile long double x=static_cast<long double>(matrix.m[0])*b.x;
            volatile float xs=static_cast<float>(x);
            x=static_cast<long double>(xs)+static_cast<long double>(matrix.m[4])*b.y;
            xs=static_cast<float>(x);
            x=static_cast<long double>(xs)+static_cast<long double>(matrix.m[8])*b.z;
            volatile long double y=static_cast<long double>(matrix.m[1])*b.x;
            y=y+static_cast<long double>(matrix.m[5])*b.y;
            volatile float ys=static_cast<float>(y);
            y=static_cast<long double>(ys)+static_cast<long double>(matrix.m[9])*b.z;
            volatile long double z=static_cast<long double>(matrix.m[2])*b.x;
            z=z+static_cast<long double>(matrix.m[6])*b.y;
            z=z+static_cast<long double>(matrix.m[10])*b.z;
            equal("002CEAC4",rotation.x,static_cast<float>(x));
            equal("002CEB14",rotation.y,static_cast<float>(y));
            equal("002CEB22",rotation.z,static_cast<float>(z));
            volatile long double upright=static_cast<long double>(a.x)*b.x;
            upright=upright+static_cast<long double>(a.y)*b.y;
            volatile float partial=static_cast<float>(upright);
            upright=static_cast<long double>(partial)+static_cast<long double>(a.z)*b.z;
            equal("002CEB6E",p::upright(a,b),static_cast<float>(upright));
            volatile long double ratio=static_cast<long double>(a.x)/(static_cast<long double>(b.x)-10.0L);
            const long double sign=ratio>0 ? 1.0L : 0>ratio ? -1.0L : 0.0L;
            volatile long double altitude=sign*ratio;altitude=ratio*altitude;
            equal("002CEC1F",p::altitudeFactor(a.x,b.x),static_cast<float>(clamp(altitude,0,1)));
            volatile long double fraction=static_cast<long double>(a.y)/43.0L;
            fraction=clamp(fraction,0,1);
            volatile long double exponent=1.0L-fraction;
            exponent=exponent*static_cast<long double>(2.302585125f);
            equal("002CEC6E",p::expArgument(a.y),static_cast<float>(clamp(exponent,-10,10)));
            long double limit=1;
            if (!(0>=static_cast<long double>(a.y))) {
                if (0>=static_cast<long double>(a.z)) limit=static_cast<long double>(b.x)/a.y;
                else if (b.x>=0) limit=static_cast<long double>(b.x)*a.y;
                else {
                    volatile long double difference=1.0L-static_cast<long double>(a.y);
                    limit=difference*static_cast<long double>(b.x);
                }
            }
            equal("002CF843/002CF865/002CF891",p::pitchLimit(a.y,a.z,b.x),limit);
            for (bool negative : {false,true}) {
                volatile long double product=static_cast<long double>(cx)*9.0L;
                volatile long double argument=negative ? 1.0L-product : product+1.0L;
                equal("002CF1BD/002CF555/002CF590",p::logArgument(cx,negative),static_cast<float>(argument));
            }
            // 002C1700..002C17C4: non-popping stores before the distance root.
            const Vec2 tn={a.x,a.z},point={b.x,b.y},normal={b.z,a.y},position={a.z,b.x};
            Vec2 target,difference;
            const auto distance=p::centreDistance(80,tn,point,normal,position,target,difference);
            volatile long double tx=80.0L*tn.x;tx=tx+point.x;
            volatile long double ty=static_cast<long double>(tn.y)*80.0L;ty=ty+point.y;
            volatile long double px=static_cast<long double>(normal.x)*80.0L;px=px+position.x;
            volatile long double py=static_cast<long double>(normal.y)*80.0L;py=py+position.y;
            volatile long double dx=tx-px,dy=ty-py;
            volatile long double squared=dx*dx;squared=squared+dy*dy;
            equal("002C1760",target.x,static_cast<float>(tx));
            equal("002C1768",target.y,static_cast<float>(ty));
            equal("002C179E",difference.x,static_cast<float>(dx));
            equal("002C17A8",difference.y,static_cast<float>(dy));
            equal("002C17B4",distance,planeRoot(squared));
            volatile float oldProduct=80.0f*tn.x;
            volatile float oldX=oldProduct+point.x;
            if (std::isfinite(oldX) && std::isfinite(static_cast<float>(tx)))
                earlyStoresDiffer += oldX!=static_cast<float>(tx);
        }
    }
    equal("002C1700 early product store must differ",earlyStoresDiffer>0,true);
}
