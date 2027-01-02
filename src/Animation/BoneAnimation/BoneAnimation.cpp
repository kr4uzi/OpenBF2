/* RECON: partial 33:3169 */ #line 1 "Animation/BoneAnimation/BoneAnimation.cpp"
 
#include <iostream>
#include "BoneAnimation.h" // [CHOSEN, not recovered] existing include supplies class declaration
#include "AnimationSampleArithmetic.h"
#include "AnimationManager.h"
#include "Skeleton.h" // [CHOSEN, not recovered] existing include supplies skeleton declaration
#include <sstream>

#include "../../Core/Debug.h"
#include "../../IO/File/File.h"
#include "../../IO/Stream/IStream.h"

#include <cstring>                     
#include <cmath> // [CHOSEN, not recovered] existing include for math calls
#include <cfloat> // [CHOSEN, not recovered] existing include for candidate tolerance
#include <cstdlib>                     
#include "../../Math/Quat.h" // [CHOSEN, not recovered] existing include supplies quaternion definition
#include "../../Math/Vec3.h" // [CHOSEN, not recovered] existing include supplies vector definition
#include "../../Platform/MsvcRand.h"   
#include "../../Platform/X87Compat.h"


namespace dice {
namespace anim {


 

BoneAnimation::BoneAnimation()
    : m_loaded(false)                      
    , looping(true)                        
    , originalLength(0.0f)                 
    , length(0.0f)                         
     
    , m_blendInTime(0.0f)
    , m_lastTime(-1.0f)                    
    , m_baseBone(-1)
    , m_boneIdToIndex(0)
    , m_jitterChance(0)                    
    , m_jitterAmplitude(0.0f)              
/* RECON: unverified */ {
    m_compressed.frameCount    = 0;        
    m_compressed.boneCount     = 0;        
    m_compressed.precisionBits = 15;       
    m_compressed.boneData      = 0;        
}


 

void BoneAnimation::cleanup()
{
    if (m_boneIdToIndex)
        operator delete[](m_boneIdToIndex);
    if (m_boneIds)
        operator delete[](m_boneIds);

    for (int i = 0; i < m_compressed.boneCount; ++i)
    {
        if (m_compressed.boneData[i].samples)
            operator delete[](m_compressed.boneData[i].samples);
    }
    if (m_compressed.boneData)
        operator delete[](m_compressed.boneData);

    m_memoryUsed = 0;                      
}


 

BoneAnimation::~BoneAnimation()
/* RECON: different 33:36041 33:41788 */ {
    if (m_loaded)
        cleanup();
}


 

void BoneAnimation::setLength(float length_)
{
    length = length_;
    m_invLength = 1.0f / length_;          
}


 
 
 
 
namespace {
 
unsigned char* s_fileBase = 0;
unsigned char* s_cursor   = 0;

template <typename T> T readField()
/* RECON: unverified */ {
    T v;
    memcpy(&v, s_cursor, sizeof(T));
    s_cursor += sizeof(T);
    return v;
}
}  

bool BoneAnimation::reload(const std::string& path)
{
    if (!m_loaded)
        return false;

    cleanup();
    m_loaded = false;
    load(path);                             
    return true;
}


 

static inline bool operator==(const hfe::Vec3& a, const hfe::Vec3& b) // [CHOSEN, not recovered] file local vector comparison inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] equality helper scope inferred
    const float xDifference = static_cast<float>(a.x - b.x); // [CHOSEN, not recovered] first difference rounded through local
    return std::fabs(xDifference) <= FLT_EPSILON // [CHOSEN, not recovered] absolute value form and epsilon inferred
        && fabsf(a.y - b.y) <= FLT_EPSILON // [CHOSEN, not recovered] absolute value form and epsilon inferred
        && fabsf(a.z - b.z) <= FLT_EPSILON; // [CHOSEN, not recovered] absolute value form and epsilon inferred
} // [CHOSEN, not recovered] equality helper scope inferred

static inline bool operator!=(const hfe::Vec3& a, const hfe::Vec3& b) // [CHOSEN, not recovered] file local inequality operator inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] inequality helper scope inferred
    return !(a == b); // [CHOSEN, not recovered] negate inferred equality operator
} // [CHOSEN, not recovered] inequality helper scope inferred

