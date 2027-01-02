/* RECON: partial 33:3258 */ #line 1 "Animation/BoneAnimation/Skeleton.cpp"
 
 


#include <cctype>         
#include <cmath>         
#include <cfloat>        
#include <cstdio>
#include <cstdlib>
#include <string>
#include <new>           

#include "Skeleton.h"
#include "IkProjectionArithmetic.h"
#include "BoneTickArithmetic.h"
#include "BoneManager.h"     
#include "BoneAnimation.h"
#include "Ik2bSolver/Ik2bSolver.h"

#include "../../Core/Debug.h"
#include "../../IO/File/File.h"           
#include "../../IO/Stream/IStream.h"      
#include "../../Math/Quat.h"              
#include "../../Math/Vec3.h"              
#include "../../Platform/X87Compat.h"
#include "../../Physics/GeomUtil.h"        
#include "../../Core/SmartItf.h"
#include "../../GeomMisc/DebugRenderer.h"
#include "../../Game/Utility/Vars.h"

namespace dice {
namespace anim {

namespace {
 
 
template<class T>
inline std::size_t skeletonArrayPrefix()
/* RECON: unverified */ {
    return __alignof__(T) > sizeof(int) ? __alignof__(T) : sizeof(int);
}

template<class T>
T* newSkeletonArray(int count)
/* RECON: unverified */ {
    unsigned char* block = static_cast<unsigned char*>(
        operator new[](sizeof(T) * count + skeletonArrayPrefix<T>()));
    unsigned char* first = block + skeletonArrayPrefix<T>();
    *reinterpret_cast<int*>(first - sizeof(int)) = count;
    T* values = reinterpret_cast<T*>(first);
     
    for (int i = 0; i < count; ++i)
        new (static_cast<void*>(&values[i])) T();
    return values;
}

template<class T>
void deleteSkeletonArray(T* values)
/* RECON: unverified */ {
    unsigned char* first = reinterpret_cast<unsigned char*>(values);
    const int count = *reinterpret_cast<const int*>(first - sizeof(int));
    for (int i = count - 1; i >= 0; --i)
        values[i].~T();
    operator delete[](first - skeletonArrayPrefix<T>());
}




#if defined(_WIN64) || defined(__LP64__)


#else


#endif
}


 

void Skeleton::initMemory()
{
}

void Skeleton::closeMemory()
{
}

 
void Skeleton::addHitPoint(int, const hfe::Vec3&)
{
}

 
void Skeleton::debugDrawBlendInfo()
{
}

namespace {
 
 
 
void skeletonDebugGeometryName(void* geometry, const std::string& name)
/* RECON: unverified */ {
    typedef void (*SetName)(void*, const std::string&);
    SetName const* table = *static_cast<SetName const* const*>(geometry);
#if defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS)
     
    table[0x68 / 4](geometry, name);
#else
    table[0x6C / 4](geometry, name);
#endif
}

void skeletonDebugGeometryColour(void* geometry, const hfe::Vec4& colour)
/* RECON: unverified */ {
    typedef void (*SetColour)(void*, const hfe::Vec4&);
    SetColour const* table = *static_cast<SetColour const* const*>(geometry);
#if defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS)
     
    table[0xF8 / 4](geometry, colour);
#else
    table[0xFC / 4](geometry, colour);
#endif
}

 
hfe::Vec3 skeletonDebugRotate(const hfe::Mat4& transform, const float* vector)
/* RECON: unverified */ {
    return hfe::Vec3(transform.m[0] * vector[0] + transform.m[4] * vector[1] + transform.m[8] * vector[2],
                     transform.m[1] * vector[0] + transform.m[5] * vector[1] + transform.m[9] * vector[2],
                     vector[0] * transform.m[2] + vector[1] * transform.m[6] + vector[2] * transform.m[10]);
}

hfe::Mat4 skeletonDebugBasis(const hfe::Vec3& direction, const hfe::Vec3& position)
/* RECON: unverified */ {
    hfe::Mat4 basis = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    hfe::Vec3 x(1.0f, 0.0f, 0.0f), y(0.0f, 1.0f, 0.0f), z = direction;
    y.makeOrthonormalBasis(z, x);
    basis.m[0] = x.x; basis.m[1] = x.y; basis.m[2] = x.z;
    basis.m[4] = y.x; basis.m[5] = y.y; basis.m[6] = y.z;
    basis.m[8] = z.x; basis.m[9] = z.y; basis.m[10] = z.z;
    basis.m[12] = position.x; basis.m[13] = position.y; basis.m[14] = position.z;
    return basis;
}
}

 
Skeleton& Skeleton::operator=(Skeleton& other)
/* RECON: different 33:28655 */ {
    if (this == &other)
        return *this;

    m_boneCount = other.m_boneCount;

     
    if (m_bones)
    {
        deleteSkeletonArray(m_bones);
    }
    m_bones = 0;

    if (m_transforms)
        operator delete[](m_transforms);
    m_transforms = 0;

     
    const int count = other.m_boneCount;
    m_bones = newSkeletonArray<Bone>(count);

     
    m_boneTemplates = other.m_boneTemplates;

     
    m_transforms = static_cast<hfe::Mat4*>(operator new[](count * 64));
    for (int i = 0; i < count; ++i)
    {
        hfe::Mat4& t = m_transforms[i];
        for (int k = 0; k < 16; ++k)
            t.m[k] = 0.0f;
        t.m[0] = 1.0f; t.m[5] = 1.0f; t.m[10] = 1.0f; t.m[15] = 1.0f;
    }
     
    for (int i = 0; i < count; ++i)
    {
        hfe::Mat4& t = m_transforms[i];
        t.m[0]  = 1.0f; t.m[1]  = 0.0f; t.m[2]  = 0.0f; t.m[3]  = 0.0f;
        t.m[4]  = 0.0f; t.m[5]  = 1.0f; t.m[6]  = 0.0f; t.m[7]  = 0.0f;
        t.m[8]  = 0.0f; t.m[9]  = 0.0f; t.m[10] = 1.0f; t.m[11] = 0.0f;
        t.m[12] = 0.0f; t.m[13] = 0.0f; t.m[14] = 0.0f; t.m[15] = 1.0f;
    }

     
    for (int i = 0; i < count; ++i)
    {
        Bone& dst = m_bones[i];
        const Bone& src = other.m_bones[i];
        for (int k = 0; k < 16; ++k)
            dst.m_transform.m[k] = src.m_transform.m[k];
        dst.m_override = src.m_override;          
        dst.m_ikHandleIndex  = src.m_ikHandleIndex;
        dst.m_transformEnabled = src.m_transformEnabled;
    }

    m_vector24 = other.m_vector24;
    return *this;
}

 
static inline hfe::Vec3 vec3Difference(const hfe::Vec3& a, const hfe::Vec3& b)
/* RECON: unverified */ {
    return hfe::Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline void vec3Add(hfe::Vec3& self, const hfe::Vec3& rhs) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    self.x += rhs.x;
    self.y += rhs.y;
    self.z += rhs.z;
}

static inline void vec3Assign(float* values, float x, float y, float z)
/* RECON: unverified */ {
    values[0] = x;
    values[1] = y;
    values[2] = z;
}

void Skeleton::setRelativeBoneTransform(int boneIndex, const hfe::Quat& rotation,
                                        const hfe::Vec3* position, float weight)
/* RECON: different 33:13846 */ {
    hfe::Mat4& transform = m_bones[boneIndex].m_transform;
    hfe::Vec3& translation = *reinterpret_cast<hfe::Vec3*>(&transform.m[12]);
    const hfe::Vec3 previous(transform.m[12], transform.m[13], transform.m[14]);

    if (weight >= 1.0f)
    {
        rotation.toMat(transform);
        if (position)
            translation.set(position->x, position->y, position->z);
        else
            translation.set(previous.x, previous.y, previous.z);
    }
    else
    {
        hfe::Quat current;
        current.x = 0.0f;
        current.y = 0.0f;
        current.z = 0.0f;
        current.fromMat(transform);
        hfe::Quat blended;
        blended.x = 0.0f;
        blended.y = 0.0f;
        blended.z = 0.0f;
        blended.w = 1.0f;
        blended.slerp(current, rotation, weight);
        blended.toMat(transform);
        if (position)
        {
            translation.set(previous.x, previous.y, previous.z);
            vec3Add(translation,
                    hfe::vec3Scaled(vec3Difference(*position, translation), weight));
        }
        else
            translation.set(previous.x, previous.y, previous.z);
    }
}



void Skeleton::setSkeletonCollisionBone(short nameId, int material, const hfe::Vec3& offset,
                                         float radius, float length)
{
    const int boneIndex = getBoneIndex(nameId);
    if (boneIndex < 0 || m_boneTemplates[boneIndex].m_parentIndex < 0)
    {
        hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/Skeleton.cpp", 462, "")
            << "setSkeletonCollisionBone, bone not found.";
        return;
    }

    BoneTemplate& bone = m_boneTemplates[boneIndex];
    vec3Assign(&bone.m_collisionOffset.x, offset.x, offset.y, offset.z);
    bone.m_float18 = length;
    bone.m_float1C = radius;
    bone.m_dword20 = material;
    m_vector24.push_back(boneIndex);
}


void Skeleton::setSkeletonCollisionBone(const std::string& name, int material,
                                         const hfe::Vec3& offset, float radius, float length)
/* RECON: different 33:22531 */ {
    const short nameId = static_cast<short>(
        BoneManager::getInstance().getBoneNameIndex(name));
    setSkeletonCollisionBone(nameId, material, offset, radius, length);
}



Skeleton::Skeleton()
    : m_float00(1.0f)
    , m_bones(0)
    , m_boneTemplates(0)
    , m_hasLoadedArrays(false)
    , m_transforms(0)
    , m_byte3C(false)
{
}

 

Skeleton::Skeleton(const std::string& name, bool* loaded, hfe::io::IStream* stream)
    : m_float00(1.0f)
    , m_bones(0)
    , m_boneTemplates(0)
    , m_hasLoadedArrays(false)
    , m_transforms(0)
    , m_byte3C(false)
/* RECON: different 33:12299 33:63655 */ {

    hfe::io::File file;
    *loaded = false;

    if (!stream)
    {
        if (!file.open(name, hfe::io::IFileSystem::FileMode(2),
                       hfe::io::IFileSystem::FileAccess(0), 0))
            return;                                   
        stream = file.getStream();
    }

    int version = 0;
    stream->read(&version, 4);
    if (version != 2)                                 
        return;

    int boneCount = 0;
    stream->read(&boneCount, 4);
    m_boneCount = boneCount;

     
    m_bones = newSkeletonArray<Bone>(boneCount);
    m_boneTemplates = newSkeletonArray<BoneTemplate>(boneCount);
    m_hasLoadedArrays = true;

     
    m_transforms = static_cast<hfe::Mat4*>(operator new[](boneCount * 64));
    for (int i = 0; i < boneCount; ++i)
    {
        hfe::Mat4& t = m_transforms[i];
        for (int k = 0; k < 16; ++k)
            t.m[k] = 0.0f;
        t.m[0] = 1.0f; t.m[5] = 1.0f; t.m[10] = 1.0f; t.m[15] = 1.0f;
    }
    for (int i = 0; i < boneCount; ++i)
    {
        hfe::Mat4& t = m_transforms[i];
        t.m[0]  = 1.0f; t.m[1]  = 0.0f; t.m[2]  = 0.0f; t.m[3]  = 0.0f;
        t.m[4]  = 0.0f; t.m[5]  = 1.0f; t.m[6]  = 0.0f; t.m[7]  = 0.0f;
        t.m[8]  = 0.0f; t.m[9]  = 0.0f; t.m[10] = 1.0f; t.m[11] = 0.0f;
        t.m[12] = 0.0f; t.m[13] = 0.0f; t.m[14] = 0.0f; t.m[15] = 1.0f;
    }

     
    for (int i = 0; i < boneCount; ++i)
    {
        unsigned short nameLength = 0;
        stream->read(&nameLength, 2);

         
         
         
        char nameBuffer[256];
        const unsigned int toRead = nameLength < sizeof(nameBuffer) - 1
                                        ? nameLength : sizeof(nameBuffer) - 1;
        stream->read(nameBuffer, toRead);
        if (toRead < nameLength)
            stream->skip(nameLength - toRead);        
        nameBuffer[toRead] = '\0';

         
        for (int t = static_cast<int>(toRead) - 1; t >= 0 && nameBuffer[t] == ' '; --t)
            nameBuffer[t] = '\0';
        for (char* c = nameBuffer; *c; ++c)
            *c = static_cast<char>(tolower(static_cast<unsigned char>(*c)));

        m_boneTemplates[i].m_index = i;
         
        m_boneTemplates[i].m_nameId = static_cast<short>(
            BoneManager::getInstance().addBoneName(std::string(nameBuffer)));

        unsigned short parent = 0;
        stream->read(&parent, 2);
        m_boneTemplates[i].m_parentIndex = static_cast<short>(parent);    

         
        if (std::string(nameBuffer).find("mesh") != std::string::npos)
        {
            hfe::Mat4& t = m_bones[i].m_transform;
            t.m[0]  = 1.0f; t.m[1]  = 0.0f; t.m[2]  = 0.0f; t.m[3]  = 0.0f;
            t.m[4]  = 0.0f; t.m[5]  = 1.0f; t.m[6]  = 0.0f; t.m[7]  = 0.0f;
            t.m[8]  = 0.0f; t.m[9]  = 0.0f; t.m[10] = 1.0f; t.m[11] = 0.0f;
            t.m[12] = 0.0f; t.m[13] = 0.0f; t.m[14] = 0.0f; t.m[15] = 1.0f;
            stream->skip(28);                         
            continue;
        }

        hfe::Quat q;
        q.x = 0.0f; q.y = 0.0f; q.z = 0.0f; q.w = 1.0f;
        stream->read(&q.x, 12);                       
        if (fabsf(q.x) < 0.001f) q.x = 0.0f;          
        if (fabsf(q.y) < 0.001f) q.y = 0.0f;
        if (fabsf(q.z) < 0.001f) q.z = 0.0f;
        stream->read(&q.w, 4);
        if (fabsf(q.w) < 0.001f) q.w = 0.0f;

        float pos[3] = { 0.0f, 0.0f, 0.0f };
        stream->read(pos, 12);
        if (fabsf(pos[0]) < 0.001f) pos[0] = 0.0f;
        if (fabsf(pos[1]) < 0.001f) pos[1] = 0.0f;
        if (fabsf(pos[2]) < 0.001f) pos[2] = 0.0f;

         
        q.toMat(m_bones[i].m_transform);
        m_bones[i].m_transform.m[12] = pos[0];
        m_bones[i].m_transform.m[13] = pos[1];
        m_bones[i].m_transform.m[14] = pos[2];
    }

     
    for (int i = 0; i < boneCount; ++i)
    {
        int depth = 0;
        for (short p = m_boneTemplates[i].m_parentIndex; p != -1;
             p = m_boneTemplates[p].m_parentIndex)
            ++depth;
        m_boneTemplates[i].m_depth = depth;
    }

    transform(0, -1);
    *loaded = true;
}


 

Skeleton::~Skeleton()
/* RECON: different 33:19936 33:58600 */ {
    if (m_hasLoadedArrays)
    {
        if (m_boneTemplates)
        {
            deleteSkeletonArray(m_boneTemplates);
        }
    }

    if (m_transforms)
        operator delete[](m_transforms);

    if (m_bones)
    {
        deleteSkeletonArray(m_bones);
    }
}

 
 
 
 
short Skeleton::getBoneIndex(short nameId) const
/* RECON: different 33:43972 */ {
    short index = 0;
    for (int i = 0; i < m_boneCount; ++i, ++index)
    {
        if (m_boneTemplates[i].m_nameId == nameId)
            return index;
    }
    return -1;
}


 


Skeleton::BoneTemplate::BoneTemplate()
    : m_index(-1)
    , m_nameId(-1)
    , m_parentIndex(-1)
/* RECON: different 33:45225 33:49539 */ {
    m_collisionOffset.x = 0.0f;        
    m_collisionOffset.y = 0.0f;
    m_collisionOffset.z = 0.0f;
    m_float18 = 1.0f;
    m_float1C = -1.0f;
     
}


 
 
 

Skeleton::Bone::Bone()
{
    MatrixRow* rows = new (m_transform.m) MatrixRow[4];

    m_override = 0;
    m_ikHandleIndex = -1;
    m_transformEnabled = true;

    rows[0].set(1.0f, 0.0f, 0.0f, 0.0f);
    rows[1].set(0.0f, 1.0f, 0.0f, 0.0f);
    rows[2].set(0.0f, 0.0f, 1.0f, 0.0f);
    rows[3].set(0.0f, 0.0f, 0.0f, 1.0f);
}


 
 
 
 

Skeleton::Bone::~Bone()
{
    operator delete(m_override);
}

void Skeleton::debugDraw(const hfe::Mat4& transformation) const
/* RECON: different 33:28107 */ {
    hfe::geom::IDebugRenderer* renderer = static_cast<hfe::geom::IDebugRenderer*>(
        hfe::classManager->getSingleton(std::string("DebugRenderer")));
    for (int i = 0; i < m_boneCount; ++i)
    {
        const int parent = m_boneTemplates[i].m_parentIndex;
        hfe::Vec3 start(0.0f, 0.0f, 0.0f);
        if (parent == -1)
            start = hfe::Vec3(transformation.m[12], transformation.m[13], transformation.m[14]);
        else
        {
            const hfe::Mat4& transform = parent < 0 ? hfe::Mat4::getIdentity() : m_transforms[parent];
            start = skeletonDebugRotate(transformation, transform.m + 12);
            start.x += transformation.m[12];
            start.y += transformation.m[13];
            start.z += transformation.m[14];
        }
        const hfe::Mat4& transform = i < 0 ? hfe::Mat4::getIdentity() : m_transforms[i];
        hfe::Vec3 end = skeletonDebugRotate(transformation, transform.m + 12);
        end.x += transformation.m[12]; end.y += transformation.m[13]; end.z += transformation.m[14];
        const hfe::Vec3 delta(end.x - start.x, end.y - start.y, end.z - start.z);
        hfe::Mat4 cylinder = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
        cylinder.scale(hfe::Vec3(0.005f, 0.005f,
            sqrtf(delta.z * delta.z + delta.y * delta.y + delta.x * delta.x)));
        const hfe::Vec3 midpoint(delta.x * 0.5f + start.x, delta.y * 0.5f + start.y, delta.z * 0.5f + start.z);
        const hfe::Mat4 basis = skeletonDebugBasis(delta, midpoint);
        const hfe::Mat4 scaled = cylinder;
        cylinder.mult(scaled, basis);
        renderer->queueGeometry(81016u, cylinder, std::string(""));
        hfe::IBase* geometry = static_cast<hfe::IBase*>(renderer->acquireGeometry(81016u));
        void* colour = geometry->queryInterface(80007u);
        if (colour) skeletonDebugGeometryColour(colour, hfe::Vec4(0.0f, 0.0f, 1.0f, 1.0f));
        if (parent != -1)
        {
            const int axes[3] = {2, 1, 0};
            const float lengths[3] = {0.1f, 2.0f, 0.2f};
            for (int axis = 0; axis < 3; ++axis)
            {
                if (axis == 1) continue;
                const hfe::Mat4& parentTransform = parent < 0 ? hfe::Mat4::getIdentity() : m_transforms[parent];
                const hfe::Vec3 direction = skeletonDebugRotate(transformation, parentTransform.m + axes[axis] * 4);
                hfe::Mat4 axisCylinder = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
                axisCylinder.scale(hfe::Vec3(0.002f, 0.002f, lengths[axis]));
                const hfe::Vec3 position(direction.x * lengths[axis] * 0.5f + start.x,
                    direction.y * lengths[axis] * 0.5f + start.y, direction.z * lengths[axis] * 0.5f + start.z);
                const hfe::Mat4 axisBasis = skeletonDebugBasis(direction, position);
                const hfe::Mat4 axisScaled = axisCylinder;
                axisCylinder.mult(axisScaled, axisBasis);
                renderer->queueGeometry(81016u, axisCylinder, std::string(""));
                geometry = static_cast<hfe::IBase*>(renderer->acquireGeometry(81016u));
                colour = geometry->queryInterface(80007u);
                if (colour) skeletonDebugGeometryColour(colour, hfe::Vec4(1.0f, 1.0f, 1.0f, 1.0f));
            }
        }
    }
}

void Skeleton::debugDrawCollisionBones(const hfe::Mat4& transformation) const
/* RECON: different 33:15536 */ {
    hfe::geom::IDebugRenderer* renderer = static_cast<hfe::geom::IDebugRenderer*>(
        hfe::classManager->getSingleton(std::string("DebugRenderer")));
    skeletonDebugGeometryName(renderer->acquireGeometry(81010u), std::string(""));
    skeletonDebugGeometryName(renderer->acquireGeometry(81016u), std::string(""));
    hfe::Vars::getFloat("cskel-len", 0.0f);
    hfe::Vars::getFloat("cskel-rad", -1.0f);
    hfe::Vars::getFloat("cskel-ofsx", 0.0f);
    hfe::Vars::getFloat("cskel-ofsy", 0.0f);
    hfe::Vars::getFloat("cskel-ofsz", 0.0f);
    const int requested = *hfe::Vars::getInt("cskel-bone", -1);
    const int selected = requested < static_cast<int>(m_vector24.size()) ? requested : -1;
    for (unsigned int i = selected >= 0 ? static_cast<unsigned int>(selected) : 0; i < m_vector24.size(); ++i)
    {
        hfe::Mat4 boneTransform = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
        const int bone = m_vector24[i];
        const BoneTemplate& metadata = m_boneTemplates[bone];
        getCollisionBoneTransform(&boneTransform, transformation, bone, m_bones[bone]);
        const float radius = metadata.m_float1C;
        const float length = std::fabs(metadata.m_float18);
        hfe::Mat4 cylinder = hfe::Mat4::getIdentity();
        cylinder.m[14] = 0.5f;
        cylinder.scale(hfe::Vec3(radius, radius, length));
        const hfe::Mat4 scaled = cylinder;
        cylinder.mult(scaled, boneTransform);
        renderer->queueGeometry(81016u, cylinder, std::string(""));
        hfe::Vec3 direction(cylinder.m[8], cylinder.m[9], cylinder.m[10]);
        const float squared = direction.z * direction.z + direction.x * direction.x + direction.y * direction.y;
        if (FLT_EPSILON <= std::fabs(squared - 1.0f))
        {
            if (FLT_EPSILON <= std::fabs(squared))
            {
                const float inverse = 1.0f / sqrtf(squared);
                direction.x *= inverse; direction.y *= inverse; direction.z *= inverse;
            }
            else direction = hfe::Vec3(0.0f, 0.0f, 0.0f);
        }
        hfe::Mat4 sphere = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
        sphere.scale(hfe::Vec3(radius, radius, radius));
        const hfe::Vec3 half(length * direction.x * 0.5f, length * direction.y * 0.5f,
                                length * direction.z * 0.5f);
        const hfe::Vec3 start(cylinder.m[12] - half.x, cylinder.m[13] - half.y, cylinder.m[14] - half.z);
        sphere.m[12] += start.x; sphere.m[13] += start.y; sphere.m[14] += start.z;
        renderer->queueGeometry(81010u, sphere, std::string(""));
        sphere.m[12] += length * direction.x;
        sphere.m[13] += length * direction.y;
        sphere.m[14] += length * direction.z;
        renderer->queueGeometry(81010u, sphere, std::string(""));
        if (selected >= 0) break;
    }
}


 

static inline float clampRayDot(float value, float lower, float upper) // [CHOSEN, not recovered] inferred clamp name and value arguments
/* RECON: unverified */ { // [CHOSEN, not recovered] begin inferred clamp helper
    return value < lower ? lower : (value > upper ? upper : value); // [CHOSEN, not recovered] conditional form for both bounds
} // [CHOSEN, not recovered] end inferred clamp helper

bool Skeleton::checkRayVsSkeleton(hfe::Vec3* hitPosition, hfe::Vec3* hitNormal, // [CHOSEN, not recovered] output names and existing function placement
                                  int* hitPart, int* hitBone, float* fraction, // [CHOSEN, not recovered] parameter names retained from reconstruction
                                  const hfe::Vec3& start, const hfe::Vec3& end, // [CHOSEN, not recovered] ray endpoint names retained
                                  const hfe::Mat4& transformation) // [CHOSEN, not recovered] matrix parameter name retained
/* RECON: different 33:53649 */ {
    hfe::Vec3 hitPoints[2]; // [CHOSEN, not recovered] array name and default construction
    float hitTimes[2]; // [CHOSEN, not recovered] array name and declaration position

    for (unsigned int i = 0; i < m_vector24.size(); ++i) // [CHOSEN, not recovered] loop name and increment form
    {
        hfe::Mat4 boneTransform; // [CHOSEN, not recovered] matrix name and loop scope
        hfe::Vec4* rows = new (boneTransform.m) hfe::Vec4[4]; // [CHOSEN, not recovered] row construction follows transform
        rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; // [CHOSEN, not recovered] chained initialization follows transform

        const int boneIndex = m_vector24[i]; // [CHOSEN, not recovered] index name and const qualification
        const Bone& bone = m_bones[boneIndex]; // [CHOSEN, not recovered] bone reference before template lookup
        const BoneTemplate& collisionTemplate = m_boneTemplates[boneIndex]; // [CHOSEN, not recovered] reference form and local name
        getCollisionBoneTransform(&boneTransform, transformation, boneIndex, bone); // [CHOSEN, not recovered] retained transform and index names

        const hfe::Vec3& axis = *reinterpret_cast<const hfe::Vec3*>(&boneTransform.m[8]); // [CHOSEN, not recovered] vector view of third matrix row
        const float radius = collisionTemplate.m_float1C; // [CHOSEN, not recovered] radius named before vector arithmetic
        const float capsuleLength = fabsf(collisionTemplate.m_float18); // [CHOSEN, not recovered] length name and separate magnitude
        const hfe::Vec3 capsuleAxis(axis.x * capsuleLength, axis.y * capsuleLength, axis.z * capsuleLength); // [CHOSEN, not recovered] component constructor for capsule direction
        const float* from = &start.x; // [CHOSEN, not recovered] coordinate pointer for grouped ray loads
        const float* to = &end.x; // [CHOSEN, not recovered] coordinate pointer for grouped ray loads
        const int intersectionCount = hfe::world::getIntersectionOfCapsAndEdgeNew( // [CHOSEN, not recovered] result name and scope
            start, hfe::Vec3(to[0] - from[0], to[1] - from[1], to[2] - from[2]), // [CHOSEN, not recovered] constructor and indexing for ray difference
            boneTransform.getTranslation(), capsuleAxis, radius, // [CHOSEN, not recovered] translation accessor and capsule names
            hitTimes, hitPoints); // [CHOSEN, not recovered] array names follow existing reconstruction

        if (intersectionCount > 0) // [CHOSEN, not recovered] nested success branch inside loop
        {
            int selected = 0; // [CHOSEN, not recovered] local name follows reconstruction
            if (intersectionCount == 2) // [CHOSEN, not recovered] test separated from index initialization
                selected = hitTimes[0] < hitTimes[1] ? 0 : 1; // [CHOSEN, not recovered] ternary for strict time comparison

            if (hitPosition) // [CHOSEN, not recovered] retained position output name
                hitPosition->set(&hitPoints[selected].x); // [CHOSEN, not recovered] setter groups three component loads

            if (hitNormal) // [CHOSEN, not recovered] retained normal output name
            {
                const hfe::Vec3& point = hitPoints[selected]; // [CHOSEN, not recovered] local reference for indexed point
                const hfe::Vec3& origin = boneTransform.getTranslation(); // [CHOSEN, not recovered] translation accessor and reference name
                const float dz = point.z - origin.z; // [CHOSEN, not recovered] component name and subtraction order
                const float dx = point.x - origin.x; // [CHOSEN, not recovered] component name and subtraction order
                const float dy = point.y - origin.y; // [CHOSEN, not recovered] component name and subtraction order
                const hfe::Vec3& right = *reinterpret_cast<const hfe::Vec3*>(&boneTransform.m[0]); // [CHOSEN, not recovered] first row vector view and name
                const hfe::Vec3& up = *reinterpret_cast<const hfe::Vec3*>(&boneTransform.m[4]); // [CHOSEN, not recovered] second row vector view and name
                const hfe::Vec3& normal = hfe::vec3Sum( // [CHOSEN, not recovered] projection sum reference and expression form
                    hfe::vec3Scaled(right, dx * right.x + dy * right.y + dz * right.z), // [CHOSEN, not recovered] first projection inside scaling expression
                    hfe::vec3Scaled(up, dx * up.x + dy * up.y + dz * up.z)); // [CHOSEN, not recovered] second projection inside scaling expression
                hitNormal->set(&normal.x); // [CHOSEN, not recovered] member setter for grouped component stores

                const float lengthSq = hitNormal->x * hitNormal->x // [CHOSEN, not recovered] squared length name and grouping
                                     + hitNormal->y * hitNormal->y // [CHOSEN, not recovered] component addition expression form
                                     + hitNormal->z * hitNormal->z; // [CHOSEN, not recovered] component addition expression form
                if (lengthSq > 0.00001f) // [CHOSEN, not recovered] retained unverified length threshold
                {
                    if (!(std::fabs(lengthSq - 1.0f) < FLT_EPSILON)) // [CHOSEN, not recovered] epsilon retained from reconstruction
                    {
                        if (std::fabs(lengthSq) < FLT_EPSILON) // [CHOSEN, not recovered] epsilon retained from reconstruction
                            hitNormal->set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] member setter for zero fallback
                        else // [CHOSEN, not recovered] normalization follows zero check
                        {
                            const float inverseLength = 1.0f / sqrtf(lengthSq); // [CHOSEN, not recovered] inverse name and expression split
                            hitNormal->x *= inverseLength; // [CHOSEN, not recovered] component scaling statement form
                            hitNormal->y *= inverseLength; // [CHOSEN, not recovered] component scaling statement form
                            hitNormal->z *= inverseLength; // [CHOSEN, not recovered] component scaling statement form
                        }
                    }
                }
                else // [CHOSEN, not recovered] short vector branch placement
                    hitNormal->set(0.0f, 1.0f, 0.0f); // [CHOSEN, not recovered] member setter for vertical fallback

                if (fraction) // [CHOSEN, not recovered] retained angle output parameter name
                {
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split retained
                    const float dot = hitNormal->x * boneTransform.m[0] + hitNormal->y * boneTransform.m[1] + hitNormal->z * boneTransform.m[2]; // [CHOSEN, not recovered] dot product name and operand order
                    const float cosine = clampRayDot(dot, -1.0f, 1.0f); // [CHOSEN, not recovered] inferred clamp helper and lower bound
#else // [CHOSEN, not recovered] existing alternate implementation retained
                    float cosine = boneTransform.m[0] * hitNormal->x // [CHOSEN, not recovered] alternate dot product retained
                                 + boneTransform.m[1] * hitNormal->y // [CHOSEN, not recovered] alternate dot product retained
                                 + boneTransform.m[2] * hitNormal->z; // [CHOSEN, not recovered] alternate dot product retained
                    if (cosine < -1.0f) // [CHOSEN, not recovered] alternate lower limit retained
                        cosine = -1.0f; // [CHOSEN, not recovered] alternate lower limit retained
                    else if (cosine > 1.0f) // [CHOSEN, not recovered] alternate upper limit retained
                        cosine = 1.0f; // [CHOSEN, not recovered] alternate upper limit retained
#endif // [CHOSEN, not recovered] existing platform split retained

#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split retained
                    const float angle = acosf(clampRayDot(cosine, -1.0f, 1.0f)) * 57.295776f; // [CHOSEN, not recovered] inferred clamp call and unverified degree factor
                    *fraction = angle; // [CHOSEN, not recovered] output and angle names retained
#else // [CHOSEN, not recovered] existing alternate implementation retained
                    const float angle = acosf(cosine) * 57.295776f; // [CHOSEN, not recovered] alternate degree conversion retained
                    *fraction = angle; // [CHOSEN, not recovered] alternate angle assignment retained
#endif // [CHOSEN, not recovered] existing platform split retained
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split retained
                    const float side = hitNormal->x * boneTransform.m[4] + hitNormal->y * boneTransform.m[5] + hitNormal->z * boneTransform.m[6]; // [CHOSEN, not recovered] side name and operand order
                    if (side > 0.0f) // [CHOSEN, not recovered] separate side test retained
                        *fraction = 360.0f - angle; // [CHOSEN, not recovered] full turn constant retained without proof
#else // [CHOSEN, not recovered] existing alternate implementation retained
                    if (boneTransform.m[4] * hitNormal->x // [CHOSEN, not recovered] alternate side calculation retained
                        + boneTransform.m[5] * hitNormal->y // [CHOSEN, not recovered] alternate side calculation retained
                        + boneTransform.m[6] * hitNormal->z > 0.0f) // [CHOSEN, not recovered] alternate side calculation retained
                    {
                        *fraction = 360.0f - angle; // [CHOSEN, not recovered] alternate full turn correction retained
                    }
#endif // [CHOSEN, not recovered] existing platform split retained
                }
            }

            if (hitPart) // [CHOSEN, not recovered] retained material output name
                *hitPart = collisionTemplate.m_dword20; // [CHOSEN, not recovered] retained output and template names
            if (hitBone) // [CHOSEN, not recovered] retained index output name
                *hitBone = boneIndex; // [CHOSEN, not recovered] retained output and index names
            return true;
        }
    }

