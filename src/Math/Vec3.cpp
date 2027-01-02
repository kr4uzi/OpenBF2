/* RECON: partial 33:3851 */ #line 1 "Math/Vec3.cpp"
 
#include <iostream>
#include "Vec3.h"
#include "../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>
#include <cmath>         
#include <istream>       
#include <ostream>
#include <ios>

namespace dice {
namespace hfe {

namespace {
 
 
std::ios_base::Init boxStreamInit;
 
std::ios_base::Init coordinateStreamInit;
 
std::ios_base::Init basisStreamInit;
#if DEDICATED && !defined(_MSC_VER)
 
float coordinateSquare(float a,float b,float c,float d)
/* RECON: unverified */ {
    
    const float first=(((a))-((b))),second=(((c))-((d)));
    return ((((first)*(first)))+(((second)*(second))));
}
 
float coordinateMagnitudeSquare(float a,float b)
/* RECON: unverified */ { return (((((a))*((a))))+((((b))*((b))))); }

inline float clampValue(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}
 
 
float coordinateRoot(float value)
/* RECON: unverified */ {
    const __typeof__(sqrtf(value)) root = sqrtf(value);
    return ((root)!=(root)) ? (::sqrtf(((float)(value)))) : root;
}
 
 
struct LineVector { float x,y,z; };
LineVector lineDifference(const Vec3& to,const Vec3& from)
/* RECON: unverified */ {  { LineVector ret_={(((to.x))-((from.x))),(((to.y))-((from.y))),(((to.z))-((from.z)))}; return ret_; } }
LineVector lineLoad(const Vec3& v)
/* RECON: unverified */ { { LineVector ret_={(v.x),(v.y),(v.z)}; return ret_; } }
Vec3 lineStore(const LineVector& v)
/* RECON: unverified */ { return Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z))); }
float lineDot(const LineVector& a,const LineVector& b)
/* RECON: unverified */ {  return ((((((a.x)*(b.x)))+(((a.y)*(b.y)))))+(((a.z)*(b.z)))); }
Vec3 lineUnit(const LineVector& live,bool storedUnit=false,bool storedZero=false)
/* RECON: unverified */ {
    
    Vec3 result=lineStore(live);
    const float square=lineDot(live,live);
    float difference=((square)-((1)));
    if (storedUnit) difference=(((float)(difference)));
    if (((fabsf(difference))<((0x1p-23f)))) return result;
    if (((fabsf(storedZero?(((float)(square))):square))<((0x1p-23f)))) return Vec3(0,0,0);
    const float inverse=(((1))/(coordinateRoot(square)));
    result.x=((float)((((result.x))*(inverse))));
    result.y=((float)((((result.y))*(inverse))));
    result.z=((float)(((inverse)*((result.z)))));
    return result;
}
#endif
}



#if !DEDICATED
 
namespace {
#if defined(BF2X87_CLIENT_FLOAT)
 
float vectorNaN(float stack, float other)
/* RECON: unverified */ {
    if (!((stack)!=(stack))) return static_cast<float>(other);
    if (!((other)!=(other))) return static_cast<float>(stack);
    uint64_t a, b;
    std::memcpy(&a, &stack, sizeof(a));
    std::memcpy(&b, &other, sizeof(b));
    const uint64_t magnitude = 0x7fffffffffffffffULL;
    return static_cast<float>((a & magnitude) > (b & magnitude) ||
        ((a & magnitude) == (b & magnitude) && !(a >> 63)) ? stack : other);
}

 
 
float vectorMemoryOperand(float stack, float memory)
/* RECON: unverified */ {
    uint32_t bits;
    std::memcpy(&bits, &memory, sizeof(bits));
    const bool signaling = (bits & 0x7fffffffU) - 0x7f800001U < 0x003fffffU;
    const float loaded = (memory);
    return signaling && ((stack)!=(stack)) ? stack : loaded;
}
#endif

float vectorStackAdd(float stack, float other)
/* RECON: unverified */ {
#if defined(BF2X87_CLIENT_FLOAT)
    if (((stack)!=(stack)) || ((other)!=(other))) return vectorNaN(stack, other);
#endif
    return ((stack)+(other));
}

float vectorMemoryAdd(float stack, float memory)
/* RECON: unverified */ {
#if defined(BF2X87_CLIENT_FLOAT)
    return vectorStackAdd(stack, vectorMemoryOperand(stack, memory));
#else
    return ((stack)+((memory)));
#endif
}

float vectorMemoryMultiply(float stack, float memory)
/* RECON: unverified */ {
#if defined(BF2X87_CLIENT_FLOAT)
    const float other = vectorMemoryOperand(stack, memory);
    if (((stack)!=(stack)) || ((other)!=(other))) return vectorNaN(stack, other);
    return ((stack)*(other));
#else
    return ((stack)*((memory)));
#endif
}
}

 
 