int BoneAnimation::applyOnSkeletonBone(Skeleton& skeleton, int bone, // [CHOSEN, not recovered] parameter names and placement for registers
                                      float time, float weight, int) // [CHOSEN, not recovered] last argument left unnamed
{
    if (!m_loaded) // [CHOSEN, not recovered] early exit spelling inferred
        return 0; // [CHOSEN, not recovered] shared zero return written separately

    if (time != m_lastTime) // [CHOSEN, not recovered] cache update written inline
    {
        const int frameCount = m_compressed.frameCount; // [CHOSEN, not recovered] frame count local inferred
        const bool loops = looping; // [CHOSEN, not recovered] flag cached in local
        m_lastTime = time;
        const float normalized = time * m_invLength; // [CHOSEN, not recovered] phase named for clarity
        const int span = loops ? frameCount : frameCount - 1; // [CHOSEN, not recovered] conditional move expressed as ternary
        m_frameA = -1;
        if (!loops) // [CHOSEN, not recovered] range checks grouped under loop flag
        {
            if (normalized >= 1.0f)
            {
                m_frameFraction = 1.0f;
                m_frameA = span - 1;
                m_frameB = span;
            }
            else if (normalized <= 0.0f) // [CHOSEN, not recovered] lower clamp written as alternative
            {
                m_frameFraction = 0.0f;
                m_frameA = 0;
                m_frameB = 1;
            }
        }
        if (m_frameA == -1)
        {
            float integral; // [CHOSEN, not recovered] integral reused by both calls
            float fraction = modff(normalized, &integral); // [CHOSEN, not recovered] fraction kept in local
            if (fraction < 0.0f)
                fraction += 1.0f; // [CHOSEN, not recovered] unit wrap inferred from phase
            m_frameFraction = modff(fraction * span, &integral); // [CHOSEN, not recovered] pass scaled phase directly
            m_frameA = static_cast<int>(integral); // [CHOSEN, not recovered] conversion expressed as explicit cast
            if (m_frameA >= frameCount) m_frameA = 0; // [CHOSEN, not recovered] wrap written as single statement
            m_frameB = m_frameA + 1;
            if (m_frameB >= frameCount) m_frameB = 0; // [CHOSEN, not recovered] wrap written as single statement
        }
    }
    if (bone > m_maxBoneId) // [CHOSEN, not recovered] bounds check as early exit
        return 0; // [CHOSEN, not recovered] shared zero return written separately

    const int index = m_boneIdToIndex[bone]; // [CHOSEN, not recovered] index widened to local integer
    if (index == 0xFFFF) // [CHOSEN, not recovered] sentinel check as separate exit
        return 0; // [CHOSEN, not recovered] shared zero return written separately
    hfe::Quat a; // [CHOSEN, not recovered] name for first quaternion
    a.w = 1.0f; a.x = 0.0f; a.y = 0.0f; a.z = 0.0f; // [CHOSEN, not recovered] explicit identity stores in listing order
    m_compressed.GetQuat(index, m_frameA, a);
    hfe::Quat b; // [CHOSEN, not recovered] name for second quaternion
    b.w = 1.0f; b.x = 0.0f; b.y = 0.0f; b.z = 0.0f; // [CHOSEN, not recovered] explicit identity stores in listing order
    m_compressed.GetQuat(index, m_frameB, b);
    hfe::Quat rotation; // [CHOSEN, not recovered] name for blended quaternion
    rotation.w = 1.0f; rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f; // [CHOSEN, not recovered] explicit identity stores in listing order
    rotation.slerp(a, b, m_frameFraction);

    hfe::Vec3 ta; // [CHOSEN, not recovered] default constructor supplies zeros
    m_compressed.GetTrans(index, m_frameA, ta);
    hfe::Vec3 tb; // [CHOSEN, not recovered] default constructor supplies zeros
    m_compressed.GetTrans(index, m_frameB, tb);
    if (ta != tb) // [CHOSEN, not recovered] call inferred vector inequality operator
    {
        const float fraction = m_frameFraction; // [CHOSEN, not recovered] read fraction before vector construction
        const float dz = tb.z - ta.z; // [CHOSEN, not recovered] component local and evaluation order inferred
        const float dy = tb.y - ta.y; // [CHOSEN, not recovered] component local and evaluation order inferred
        const float dx = tb.x - ta.x; // [CHOSEN, not recovered] component local and evaluation order inferred
        const hfe::Vec3 position = ta.plus(hfe::Vec3(dx, dy, dz).scaledBy(fraction)); // [CHOSEN, not recovered] compose existing vector operations
        skeleton.setRelativeBoneTransform(bone, rotation, &position, weight);
    }
    else // [CHOSEN, not recovered] shared call written in both arms
        skeleton.setRelativeBoneTransform(bone, rotation, &ta, weight);
    return 0;
}


 