    return false;
}


 
 
static int stub_25(int*) /* RECON: stub 33:54542 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_25(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_25(a); } return x+y+z; }  
void Skeleton::transformUsedBones(const hfe::Mat4* parent, const std::vector<int>& usedBones)
{
    Bone* bone = m_bones;
    for (int i = 0; i < m_boneCount; ++i, ++bone)
        bone->m_transformEnabled = false;

    for (std::vector<int>::const_iterator it = usedBones.begin(); it != usedBones.end(); ++it)
        m_bones[*it].m_transformEnabled = true;

     
    for (int i = m_boneCount - 1; i >= 0; --i)
    {
        if (!m_bones[i].m_transformEnabled)
            continue;

        const int parentIndex = m_boneTemplates[i].m_parentIndex;
        if (parentIndex >= 0)
            m_bones[parentIndex].m_transformEnabled = true;
    }

    transform(parent, -1);

    bone = m_bones;
    for (int i = 0; i < m_boneCount; ++i, ++bone)
        bone->m_transformEnabled = true;
}

 
 
 
 
static inline const hfe::Mat4& selectTransform(const Skeleton& skeleton, int index) // [CHOSEN, not recovered] overload delays loading the transform array
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred lookup overload
    if (index < 0) // [CHOSEN, not recovered] check follows existing transform lookup
        return hfe::Mat4::getIdentity(); // [CHOSEN, not recovered] identity fallback in inferred overload
    return skeleton.m_transforms[index]; // [CHOSEN, not recovered] defer array access until index checked
} // [CHOSEN, not recovered] end of inferred lookup overload

void Skeleton::transform(const hfe::Mat4* parent, int maxDepth) // [CHOSEN, not recovered] parameter names and placement after transformUsedBones
/* RECON: different 33:49319 */ {
    executeAnimations();

    hfe::Vec4 accumRows[4]; // [CHOSEN, not recovered] vector array represents four matrix rows
    hfe::Mat4& accum = *reinterpret_cast<hfe::Mat4*>(accumRows); // [CHOSEN, not recovered] matrix view and accumulator name
    accumRows[0].x = 1.0f; accumRows[1].y = 1.0f; accumRows[2].z = 1.0f; accumRows[3].w = 1.0f; // [CHOSEN, not recovered] initialize diagonal in ascending row order
    accumRows[0].y = 0.0f; accumRows[0].z = 0.0f; accumRows[0].w = 0.0f; // [CHOSEN, not recovered] off diagonal fields set separately
    accumRows[1].x = 0.0f; accumRows[1].z = 0.0f; accumRows[1].w = 0.0f; // [CHOSEN, not recovered] off diagonal fields set separately
    accumRows[2].x = 0.0f; accumRows[2].y = 0.0f; accumRows[2].w = 0.0f; // [CHOSEN, not recovered] off diagonal fields set separately
    accumRows[3].x = 0.0f; accumRows[3].y = 0.0f; accumRows[3].z = 0.0f; // [CHOSEN, not recovered] off diagonal fields set separately

    for (int i = 0; i < m_boneCount; ++i) // [CHOSEN, not recovered] loop variable name retained
    {
        Bone& bone = m_bones[i]; // [CHOSEN, not recovered] reference name follows existing source
        BoneTemplate& tmpl = m_boneTemplates[i]; // [CHOSEN, not recovered] reference name follows existing source
        hfe::Mat4& out = m_transforms[i]; // [CHOSEN, not recovered] reference name follows existing source

        if (!bone.m_transformEnabled || (maxDepth >= 0 && tmpl.m_depth > maxDepth)) // [CHOSEN, not recovered] combined condition inferred from branch order
        {
            if (tmpl.m_parentIndex >= 0)
            {
                const hfe::Mat4& p = selectTransform(*this, tmpl.m_parentIndex); // [CHOSEN, not recovered] parent name and inferred lookup overload
                vec3Assign(&out.m[12], p.m[12], p.m[13], p.m[14]); // [CHOSEN, not recovered] existing helper for grouped translation stores
            }
            continue;
        }

        if (bone.m_ikHandleIndex != -1)
        {
            i = applyIkSolver(m_ikHandles[bone.m_ikHandleIndex]); // [CHOSEN, not recovered] implicit conversion of signed handle index
            continue;
        }

        if (bone.m_override)
        {
            hfe::Mat4 prev; // [CHOSEN, not recovered] temporary name follows existing source
            MatrixRow* rows = new (prev.m) MatrixRow[4]; // [CHOSEN, not recovered] default row construction for matrix copy
            rows[0].set(accum.m[0], accum.m[1], accum.m[2], accum.m[3]); // [CHOSEN, not recovered] row setter groups four component loads
            rows[1].set(accum.m[4], accum.m[5], accum.m[6], accum.m[7]); // [CHOSEN, not recovered] row setter groups four component loads
            rows[2].set(accum.m[8], accum.m[9], accum.m[10], accum.m[11]); // [CHOSEN, not recovered] row setter groups four component loads
            rows[3].set(accum.m[12], accum.m[13], accum.m[14], accum.m[15]); // [CHOSEN, not recovered] row setter groups four component loads
            accum.rotMult(*bone.m_override, prev);
        }

        if (tmpl.m_parentIndex >= 0) // [CHOSEN, not recovered] child branch first follows machine layout
        {
            const hfe::Mat4& parentTransform = selectTransform(*this, tmpl.m_parentIndex); // [CHOSEN, not recovered] parent name and inferred lookup overload
            if (bone.m_override)
            {
                hfe::Mat4 tmp; // [CHOSEN, not recovered] temporary name follows existing source
                hfe::Vec4* tempRows = new (tmp.m) hfe::Vec4[4]; // [CHOSEN, not recovered] vector constructors for temporary matrix rows
                tempRows[0].x = tempRows[1].y = tempRows[2].z = tempRows[3].w = 1.0f; // [CHOSEN, not recovered] chained diagonal setup follows IkHandle constructor
                tmp.mult(bone.m_transform, parentTransform);
                out.rotMult(tmp, *bone.m_override);
                vec3Assign(&out.m[12], tmp.m[12], tmp.m[13], tmp.m[14]); // [CHOSEN, not recovered] existing helper for grouped translation stores
            }
            else
                out.mult(bone.m_transform, parentTransform);
        }
        else
        {
            if (parent)
                out.mult(bone.m_transform, *parent);
            else
            {
                MatrixRow* rows = reinterpret_cast<MatrixRow*>(out.m); // [CHOSEN, not recovered] row pointer name and access form
                rows[0].set(bone.m_transform.m[0], bone.m_transform.m[1], bone.m_transform.m[2], bone.m_transform.m[3]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[1].set(bone.m_transform.m[4], bone.m_transform.m[5], bone.m_transform.m[6], bone.m_transform.m[7]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[2].set(bone.m_transform.m[8], bone.m_transform.m[9], bone.m_transform.m[10], bone.m_transform.m[11]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[3].set(bone.m_transform.m[12], bone.m_transform.m[13], bone.m_transform.m[14], bone.m_transform.m[15]); // [CHOSEN, not recovered] row setter groups four component loads
            }

            if (bone.m_override)
            {
                hfe::Mat4 tmp; // [CHOSEN, not recovered] temporary name follows existing source
                hfe::Vec4* tempRows = new (tmp.m) hfe::Vec4[4]; // [CHOSEN, not recovered] vector constructors for temporary matrix rows
                tempRows[0].x = tempRows[1].y = tempRows[2].z = tempRows[3].w = 1.0f; // [CHOSEN, not recovered] chained diagonal setup follows IkHandle constructor
                tmp.mult(out, *bone.m_override);
                MatrixRow* rows = reinterpret_cast<MatrixRow*>(out.m); // [CHOSEN, not recovered] row pointer name and access form
                rows[0].set(tmp.m[0], tmp.m[1], tmp.m[2], tmp.m[3]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[1].set(tmp.m[4], tmp.m[5], tmp.m[6], tmp.m[7]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[2].set(tmp.m[8], tmp.m[9], tmp.m[10], tmp.m[11]); // [CHOSEN, not recovered] row setter groups four component loads
                rows[3].set(tmp.m[12], tmp.m[13], tmp.m[14], tmp.m[15]); // [CHOSEN, not recovered] row setter groups four component loads
            }
        }
    }
}

static inline void copyMatrixRows(hfe::Mat4& destination, const hfe::Mat4& source) // [CHOSEN, not recovered] retained row helper name and parameters
/* RECON: unverified */ { // [CHOSEN, not recovered] begin inferred row copy helper
    MatrixRow* to = reinterpret_cast<MatrixRow*>(destination.m); // [CHOSEN, not recovered] row view follows Skeleton transform

    to[0].set(source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] row setter groups four component loads
    to[1].set(source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] row setter groups four component loads
    to[2].set(source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] row setter groups four component loads
    to[3].set(source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] row setter groups four component loads
} // [CHOSEN, not recovered] end inferred row copy helper

static inline void constructMatrixCopy(hfe::Mat4& destination, const hfe::Mat4& source) // [CHOSEN, not recovered] retained construction helper name and parameters
/* RECON: unverified */ { // [CHOSEN, not recovered] begin inferred matrix construction helper
    new (destination.m) MatrixRow[4]; // [CHOSEN, not recovered] placement construction models four zeroed rows
    copyMatrixRows(destination, source); // [CHOSEN, not recovered] retained helper for grouped row copies
} // [CHOSEN, not recovered] end inferred matrix construction helper

static inline void invertMatrix(hfe::Mat4& matrix) // [CHOSEN, not recovered] retained inversion helper and argument name
/* RECON: unverified */ { // [CHOSEN, not recovered] begin inferred inversion helper
    hfe::Mat4 source; // [CHOSEN, not recovered] temporary name and scope retained
    constructMatrixCopy(source, matrix); // [CHOSEN, not recovered] retained helper for inverse input copy
    matrix.setInverse(source); // [CHOSEN, not recovered] retained names for inverse operands
} // [CHOSEN, not recovered] end inferred inversion helper

static inline const hfe::Mat4& selectTransform(const hfe::Mat4* transforms, int index) // [CHOSEN, not recovered] retained pointer overload and parameter names
/* RECON: unverified */ { // [CHOSEN, not recovered] begin inferred transform lookup helper
    if (index < 0) // [CHOSEN, not recovered] signed fallback test in lookup helper
        return hfe::Mat4::getIdentity(); // [CHOSEN, not recovered] fallback return inside lookup helper
    return transforms[index]; // [CHOSEN, not recovered] indexed reference in lookup helper
} // [CHOSEN, not recovered] end inferred transform lookup helper

void Skeleton::calculateRelativeTransforms(const hfe::Mat4& transformation) // [CHOSEN, not recovered] retained parameter name and function placement
{
    if (m_boneCount == 0) // [CHOSEN, not recovered] explicit comparison for empty skeleton
        return; // [CHOSEN, not recovered] early return form retained

    removeAllPostAbsoluteBoneTransforms(); // [CHOSEN, not recovered] implicit receiver for cleanup call

    for (int i = 0; i < m_boneCount; ++i) // [CHOSEN, not recovered] loop variable name and increment form
    {
        Bone& bone = m_bones[i]; // [CHOSEN, not recovered] local bone reference and name
        const hfe::Mat4& absoluteTransform = m_transforms[i]; // [CHOSEN, not recovered] retained name and const reference
        const BoneTemplate& tmpl = m_boneTemplates[i]; // [CHOSEN, not recovered] template reference follows Skeleton transform

        if (tmpl.m_parentIndex < 0) // [CHOSEN, not recovered] root branch first in source
        {
            copyMatrixRows(bone.m_transform, absoluteTransform); // [CHOSEN, not recovered] retained helper for root assignment
        }
        else // [CHOSEN, not recovered] child branch after root assignment
        {
            hfe::Mat4 inverseParent; // [CHOSEN, not recovered] retained temporary name and scope
            constructMatrixCopy(inverseParent, selectTransform(m_transforms, tmpl.m_parentIndex)); // [CHOSEN, not recovered] nested construction and lookup helpers
            invertMatrix(inverseParent); // [CHOSEN, not recovered] retained helper for parent inversion
            bone.m_transform.mult(absoluteTransform, inverseParent); // [CHOSEN, not recovered] retained local names for matrix operands
        }
    }

    for (int i = 0; i < m_boneCount; ++i) // [CHOSEN, not recovered] separate loop variable and prefix increment
    {
        if (m_boneTemplates[i].m_parentIndex < 0) // [CHOSEN, not recovered] direct parent test in nested branch
        {
            hfe::Mat4& root = m_bones[i].m_transform; // [CHOSEN, not recovered] reference shares root address across calls
            hfe::Mat4 oldTransform; // [CHOSEN, not recovered] retained temporary name and scope
            constructMatrixCopy(oldTransform, root); // [CHOSEN, not recovered] retained helper for root input copy
            root.mult(oldTransform, transformation); // [CHOSEN, not recovered] root reference and operand names
        }
    }
}


 
 
 

namespace {

const int kMaxStagesPerBone = 5;                      
const int kStagingTableBones = 256;                   

struct BoneStaging
{
    Skeleton::ApplyStage m_stages[kMaxStagesPerBone];
    int                  m_count;
};

BoneStaging g_boneStaging[kStagingTableBones];

 
 
 
 
void failStagingIndex(const char* caller, unsigned int index)
/* RECON: unverified */ {
    std::fprintf(stderr, "[FRONTIER] %s: staging index/count %u exceeds the 256-entry table\n",
                 caller, index);
    std::fflush(stderr);
    std::abort();
}
}  


 

namespace {
int stagingSlotFor(BoneStaging& staging, float weight)
/* RECON: unverified */ {
    int count = staging.m_count;

     
    if (weight >= 1.0f && count > 0)
    {
        count = 0;
        staging.m_count = 0;
    }

     
    if (count > kMaxStagesPerBone - 1)
    {
        for (int i = 1; i < staging.m_count; ++i)
            staging.m_stages[i - 1] = staging.m_stages[i];
        count = staging.m_count - 1;
        staging.m_count = count;
    }

    staging.m_count = count + 1;
    return count;
}
}  


 

void Skeleton::applyBlendedAnimationStage(const ApplyStage& stage)
/* RECON: different 33:61573 */ {
    const int boneCount = stage.m_animA->m_boneCount;
    const unsigned short* indices = stage.m_animA->m_boneIds;

    for (int i = 0; i < boneCount; ++i)
    {
        const unsigned short boneIndex = indices[i];
        if (boneIndex == 0xFFFF)                            
            continue;

        const int baseBone = stage.m_animA->m_baseBone;
        if (baseBone && boneIndex < baseBone)
            continue;


         
        if (boneIndex >= static_cast<unsigned>(kStagingTableBones))
            failStagingIndex("dice::anim::Skeleton::applyBlendedAnimationStage", boneIndex);
        BoneStaging& staging = g_boneStaging[boneIndex];
        const int slot = stagingSlotFor(staging, stage.m_weight);

        ApplyStage& out = staging.m_stages[slot];
        out.m_weight       = stage.m_weight;
        out.m_animA        = stage.m_animA;
        out.m_timeA        = stage.m_timeA;
        out.m_blend        = stage.m_blend;
        out.m_weightFactor = stage.m_weightFactor;
        out.m_animB        = stage.m_animB;
        out.m_timeB        = stage.m_timeB;
    }
}


 

void Skeleton::applySimpleAnimationStage(const ApplyStage& stage)
/* RECON: different 33:60929 */ {
    const int boneCount = stage.m_animA->m_boneCount;
    const unsigned short* indices = stage.m_animA->m_boneIds;

    for (int i = 0; i < boneCount; ++i)
    {
        const unsigned short boneIndex = indices[i];       

        const int baseBone = stage.m_animA->m_baseBone;
        if (baseBone && boneIndex < baseBone)
            continue;


         
        if (boneIndex >= static_cast<unsigned>(kStagingTableBones))
            failStagingIndex("dice::anim::Skeleton::applySimpleAnimationStage", boneIndex);
        BoneStaging& staging = g_boneStaging[boneIndex];
        const int slot = stagingSlotFor(staging, stage.m_weight);

        ApplyStage& out = staging.m_stages[slot];
        out.m_weight       = stage.m_weight;
        out.m_animA        = stage.m_animA;
        out.m_timeA        = stage.m_timeA;
        out.m_weightFactor = stage.m_weightFactor;
        out.m_animB        = 0;                             
    }
}


 
 
void Skeleton::buildApplyAnimationData(bool clearQueue)
/* RECON: different 33:20389 */ {
     
    if (static_cast<unsigned>(m_boneCount) > static_cast<unsigned>(kStagingTableBones))
        failStagingIndex("dice::anim::Skeleton::buildApplyAnimationData",
                         static_cast<unsigned>(m_boneCount));
    for (int i = 0; i < m_boneCount; ++i)
        g_boneStaging[i].m_count = 0;

     
    for (size_t i = 0; i < m_pendingStages.size(); ++i)
    {
        const ApplyStage& stage = m_pendingStages[i];
        if (stage.m_animB)
            applyBlendedAnimationStage(stage);
        else
            applySimpleAnimationStage(stage);
    }

    if (clearQueue)
    {
#if defined(_WIN32)
         
         
        std::vector<ApplyStage>().swap(m_pendingStages);
#else
        m_pendingStages.erase(m_pendingStages.begin(), m_pendingStages.end());
#endif
    }
}


 
 

void Skeleton::executeAnimations()
/* RECON: different 33:22160 */ {
    buildApplyAnimationData(true);                    

    for (int boneIndex = 0; boneIndex < m_boneCount; ++boneIndex)
    {
        Bone& bone = m_bones[boneIndex];
        BoneStaging& staging = g_boneStaging[boneIndex];

        if (!bone.m_transformEnabled)
        {
            staging.m_count = 0;                      
            continue;
        }

        const int stageCount = staging.m_count;
        if (stageCount == 0)
            continue;                                 

         
        hfe::Quat accRotation;
        accRotation.x = 0.0f; accRotation.y = 0.0f; accRotation.z = 0.0f; accRotation.w = 1.0f;
        hfe::Vec3 accPosition;
        accPosition.x = 0.0f; accPosition.y = 0.0f; accPosition.z = 0.0f;

         
        float runningWeight = m_float00;

#if DEDICATED && !defined(_MSC_VER)
         
        hfe::Quat stageRotation={0,0,0,1},rotA={0,0,0,1},rotB={0,0,0,1};
        hfe::Vec3 stagePosition(0,0,0),posA(0,0,0),posB(0,0,0);
        for (int stageIndex=0;stageIndex<staging.m_count;++stageIndex)
#else
        for (int stageIndex = 0; stageIndex < stageCount; ++stageIndex)
#endif
        {
            const ApplyStage& stage = staging.m_stages[stageIndex];
            const float stageWeight = stage.m_weight;
#if DEDICATED && !defined(_MSC_VER)
            runningWeight=((float)((((runningWeight))*((stage.m_weightFactor)))));
#else
            runningWeight *= stage.m_weightFactor;
#endif

#if !DEDICATED || defined(_MSC_VER)
            hfe::Quat stageRotation;
            stageRotation.x = 0.0f; stageRotation.y = 0.0f; stageRotation.z = 0.0f;
            stageRotation.w = 1.0f;
            hfe::Vec3 stagePosition;
            stagePosition.x = 0.0f; stagePosition.y = 0.0f; stagePosition.z = 0.0f;
#endif

            if (stage.m_animB)
            {
                 
#if !DEDICATED || defined(_MSC_VER)
                hfe::Quat rotA, rotB;
                hfe::Vec3 posA, posB;
                rotA.x = 0.0f; rotA.y = 0.0f; rotA.z = 0.0f; rotA.w = 1.0f;
                rotB.x = 0.0f; rotB.y = 0.0f; rotB.z = 0.0f; rotB.w = 1.0f;
                posA.x = 0.0f; posA.y = 0.0f; posA.z = 0.0f;
                posB.x = 0.0f; posB.y = 0.0f; posB.z = 0.0f;
#endif

                stage.m_animA->getValue(boneIndex, stage.m_timeA, rotA, posA,
                                      stage.m_weight);
                stage.m_animB->getValue(boneIndex, stage.m_timeB, rotB, posB,
                                      stageWeight);

                const float blend = stage.m_blend;
                stageRotation.slerp(rotA, rotB, blend);
#if DEDICATED && !defined(_MSC_VER)
                stagePosition=bone_tick_arithmetic::blend(posA,posB,blend);
#else
                stagePosition.x = posA.x + (posB.x - posA.x) * blend;    
                stagePosition.y = posA.y + (posB.y - posA.y) * blend;
                stagePosition.z = posA.z + (posB.z - posA.z) * blend;
#endif
            }
            else
            {
                 
                 
                if (stage.m_animA->m_baseBone == boneIndex)
                    calculateTransformed(boneIndex, stage.m_animA, stage.m_timeA,
                                         stageRotation, stagePosition);
                else
                    stage.m_animA->getValue(boneIndex, stage.m_timeA,
                                          stageRotation, stagePosition, stageWeight);
            }

             
            if (stageIndex > 0 && stageWeight < 1.0f)
            {
                hfe::Quat previous = accRotation;
                accRotation.slerp(previous, stageRotation, stageWeight);
#if DEDICATED && !defined(_MSC_VER)
                accPosition=bone_tick_arithmetic::blend(accPosition,stagePosition,stageWeight);
#else
                accPosition.x += (stagePosition.x - accPosition.x) * stageWeight;
                accPosition.y += (stagePosition.y - accPosition.y) * stageWeight;
                accPosition.z += (stagePosition.z - accPosition.z) * stageWeight;
#endif
            }
            else
            {
                accRotation = stageRotation;
                accPosition = stagePosition;
            }
        }

         
        if (runningWeight < 1.0f)
        {
            hfe::Quat current;
            current.x = 0.0f; current.y = 0.0f; current.z = 0.0f; current.w = 0.0f;
            current.fromMat(bone.m_transform);

             
            if (fabsf(current.x) < 0.001f) current.x = 0.0f;
            if (fabsf(current.y) < 0.001f) current.y = 0.0f;
            if (fabsf(current.z) < 0.001f) current.z = 0.0f;

            hfe::Quat animated = accRotation;
            accRotation.slerp(current, animated, runningWeight);

            const float bx = bone.m_transform.m[12];
            const float by = bone.m_transform.m[13];
            const float bz = bone.m_transform.m[14];
#if DEDICATED && !defined(_MSC_VER)
            accPosition=bone_tick_arithmetic::blend(hfe::Vec3(bx,by,bz),accPosition,runningWeight);
#else
            accPosition.x = bx + (accPosition.x - bx) * runningWeight;
            accPosition.y = by + (accPosition.y - by) * runningWeight;
            accPosition.z = bz + (accPosition.z - bz) * runningWeight;
#endif
        }

         
         
        accRotation.toMat(bone.m_transform);
        bone.m_transform.m[12] = accPosition.x;
        bone.m_transform.m[13] = accPosition.y;
        bone.m_transform.m[14] = accPosition.z;

        staging.m_count = 0;
    }
}


 

void Skeleton::getCollisionBoneTransform(hfe::Mat4* out, const hfe::Mat4& transformation, // [CHOSEN, not recovered] placed here only for register state
                                         int boneIndex, const Bone&  ) const
{
    const BoneTemplate& collisionTemplate = m_boneTemplates[boneIndex]; // [CHOSEN, not recovered] reference form and local name
    const bool flipped = collisionTemplate.m_float18 < 0.0f; // [CHOSEN, not recovered] local name for the stored test

    copyMatrixRows(*out, hfe::Mat4::getIdentity()); // [CHOSEN, not recovered] existing helper for grouped row copies
    const hfe::Vec3 offset(collisionTemplate.m_collisionOffset.x, collisionTemplate.m_collisionOffset.y, collisionTemplate.m_collisionOffset.z); // [CHOSEN, not recovered] local name and component constructor form
    if (flipped)
    {
        out->m[12] += offset.x; // [CHOSEN, not recovered] component addition statement form
        out->m[13] += offset.y; // [CHOSEN, not recovered] component addition statement form
        out->m[14] += offset.z; // [CHOSEN, not recovered] component addition statement form
    }
    else
    {
        const hfe::Vec3 mirrored(offset.x, offset.y, -offset.z); // [CHOSEN, not recovered] local name and constructor form
        out->m[12] += mirrored.x; // [CHOSEN, not recovered] component addition statement form
        out->m[13] += mirrored.y; // [CHOSEN, not recovered] component addition statement form
        out->m[14] += mirrored.z; // [CHOSEN, not recovered] component addition statement form
    }

    hfe::Mat4 rotation; // [CHOSEN, not recovered] local name and declaration position
    MatrixRow* rows = new (rotation.m) MatrixRow[4]; // [CHOSEN, not recovered] stands for a Mat4 constructor
    rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; // [CHOSEN, not recovered] chained diagonal setup follows IkHandle constructor
    if (flipped)
        hfe::setRotateXDeg(rotation, -90.0f);
    else
        hfe::setRotateXDeg(rotation, 90.0f);

    hfe::Mat4 copy; // [CHOSEN, not recovered] one temporary shared by three products
    constructMatrixCopy(copy, *out); // [CHOSEN, not recovered] existing helper for constructed matrix copy
    out->mult(copy, rotation);

    const hfe::Mat4& boneTransform = selectTransform(*this, boneIndex); // [CHOSEN, not recovered] local name and existing lookup helper
    constructMatrixCopy(copy, *out); // [CHOSEN, not recovered] existing helper for constructed matrix copy
    out->mult(copy, boneTransform);

    constructMatrixCopy(copy, *out); // [CHOSEN, not recovered] existing helper for constructed matrix copy
    out->mult(copy, transformation);
}

void Skeleton::clearAllIk()
{
    if (m_ikHandles.empty())
        return;

    for (std::vector<IkHandle>::iterator it = m_ikHandles.begin(); it != m_ikHandles.end(); ++it)
    {
        const int boneIndex = it->m_boneIndex;
        m_bones[boneIndex].m_ikHandleIndex = -1;       
    }

    m_ikHandles.resize(0);
}

namespace {

 
 
void normalizeIkVector(hfe::Vec3& value)
/* RECON: unverified */ {
    const float squaredLength = value.x * value.x + value.y * value.y + value.z * value.z;
    if (fabsf(squaredLength - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(squaredLength) >= FLT_EPSILON)
        {
            const float scale = 1.0f / sqrtf(squaredLength);
            value.x *= scale;
            value.y *= scale;
            value.z *= scale;
        }
        else
        {
            value.x = 0.0f;
            value.y = 0.0f;
            value.z = 0.0f;
        }
    }
}

void rebuildIkTranslation(hfe::Mat4& absolute,
                          const hfe::Mat4& local,
                          const hfe::Mat4& parent)
/* RECON: unverified */ {
    const float x = local.m[12];
    const float y = local.m[13];
    const float z = local.m[14];
#if DEDICATED && !defined(_MSC_VER)
    absolute.m[12]=bone_tick_arithmetic::translation(x,y,z,parent.m[0],parent.m[4],parent.m[8],parent.m[12]);
    absolute.m[13]=bone_tick_arithmetic::translation(x,y,z,parent.m[1],parent.m[5],parent.m[9],parent.m[13]);
    absolute.m[14]=bone_tick_arithmetic::translation(x,y,z,parent.m[2],parent.m[6],parent.m[10],parent.m[14]);
#else
    absolute.m[12] = x * parent.m[0] + y * parent.m[4] + z * parent.m[8] + parent.m[12];
    absolute.m[13] = x * parent.m[1] + y * parent.m[5] + z * parent.m[9] + parent.m[13];
    absolute.m[14] = x * parent.m[2] + y * parent.m[6] + z * parent.m[10] + parent.m[14];
#endif
}

}  


 

void Skeleton::applyIk(int boneIndex, int effectorBoneIndex, // [CHOSEN, not recovered] placed before applyIkSolver to keep matches
                       const hfe::Vec3& target, const hfe::Mat4& transform)
/* RECON: different 33:65256 */ {
    const char existing = m_bones[boneIndex].m_ikHandleIndex;                  
    int handleIndex;
    if (existing == -1)
    {
        handleIndex = static_cast<int>(m_ikHandles.size());
        IkHandle blank;
        blank.m_target.x = 0.0f;
        blank.m_target.y = 0.0f;
        blank.m_target.z = 0.0f;
        blank.m_transform = hfe::Mat4::getIdentity();
        blank.m_boneIndex = 0;
        blank.m_effectorBoneIndex = 0;
        m_ikHandles.push_back(blank);                     
        m_ikHandles[handleIndex].m_boneIndex = boneIndex;                      
        m_bones[boneIndex].m_ikHandleIndex = static_cast<char>(handleIndex);  
    }
    else
    {
        handleIndex = existing;
    }

    IkHandle& handle = m_ikHandles[handleIndex];
    handle.m_target.x = target.x;
    handle.m_target.y = target.y;
    handle.m_target.z = target.z;
    handle.m_effectorBoneIndex = effectorBoneIndex;                            
    handle.m_transform = transform;                                            
}

int Skeleton::applyIkSolver(const IkHandle& handle)
/* RECON: different 33:54542 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "SkeletonIk.inl"
#else
    const int boneIndex = handle.m_boneIndex;
    hfe::Mat4& startJoint = m_transforms[boneIndex - 3];
    hfe::Mat4& middleJoint = m_transforms[boneIndex - 2];
    hfe::Mat4& endJoint = m_transforms[boneIndex - 1];
    hfe::Mat4& drivenBone = m_transforms[boneIndex];

    drivenBone.mult(m_bones[boneIndex].m_transform, endJoint);

    hfe::Vec3 currentEffector;
    if (handle.m_effectorBoneIndex == boneIndex)
    {
        currentEffector.x = drivenBone.m[12];
        currentEffector.y = drivenBone.m[13];
        currentEffector.z = drivenBone.m[14];
    }
    else
    {
        hfe::Mat4& child = m_transforms[boneIndex + 1];
        child.mult(m_bones[boneIndex + 1].m_transform, drivenBone);
        currentEffector.x = child.m[12];
        currentEffector.y = child.m[13];
        currentEffector.z = child.m[14];
    }

    const float segmentX = endJoint.m[12] - middleJoint.m[12];
    const float segmentY = endJoint.m[13] - middleJoint.m[13];
    const float segmentZ = endJoint.m[14] - middleJoint.m[14];
    const float segmentLength = sqrtf(segmentX * segmentX
                                    + segmentY * segmentY
                                    + segmentZ * segmentZ);

    hfe::Vec3 projectedHandle;
    projectedHandle.x = startJoint.m[12] - handle.m_transform.m[12];
    projectedHandle.y = startJoint.m[13] - handle.m_transform.m[13];
    projectedHandle.z = startJoint.m[14] - handle.m_transform.m[14];
    normalizeIkVector(projectedHandle);
    projectedHandle.x = handle.m_transform.m[12] + projectedHandle.x * segmentLength;
    projectedHandle.y = handle.m_transform.m[13] + projectedHandle.y * segmentLength;
    projectedHandle.z = handle.m_transform.m[14] + projectedHandle.z * segmentLength;

    hfe::Vec3 projectedEffector;
    projectedEffector.x = startJoint.m[12] - currentEffector.x;
    projectedEffector.y = startJoint.m[13] - currentEffector.y;
    projectedEffector.z = startJoint.m[14] - currentEffector.z;
    normalizeIkVector(projectedEffector);
    projectedEffector.x = currentEffector.x + projectedEffector.x * segmentLength;
    projectedEffector.y = currentEffector.y + projectedEffector.y * segmentLength;
    projectedEffector.z = currentEffector.z + projectedEffector.z * segmentLength;

    hfe::Vec3 startPosition;
    startPosition.x = startJoint.m[12];
    startPosition.y = startJoint.m[13];
    startPosition.z = startJoint.m[14];
    hfe::Vec3 middlePosition;
    middlePosition.x = middleJoint.m[12];
    middlePosition.y = middleJoint.m[13];
    middlePosition.z = middleJoint.m[14];

    hfe::Mat4 startRotation = hfe::Mat4::getIdentity();
    hfe::Mat4 bendRotation = hfe::Mat4::getIdentity();
    maya::applyIK2BoneSolver(handle.m_target, startPosition, middlePosition,
                             projectedEffector, projectedHandle,
                             startRotation, bendRotation);

    hfe::Mat4 previous = startJoint;
    startJoint.rotMult(previous, startRotation);

    previous = middleJoint;
    middleJoint.rotMult(previous, bendRotation);
    previous = middleJoint;
    middleJoint.rotMult(previous, startRotation);
    rebuildIkTranslation(middleJoint, m_bones[boneIndex - 2].m_transform, startJoint);

    previous = endJoint;
    endJoint.rotMult(previous, bendRotation);
    previous = endJoint;
    endJoint.rotMult(previous, bendRotation);
    previous = endJoint;
    endJoint.rotMult(previous, startRotation);
    rebuildIkTranslation(endJoint, m_bones[boneIndex - 1].m_transform, middleJoint);

    if (handle.m_effectorBoneIndex != boneIndex)
        drivenBone.mult(m_bones[boneIndex].m_transform, endJoint);

    m_transforms[handle.m_effectorBoneIndex] = handle.m_transform;
    return handle.m_effectorBoneIndex;
#endif
}


 


 

void Skeleton::removeAllPostAbsoluteBoneTransforms()
/* RECON: different 33:14733 */ {
    for (int i = 0; i < m_boneCount; ++i)                   
    {
        ::operator delete(m_bones[i].m_override);           
        m_bones[i].m_override = 0;
    }
}

void Skeleton::applyAnimations(BoneAnimation* animationA, BoneAnimation* animationB,
                               float timeA, float timeB, float blend, float weight,
                               float weightFactor)
/* RECON: different 33:38769 */ {
    if (weight > 0.0f)
    {
        ApplyStage stage;
        stage.m_animA        = animationA;
        stage.m_animB        = animationB;
        stage.m_timeA        = timeA;
        stage.m_timeB        = timeB;
        stage.m_weight       = (weight >= 1.0f) ? 1.0f : weight;
        stage.m_blend        = blend;
        stage.m_weightFactor = weightFactor;
        m_pendingStages.push_back(stage);
    }
}


 

void Skeleton::applyAnimation(BoneAnimation* animation, float time, float weight, float weightFactor)
/* RECON: different 33:58917 */ {
    if (weight > 0.0f)
    {
        ApplyStage stage;
        stage.m_animA        = animation;
        stage.m_animB        = 0;
        stage.m_weight       = (weight >= 1.0f) ? 1.0f : weight;
        stage.m_timeA        = time;
        stage.m_weightFactor = weightFactor;
        stage.m_blend        = 0.0f;                      
        stage.m_timeB        = 0.0f;
        m_pendingStages.push_back(stage);
    }
}


 

static inline hfe::Vec3 scaledAxis(const hfe::Vec3& axis, float scale) // [CHOSEN, not recovered] invented name of the inlined vector scaling
/* RECON: unverified */ {
    hfe::Vec3 result; // [CHOSEN, not recovered] zero-initialised local, only indirect evidence
    result.x = scale * axis.x;
    result.y = scale * axis.y;
    result.z = scale * axis.z;
    return result;
}

static inline void multiplyRotations(hfe::Quat& result, const hfe::Quat& a, const hfe::Quat& b) // [CHOSEN, not recovered] invented name of the inlined quaternion product
/* RECON: unverified */ {
    hfe::Vec3& axis = reinterpret_cast<hfe::Vec3&>(result); // [CHOSEN, not recovered] vector view of the quaternion axis
    const hfe::Vec3& axisA = reinterpret_cast<const hfe::Vec3&>(a); // [CHOSEN, not recovered] vector view of the quaternion axis
    const hfe::Vec3& axisB = reinterpret_cast<const hfe::Vec3&>(b); // [CHOSEN, not recovered] vector view of the quaternion axis
    result.w = a.w * b.w - (axisA.x * axisB.x + axisA.y * axisB.y + axisA.z * axisB.z);
    axis.x = axisA.y * axisB.z - axisA.z * axisB.y;
    axis.y = axisA.z * axisB.x - axisA.x * axisB.z;
    axis.z = axisA.x * axisB.y - axisA.y * axisB.x;
    vec3Add(axis, scaledAxis(axisB, a.w)); // [CHOSEN, not recovered] statement form of the axis sum
    vec3Add(axis, scaledAxis(axisA, b.w)); // [CHOSEN, not recovered] statement form of the axis sum
}

static inline void setRotation(hfe::Quat& rotation, float x, float y, float z, float w) // [CHOSEN, not recovered] invented name of the inlined setter
/* RECON: unverified */ {
    rotation.w = w;
    rotation.x = x;
    rotation.y = y;
    rotation.z = z;
}

static inline hfe::Quat rotationProduct(const hfe::Quat& a, const hfe::Quat& b) // [CHOSEN, not recovered] invented name, returns product by value
/* RECON: unverified */ {
    hfe::Quat result;
    multiplyRotations(result, a, b); // [CHOSEN, not recovered] call of an invented helper
    return result;
}

static inline void assignRotation(hfe::Quat& destination, const hfe::Quat& source) // [CHOSEN, not recovered] invented name of the member copy
/* RECON: unverified */ {
    destination.x = source.x;
    destination.y = source.y;
    destination.z = source.z;
    destination.w = source.w;
}

void Skeleton::calculateTransformed(int boneIndex, BoneAnimation* animation, float time,
                                    hfe::Quat& outRotation, hfe::Vec3& outPosition)
{
    hfe::Quat accumulated;
    setRotation(accumulated, 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] call of an invented helper
    hfe::Mat4 hierarchy;
    new (hierarchy.m) MatrixRow[4]; // [CHOSEN, not recovered] stands for a Mat4 constructor
    hierarchy.m[0]  = 1.0f; hierarchy.m[1]  = 0.0f; hierarchy.m[2]  = 0.0f; hierarchy.m[3]  = 0.0f;
    hierarchy.m[4]  = 0.0f; hierarchy.m[5]  = 1.0f; hierarchy.m[6]  = 0.0f; hierarchy.m[7]  = 0.0f;
    hierarchy.m[8]  = 0.0f; hierarchy.m[9]  = 0.0f; hierarchy.m[10] = 1.0f; hierarchy.m[11] = 0.0f;
    hierarchy.m[12] = 0.0f; hierarchy.m[13] = 0.0f; hierarchy.m[14] = 0.0f; hierarchy.m[15] = 1.0f;
    hfe::Quat sample;
    setRotation(sample, 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] call of an invented helper
    hfe::Vec3 position;

    int bone = boneIndex;
    while (bone != -1)
    {
        animation->getValue(bone, time, sample, position, 1.0f);
        assignRotation(accumulated, rotationProduct(accumulated, sample)); // [CHOSEN, not recovered] calls of invented helpers

        if (boneIndex == bone)
        {
            outPosition = position;
        }
        else
        {
            hfe::Mat4 product;
            MatrixRow* productRows = new (product.m) MatrixRow[4]; // [CHOSEN, not recovered] stands for a Mat4 constructor
            productRows[0].x = productRows[1].y = productRows[2].z = productRows[3].w = 1.0f; // [CHOSEN, not recovered] stands for a Mat4 constructor
            product.rotMult(hierarchy, m_bones[bone].m_transform);
            hierarchy = product;
        }
        bone = m_boneTemplates[bone].m_parentIndex;
    }

    hfe::Quat inverse;
    setRotation(inverse, 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] call of an invented helper
    inverse.fromMat(hierarchy);
    // The original adds w itself here, not its square.
    const float lengthSq = inverse.x * inverse.x + inverse.y * inverse.y
                         + inverse.z * inverse.z + inverse.w;
    inverse.x = -inverse.x;
    inverse.y = -inverse.y;
    inverse.z = -inverse.z;
    if (fabsf(lengthSq) > FLT_EPSILON)
    {
        const float scale = 1.0f / lengthSq;
        inverse.w = inverse.w * scale;
        inverse.x = inverse.x * scale;
        inverse.y = inverse.y * scale;
        inverse.z = inverse.z * scale;
    }
    else
    {
        inverse.w = 0.0f; inverse.x = 0.0f; inverse.y = 0.0f; inverse.z = 0.0f;
    }

    multiplyRotations(outRotation, accumulated, inverse); // [CHOSEN, not recovered] call of an invented helper
}


 

}  
}  
namespace dice { namespace anim { Skeleton::BoneTemplate::~BoneTemplate() { } } }
/* RECON: missing 33:12290 std::__uninitialized_copy_aux */
/* RECON: missing 33:24734 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:48138 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:48679 std::__uninitialized_copy_aux */
/* RECON: missing 33:51481 std::vector::_M_fill_insert */
/* RECON: missing 33:59519 std::fill */
