/* RECON: partial 33:1209 */ #line 1 "Game/Objects/Game/AntennaObject.cpp"
 

#include "AntennaObject.h"
#include "AntennaArithmetic.h"
#include "../GeometryPartAccess.h"    

#include <cfloat>
#include <cmath>

#include "../../../Animation/BoneAnimation/Skeleton.h"    
#include "../../../Core/Ids.h"
#include "../../../Math/Mat4.h"                           
#include "../AntennaObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

 
 
#if defined(_MSC_VER)
#define BF2_ANTENNA_GEOM_CALL __thiscall
const unsigned int setBoneTransformsSlot = 0x54;
#endif
void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, int boneCount)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    typedef void (BF2_ANTENNA_GEOM_CALL* F)(void*, const Mat4*, int);
    reinterpret_cast<F>(
        (*static_cast<void***>(geometry))[setBoneTransformsSlot / 4])(geometry, transforms, boneCount);
#else
    geometry_part::setBoneTransforms(geometry, transforms, boneCount);            
#endif
}
#undef BF2_ANTENNA_GEOM_CALL

 
 
 
void rotateByUpper3x3(Vec3& v, const Mat4& m)
/* RECON: unverified */ {
    const float x = m.m[0] * v.x + m.m[4] * v.y + m.m[8]  * v.z;
    const float y = m.m[1] * v.x + m.m[5] * v.y + m.m[9]  * v.z;
    const float z = m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z;
    v.x = x; v.y = y; v.z = z;
}

 
 
 
 
 
void normaliseIfNeeded2(float& x, float& y)
/* RECON: unverified */ {
    const float lenSq = x * x + y * y;
    if (std::fabs(lenSq - 1.0f) < FLT_EPSILON)
        return;                                           
    if (std::fabs(lenSq) < 1.4210855e-14f)                
    {
        x = 0.0f;
        y = 0.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(lenSq);
    x *= inv;
    y *= inv;
}

 
float clampRange(float value, float low, float high)
/* RECON: unverified */ {
    if (value < low)
        return low;
    return value > high ? high : value;
}

 
float signOf(float value)
/* RECON: unverified */ {
    if (value > 0.0f)
        return 1.0f;
    return value < 0.0f ? -1.0f : 0.0f;
}

 
 
 
 
 
 
void setBoneOverride(anim::Skeleton* skeleton, int boneIndex, const Mat4& transform)
/* RECON: unverified */ {
    anim::Skeleton::Bone& bone = skeleton->m_bones[boneIndex];
    if (!bone.m_override)
        bone.m_override = new Mat4(Mat4::getIdentity());           
    *bone.m_override = transform;
}

}   