bool BoneAnimation::load(const std::string& path)
/* RECON: different 33:43458 */ {
    if (m_loaded)
        return true;                        

    hfe::io::File file;
    if (!file.open(path, hfe::io::IFileSystem::FILEMODE_READ,
                   static_cast<hfe::io::IFileSystem::FileAccess>(0), 0))
    {
         
        hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/BoneAnimation.cpp", 122, "")
            << "BoneAnimation file " << path << " not found";
        return false;
    }

    hfe::io::IStream* stream = file.getStream();
    const unsigned int size = static_cast<unsigned int>(file.getSize());
    s_fileBase = new unsigned char[size];
    s_cursor   = s_fileBase;
    stream->read(s_cursor, size);           

    if (readField<int>() != 4)
        return false;                       

     
    m_boneCount = readField<unsigned short>();
    m_boneIds   = new unsigned short[m_boneCount];
    m_maxBoneId = 0;
    m_memoryUsed += 2 * m_boneCount;
    m_minBoneId = 4711;                     

    for (int i = 0; i < m_boneCount; ++i)
    {
        const unsigned short id = readField<unsigned short>();
        m_boneIds[i] = id;
        if (m_maxBoneId < id) m_maxBoneId = id;
        if (m_minBoneId > id) m_minBoneId = id;
    }

     
     
     
    m_boneIdToIndex = new unsigned short[m_maxBoneId + 1];
    m_memoryUsed += 2 * m_maxBoneId + 2;
    for (int i = 0; i <= m_maxBoneId; ++i)
        m_boneIdToIndex[i] = 0xFFFF;
    for (int i = 0; i < m_boneCount; ++i)
    {
        if (m_boneIds[i] <= m_maxBoneId)    
            m_boneIdToIndex[m_boneIds[i]] = static_cast<unsigned short>(i);
    }

     
    const int frames = readField<int>();
    const unsigned char flags = readField<unsigned char>();
    m_compressed.frameCount    = static_cast<unsigned short>(frames);           
    m_compressed.boneCount = static_cast<unsigned char>(m_boneCount);       
    m_compressed.precisionBits        = flags;

     
    m_compressed.boneData = new BoneData[m_boneCount];
    m_memoryUsed += 16 * m_boneCount;

    for (int b = 0; b < m_boneCount; ++b)
    {
        const unsigned short sampleCount = readField<unsigned short>();
        m_compressed.boneData[b].samples = new unsigned short[sampleCount];
        m_memoryUsed += 2 * sampleCount;

        unsigned int offset = 0;
        for (int c = 0; c <= 6; ++c)        
        {
            unsigned int count = readField<unsigned short>();
             
             
             
            if (offset + count > sampleCount)
                count = (offset < sampleCount) ? (sampleCount - offset) : 0;

            memcpy(m_compressed.boneData[b].samples + offset, s_cursor, 2 * count);
            s_cursor += 2 * count;
            offset += count;
            if (c <= 5)
                m_compressed.boneData[b].channelEnd[c] = static_cast<unsigned short>(offset);
        }
    }

    if (s_fileBase)
        operator delete[](s_fileBase);

     
     
     
    originalLength = static_cast<float>(m_compressed.frameCount) / 24.0f;
    if (length == 0.0f)
    {
        length = originalLength;
        m_invLength = 1.0f / originalLength;
    }

    m_loaded = true;                        
    return true;
}

 
void BoneAnimation::applyOnSkeleton(Skeleton&  , float, float, int) /* RECON: different 33:15408 */ { }