bool Vec2::operator==(const Vec2& other) const
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float firstX = (x);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float secondX = (other.x);
    if (!(firstX == secondX)) return false;
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float firstY = (y);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float secondY = (other.y);
    return firstY == secondY;
}

 
bool Vec2::differsBeyondEpsilon(const Vec2& other) const
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float differenceY = fabsf((((y))-((other.y))));
    const float differenceX = fabsf((((x))-((other.x))));
    return !((((differenceY)+(differenceX)))<=((0.00000011920928955078125f)));
}

 
void Vec3::setScaledSum(const Vec3& a, const Vec3& b, float scale)
/* RECON: unverified */ {
     
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float az = (a.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float ay = (a.y);
    uint32_t ax;
    std::memcpy(&ax, &a.x, sizeof(ax));
    y = ((float)(ay));
    std::memcpy(&x, &ax, sizeof(ax));
    z = ((float)(az));
    const float px = vectorMemoryMultiply((scale), b.x);
    const float py = ((float)(vectorMemoryMultiply((scale), b.y)));
    const float pz = ((float)(vectorMemoryMultiply((scale), b.z)));
    x = ((float)(vectorMemoryAdd(px, x)));
    y = ((float)(vectorMemoryAdd(ay, py)));
    z = ((float)(vectorStackAdd((pz), az)));
}

 
Vec4 Vec4::lerp(float t, Vec4 other) const
/* RECON: unverified */ {
    const float scale = (((1.0f))-((t)));
    Vec4 result;
    result.x = ((float)(vectorStackAdd(vectorMemoryMultiply(scale, x),
        vectorMemoryMultiply((t), other.x))));
    result.y = ((float)(vectorStackAdd(vectorMemoryMultiply(scale, y),
        vectorMemoryMultiply((t), other.y))));
    result.z = ((float)(vectorStackAdd(vectorMemoryMultiply(scale, z),
        vectorMemoryMultiply((t), other.z))));
    result.w = ((float)(vectorStackAdd(vectorMemoryMultiply(scale, w),
        vectorMemoryMultiply((t), other.w))));
    return result;
}
#endif


 

const Vec3& Vec3::getZero()
{
    static const Vec3 vec3zero( 0.0f, 0.0f, 0.0f );
    return vec3zero;
}


 

namespace {

const float BASIS_EPS = 1.19209290e-7f;                   

 
bool normaliseIfNeeded(Vec3& v)
/* RECON: unverified */ {
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (std::fabs(lenSq - 1.0f) < BASIS_EPS)
        return true;                                      
    if (std::fabs(lenSq) < BASIS_EPS)
        return false;
    const float inv = 1.0f / std::sqrt(lenSq);
    v.x *= inv; v.y *= inv; v.z *= inv;
    return true;
}

void zero(Vec3& v) /* RECON: unverified */ { v.x = 0.0f; v.y = 0.0f; v.z = 0.0f; }

void cross(Vec3& out, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (std::fabs(v.x) < BASIS_EPS) v.x = 0.0f;
    if (std::fabs(v.y) < BASIS_EPS) v.y = 0.0f;
    if (std::fabs(v.z) < BASIS_EPS) v.z = 0.0f;
}

#if DEDICATED && !defined(_MSC_VER)
inline float basisSquared(float x,float y,float z)
/* RECON: unverified */ {
    return ((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
}

inline float basisLength(const Vec3& v)
/* RECON: unverified */ {
    return basisSquared((v.x),(v.y),(v.z));
}

inline float basisCrossLength(Vec3& out,const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float x=(((((b.z))*((a.y))))-((((b.y))*((a.z))))); out.x=((float)(x));
    const float y=(((((b.x))*((a.z))))-((((b.z))*((a.x))))); out.y=((float)(y));
    const float z=(((((b.y))*((a.x))))-((((b.x))*((a.y))))); out.z=((float)(z));
    return basisSquared(x,y,z);
}

inline bool basisNormalize(Vec3& v,float sq,bool liveDifference)
/* RECON: unverified */ {
    float difference=((sq)-((1)));
#if !defined(BF2_IMAGE_AIDLL)
    if (!liveDifference) difference=(((float)(difference)));
#endif
    if (((fabsf(difference))<((BASIS_EPS)))) return true;
#if defined(BF2_IMAGE_AIDLL)
    const float magnitude=liveDifference ? sq : (((float)(sq)));
#else
    const float magnitude=sq;
#endif
    if (((fabsf(magnitude))<((BASIS_EPS)))) return false;
    float root=sqrtf(sq);
    if (((root)!=(root))) root=(std::sqrt(((float)(sq))));
    const float inv=(((1))/(root));
    v.x=((float)((((v.x))*(inv))));
    v.y=((float)((((v.y))*(inv))));
    v.z=((float)(((inv)*((v.z)))));
    return true;
}

inline bool inRange(float t)
/* RECON: unverified */ {
    return ((t)>=((0))) && (((1))>=(t));
}
#endif

}  

int Vec3::makeOrthonormalBasis(Vec3& forward, Vec3& up)
/* RECON: different 33:19629 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
         
         
         
    if (!basisNormalize(forward,basisLength(forward),false)) { zero(forward); return -20003; }
    if (!basisNormalize(up,basisLength(up),false)) { zero(up); return -20003; }
    if (!basisNormalize(*this,basisCrossLength(*this,forward,up),false)) { zero(*this); return -20003; }
    if (!basisNormalize(up,basisCrossLength(up,*this,forward),true)) zero(up);
    if (!basisNormalize(forward,basisCrossLength(forward,up,*this),false)) { zero(forward); return -20003; }
    snapSmall(*this); snapSmall(forward); snapSmall(up);
    return 0;
#else
    if (!normaliseIfNeeded(forward)) { zero(forward); return -20003; }
    if (!normaliseIfNeeded(up))      { zero(up);      return -20003; }

    cross(*this, forward, up);
    if (!normaliseIfNeeded(*this))   { zero(*this);   return -20003; }

     
    cross(up, *this, forward);
    if (!normaliseIfNeeded(up))
        zero(up);

    cross(forward, up, *this);
    if (!normaliseIfNeeded(forward)) { zero(forward); return -20003; }

    snapSmall(*this);
    snapSmall(forward);
    snapSmall(up);
    return 0;
#endif
}

const Vec3& Vec3::getIdentity()
{
    static const Vec3 vec3identity( 1.0f, 1.0f, 1.0f );
    return vec3identity;
}

 
 
std::istream& operator>>(std::istream& in, Vec3& v)
/* RECON: unverified */ {
    float f = 0.0f;
    char sep = 0;
    in >> f;                 
    in >> sep;               
    v.x = f;
    in >> f;
    in >> sep;
    v.y = f;
    in >> f;                 
    v.z = f;
    return in;
}

 
 
std::ostream& operator<<(std::ostream& out, const Vec3& v)
/* RECON: unverified */ {
    out << v.x << '/' << v.y << '/' << v.z;     
    return out;
}

 
std::istream& operator>>(std::istream& in, Vec2& v)
/* RECON: unverified */ {
    float f = 0.0f;
    char sep = 0;
    in >> f;
    in >> sep;
    v.x = f;
    in >> f;
    v.y = f;
    return in;
}

 
 
std::ostream& operator<<(std::ostream& out, const Vec2& v)
/* RECON: unverified */ {
    out << v.x << '/' << v.y;
    return out;
}

 
 
std::istream& operator>>(std::istream& in, Vec4& v)
/* RECON: unverified */ {
    float f = 0.0f;
    char sep = 0;
    in >> f;
    in >> sep;
    v.x = f;
    in >> f;
    in >> sep;
    v.y = f;
    in >> f;
    in >> sep;
    v.z = f;
    in >> f;                 
    v.w = f;
    return in;
}

 
 
std::ostream& operator<<(std::ostream& out, const Vec4& v)
/* RECON: unverified */ {
    out << v.x << '/' << v.y << '/' << v.z << '/' << v.w;
    return out;
}


 

Vec2& vec3ToVec2XY(const Vec3& in, Vec2& out)
{
    out.x = in.x;
    out.y = in.y;
    return out;
}


 

Vec3& vec2ToVec3XY(const Vec2& in, Vec3& out)
{
    out.x = in.x;
    out.y = in.y;
    out.z = 0.0f;
    return out;
}

 
Vec2& vec3ToVec2XZ(const Vec3& in, Vec2& out)
{
    out.x = in.x;
    out.y = in.z;
    return out;
}

 
Vec3& vec2ToVec3XZ(const Vec2& in, Vec3& out)
{
    out.x = in.x;
    out.y = 0.0f;
    out.z = in.y;
    return out;
}

 
Vec2& vec3ToVec2YZ(const Vec3& in, Vec2& out)
{
    out.x = in.y;
    out.y = in.z;
    return out;
}

 
Vec3& vec2ToVec3YZ(const Vec2& in, Vec3& out)
{
    out.x = 0.0f;
    out.y = in.x;
    out.z = in.y;
    return out;
}

 
void addVec3ToVec2XZ(const Vec3& in, Vec2& out)
{
    out.x += in.x;
    out.y += in.z;
}

 
void subVec3ToVec2XZ(const Vec3& in, Vec2& out)
{
    out.x = out.x - in.x;
    out.y = out.y - in.z;
}

 
void addVec2ToVec3XZ(const Vec2& in, Vec3& out)
{
    out.x += in.x;
    out.z += in.y;
}

 
void subVec2ToVec3XZ(const Vec2& in, Vec3& out)
{
    out.x = out.x - in.x;
    out.z = out.z - in.y;
}

 
void rotateXZ(const Vec3& in, Vec3& out, float radians)
/* RECON: different 33:10570 */ {
    out.y = 0.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    out.x = in.x * c - s * in.z;
    out.z = in.x * s + in.z * c;
}

 
CoordinateScalar distXZSqr(const Vec3& a, const Vec3& b)
/* RECON: different 33:46385 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateSquare(a.x,b.x,a.z,b.z));
#else
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return dx * dx + dz * dz;
#endif
}

 
void getNormal(const Vec2& in, Vec2& out)
/* RECON: different 33:60513 */ {
    const float x = in.x;
    const float y = in.y;
    out.x = y;
    out.y = -x;
}

 
 
void getVec2NormalFromVec3XZ(const Vec3& in, Vec2& out)
/* RECON: different 33:46033 */ {
    out.x = in.z;
    out.y = -in.x;
}

static int stub_50(int*) /* RECON: stub 33:53422 */ { int a[40]; stub_50(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_50(a); } return x+y+z; }  
bool lineIntersect(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, float& t, float& s)
{
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float denominator = (d.y - c.y) * (b.x - a.x) - (d.x - c.x) * (b.y - a.y);
    if (denominator == 0.0f)
        return false;
    t = ((d.x - c.x) * (a.y - c.y) - (d.y - c.y) * (a.x - c.x)) / denominator;
    s = ((b.x - a.x) * (a.y - c.y) - (b.y - a.y) * (a.x - c.x)) / denominator;
    return true;
#else
    const float denominator = (b.x - a.x) * (d.y - c.y) - (b.y - a.y) * (d.x - c.x);
    if (denominator == 0.0f)
        return false;
    t = ((a.y - c.y) * (d.x - c.x) - (d.y - c.y) * (a.x - c.x)) / denominator;
    s = ((a.y - c.y) * (b.x - a.x) - (a.x - c.x) * (b.y - a.y)) / denominator;
    return true;
#endif
}

 
 
bool lineIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& output)
/* RECON: different 33:46271 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
    const LineVector firstLive=lineDifference(b,a);
    const Vec3 first=lineStore(firstLive),firstUnit=lineUnit(firstLive);
    const LineVector secondLive=lineDifference(d,c);
    const Vec3 second=lineStore(secondLive),secondUnit=lineUnit(secondLive);
    const float parallel=(((float)(((fabsf(lineDot(lineLoad(firstUnit),lineLoad(secondUnit))))-((1))))));
    if (((fabsf(parallel))<((0.001f)))) return false;
    const Vec3 origin=a;
    const LineVector offsetLive=lineDifference(c,a);
    const float ox=(((float)(offsetLive.x))),oy=(((float)(offsetLive.y))),oz=offsetLive.z;
    const float cx=(((((first.y))*((second.z))))-((((first.z))*((second.y)))));
    const float cy=(((((first.z))*((second.x))))-((((first.x))*((second.z)))));
    const float cz=(((((first.x))*((second.y))))-((((first.y))*((second.x)))));
    const float tx=((((oy)*((second.z))))-((((second.y))*(oz))));
    const float ty=((((oz)*((second.x))))-((((second.z))*(ox))));
    const float tz=((((ox)*((second.y))))-((((second.x))*(oy))));
#if defined(BF2_IMAGE_AIDLL)
    const float denominator=((((cz)*(cz)))+(((((cy)*(cy)))+(((cx)*(cx))))));
#else
    const float denominator=((((((cx)*(cx)))+(((cy)*(cy)))))+(((cz)*(cz))));
#endif
    if (denominator==(0)) {
        if (((((((ty)*(ty)))+(((tx)*(tx)))))+(((tz)*(tz))))!=(0)) return false;
        output=origin;
        return true;
    }
    const float parameter=((((((tz)*(cz)))+(((((ty)*(cy)))+(((tx)*(cx)))))))/(denominator));
    const float x=(((first.x))*(parameter)),y=(((first.y))*(parameter)),z=((parameter)*((first.z)));
    output=Vec3(((float)(x)),((float)(y)),((float)(z)));
    output.x=((float)(((x)+((a.x)))));
    output.y=((float)(((y)+((a.y)))));
    output.z=((float)(((z)+((a.z)))));
    return true;
#else
    const Vec3 first(b.x - a.x, b.y - a.y, b.z - a.z);
    Vec3 firstUnit = first;
    if (!normaliseIfNeeded(firstUnit))
        zero(firstUnit);
    const Vec3 second(d.x - c.x, d.y - c.y, d.z - c.z);
    Vec3 secondUnit = second;
    if (!normaliseIfNeeded(secondUnit))
        zero(secondUnit);
    const float dot = firstUnit.x * secondUnit.x + firstUnit.y * secondUnit.y +
                      firstUnit.z * secondUnit.z;
    if (std::fabs(std::fabs(dot) - 1.0f) < 0.001f)
        return false;
    const Vec3 offset(c.x - a.x, c.y - a.y, c.z - a.z);
    Vec3 cross;
    cross(cross, first, second);
    Vec3 offsetCross;
    cross(offsetCross, offset, second);
    const float denominator = cross.x * cross.x + cross.y * cross.y + cross.z * cross.z;
    if (denominator == 0.0f)
    {
        if (offsetCross.x * offsetCross.x + offsetCross.y * offsetCross.y +
            offsetCross.z * offsetCross.z != 0.0f)
            return false;
        output = a;
        return true;
    }
    const float parameter = (cross.x * offsetCross.x + cross.y * offsetCross.y +
                             cross.z * offsetCross.z) / denominator;
    output.x = first.x * parameter;
    output.y = first.y * parameter;
    output.z = first.z * parameter;
    output.x += a.x;
    output.y += a.y;
    output.z += a.z;
    return true;
#endif
}

 
bool linePointOnSegment(const Vec3& point, const Vec3& a, const Vec3& b)
/* RECON: different 33:67407 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
    const LineVector live=lineDifference(b,a);
    const Vec3 direction=lineStore(live),offset=lineStore(lineDifference(point,a));
    const Vec3 unitDirection=lineUnit(live);
#if defined(BF2_IMAGE_AIDLL)
    const Vec3 unitOffset=lineUnit(lineLoad(offset),false,true);
    const float nearDistance=coordinateRoot(lineDot(lineLoad(offset),lineLoad(offset)));
#else
    const Vec3 unitOffset=lineUnit(lineLoad(offset),true,false);
    const float nearDistance=(((float)(coordinateRoot(lineDot(lineLoad(offset),lineLoad(offset))))));
#endif
    if (((fabsf(nearDistance))<((0.001f)))) return true;
    float dotDifference=((lineDot(lineLoad(unitOffset),lineLoad(unitDirection)))-((1)));
#if defined(BF2_IMAGE_AIDLL)
    dotDifference=(((float)(dotDifference)));
#endif
    if (((fabsf(dotDifference))>((0.001f)))) return false;
    const float segmentLength=coordinateRoot(lineDot(lineLoad(direction),lineLoad(direction)));
    const float offsetLength=coordinateRoot(lineDot(lineLoad(offset),lineLoad(offset)));
    const float difference=((segmentLength)-(offsetLength));
#if defined(BF2_IMAGE_AIDLL)
    const float differenceTest=difference;
#else
    const float differenceTest=(((float)(difference)));
#endif
    if (((fabsf(differenceTest))>((0.001f))) && ((difference)<((0)))) return false;
    const float scale=((segmentLength)/(offsetLength));
    const LineVector error={(((((offset.x))*(scale)))-((direction.x))),
        (((((offset.y))*(scale)))-((direction.y))),((((scale)*((offset.z))))-((direction.z)))};
    float square=lineDot(error,error);
#if defined(BF2_IMAGE_AIDLL)
    square=(((float)(square)));
#endif
    return ((fabsf(square))<((0.001f)));
#else
    const Vec3 direction(b.x - a.x, b.y - a.y, b.z - a.z);
    const Vec3 offset(point.x - a.x, point.y - a.y, point.z - a.z);
    Vec3 unitDirection = direction;
    if (!normaliseIfNeeded(unitDirection))
        zero(unitDirection);
    Vec3 unitOffset = offset;
    if (!normaliseIfNeeded(unitOffset))
        zero(unitOffset);
    if (std::fabs(std::sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z)) <
        0.001f)
        return true;
    const float dot = unitOffset.x * unitDirection.x + unitOffset.y * unitDirection.y +
                      unitOffset.z * unitDirection.z;
    if (std::fabs(dot - 1.0f) > 0.001f)
        return false;
    const float segmentLength = std::sqrt(direction.x * direction.x + direction.y * direction.y +
                                          direction.z * direction.z);
    const float offsetLength = std::sqrt(offset.x * offset.x + offset.y * offset.y +
                                         offset.z * offset.z);
    const float difference = segmentLength - offsetLength;
    if (std::fabs(difference) > 0.001f && difference < 0.0f)
        return false;
    const float scale = segmentLength / offsetLength;
    const Vec3 projected(offset.x * scale, offset.y * scale, offset.z * scale);
    const Vec3 error(projected.x - direction.x, projected.y - direction.y,
                         projected.z - direction.z);
    return std::fabs(error.x * error.x + error.y * error.y + error.z * error.z) < 0.001f;
#endif
}

 
bool lineSegmentIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d)
{
    Vec3 output;
    return lineSegmentIntersect(a, b, c, d, output);
}

 
bool lineSegmentIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& output)
{
     
    lineIntersect(a, b, c, d, output);
    return linePointOnSegment(output, a, b) && linePointOnSegment(output, c, d);
}

 
 
 
bool pointWithinPolygon2d(const Vec3& point, Vec3* polygon, int count)
{
    for (int i = 0; i < count; i++)
    {
        Vec2 a( 0.0f, 0.0f );
        vec3ToVec2XZ(polygon[i], a);
        Vec2 b( 0.0f, 0.0f );
        vec3ToVec2XZ(polygon[(i + 1) % count], b);
#if DEDICATED && !defined(_MSC_VER)
         
        
        const Vec2 edge(b.x - a.x, b.y - a.y);
        const Vec2 normal(edge.y, -edge.x);
#else
        Vec2 edge;
        edge.x = b.x - a.x;
        edge.y = b.y - a.y;
        Vec2 normal;
        getNormal(edge, normal);
#endif
        Vec2 p( 0.0f, 0.0f );
        vec3ToVec2XZ(point, p);
#if DEDICATED && !defined(_MSC_VER)
         
        const Vec2 toPoint(p.x - a.x, p.y - a.y);
        const float dot = toPoint.x * normal.x + toPoint.y * normal.y;
        if (0.0f > dot)
            return false;
#else
        const float dot = (p.x - a.x) * normal.x + (p.y - a.y) * normal.y;
        if (0.0f > dot)
            return false;
#endif
    }
    return true;
}

 
bool pointWithinPolygon2d(const Vec2& point, Vec2* polygon, int count)
{
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    for (int i = 0; i < count; i++)
    {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % count];
        const Vec2 edge(b.x - a.x, b.y - a.y);
        const Vec2 normal(edge.y, -edge.x);
        const Vec2 toPoint(point.x - a.x, point.y - a.y);
        const float dot = normal.x * toPoint.x + toPoint.y * normal.y;
        if (0.0f > dot)
            return false;
    }
    return true;
#else
    for (int i = 0; i < count;)
    {
        const Vec2& a = polygon[i];
        ++i;
        const Vec2& b = polygon[i % count];
        Vec2 edge;
        edge.x = b.x - a.x;
        edge.y = b.y - a.y;
        Vec2 normal;
        getNormal(edge, normal);
        const float dot = (point.x - a.x) * normal.x + (point.y - a.y) * normal.y;
        if (0.0f > dot)
            return false;
    }
    return true;
#endif
}

 
 
Vec2& getBoxMaxCorner(const Vec2& minimum, const Vec2& centre, Vec2& output)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    output.x = centre.x + (centre.x - minimum.x);
    output.y = centre.y + (centre.y - minimum.y);
#else
    output.x = static_cast<float>((static_cast<double>(centre.x) - minimum.x) + centre.x);
    output.y = static_cast<float>((static_cast<double>(centre.y) - minimum.y) + centre.y);
#endif
    return output;
}

 
bool insideCentreBox(const Vec2& point, const Vec2& minimum, const Vec2& centre)
/* RECON: different 33:55267 */ {
    Vec2 maximum;
    if (minimum.x > point.x || minimum.y > point.y)
        return false;
    getBoxMaxCorner(minimum, centre, maximum);
    if (point.x > maximum.x || point.y > maximum.y)
        return false;
    return true;
}

 
bool insideCornerBox(const Vec2& point, const Vec2& minimum, const Vec2& maximum)
/* RECON: different 33:50009 */ {
    if (point.x < minimum.x)
        return false;
    if (point.y < minimum.y)
        return false;
    if (point.x > maximum.x)
        return false;
    if (point.y > maximum.y)
        return false;
    return true;
}

 
void getBoxCentre(const Vec2& minimum, Vec2& centre, const Vec2& maximum)
/* RECON: different 33:43059 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    centre.x = (minimum.x + maximum.x) * 0.5f;
    centre.y = (minimum.y + maximum.y) * 0.5f;
#else
    centre.x = (maximum.x + minimum.x) * 0.5f;
    centre.y = (maximum.y + minimum.y) * 0.5f;
#endif
}

 
bool getBoxIntersections(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d,
                         Vec2& outMinimum, Vec2& outMaximum)
{
    float minimum;
    float maximum;
    float collapsedY = 0.0f; // [CHOSEN, not recovered] local name guessed
    float collapsedX = 0.0f; // [CHOSEN, not recovered] local name guessed
    bool collapse; // [CHOSEN, not recovered] name and missing initialiser guessed
    if (b.x < d.x) // [CHOSEN, not recovered] operand order chosen by load order
    {
        if (b.x < c.x) // [CHOSEN, not recovered] operand order chosen by load order
            return false;
        else if (b.x == c.x) // [CHOSEN, not recovered] else-if chain form guessed
        {
            minimum = c.x;
            maximum = b.x;
            collapse = false;
        }
        else if (a.x < c.x) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.x;
            maximum = b.x;
            collapse = false;
        }
        else
        {
            minimum = a.x;
            maximum = b.x;
            collapse = true;
            collapsedY = d.y < b.y ? d.y : c.y; // [CHOSEN, not recovered] conditional expression form guessed
        }
    }
    else if (b.x == d.x)
    {
        if (a.x < c.x) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.x;
            maximum = d.x;
            collapse = false;
        }
        else
        {
            minimum = a.x;
            maximum = d.x;
            collapse = false;
        }
    }
    else
    {
        if (d.x < a.x) // [CHOSEN, not recovered] operand order chosen by load order
            return false;
        else if (a.x == d.x) // [CHOSEN, not recovered] else-if chain form guessed
        {
            minimum = a.x;
            maximum = d.x;
            collapse = false;
        }
        else if (a.x < c.x) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.x;
            maximum = d.x;
            collapse = true;
            collapsedY = b.y < d.y ? b.y : a.y; // [CHOSEN, not recovered] conditional expression form guessed
        }
        else
        {
            minimum = a.x;
            maximum = d.x;
            collapse = false;
        }
    }
    outMinimum.x = minimum;
    outMaximum.x = maximum;
    if (collapse)
    {
        outMinimum.y = collapsedY; // [CHOSEN, not recovered] local names guessed
        outMaximum.y = collapsedY; // [CHOSEN, not recovered] local names guessed
        return true;
    }

    bool collapseX; // [CHOSEN, not recovered] second flag chosen for register use
    if (b.y < d.y) // [CHOSEN, not recovered] operand order chosen by load order
    {
        if (b.y < c.y) // [CHOSEN, not recovered] operand order chosen by load order
            return false;
        else if (b.y == c.y) // [CHOSEN, not recovered] else-if chain form guessed
        {
            minimum = c.y;
            maximum = b.y;
            collapseX = false;
        }
        else if (a.y < c.y) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.y;
            maximum = b.y;
            collapseX = false;
        }
        else
        {
            minimum = a.y;
            maximum = b.y;
            collapseX = true;
            collapsedX = d.x < b.x ? d.x : c.x; // [CHOSEN, not recovered] conditional expression form guessed
        }
    }
    else if (b.y == d.y)
    {
        if (a.y < c.y) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.y;
            maximum = d.y;
            collapseX = false;
        }
        else
        {
            minimum = a.y;
            maximum = d.y;
            collapseX = false;
        }
    }
    else
    {
        if (d.y < a.y) // [CHOSEN, not recovered] operand order chosen by load order
            return false;
        else if (a.y == d.y) // [CHOSEN, not recovered] else-if chain form guessed
        {
            minimum = a.y;
            maximum = d.y;
            collapseX = false;
        }
        else if (a.y < c.y) // [CHOSEN, not recovered] operand order chosen by load order
        {
            minimum = c.y;
            maximum = d.y;
            collapseX = true;
            collapsedX = b.x < d.x ? b.x : a.x; // [CHOSEN, not recovered] conditional expression form guessed
        }
        else
        {
            minimum = a.y;
            maximum = d.y;
            collapseX = false;
        }
    }
    outMinimum.y = minimum;
    outMaximum.y = maximum;
    if (collapseX) // [CHOSEN, not recovered] local names guessed
    {
        outMinimum.x = collapsedX; // [CHOSEN, not recovered] local names guessed
        outMaximum.x = collapsedX; // [CHOSEN, not recovered] local names guessed
        return true; // [CHOSEN, not recovered] separate return chosen from early load
    }
    return true;
}

 
 
 
void getIntersection(const Vec2& minimum, const Vec2& maximum, const Vec2& normal,
                     const Vec2& point, Vec2& out)
/* RECON: different 33:30749 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float maxX=maximum.x,minX=minimum.x,maxY=maximum.y,minY=minimum.y;
    const float width=(((maxX))-((minX)));
    const float height=(((maxY))-((minY)));
    const float savedHeight=((float)(height));
    if (width==(0) || height==(0)) { out=point; return; }
    const float nx=normal.x;
    const float dx=(normal.y),dy=-(nx);
    const float offset=-((((dy)*((point.y))))+(((dx)*((point.x)))));
    const float minProduct=((float)((((minX))*(dx))));
    const float atMinimum=((float)(((((((dy)*((minY))))+((minProduct))))+(offset))));
    const float atMaximum=((((((dy)*((maxY))))+((((maxX))*(dx)))))+(offset));
    const float savedMaximum=((float)(atMaximum));
    if ((((normal.y))>((0)))) {
        const float t=((atMaximum)/(((dx)*(width))));
        if (inRange(t)) {
            out.y=maxY;
            out.x=((float)((((maxX))-(((t)*(width))))));
            return;
        }
    } else if ((((0))>((normal.y)))) {
        const float t=((-(atMinimum))/(((dx)*(width))));
        if (inRange(t)) {
            out.y=minY;
            out.x=((float)(((((t)*(width)))+((minX)))));
            return;
        }
    }
    if ((((0))>((nx)))) {
        const float t=((-(atMinimum))/((((savedHeight))*(dy))));
        if (!inRange(t)) return;
        out.x=minX;
        out.y=((float)((((minY))+(((t)*((savedHeight)))))));
    } else if ((((nx))>((0)))) {
        const float t=(((savedMaximum))/((((savedHeight))*(dy))));
        if (!inRange(t)) return;
        out.x=maxX;
        out.y=((float)((((maxY))-(((t)*((savedHeight)))))));
    }
#else
    const float width = maximum.x - minimum.x;
    const float height = maximum.y - minimum.y;
    if (width == 0.0f || height == 0.0f)
    {
        out = point;
        return;
    }
    Vec2 direction;
    direction.x = normal.y;
    direction.y = -normal.x;
    const float offset = -(direction.x * point.x + direction.y * point.y);
    const float atMinimum = direction.y * minimum.y + minimum.x * direction.x + offset;
    const float atMaximum = maximum.x * direction.x + direction.y * maximum.y + offset;
    if (normal.y > 0.0f)
    {
        const float t = atMaximum / (normal.y * width);
        if (t >= 0.0f && t <= 1.0f)
        {
            out.y = maximum.y;
            out.x = maximum.x - t * width;
            return;
        }
    }
    else if (normal.y < 0.0f)
    {
        const float t = -atMinimum / (normal.y * width);
        if (t >= 0.0f && t <= 1.0f)
        {
            out.y = minimum.y;
            out.x = t * width + minimum.x;
            return;
        }
    }
    if (normal.x < 0.0f)
    {
        const float t = -atMinimum / (height * direction.y);
        if (!(t >= 0.0f && t <= 1.0f))
            return;
        out.x = minimum.x;
        out.y = minimum.y + t * height;
    }
    else if (normal.x > 0.0f)
    {
        const float t = atMaximum / (height * direction.y);
        if (!(t >= 0.0f && t <= 1.0f))
            return;
        out.x = maximum.x;
        out.y = maximum.y - t * height;
    }
#endif
}

 
 
 
CoordinateScalar getSignedDiffAngleToDir(const Vec2& a, const Vec2& b)
/* RECON: different 33:32443 */ {
    Vec2 normal;
    normal.x = 0.0f;
    normal.y = 0.0f;
    getNormal(a, normal);
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float c = clampValue(normal.x * b.x + normal.y * b.y, -1.0f, 1.0f);
    const float angle = 1.57079637f - acosf(clampValue(c, -1.0f, 1.0f));
    const float dot = a.x * b.x + a.y * b.y;
    if (((dot)>=((0)))) return static_cast<CoordinateScalar>(angle);
    const float sign=((angle)>((0))) ? (1) : ((angle)<((0))) ? (-1) : (0);
    return static_cast<CoordinateScalar>(((((sign)*((3.14159274f))))-(angle)));
#else
    float c = b.x * normal.x + b.y * normal.y;
    if (!(-1.0f <= c))
        c = -1.0f;
    else if (1.0f < c)
        c = 1.0f;
    float angle = 1.57079637f - std::acos(c);
    if (b.x * a.x + b.y * a.y < 0.0f)
    {
        float sign = 1.0f;
        if (angle <= 0.0f)
            sign = (angle < 0.0f) ? -1.0f : 0.0f;
        angle = sign * 3.14159274f - angle;
    }
    return angle;
#endif
}

 
 
CoordinateScalar getSignedDiffAngleToDirWithNormal(const Vec2& a, const Vec2& normal, const Vec2& b)
/* RECON: different 33:12263 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float c = clampValue(normal.x * b.x + normal.y * b.y, -1.0f, 1.0f);
    const float angle = 1.57079637f - acosf(clampValue(c, -1.0f, 1.0f));
    const float dot = a.x * b.x + a.y * b.y;
    if (((dot)>=((0)))) return static_cast<CoordinateScalar>(angle);
    const float sign=((angle)>((0))) ? (1) : ((angle)<((0))) ? (-1) : (0);
    return static_cast<CoordinateScalar>(((((sign)*((3.14159274f))))-(angle)));
#else
    float c = b.y * normal.y + b.x * normal.x;
    if (-1.0f > c)
        c = -1.0f;
    else if (c > 1.0f)
        c = 1.0f;
    float angle = 1.57079637f - std::acos(c);
    if (!(b.y * a.y + b.x * a.x >= 0.0f))
    {
        float sign = 1.0f;
        if (!(angle > 0.0f))
            sign = (0.0f > angle) ? -1.0f : 0.0f;
        angle = sign * 3.14159274f - angle;
    }
    return angle;
#endif
}

 
void addVec2ToPos3XZ(const Vec2& in, Vec3& out)
{
    out.x += in.x;
    out.z += in.y;
}

 
void subVec2ToPos3XZ(const Vec2& in, Vec3& out)
{
    out.x = out.x - in.x;
    out.z = out.z - in.y;
}

 
void getVectorToXZ(const Vec3& from, const Vec3& to, Vec2& out)
/* RECON: different 33:17750 */ {
    out.x = to.x - from.x;
    out.y = to.z - from.z;
}

 
void getVectorToXY(const Vec3& from, const Vec3& to, Vec2& out)
/* RECON: different 33:67236 */ {
    out.x = to.x - from.x;
    out.y = to.y - from.y;
}

 
void getVectorToYZ(const Vec3& from, const Vec3& to, Vec2& out)
/* RECON: different 33:13941 */ {
    out.x = to.y - from.y;
    out.y = to.z - from.z;
}

 
void flipVec3XZ(Vec3& value)
/* RECON: different 33:26616 */ {
    const float x = value.x;
    const float z = value.z;
    value.z = x;
    value.x = z;
}

 
CoordinateScalar getSignedDiffAngleToDirXZ(const Vec3& a, const Vec3& b)
{
    return getSignedDiffAngleToDir(Vec2(a.x, a.z), Vec2(b.x, b.z));
}

 
CoordinateScalar getSignedDiffAngleToDirYZ(const Vec3& a, const Vec3& b)
{
    return getSignedDiffAngleToDir(Vec2(a.y, a.z), Vec2(b.y, b.z));
}

 
CoordinateScalar distXZ(const Vec3& a, const Vec3& b)
/* RECON: different 33:42310 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateSquare(a.x,b.x,a.z,b.z)));
#else
    return std::sqrt(distXZSqr(a, b));
#endif
}

 
CoordinateScalar distXY(const Vec3& a, const Vec3& b)
/* RECON: different 33:21741 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateSquare(a.x,b.x,a.y,b.y)));
#else
    return std::sqrt(distXYSqr(a, b));
#endif
}

 
CoordinateScalar distXYSqr(const Vec3& a, const Vec3& b)
/* RECON: different 33:60442 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateSquare(a.x,b.x,a.y,b.y));
#else
    const float x = a.x - b.x;
    const float y = a.y - b.y;
    return x * x + y * y;
#endif
}

 
CoordinateScalar distYZ(const Vec3& a, const Vec3& b)
/* RECON: different 33:27215 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateSquare(a.y,b.y,a.z,b.z)));
#else
    return std::sqrt(distYZSqr(a, b));
#endif
}

 
CoordinateScalar distYZSqr(const Vec3& a, const Vec3& b)
/* RECON: different 33:25747 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateSquare(a.y,b.y,a.z,b.z));
#else
    const float y = a.y - b.y;
    const float z = a.z - b.z;
    return y * y + z * z;
#endif
}

 
CoordinateScalar magnitudeXY(const Vec3& value)
/* RECON: different 33:35509 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateMagnitudeSquare(value.x,value.y)));
#else
    return std::sqrt(magnitudeXYSqr(value));
#endif
}

 
CoordinateScalar magnitudeXYSqr(const Vec3& value)
/* RECON: different 33:42740 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateMagnitudeSquare(value.x,value.y));
#else
    return value.x * value.x + value.y * value.y;
#endif
}

 
CoordinateScalar magnitudeXZ(const Vec3& value)
/* RECON: different 33:32243 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateMagnitudeSquare(value.x,value.z)));
#else
    return std::sqrt(magnitudeXZSqr(value));
#endif
}

 
CoordinateScalar magnitudeXZSqr(const Vec3& value)
/* RECON: different 33:60265 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateMagnitudeSquare(value.x,value.z));
#else
    return value.x * value.x + value.z * value.z;
#endif
}

 
CoordinateScalar magnitudeYZ(const Vec3& value)
/* RECON: different 33:30079 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateRoot(coordinateMagnitudeSquare(value.y,value.z)));
#else
    return std::sqrt(magnitudeYZSqr(value));
#endif
}

 
CoordinateScalar magnitudeYZSqr(const Vec3& value)
/* RECON: different 33:58158 */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<CoordinateScalar>(coordinateMagnitudeSquare(value.y,value.z));
#else
    return value.y * value.y + value.z * value.z;
#endif
}

 
void rotateXY(const Vec3& in, Vec3& out, float radians)
/* RECON: different 33:10405 */ {
    out.z = 0.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    out.x = in.x * c - s * in.y;
    out.y = in.x * s + in.y * c;
}

 
void rotateYZ(const Vec3& in, Vec3& out, float radians)
/* RECON: different 33:53422 */ {
    out.x = 0.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    out.y = in.y * c - s * in.z;
    out.z = in.y * s + in.z * c;
}

namespace {

 
float& boxComponent(Vec2& value, int axis)
/* RECON: unverified */ {
    return *reinterpret_cast<float*>(reinterpret_cast<unsigned char*>(&value) + axis * sizeof(float));
}

const float& boxComponent(const Vec2& value, int axis)
/* RECON: unverified */ {
    return *reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(&value) + axis * sizeof(float));
}

 
void normaliseGeometry(Vec3& value)
/* RECON: unverified */ {
    if (!normaliseIfNeeded(value))
        zero(value);
}

float geometryDot(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 geometryDifference(const Vec3& to, const Vec3& from)
/* RECON: unverified */ {
    Vec3 result( to.x - from.x, to.y - from.y, to.z - from.z );
    return result;
}

}  

 
 
int getLineIntersections(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d,
                          Vec2& outFirst, Vec2& outSecond, bool& overlap, int firstAxis, int secondAxis)
/* RECON: different 33:50945 */ {
    if (firstAxis != secondAxis)
    {
        const float coordinate = boxComponent(a, secondAxis);
        if (!(coordinate >= boxComponent(c, secondAxis)))
            return false;
        if (!(boxComponent(d, secondAxis) >= coordinate))
            return false;
        const float other = boxComponent(c, firstAxis);
        if (!(other >= boxComponent(a, firstAxis)))
            return false;
        if (!(boxComponent(b, firstAxis) >= other))
            return false;
        boxComponent(outFirst, firstAxis) = other;
        boxComponent(outFirst, secondAxis) = boxComponent(a, secondAxis);
        overlap = false;
        return true;
    }

    const int otherAxis = (firstAxis + 1) % 2;
    if (boxComponent(d, otherAxis) != boxComponent(c, otherAxis))
        return false;
    const float firstMinimum = boxComponent(a, firstAxis);
    const float secondMaximum = boxComponent(d, firstAxis);
    if (!(secondMaximum > firstMinimum))
        return false;
    const float secondMinimum = boxComponent(c, firstAxis);
    const float firstMaximum = boxComponent(b, firstAxis);
    if (secondMinimum > firstMaximum)
        return false;

    const Vec2& left = !(secondMinimum > firstMinimum) ? a : c;
    const Vec2& right = !(secondMaximum > firstMaximum) ? d : b;
    const float leftX = left.x;
    const float leftY = left.y;
    outFirst.y = leftY;
    outFirst.x = leftX;
    const float rightX = right.x;
    const float rightY = right.y;
    outSecond.x = rightX;
    outSecond.y = rightY;
    overlap = true;
    return true;
}

 
bool allPointsOnSameLine(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d)
/* RECON: different 33:37745 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
    const Vec3 first=lineUnit(lineDifference(b,a));
    Vec3 current=lineUnit(lineDifference(c,a));
    for (int i=0;i<2;++i) {
        const float error=((fabsf(lineDot(lineLoad(first),lineLoad(current))))-((1)));
        if (((lineDot(lineLoad(first),lineLoad(first)))>((0.001f))) &&
            ((lineDot(lineLoad(current),lineLoad(current)))>((0.001f))) &&
            ((fabsf(error))>((0.001f)))) return false;
#if defined(BF2_IMAGE_AIDLL)
        current=lineUnit(lineDifference(d,a),false,true);
#else
        current=lineUnit(lineDifference(d,a),true,false);
#endif
    }
    return true;
#else
    Vec3 first = geometryDifference(b, a);
    normaliseGeometry(first);
    Vec3 current = geometryDifference(c, a);
    normaliseGeometry(current);
    for (int i = 0; i < 2; ++i)
    {
        const float error = std::fabs(geometryDot(first, current)) - 1.0f;
        if (geometryDot(first, first) > 0.001f && geometryDot(current, current) > 0.001f
            && std::fabs(error) > 0.001f)
            return false;
         
        current = geometryDifference(d, a);
        normaliseGeometry(current);
    }
    return true;
#endif
}


}  
}  