AntennaObject::AntennaObject(const AntennaObjectTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
    , m_refCount(1)                                                                   
    , m_template(objectTemplate)                                                      
    , m_skeleton(0)                                                                   
    , m_swayAngleX(0.0f)                                                              
    , m_swayAngleZ(0.0f)
    , m_swayVelocityX(0.0f)
    , m_swayVelocityZ(0.0f)
    , m_heading(0.0f)                                                                 
    , m_wobblePhase(0.0f)                                                             
/* RECON: different 33:40984 33:56238 */ {
    m_previousPosition.x = 0.0f;                                                      
    m_previousPosition.y = 0.0f;
    m_previousPosition.z = 0.0f;
    m_previousVelocity.x = 0.0f;                                                      
    m_previousVelocity.y = 0.0f;
    m_previousVelocity.z = 0.0f;
    if (objectTemplate->m_skeleton)                                                   
    {
        m_skeleton = new anim::Skeleton();                                            
        *m_skeleton = *objectTemplate->m_skeleton;                                    
        updateFlags(0x1000u, 0u);
    }
}


AntennaObject::~AntennaObject()
{
    if (m_skeleton)
        delete m_skeleton;                                                            
}

 
void AntennaObject::addRef()  { ++m_refCount; }
int  AntennaObject::getRef()  { return m_refCount; }
int  AntennaObject::release()
/* RECON: different 33:21532 */ {
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                                                  
    return left;
}

void* AntennaObject::queryInterface(unsigned int iid) const
/* RECON: different 33:32126 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<AntennaObject*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AntennaObject*>(this));    
    return 0;
}

 
 
 
void AntennaObject::handleVisualUpdate(float deltaTime, float)
/* RECON: different 33:43673 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    void* geometry=m_geometry;
    if(!m_skeleton||!geometry||library_site_arithmetic::quietLessEqual((deltaTime),(FLT_EPSILON)))return;
    const Mat4& absolute=getAbsoluteTransformation();
    const Vec3 position(absolute.m[12],absolute.m[13],absolute.m[14]);
    if(m_previousPosition.x==0&&m_previousPosition.y==0&&m_previousPosition.z==0)m_previousPosition=position;
    Vec3 velocity;
    Vec3 acceleration=antenna_arithmetic::motion(position,m_previousPosition,m_previousVelocity,deltaTime,velocity);
    m_previousVelocity=velocity;m_previousPosition=position;
    const Mat4& inverse=getInvAbsoluteTransformation();
    const float accelerationZ=antenna_arithmetic::rotate(acceleration,inverse);
    const float velocityZ=antenna_arithmetic::rotate(velocity,inverse);
    __typeof__(m_template) t = m_template;
    antenna_arithmetic::spring(m_swayVelocityX,m_swayAngleX,accelerationZ,velocityZ,t->accelerationFactor,
        t->speedFactor,t->stiffness,t->damping,t->maxSwayAngle[0],deltaTime,false);
    antenna_arithmetic::spring(m_swayVelocityZ,m_swayAngleZ,(acceleration.x),(velocity.x),t->accelerationFactor,
        t->speedFactor,t->stiffness,t->damping,t->maxSwayAngle[1],deltaTime,true);
    float target=antenna_arithmetic::target(m_swayAngleX,m_swayAngleZ),wobble=(0);
    const float x=(velocity.x),y=(velocity.y),z=(velocity.z);
    const float sq=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
    float speed=sqrtf(sq);
    if(((speed)!=(speed))){target=(((float)(target)));speed=(::sqrtf(((float)(sq))));}
    if(((speed)>((.5f)))) {
        float phase=((((speed)*((deltaTime))))+((m_wobblePhase)));
        m_wobblePhase=((float)(phase));
        if(((fabsf((m_wobblePhase)))>((360))))for(;;) {
            const float current=(m_wobblePhase);
            const float sign=((current)>((0)))?(1):((((0))>(current))?(-1):wide(0));
            phase=((current)-(((sign)*((360)))));m_wobblePhase=((float)(phase));
            if(!((fabsf(phase))>((360))))break;
        }
        const float argument=((float)((((.017453292f))*((m_wobblePhase)))));
        target=(((float)(target)));
        wobble=((sinf(argument))*((10)));  
    }
    const float headingArgument=antenna_arithmetic::heading(m_heading,target,wobble,deltaTime);
#else
    void* geometry = m_geometry;                                                      
    if (!m_skeleton || !geometry || deltaTime <= FLT_EPSILON)
        return;

     
     
    const Mat4& absolute = getAbsoluteTransformation();
    Vec3 position;
    position.x = absolute.m[12];
    position.y = absolute.m[13];
    position.z = absolute.m[14];

    if (m_previousPosition.x == 0.0f && m_previousPosition.y == 0.0f
        && m_previousPosition.z == 0.0f)
    {
        m_previousPosition = position;
    }

    const float invDeltaTime = 1.0f / deltaTime;
    Vec3 velocity;
    velocity.x = (position.x - m_previousPosition.x) * invDeltaTime;
    velocity.y = (position.y - m_previousPosition.y) * invDeltaTime;
    velocity.z = (position.z - m_previousPosition.z) * invDeltaTime;

    Vec3 acceleration;                                                                
    acceleration.x = velocity.x - m_previousVelocity.x;
    acceleration.y = velocity.y - m_previousVelocity.y;
    acceleration.z = velocity.z - m_previousVelocity.z;

    m_previousVelocity = velocity;
    m_previousPosition = position;

    const Mat4& inverse = getInvAbsoluteTransformation();                             
    rotateByUpper3x3(acceleration, inverse);
    rotateByUpper3x3(velocity, inverse);

    const AntennaObjectTemplate* const t = m_template;

     
    m_swayVelocityX -= acceleration.z * t->accelerationFactor + velocity.z * t->speedFactor;
    m_swayVelocityX -= t->stiffness * m_swayAngleX;
    m_swayVelocityX -= t->damping * m_swayVelocityX;
    if (std::fabs(m_swayVelocityX) < 0.001f)
        m_swayVelocityX = 0.0f;
    m_swayAngleX += deltaTime * m_swayVelocityX;
    if (std::fabs(m_swayAngleX) < 0.001f)
        m_swayAngleX = 0.0f;
    m_swayAngleX = clampRange(m_swayAngleX, -t->maxSwayAngle[0], t->maxSwayAngle[0]);

     
    m_swayVelocityZ -= acceleration.x * t->accelerationFactor - velocity.x * t->speedFactor;
    m_swayVelocityZ -= t->stiffness * m_swayAngleZ;
    m_swayVelocityZ -= t->damping * m_swayVelocityZ;
    if (std::fabs(m_swayVelocityZ) < 0.001f)
        m_swayVelocityZ = 0.0f;
    m_swayAngleZ += deltaTime * m_swayVelocityZ;
    if (std::fabs(m_swayAngleZ) < 0.001f)
        m_swayAngleZ = 0.0f;
    m_swayAngleZ = clampRange(m_swayAngleZ, -t->maxSwayAngle[1], t->maxSwayAngle[1]);

     
    float target = 0.0f;
    if (std::fabs(m_swayAngleX) > 0.5f || std::fabs(m_swayAngleZ) > 0.5f)
    {
        float leanX = -m_swayAngleZ;
        float leanY = m_swayAngleX;
        normaliseIfNeeded2(leanX, leanY);

         
        float dot = leanY * -1.0f + leanX * 0.0f;
         
         
        dot = clampRange(dot, -1.0f, 1.0f);
        dot = clampRange(dot, -1.0f, 1.0f);

        float degrees = std::acos(dot) * 57.295776f;
        if (leanX < 0.0f)
            degrees = -degrees;
        target = clampRange(degrees, -360.0f, 360.0f);
    }

     
    float wobble = 0.0f;
    const float speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y
                                  + velocity.z * velocity.z);
    if (speed > 0.5f)
    {
        m_wobblePhase += speed * deltaTime;
        while (std::fabs(m_wobblePhase) > 360.0f)
            m_wobblePhase -= signOf(m_wobblePhase) * 360.0f;
        wobble = std::sin(0.017453292f * m_wobblePhase) * 10.0f;
    }

     
    if (target < 0.0f)
        target += 360.0f;
    if (std::fabs(m_heading - target) > 0.0099999998f)
    {
        const float distance = std::fabs(target - m_heading);
        float direction = distance > 180.0f ? -1.0f : 1.0f;       
        if (m_heading > target)
            direction = -direction;
        const float step = (direction * distance + direction * distance) * deltaTime;
        if (std::fabs(step) < distance)
        {
            m_heading += step;
            if (m_heading < 0.0f)
                m_heading += 360.0f;
            else if (m_heading > 360.0f)
                m_heading -= 360.0f;
        }
        else
        {
            m_heading = target;                                   
        }
    }

    const float headingArgument=wobble+m_heading;
#endif
     
     
     
     
     
     
    Mat4 headingRotation = Mat4::getIdentity();
    setRotateYDeg(headingRotation, headingArgument);
    setBoneOverride(m_skeleton, 0, headingRotation);

    Mat4 bendX = Mat4::getIdentity();
    Mat4 bendZ = Mat4::getIdentity();
    Mat4 bend  = Mat4::getIdentity();
    setRotateXDeg(bendX, m_swayAngleX);
    setRotateZDeg(bendZ, m_swayAngleZ);
    bend.rotMult(bendX, bendZ);
    setBoneOverride(m_skeleton, 1, bend);

    m_skeleton->transform(0, -1);
    geometrySetBoneTransforms(geometry, m_skeleton->m_transforms, m_skeleton->m_boneCount);
}

}  
}  
}  
/* RECON: missing 33:13459 _ZThn8_N4dice3hfe5world21AntennaObjectTemplate7releaseEv */
/* RECON: missing 33:21659 _ZThn48_NK4dice3hfe5world21AntennaObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:21680 _ZThn8_N4dice3hfe5world21AntennaObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:22169 _ZThn48_N4dice3hfe5world21AntennaObjectTemplate6getRefEv */
/* RECON: missing 33:24883 dice::hfe::world::AntennaObjectTemplate::addRef */
/* RECON: missing 33:25061 dice::hfe::world::AntennaObjectTemplate::queryImplementation */
/* RECON: missing 33:25089 dice::hfe::world::AntennaObjectTemplate::getRef */
/* RECON: missing 33:27713 _ZThn8_NK4dice3hfe5world21AntennaObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:32507 _ZThn8_N4dice3hfe5world21AntennaObjectTemplate6getRefEv */
/* RECON: missing 33:34857 dice::hfe::world::AntennaObjectTemplate::createObject */
/* RECON: missing 33:38127 _ZThn48_N4dice3hfe5world21AntennaObjectTemplate7releaseEv */
/* RECON: missing 33:42377 _ZThn48_N4dice3hfe5world21AntennaObjectTemplate6addRefEv */
/* RECON: missing 33:42958 _ZThn8_N4dice3hfe5world21AntennaObjectTemplate6addRefEv */
/* RECON: missing 33:47927 dice::hfe::world::AntennaObjectTemplate::getClassID */
/* RECON: missing 33:50288 dice::hfe::world::AntennaObjectTemplate::release */
/* RECON: missing 33:55172 dice::hfe::world::AntennaObjectTemplate::queryInterface */