void BoneAnimation::updateFrameCache(float time)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
     
    sample_arithmetic::frames(time,m_invLength,m_compressed.frameCount,looping,
                              m_lastTime,m_frameA,m_frameFraction,m_frameB);
#else
    if (time == m_lastTime)
        return;

    const int frameCount = m_compressed.frameCount;
    const bool loops = looping;
    m_lastTime = time;
    const float normalised = time * m_invLength;
    int span = frameCount;
    m_frameA = -1;
    if (!loops)
    {
        span = frameCount - 1;
        if (normalised < 1.0f)
        {
            if (normalised <= 0.0f)
            {
                m_frameFraction = 0.0f;
                m_frameA = 0;
                m_frameB = 1;
            }
        }
        else
        {
            m_frameFraction = 1.0f;
            m_frameA = frameCount - 2;
            m_frameB = frameCount - 1;
        }
    }
    if (m_frameA == -1)
    {
        float integral;
        float fraction = modff(normalised, &integral);
        if (fraction < 0.0f)
            fraction = fraction + 1.0f;
        const float scaled = fraction * static_cast<float>(span);
        m_frameFraction = modff(scaled, &integral);
        m_frameA = static_cast<int>(integral);                     
        if (m_frameA >= frameCount)
            m_frameA = 0;
        m_frameB = m_frameA + 1;
        if (m_frameB >= frameCount)
            m_frameB = 0;
    }
#endif
}


 
bool BoneAnimation::getBonePose(int bone, float time, hfe::Quat& rotation, hfe::Vec3& position)
/* RECON: different 33:15304 */ {
#if DEDICATED && !defined(_MSC_VER)
    time=sample_arithmetic::load(time);  
#endif
    if (!m_loaded)
        return false;
    updateFrameCache(time);
    if (bone > m_maxBoneId || m_boneIdToIndex[bone] == 0xFFFF)
        return false;

    const int index = m_boneIdToIndex[bone];
    hfe::Quat a = {0.0f, 0.0f, 0.0f, 1.0f};
    hfe::Quat b = {0.0f, 0.0f, 0.0f, 1.0f};
    m_compressed.GetQuat(index, m_frameA, a);
    m_compressed.GetQuat(index, m_frameB, b);
    rotation.slerp(a, b, m_frameFraction);

    hfe::Vec3 ta(0.0f, 0.0f, 0.0f);
    hfe::Vec3 tb(0.0f, 0.0f, 0.0f);
    m_compressed.GetTrans(index, m_frameA, ta);
    m_compressed.GetTrans(index, m_frameB, tb);
    const float fraction = m_frameFraction;
#if DEDICATED && !defined(_MSC_VER)
    sample_arithmetic::interpolate(position,ta,tb,fraction);
#else
    position = ta;
    position.x = ta.x + (tb.x - ta.x) * fraction;
    position.y = position.y + (tb.y - ta.y) * fraction;
    position.z = position.z + (tb.z - ta.z) * fraction;
#endif
    return true;
}

 
 

void BoneAnimation::getValue(int bone, float time, hfe::Quat& rotation, hfe::Vec3& position,
                             float jitter)
/* RECON: different 33:21084 */ {
#if DEDICATED && !defined(_MSC_VER)
    time=sample_arithmetic::load(time);  
#endif
    if (!m_loaded)
        return;
    updateFrameCache(time);

    if (bone > m_maxBoneId || m_boneIdToIndex[bone] == 0xFFFF)
    {
        rotation.w = 1.0f;
        rotation.x = 0.0f;
        rotation.y = 0.0f;
        rotation.z = 0.0f;
        position.x = 0.0f;
        position.y = 0.0f;
        position.z = 0.0f;
        return;
    }
    const int index = m_boneIdToIndex[bone];

    hfe::Quat a;
    a.x = 0.0f; a.y = 0.0f; a.z = 0.0f; a.w = 1.0f;
    hfe::Quat b;
    b.x = 0.0f; b.y = 0.0f; b.z = 0.0f; b.w = 1.0f;
    m_compressed.GetQuat(index, m_frameA, a);
    m_compressed.GetQuat(index, m_frameB, b);
    rotation.slerp(a, b, m_frameFraction);

    hfe::Vec3 ta;
    ta.x = 0.0f; ta.y = 0.0f; ta.z = 0.0f;
    hfe::Vec3 tb;
    tb.x = 0.0f; tb.y = 0.0f; tb.z = 0.0f;
    m_compressed.GetTrans(index, m_frameA, ta);
    m_compressed.GetTrans(index, m_frameB, tb);

#if DEDICATED && !defined(_MSC_VER)
    const bool same=sample_arithmetic::same(ta,tb);
#else
    const bool same = fabsf(ta.x - tb.x) <= FLT_EPSILON
                   && fabsf(ta.y - tb.y) <= FLT_EPSILON
                   && fabsf(ta.z - tb.z) <= FLT_EPSILON;
#endif
    if (!same)
    {
        const float fraction = m_frameFraction;
#if DEDICATED && !defined(_MSC_VER)
        sample_arithmetic::interpolate(position,ta,tb,fraction);
#else
        position.x = ta.x + (tb.x - ta.x) * fraction;
        position.y = ta.y + (tb.y - ta.y) * fraction;
        position.z = ta.z + (tb.z - ta.z) * fraction;
#endif
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
        position.x=sample_arithmetic::load(ta.x);
        position.y=sample_arithmetic::load(ta.y);
        position.z=sample_arithmetic::load(ta.z);
#else
        position.x = ta.x;
        position.y = ta.y;
        position.z = ta.z;
#endif
    }

    if (bone == 0 && m_jitterChance != 0 && bf2crt::rand() % 10 < m_jitterChance)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float amplitudeX=sample_arithmetic::amplitude(jitter,m_jitterAmplitude);  
        const int xDraw=bf2crt::rand();
        position.x=sample_arithmetic::jitter(position.x,amplitudeX,xDraw,false);
        const float amplitudeY=sample_arithmetic::amplitude(jitter,m_jitterAmplitude);  
        const int yDraw=bf2crt::rand();
        position.y=sample_arithmetic::jitter(position.y,amplitudeY,yDraw,true);
#else
        const float amplitudeX = jitter * m_jitterAmplitude;
        position.x = amplitudeX * static_cast<float>(bf2crt::rand() % 256 - 128) * 0.00390625f + position.x;
        const float amplitudeY = jitter * m_jitterAmplitude;
        position.y = 0.00390625f * (static_cast<float>(bf2crt::rand() % 256 - 128) * amplitudeY) + position.y;
#endif
    }
}

static int stub_12(int*) /* RECON: stub 33:41788 */ { int a[40]; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
void BoneAnimation::makeScript(hfe::io::IStream* stream)
{
    std::ostringstream output;
    output << "animationSystem.createAnimation " << animationManager->getName(this) << std::endl;
    if (!looping) output << "animationManager.looping 0" << std::endl;
    if (m_baseBone >= 0)
        output << "animationManager.ignoreMotherOrientation " << m_baseBone << std::endl;
    if (static_cast<float>(m_jitterChance) > 0.0f)
    {
        output << "animationManager.noiceFreq " << m_jitterChance << std::endl;
        output << "animationManager.noiceAmplitude " << m_jitterAmplitude << std::endl;
    }
    if (originalLength != length) output << "animationManager.length " << length << std::endl;
    if (m_blendInTime != 0.0f) output << "animationManager.fadeInTime " << m_blendInTime << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

}  
}  
/* RECON: missing 33:13846 dice::anim::Skeleton::setRelativeBoneTransform */
