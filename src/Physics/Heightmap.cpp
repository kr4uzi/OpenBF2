/* RECON: partial 33:3662 */ #line 1 "Physics/Heightmap.cpp"
 

#include <iostream>
#include "Heightmap.h"
#include "HeightmapRayArithmetic.h"
#include "../Platform/X87Compat.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>

#include "../Core/Debug.h"
#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"              
#include "../Game/Objects/ObjectLayoutAccess.h"   
#include "../Game/Objects/ObjectTemplate.h"       
#include "../IO/File/FileManager.h"               
#include "../Scene/Object/ObjectManager.h"        
#include "../Scene/Object/ObjectPredicator.h"     
#include "ICollisionMesh.h"                       
#include "Material.h"                             
#include "MaterialManager.h"                      

namespace dice {
namespace hfe {
namespace world {

extern IBase* materialManager;                    
                                                  
                                                  
                                                  

namespace {

 
 
 
int s_heightmapRayInsideCount = 0;
int s_heightmapRayCrossingCount = 0;

void normalizeHeightmapRayNormal(Vec3& value)
/* RECON: unverified */ {
    const float lengthSq = value.x * value.x + value.y * value.y + value.z * value.z;
    if (fabsf(lengthSq - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(lengthSq) < FLT_EPSILON)
        {
            value.x = value.y = value.z = 0.0f;
        }
        else
        {
            const float inverseLength = 1.0f / sqrtf(lengthSq);
            value.x *= inverseLength;
            value.y *= inverseLength;
            value.z *= inverseLength;
        }
    }
}

float clampHeightmapRayCoordinate(float value, float high)
/* RECON: unverified */ {
    if (value >= high)
        value = high;
     
    if (!(value >= 0.0f))
        value = 0.0f;
    return value;
}

 
 
 
void normalizeHeightmapQueryNormal(Vec3& value)
/* RECON: unverified */ {
    const float lengthSq = value.x * value.x + value.y * value.y + value.z * value.z;
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(lengthSq) < FLT_EPSILON)
    {
        value.x = value.y = value.z = 0.0f;
        return;
    }
    const float inverseLength = 1.0f / sqrtf(lengthSq);
    value.x *= inverseLength;
    value.y *= inverseLength;
    value.z *= inverseLength;
}

 
int clampHeightmapQueryIndex(int value, int low, int high)
/* RECON: unverified */ {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

}  

 
IHeightmap::~IHeightmap()
{
}

 
 
Heightmap::Heightmap()
/* RECON: different 33:26929 33:29359 */ {
    m_refCount = 1;                               
    m_heightData = 0;                             
    m_posX = 0; m_posZ = 0;                       
    m_sizeX = 0; m_sizeZ = 0;                     
    m_bitResolution = 0;                          
    m_halfSizeX = 0; m_halfSizeZ = 0;             
    m_scale = Vec3::getZero();                    
    m_invScale = Vec3::getZero();                 
    m_usePhongNormalInterpolation = false;        
    m_seaWaterLevel = -10000.0f;                  
    m_quadTreeLevels = 0;                         
    m_quadTree = 0;                               
    for (int i = 0; i < 7; ++i) _unresolved54[i] = 0;
    m_rayHitPoint = Vec3::getZero();
    m_rayHitNormal = Vec3::getZero();
    m_rayWaterHitPoint = Vec3::getZero();
    m_rayWaterHitNormal = Vec3::getZero();
    m_rayHitFraction = 0.0f;
    m_rayDzOverDx = 0.0f;
    m_rayDxOverDz = 0.0f;
    m_rayDyOverDx = 0.0f;
    m_rayDyOverDz = 0.0f;
    m_rayZeroDeltaX = false;
    m_rayZeroDeltaZ = false;
    m_materialScale = 1;                          
    m_materialData = 0;                           
    m_waterQuadTree = 0;                          
    m_waterData = 0;                              
     
    m_rayHitKind = -1;
}

Heightmap::~Heightmap()
{
    delete[] static_cast<unsigned char*>(m_heightData);
    if (m_quadTree)
    {
        for (int i = 0; i < m_quadTreeLevels; ++i)
            delete[] m_quadTree[i];
    }
    if (m_waterQuadTree)
    {
        for (int i = 0; i < m_quadTreeLevels - 1; ++i)
            delete[] m_waterQuadTree[i];
    }
    delete[] m_quadTree;
    delete[] m_waterQuadTree;
    delete[] m_waterData;
    delete[] m_materialData;
}

 
void Heightmap::setUsePhongNormalInterpolation(bool on) { m_usePhongNormalInterpolation = on; }

bool Heightmap::getUsePhongNormalInterpolation() const  { return m_usePhongNormalInterpolation; }

 
 
 
unsigned char Heightmap::getMaterialFromGrid(int x, int z) const
/* RECON: different 33:21109 */ {
    if (!m_materialData)
        return 0;
    unsigned int gx = static_cast<unsigned int>(x + m_halfSizeX);
    unsigned int gz = static_cast<unsigned int>(z + m_halfSizeZ);
    if (gx < static_cast<unsigned int>(m_sizeX) && gz < static_cast<unsigned int>(m_sizeZ))
    {
        char errorMessage[336];
        gz *= m_materialScale;
        gx *= m_materialScale;
        const unsigned int material =
            m_materialData[(m_sizeX * m_materialScale) * gz + gx];
        if (static_cast<MaterialManager*>(materialManager)->getMaterialPtr(0u) &&
            !static_cast<MaterialManager*>(materialManager)->getMaterialPtr(material))
            abort();
        if (static_cast<MaterialManager*>(materialManager)->getMaterialPtr(material) &&
            static_cast<MaterialManager*>(materialManager)->getMaterialPtr(material)->getHasWaterPhysics())
            abort();
        return material;
    }
    return 0;
}

void Heightmap::addRef()
/* RECON: different 33:19472 */ {
    Heightmap* self = this;
    int count = self->m_refCount;
    count = count + 1;
    self->m_refCount = count;
}

 
 
int  Heightmap::getRef()  { return m_refCount; }

 
int  Heightmap::release()
{
    const int r = --m_refCount;
    if (r == 0) delete this;
    return r;
}
void* Heightmap::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)             return const_cast<Heightmap*>(this);
    if (iid == world::IID_IHeightmap) return const_cast<Heightmap*>(this);
    return 0;
}

 
bool Heightmap::getModified() const   { return false; }
void Heightmap::setModified(bool  ) {}

 
 
IBase* Heightmap::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;
    Heightmap* self = new Heightmap();
    void* out = self->queryInterface(iid);
    if (!out)
        self->release();
    return static_cast<IBase*>(out);
}

 
unsigned char Heightmap::getMaterialInWorldCoords(float x, float z) const
/* RECON: different 33:58677 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const int ix=((int)(((float)((((((x))-((static_cast<float>(m_posX)))))*((m_invScale.x)))))));
    const int iz=((int)(((float)((((((z))-((static_cast<float>(m_posZ)))))*((m_invScale.z)))))));
#else
    const int ix = static_cast<int>((x - static_cast<float>(m_posX)) * m_invScale.x);
    const int iz = static_cast<int>((z - static_cast<float>(m_posZ)) * m_invScale.z);
#endif
    return getMaterialFromGrid(ix, iz);
}

 
void Heightmap::setMaterialInGrid(int x, int z, unsigned char material)
/* RECON: different 33:32001 */ {
    if (m_materialData)
    {
        int offset = (m_halfSizeX + x) * m_materialScale;
        offset += (m_halfSizeZ + z) * m_materialScale * m_sizeX * m_materialScale;
        m_materialData[offset] = material;
    }
}

 
static int stub_22(int*) /* RECON: stub 33:58677 */ { int a[40]; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }  
bool Heightmap::getUsingValidMaterials() const
{
    const int count = m_sizeX * m_sizeZ;
    for (int i = 0; i < count; ++i)
        if (!static_cast<MaterialManager*>(materialManager)->getMaterialPtr(m_materialData[i]))
            return false;
    return true;
}

 
 
void Heightmap::replaceNonMappedMaterials(int material)
{
    int mapped[256];
    memset(mapped, 0xff, sizeof(mapped));
    const int count = m_sizeX * m_sizeZ;
    for (int i = 0; i < count; ++i)
    {
        const unsigned char id = m_materialData[i];
        int value = mapped[id];
        if (value < 0)
        {
            if (value == -1)
            {
                mapped[id] = static_cast<MaterialManager*>(materialManager)->getMaterialPtr(id)
                           ? static_cast<int>(id) : -2;
                value = mapped[id];
            }
            if (value == -2)
                m_materialData[i] = static_cast<unsigned char>(material);
        }
    }
}

 
 
void Heightmap::getMinMaxHeightInLocalCoords(float x0, float z0, float x1, float z1,
                                            float& minY, float& maxY)
/* RECON: different 33:49323 */ {
    const float gx0 = x0 * m_invScale.x, gz0 = z0 * m_invScale.z;
    const float gx1 = x1 * m_invScale.x, gz1 = z1 * m_invScale.z;
#if DEDICATED && !defined(_MSC_VER)
     
    const int ix0=((int)(floorf(gx0)));
    const int iz0=((int)(floorf(gz0)));
    const int ix1=((int)(ceilf(gx1)));
    const int iz1=((int)(ceilf(gz1)));
#else
    const int ix0 = static_cast<int>(floorf(gx0));
    const int iz0 = static_cast<int>(floorf(gz0));
    const int ix1 = static_cast<int>(ceilf(gx1));
    const int iz1 = static_cast<int>(ceilf(gz1));
#endif
    const int firstX = clampHeightmapQueryIndex(ix0, -m_sizeX / 2, m_sizeX / 2);
    const int firstZ = clampHeightmapQueryIndex(iz0, -m_sizeX / 2, m_sizeZ / 2);
    const int lastX = clampHeightmapQueryIndex(ix1, -m_sizeX / 2, m_sizeX / 2);
    const int lastZ = clampHeightmapQueryIndex(iz1, -m_sizeX / 2, m_sizeZ / 2);
    unsigned int low = ~0u, high = 0;
    for (int z = firstZ; z < lastZ; ++z)
        for (int x = firstX; x < lastX; ++x)
        {
            const unsigned int height = static_cast<unsigned int>(getHeightFromGrid(x, z));
            if (height < low) low = height;
            if (height > high) high = height;
        }
#if DEDICATED && !defined(_MSC_VER)
     
    minY=((float)((((low))*((m_scale.y)))));
    maxY=((float)((((high))*((m_scale.y)))));
#else
    minY = static_cast<float>(low) * m_scale.y;
    maxY = static_cast<float>(high) * m_scale.y;
#endif
}

 
void Heightmap::getMinMaxHeightInWorldCoords(float x0, float z0, float x1, float z1,
                                            float& minY, float& maxY)
{
    getMinMaxHeightInLocalCoords(x0 - static_cast<float>(m_posX), z0 - static_cast<float>(m_posZ),
                                x1 - static_cast<float>(m_posX), z1 - static_cast<float>(m_posZ),
                                minY, maxY);
}

 
 
TerrainContactHeight Heightmap::getWorldScaledHeightInWorldCoords(float x, float z) const
{
    return getHeightInLocalCoords(x - static_cast<float>(m_posX), z - static_cast<float>(m_posZ));
}
TerrainContactHeight Heightmap::getWorldScaledHeightInWorldCoords(const Vec3& p) const
{
    return getWorldScaledHeightInWorldCoords(p.x, p.z);
}

 
 
 
void Heightmap::getNormalInLocalCoords(float x, float z, Vec3& normal) const
{
#if DEDICATED && !defined(_MSC_VER)
    const float gx = m_invScale.x * x, gz = m_invScale.z * z; // [CHOSEN, not recovered] grid local form follows nearby queries
    const int ix = static_cast<int>(floorf(gx)), iz = static_cast<int>(floorf(gz)); // [CHOSEN, not recovered] cast spelling and local names
    const float fx = gx - static_cast<float>(ix), fz = gz - static_cast<float>(iz); // [CHOSEN, not recovered] fraction locals, guessed names
    const float h10 = static_cast<float>(getHeightFromGrid(ix + 1, iz)); // [CHOSEN, not recovered] guessed local name
    const float h01 = static_cast<float>(getHeightFromGrid(ix, iz + 1)); // [CHOSEN, not recovered] guessed local name
    const float slope = m_scale.y * m_invScale.x; // [CHOSEN, not recovered] guessed local name, operand order by trial
    if (1.0f > fx + fz) { // [CHOSEN, not recovered] test spelling
        const float h00 = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] guessed local name
        const float dx = (h10 - h00) * slope, dz = (h01 - h00) * slope; // [CHOSEN, not recovered] products held in named locals
        normal.x = -dx; // [CHOSEN, not recovered] negation at the store
        normal.y = 1.0f; // [CHOSEN, not recovered] statement position between x and z
        normal.z = -dz; // [CHOSEN, not recovered] negation at the store
    } else {
        const float h11 = static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)); // [CHOSEN, not recovered] guessed local name
        const float dz = (h10 - h11) * slope, dx = (h01 - h11) * slope; // [CHOSEN, not recovered] products held in named locals
        normal.y = 1.0f; // [CHOSEN, not recovered] statement position before z and x
        normal.z = dz; // [CHOSEN, not recovered] component store order by listing, form chosen
        normal.x = dx; // [CHOSEN, not recovered] component store order by listing, form chosen
    }
    const float lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z; // [CHOSEN, not recovered] local form follows internalPhongGetNormal
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON) return; // [CHOSEN, not recovered] tolerance follows internalPhongGetNormal
    if (fabsf(lengthSq) < FLT_EPSILON) { // [CHOSEN, not recovered] tolerance follows internalPhongGetNormal
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Degenerate heightmap normal, squared length " << lengthSq; // [CHOSEN, not recovered] removed diagnostic, text guessed
        normal.set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] setter form follows internalPhongGetNormal
        return;
    }
    const float inverseLength = 1.0f / sqrtf(lengthSq); // [CHOSEN, not recovered] reciprocal local follows internalPhongGetNormal
    normal.x *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
    normal.y *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
    normal.z *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
#else // [CHOSEN, not recovered] existing platform split retained
    const float gx = x * m_invScale.x, gz = z * m_invScale.z; // [CHOSEN, not recovered] alternate platform branch, grid locals guessed
    const int ix = static_cast<int>(floorf(gx)), iz = static_cast<int>(floorf(gz)); // [CHOSEN, not recovered] alternate platform branch, cast spelling guessed
    const float fx = gx - static_cast<float>(ix), fz = gz - static_cast<float>(iz); // [CHOSEN, not recovered] alternate platform branch, fraction locals guessed
    const float h10 = static_cast<float>(getHeightFromGrid(ix + 1, iz)); // [CHOSEN, not recovered] alternate platform branch, local name guessed
    const float h01 = static_cast<float>(getHeightFromGrid(ix, iz + 1)); // [CHOSEN, not recovered] alternate platform branch, local name guessed
    const float slopeScale = m_invScale.x * m_scale.y; // [CHOSEN, not recovered] alternate platform branch, operand order guessed
    if (fx + fz < 1.0f) // [CHOSEN, not recovered] alternate platform branch, test spelling guessed
    {
        const float h00 = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] alternate platform branch, local name guessed
        normal.x = -((h10 - h00) * slopeScale); // [CHOSEN, not recovered] alternate platform branch, store form guessed
        normal.z = -((h01 - h00) * slopeScale); // [CHOSEN, not recovered] alternate platform branch, store form guessed
    }
    else
    {
        const float h11 = static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)); // [CHOSEN, not recovered] alternate platform branch, local name guessed
        normal.x = (h01 - h11) * slopeScale; // [CHOSEN, not recovered] alternate platform branch, store form guessed
        normal.z = (h10 - h11) * slopeScale; // [CHOSEN, not recovered] alternate platform branch, store form guessed
    }
    normal.y = 1.0f; // [CHOSEN, not recovered] alternate platform branch, statement position guessed
    normalizeHeightmapQueryNormal(normal); // [CHOSEN, not recovered] alternate platform branch, helper name guessed
#endif
}


 
void Heightmap::getNormalInWorldCoords(float x, float z, Vec3& normal) const
{
    getNormalInLocalCoords(x - static_cast<float>(m_posX), z - static_cast<float>(m_posZ), normal);
}
void Heightmap::getNormalInLocalCoords(const Vec3& p, Vec3& normal) const
{
    getNormalInLocalCoords(p.x, p.z, normal);
}
void Heightmap::getNormalInWorldCoords(const Vec3& p, Vec3& normal) const
{
    const float z = p.z - static_cast<float>(m_posZ);
    const float x = p.x - static_cast<float>(m_posX);
    getNormalInLocalCoords(x, z, normal);
}

 
 
void Heightmap::getTriangleAndNormalAndMaterialInLocalCoords(
        float x, float z, Vec3& normal, Vec3& v0, Vec3& v1, Vec3& v2, // [CHOSEN, not recovered] parameter names retained from reconstruction
        unsigned char& material) const // [CHOSEN, not recovered] parameter names retained from reconstruction
{
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split retained
    const float gx = m_invScale.x * x; // [CHOSEN, not recovered] grid local form follows nearby queries
    const float gz = m_invScale.z * z; // [CHOSEN, not recovered] grid local form follows nearby queries
    const float bx = floorf(gx); // [CHOSEN, not recovered] floor result kept in named local
    const float bz = floorf(gz); // [CHOSEN, not recovered] floor result kept in named local
    const int ix = static_cast<int>(bx); // [CHOSEN, not recovered] cast spelling and local name
    const int iz = static_cast<int>(bz); // [CHOSEN, not recovered] cast spelling and local name
    material = getMaterialFromGrid(ix, iz);
    if (1.0f - (gx - bx) > gz - bz) // [CHOSEN, not recovered] test form follows getSquareInLocalCoords
    {
        v0.set(bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz)) * m_scale.y, bz * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
        v1.set((bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz)) * m_scale.y, bz * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
        v2.set(bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz + 1)) * m_scale.y, (bz + 1.0f) * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
    }
    else
    {
        v0.set(bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz + 1)) * m_scale.y, (bz + 1.0f) * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
        v1.set((bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz)) * m_scale.y, bz * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
        v2.set((bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)) * m_scale.y, (bz + 1.0f) * m_scale.z); // [CHOSEN, not recovered] setter form follows square query
    }

    { // [CHOSEN, not recovered] limit edge lifetime to cross product
        const float* p0 = &v0.x; // [CHOSEN, not recovered] component access for edge load order
        const float* p2 = &v2.x; // [CHOSEN, not recovered] component access for edge load order
        const float* p1 = &v1.x; // [CHOSEN, not recovered] component access for edge load order
        const Vec3 edge2(p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]); // [CHOSEN, not recovered] construct edge from contiguous components
        const Vec3 edge1(p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]); // [CHOSEN, not recovered] construct edge from contiguous components
        normal.x = edge2.y * edge1.z - edge2.z * edge1.y; // [CHOSEN, not recovered] component form follows internalPhongGetNormal
        normal.y = edge2.z * edge1.x - edge2.x * edge1.z; // [CHOSEN, not recovered] component form follows internalPhongGetNormal
        normal.z = edge2.x * edge1.y - edge2.y * edge1.x; // [CHOSEN, not recovered] component form follows internalPhongGetNormal
    } // [CHOSEN, not recovered] end of chosen edge scope
    const float lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z; // [CHOSEN, not recovered] local form follows internalPhongGetNormal
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON) // [CHOSEN, not recovered] tolerance follows internalPhongGetNormal
        return;
    if (fabsf(lengthSq) < FLT_EPSILON) // [CHOSEN, not recovered] tolerance follows internalPhongGetNormal
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Degenerate heightmap triangle, squared normal length " << lengthSq; // [CHOSEN, not recovered] removed diagnostic, text guessed
        normal.set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] setter form follows internalPhongGetNormal
        return;
    }
    const float inverseLength = 1.0f / sqrtf(lengthSq); // [CHOSEN, not recovered] reciprocal local follows internalPhongGetNormal
    normal.x *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
    normal.y *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
    normal.z *= inverseLength; // [CHOSEN, not recovered] compound assignment follows internalPhongGetNormal
#else // [CHOSEN, not recovered] existing platform split retained
    const float gx = x * m_invScale.x, gz = z * m_invScale.z; // [CHOSEN, not recovered] existing alternate source form retained
    const float bx = floorf(gx), bz = floorf(gz); // [CHOSEN, not recovered] existing alternate source form retained
    const int ix = static_cast<int>(bx), iz = static_cast<int>(bz); // [CHOSEN, not recovered] existing alternate source form retained
    material = getMaterialFromGrid(ix, iz); // [CHOSEN, not recovered] existing alternate source form retained
    if (1.0f - (gx - bx) > gz - bz) // [CHOSEN, not recovered] existing alternate source form retained
    {
        v0 = Vec3{bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  bz * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
        v1 = Vec3{(bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  bz * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
        v2 = Vec3{bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz + 1)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  (bz + 1.0f) * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
    }
    else // [CHOSEN, not recovered] existing alternate source form retained
    {
        v0 = Vec3{bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz + 1)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  (bz + 1.0f) * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
        v1 = Vec3{(bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  bz * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
        v2 = Vec3{(bx + 1.0f) * m_scale.x, // [CHOSEN, not recovered] existing alternate source form retained
                  static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)) * m_scale.y, // [CHOSEN, not recovered] existing alternate source form retained
                  (bz + 1.0f) * m_scale.z}; // [CHOSEN, not recovered] existing alternate source form retained
    }
    const Vec3 edge1(v1.x - v0.x, v1.y - v0.y, v1.z - v0.z); // [CHOSEN, not recovered] existing alternate source form retained
    const Vec3 edge2(v2.x - v0.x, v2.y - v0.y, v2.z - v0.z); // [CHOSEN, not recovered] existing alternate source form retained
    normal.x = edge2.y * edge1.z - edge2.z * edge1.y; // [CHOSEN, not recovered] existing alternate source form retained
    normal.y = edge2.z * edge1.x - edge2.x * edge1.z; // [CHOSEN, not recovered] existing alternate source form retained
    normal.z = edge2.x * edge1.y - edge2.y * edge1.x; // [CHOSEN, not recovered] existing alternate source form retained
    normalizeHeightmapQueryNormal(normal); // [CHOSEN, not recovered] fallback helper and epsilon retained
#endif // [CHOSEN, not recovered] existing platform split retained
}

 
void Heightmap::getTriangleAndNormalAndMaterialInWorldCoords(
        float x, float z, Vec3& normal, Vec3& v0, Vec3& v1, Vec3& v2,
        unsigned char& material) const
{
    getTriangleAndNormalAndMaterialInLocalCoords(x - static_cast<float>(m_posX),
        z - static_cast<float>(m_posZ), normal, v0, v1, v2, material);
    v0.x += static_cast<float>(m_posX); v0.z += static_cast<float>(m_posZ);
    v1.x += static_cast<float>(m_posX); v1.z += static_cast<float>(m_posZ);
    v2.x += static_cast<float>(m_posX); v2.z += static_cast<float>(m_posZ);
}

 
 
inline void setHeightmapVec3(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    v.x = x;
    v.y = y;
    v.z = z;
}

void Heightmap::getSquareInLocalCoords(float x, float z, Vec3* corners, bool& flipped) const
{
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float gx = x * m_invScale.x;
    const float gz = z * m_invScale.z;
    const float bx = floorf(gx);
    const float bz = floorf(gz);
    const int ix = (int)bx;
    const int iz = (int)bz;
    if (1.0f - (gx - bx) > gz - bz)
        flipped = true;
    else
        flipped = false;

    setHeightmapVec3(corners[0], bx * m_scale.x,
                     (float)getHeightFromGrid(ix, iz) * m_scale.y,
                     bz * m_scale.z);
    setHeightmapVec3(corners[1], (bx + 1.0f) * m_scale.x,
                     (float)getHeightFromGrid(ix + 1, iz) * m_scale.y,
                     bz * m_scale.z);
    setHeightmapVec3(corners[2], bx * m_scale.x,
                     (float)getHeightFromGrid(ix, iz + 1) * m_scale.y,
                     (bz + 1.0f) * m_scale.z);
    setHeightmapVec3(corners[3], (bx + 1.0f) * m_scale.x,
                     (float)getHeightFromGrid(ix + 1, iz + 1) * m_scale.y,
                     (bz + 1.0f) * m_scale.z);
#else
    const float gx = x * m_invScale.x, gz = z * m_invScale.z;
    const float bx = floorf(gx), bz = floorf(gz);
    const int ix = static_cast<int>(bx), iz = static_cast<int>(bz);
    flipped = 1.0f - (gx - bx) > gz - bz;
    corners[0] = Vec3{bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz)) * m_scale.y,
                      bz * m_scale.z};
    corners[1] = Vec3{(bx + 1.0f) * m_scale.x, static_cast<float>(getHeightFromGrid(ix + 1, iz)) * m_scale.y,
                      bz * m_scale.z};
    corners[2] = Vec3{bx * m_scale.x, static_cast<float>(getHeightFromGrid(ix, iz + 1)) * m_scale.y,
                      (bz + 1.0f) * m_scale.z};
    corners[3] = Vec3{(bx + 1.0f) * m_scale.x,
                      static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)) * m_scale.y,
                      (bz + 1.0f) * m_scale.z};
#endif
}

 
void Heightmap::getSquareInWorldCoords(float x, float z, Vec3* corners, bool& flipped) const
{
    getSquareInLocalCoords(x - static_cast<float>(m_posX), z - static_cast<float>(m_posZ), corners, flipped);
    for (unsigned int i = 0; i < 4; ++i)
    {
        Vec3& corner = corners[i];
        corner.x += static_cast<float>(m_posX);
        corner.z += static_cast<float>(m_posZ);
    }
}

 
 
 
void Heightmap::internalPhongGetNormal(int x, int z, Vec3& normal) const
/* RECON: different 33:23290 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    Vec3 edgeX;
    Vec3 edgeZ;
    const float height = (float)getHeightFromGrid(x, z);
    setHeightmapVec3(edgeX, m_scale.x,
                     ((float)getHeightFromGrid(x + 1, z) - height) * m_scale.y,
                     0.0f);
    setHeightmapVec3(edgeZ, 0.0f,
                     ((float)getHeightFromGrid(x, z + 1) - height) * m_scale.y,
                     m_scale.x);

    normal.x = edgeZ.y * edgeX.z - edgeZ.z * edgeX.y;
    normal.y = edgeZ.z * edgeX.x - edgeZ.x * edgeX.z;
    normal.z = edgeZ.x * edgeX.y - edgeZ.y * edgeX.x;

    const float lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(lengthSq) < FLT_EPSILON)
    {
        setHeightmapVec3(normal, 0.0f, 0.0f, 0.0f);
        return;
    }
    const float inverseLength = 1.0f / sqrtf(lengthSq);
    normal.x *= inverseLength;
    normal.y *= inverseLength;
    normal.z *= inverseLength;
#else
    const float height = static_cast<float>(getHeightFromGrid(x, z));
#if !defined(_WIN32)
    const float edgeX = m_scale.x;  
#endif
    const float heightX = static_cast<float>(getHeightFromGrid(x + 1, z));
#if defined(_WIN32)
    const float edgeX = m_scale.x;  
#endif
    const float dyX = (heightX - height) * m_scale.y;
    const float heightZ = static_cast<float>(getHeightFromGrid(x, z + 1));
#if defined(_WIN32)
    const float edgeZ = edgeX;  
#else
    const float edgeZ = m_scale.x;
#endif
    const float dyZ = (heightZ - height) * m_scale.y;
    normal.x = dyZ * 0.0f - edgeZ * dyX;
    normal.y = edgeZ * edgeX - 0.0f * 0.0f;
    normal.z = dyX * 0.0f - dyZ * edgeX;
    normalizeHeightmapQueryNormal(normal);
#endif
}

 
 
#if DEDICATED && !defined(_MSC_VER)
#endif

static inline void assignPhongNormal(Vec3& out, const Vec3& value)
/* RECON: unverified */ {
    float* components = &out.x;
    components[0] = value.x;
    components[1] = value.y;
    components[2] = value.z;
}

static inline void normalizePhongNormal(Vec3& value)
/* RECON: unverified */ {
    float length = value.x * value.x + value.y * value.y + value.z * value.z;
    if (fabsf(length - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(length) < FLT_EPSILON)
    {
        value.x = 0.0f;
        value.y = 0.0f;
        value.z = 0.0f;
        return;
    }
    length = 1.0f / sqrtf(length);
    value.x *= length;
    value.y *= length;
    value.z *= length;
}

void Heightmap::getPhongInterpolation(float x, float z, Vec3& normal) const
{
    float fx = m_invScale.x * x;
    float fz = m_invScale.z * z;
    const int ix = static_cast<int>(floorf(fx));
    const int iz = static_cast<int>(floorf(fz));
    fx -= static_cast<float>(ix);
    fz -= static_cast<float>(iz);

    Vec3 corners[4];
    internalPhongGetNormal(ix, iz, corners[0]);
    internalPhongGetNormal(ix + 1, iz, corners[1]);
    internalPhongGetNormal(ix, iz + 1, corners[2]);
    internalPhongGetNormal(ix + 1, iz + 1, corners[3]);

    Vec3 rows[2];
    assignPhongNormal(rows[0], corners[0].scaledBy(1.0f - fx).plus(corners[1].scaledBy(fx)));
    normalizePhongNormal(rows[0]);
    assignPhongNormal(rows[1], corners[2].scaledBy(1.0f - fx).plus(corners[3].scaledBy(fx)));
    normalizePhongNormal(rows[1]);
    assignPhongNormal(normal, rows[0].scaledBy(1.0f - fz).plus(rows[1].scaledBy(fz)));
    normalizePhongNormal(normal);
}

 
 
TerrainContactHeight Heightmap::getHeightAndNormalInLocalCoords(float x, float z, Vec3& normal,
                                                 unsigned char& material) const
/* RECON: different 33:16904 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    const float gx=((float)((((x))*((m_invScale.x)))));
    const float gz=((float)((((z))*((m_invScale.z)))));
    const int ix=((int)((::floorf(gx))));
    const int iz=((int)((::floorf(gz))));
    material=getMaterialFromGrid(ix,iz);
    const float fx=((float)((((gx))-((static_cast<float>(ix))))));
    const float fz=((float)((((gz))-((static_cast<float>(iz))))));
    const int nextX=((int)(static_cast<int64_t>(ix)+1));
    const int nextZ=((int)(static_cast<int64_t>(iz)+1));
    const float h10=static_cast<float>(getHeightFromGrid(nextX,iz));
    const float h01=static_cast<float>(getHeightFromGrid(ix,nextZ));
    const float slope=((float)((((m_invScale.x))*((m_scale.y)))));
    const bool upper=(((fx))>((0))) && (((fz))>((0)))
        && !(((1))>((((fx))+((fz)))));
    const float base=static_cast<float>(getHeightFromGrid(upper?nextX:ix,upper?nextZ:iz));
    float height=terrain_contact_arithmetic::triangle(fx,fz,h10,h01,base,slope,normal);
    if (m_usePhongNormalInterpolation) {
        height=(((float)(height)));
        getPhongInterpolation(x,z,normal);
    } else terrain_contact_arithmetic::normalize(normal,height);
    return ((height)*((m_scale.y)));
#else
    const float gx = x * m_invScale.x;
    const float gz = z * m_invScale.z;
    const int ix = static_cast<int>(floorf(gx));
    const int iz = static_cast<int>(floorf(gz));
    material = getMaterialFromGrid(ix, iz);                           
    const float fx = gx - static_cast<float>(ix);
    const float fz = gz - static_cast<float>(iz);
    const float h10 = static_cast<float>(getHeightFromGrid(ix + 1, iz));    
    const float h01 = static_cast<float>(getHeightFromGrid(ix, iz + 1));
    const float s = m_invScale.x * m_scale.y;

    float height;
    if (fx <= 0.0f)
    {
        const float h00 = static_cast<float>(getHeightFromGrid(ix, iz));
        const float dz = h01 - h00;
        if (fz <= 0.0f)
            height = h00;
        else
            height = fz * dz + h00;
        normal.y = 1.0f;
        normal.x = -((h10 - h00) * s);
        normal.z = -(dz * s);
    }
    else if (fz <= 0.0f)
    {
        const float h00 = static_cast<float>(getHeightFromGrid(ix, iz));
        const float dx = h10 - h00;
        height = fx * dx + h00;
        normal.x = -(dx * s);
        normal.y = 1.0f;
        normal.z = -((h01 - h00) * s);
    }
    else if (fz + fx < 1.0f)
    {
        const float h00 = static_cast<float>(getHeightFromGrid(ix, iz));
        const float dx = h10 - h00;
        const float dz = h01 - h00;
        normal.y = 1.0f;
        normal.x = -(dx * s);
        height = fz * dz + fx * dx + h00;
        normal.z = -(dz * s);
    }
    else
    {
        const float h11 = static_cast<float>(getHeightFromGrid(ix + 1, iz + 1));
        const float dx = h01 - h11;
        const float dz = h10 - h11;
        normal.y = 1.0f;
        normal.x = dx * s;
        height = (1.0f - fx) * dx + h11 + (1.0f - fz) * dz;
        normal.z = dz * s;
    }

    if (m_usePhongNormalInterpolation)                                
    {
        getPhongInterpolation(x, z, normal);
    }
    else
    {
        const float nn = normal.y * normal.y + normal.x * normal.x + normal.z * normal.z;
        if (fabsf(nn - 1.0f) >= FLT_EPSILON)
        {
            if (fabsf(nn) >= FLT_EPSILON)
            {
                const float inv = 1.0f / sqrtf(nn);
                normal.x = normal.x * inv;
                normal.y = normal.y * inv;
                normal.z = inv * normal.z;
            }
            else
            {
                normal.x = normal.y = normal.z = 0.0f;
            }
        }
    }
    return height * m_scale.y;
#endif
}

 
TerrainContactHeight Heightmap::getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                 unsigned char& material) const
{
    return getHeightAndNormalInLocalCoords(x - static_cast<float>(m_posX),
                                           z - static_cast<float>(m_posZ), normal, material);
}

 
 
 
inline Vec3 vec3Difference(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    return Vec3(self.x - rhs.x, self.y - rhs.y, self.z - rhs.z);
}

bool Heightmap::intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                          float& hitFraction, Vec3& hitNormal,
                                          unsigned char& material, bool twoSided)
/* RECON: different 33:39363 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    Vec3 offset(static_cast<float>(m_posX), 0.0f, static_cast<float>(m_posZ));
    if (intersectRayInLocalCoords(vec3Difference(from, offset), vec3Difference(to, offset),
                                  hitPoint, hitFraction, hitNormal, material, twoSided))
    {
        hitPoint.x = hitPoint.x + offset.x;
        hitPoint.y = hitPoint.y + offset.y;
        hitPoint.z = hitPoint.z + offset.z;
        return true;
    }
    return false;
#else
    Vec3 localFrom;
    localFrom.x = from.x - static_cast<float>(m_posX);
    localFrom.y = from.y;
    localFrom.z = from.z - static_cast<float>(m_posZ);
    Vec3 localTo;
    localTo.x = to.x - static_cast<float>(m_posX);
    localTo.y = to.y;
    localTo.z = to.z - static_cast<float>(m_posZ);

    if (!intersectRayInLocalCoords(localFrom, localTo, hitPoint, hitFraction,
                                   hitNormal, material, twoSided))
        return false;

    hitPoint.x += static_cast<float>(m_posX);
    hitPoint.z += static_cast<float>(m_posZ);
    return true;
#endif
}

bool Heightmap::intersectRayInLocalCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                          float& hitFraction, Vec3& hitNormal,
                                          unsigned char& material, bool twoSided)
/* RECON: different 33:57804 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float halfX=(static_cast<float>(m_halfSizeX)),halfZ=(static_cast<float>(m_halfSizeZ));
    const float startX=(((((from.x))*((m_invScale.x))))+(halfX));
    const float startZ=(((((from.z))*((m_invScale.z))))+(halfZ));
    const float fromY=from.y,toY=to.y;
    const float endX=(((((to.x))*((m_invScale.x))))+(halfX));
    const float endZ=(((((to.z))*((m_invScale.z))))+(halfZ));
    const float dx=((endX)-(startX)),dy=(((toY))-((fromY))),dz=((endZ)-(startZ));
    m_rayZeroDeltaX=(((FLT_EPSILON))>=((std::fabs(((float)(((dx)-((0)))))))));
    if (!m_rayZeroDeltaX) {
        m_rayDzOverDx=((float)(((dz)/(dx))));
        m_rayDyOverDx=((float)(((dy)/(dx))));
    }
    m_rayZeroDeltaZ=(((FLT_EPSILON))>=((((float)(fabsf(((dz)-((0)))))))));
    if (!m_rayZeroDeltaZ) {
        m_rayDxOverDz=((float)(((dx)/(dz))));
        m_rayDyOverDz=((float)(((dy)/(dz))));
    }
    if (m_rayZeroDeltaX && m_rayZeroDeltaZ && (((FLT_EPSILON))>=(fabsf(((dy)-((0)))))))
        return false;
    const float fromX=((float)(startX)),fromZ=((float)(startZ)),toX=((float)(endX)),toZ=((float)(endZ));
#else
    const float fromX = from.x * m_invScale.x + static_cast<float>(m_halfSizeX);
    const float fromY = from.y;
    const float fromZ = from.z * m_invScale.z + static_cast<float>(m_halfSizeZ);
    const float toX = to.x * m_invScale.x + static_cast<float>(m_halfSizeX);
    const float toY = to.y;
    const float toZ = to.z * m_invScale.z + static_cast<float>(m_halfSizeZ);

    const float deltaX = toX - fromX;
    const float deltaY = toY - fromY;
    const float deltaZ = toZ - fromZ;
    if (fabsf(deltaX) > FLT_EPSILON)
    {
        const float inverseDeltaX = 1.0f / deltaX;
        m_rayZeroDeltaX = false;
        m_rayDzOverDx = inverseDeltaX * deltaZ;
        m_rayDyOverDx = inverseDeltaX * deltaY;
    }
    else
    {
        m_rayZeroDeltaX = true;
    }
    if (fabsf(deltaZ) > FLT_EPSILON)
    {
        const float inverseDeltaZ = 1.0f / deltaZ;
        m_rayZeroDeltaZ = false;
        m_rayDxOverDz = inverseDeltaZ * deltaX;
        m_rayDyOverDz = inverseDeltaZ * deltaY;
    }
    else
    {
        m_rayZeroDeltaZ = true;
    }
    if (m_rayZeroDeltaX && m_rayZeroDeltaZ && fabsf(deltaY) <= FLT_EPSILON)
        return false;
#endif

    if (!intersectRay(0, 0, 0, fromX, fromY, fromZ, toX, toY, toZ, twoSided))
        return false;

    if (m_rayHitKind == 1 && m_rayWaterHitPoint.y > m_rayHitPoint.y)
    {
        m_rayHitPoint = m_rayWaterHitPoint;
        m_rayHitNormal = m_rayWaterHitNormal;
    }
    else
    {
        m_rayHitKind = -1;
    }

    hitPoint.x = clampHeightmapRayCoordinate(m_rayHitPoint.x,
                                              static_cast<float>(m_sizeX - 1))
                     - static_cast<float>(m_halfSizeX);
    hitPoint.y = m_rayHitPoint.y;
    hitPoint.z = clampHeightmapRayCoordinate(m_rayHitPoint.z,
                                              static_cast<float>(m_sizeZ - 1))
                     - static_cast<float>(m_halfSizeZ);

    if (m_rayHitKind == -1)
#if DEDICATED && !defined(_MSC_VER)
    {
         
        const int iz=((int)(::floorf(hitPoint.z)));
        const int ix=((int)(::floorf(hitPoint.x)));
        material=getMaterialFromGrid(ix,iz);
    }
#else
        material = getMaterialFromGrid(static_cast<int>(floorf(hitPoint.x)),
                                       static_cast<int>(floorf(hitPoint.z)));
#endif
    else
        material = static_cast<unsigned char>(m_rayHitKind);

    hitPoint.x *= m_scale.x;
    hitPoint.y *= m_scale.x;
    hitPoint.z *= m_scale.x;
    hitFraction = m_rayHitFraction;
    hitNormal = m_rayHitNormal;
    return true;
}

bool Heightmap::splitVerticalRay(float fromX, float fromY, float fromZ, float splitZ,
                                 float& outX, float& outY, float& outZ) const
/* RECON: different 33:34231 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float delta=(((splitZ))-((fromZ)));
    outY=((float)((((((m_rayDyOverDz))*(delta)))+((fromY)))));
    outZ=splitZ;
    float x=(fromX);
    if (!m_rayZeroDeltaX) x=((x)+((((m_rayDxOverDz))*(delta))));
    const float tested=((float)(((delta)-((0)))));
    outX=((float)(x));
    return !(fabsf(tested) <= FLT_EPSILON);
#else
    const float delta = splitZ - fromZ;
    outY = m_rayDyOverDz * delta + fromY;
    outZ = splitZ;
    outX = fromX;
    if (!m_rayZeroDeltaX)
        outX += m_rayDxOverDz * delta;
    return fabsf(delta) > FLT_EPSILON;
#endif
}

bool Heightmap::splitHorizontalRay(float fromX, float fromY, float fromZ, float splitX,
                                   float& outX, float& outY, float& outZ) const
/* RECON: different 33:39985 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float delta=(((splitX))-((fromX)));
    outY=((float)((((((m_rayDyOverDx))*(delta)))+((fromY)))));
    outX=splitX;
    float z=(fromZ);
    if (!m_rayZeroDeltaZ) z=((z)+((((m_rayDzOverDx))*(delta))));
    const float tested=((float)(((delta)-((0)))));
    outZ=((float)(z));
    return !(fabsf(tested) <= FLT_EPSILON);
#else
    const float delta = splitX - fromX;
    outY = m_rayDyOverDx * delta + fromY;
    outX = splitX;
    outZ = fromZ;
    if (!m_rayZeroDeltaZ)
        outZ += m_rayDzOverDx * delta;
    return fabsf(delta) > FLT_EPSILON;
#endif
}

bool Heightmap::intersectRay(int level, int cellX, int cellZ,
                             float fromX, float fromY, float fromZ,
                             float toX, float toY, float toZ, bool twoSided)
/* RECON: different 33:20960 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    if (level != m_quadTreeLevels)
    {
        const int dimension = 1 << level;
        const int nodeIndex = cellX + dimension * cellZ;
        float maximumHeight=(static_cast<float>(m_quadTree[level][nodeIndex] << 8));
        float waterMaximumHeight=(0);
        if (m_waterQuadTree)
        {
            const int waterMaximum = level == m_quadTreeLevels - 1
                ? m_waterQuadTree[level - 1][cellX / 2 + (dimension / 2) * (cellZ / 2)] << 8
                : m_waterQuadTree[level][nodeIndex] << 8;
            waterMaximumHeight=(static_cast<float>(waterMaximum));
        }
         
        if (!((maximumHeight)>(waterMaximumHeight))) maximumHeight=waterMaximumHeight;
        maximumHeight=((maximumHeight)*((m_scale.y)));
        if ((((fromY))>(maximumHeight)) && (((toY))>(maximumHeight)))
            return false;

        const int span = 1 << (m_quadTreeLevels - level);
        const float midX = heightmap_ray_arithmetic::midpointX(cellX,span);
        const float midZ = heightmap_ray_arithmetic::midpointZ(cellZ,span);
        const int nextLevel = level + 1;
        const int childX = 2 * cellX;
        const int childZ = 2 * cellZ;
        float splitX1, splitY1, splitZ1;
        float splitX2, splitY2, splitZ2;

        if (!(((midX))>((fromX))))
        {
            if (!(((midX))>((toX))))
            {
                if (!((midZ)>((fromZ))))
                {
                    if (((midZ)>((toZ))))
                    {
                        if (splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                             splitX1, splitY1, splitZ1) &&
                            intersectRay(nextLevel, childX + 1, childZ + 1,
                                         fromX, fromY, fromZ,
                                         splitX1, splitY1, splitZ1, twoSided))
                            return true;
                        return intersectRay(nextLevel, childX + 1, childZ,
                                            splitX1, splitY1, splitZ1,
                                            toX, toY, toZ, twoSided);
                    }
                    return intersectRay(nextLevel, childX + 1, childZ + 1,
                                        fromX, fromY, fromZ, toX, toY, toZ, twoSided);
                }

                if (!((midZ)>=((toZ))))
                {
                    splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                     splitX1, splitY1, splitZ1);
                    if (intersectRay(nextLevel, childX + 1, childZ,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX + 1, childZ + 1,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }
                return intersectRay(nextLevel, childX + 1, childZ,
                                    fromX, fromY, fromZ, toX, toY, toZ, twoSided);
            }

            if (!((midZ)>((fromZ))))
            {
                if (!((midZ)>((toZ))))
                {
                    if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                           splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX + 1, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ + 1,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }

                if (heightmap_ray_arithmetic::crossesAbove(midX,fromX,fromZ,m_rayDzOverDx,midZ))
                {
                     
                    const float savedMidZ=((float)(midZ));
                    if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                           splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX + 1, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    if (splitVerticalRay(splitX1, splitY1, splitZ1, savedMidZ,
                                         splitX2, splitY2, splitZ2) &&
                        intersectRay(nextLevel, childX, childZ + 1,
                                     splitX1, splitY1, splitZ1,
                                     splitX2, splitY2, splitZ2, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ,
                                        splitX2, splitY2, splitZ2,
                                        toX, toY, toZ, twoSided);
                }

                if (splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                     splitX1, splitY1, splitZ1) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                                       splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

            if (((midZ)>=((toZ))))
            {
                if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                       splitX1, splitY1, splitZ1) &&
                    intersectRay(nextLevel, childX + 1, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }

            if (heightmap_ray_arithmetic::crossesAbove(midX,fromX,fromZ,m_rayDzOverDx,midZ))
            {
                splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                 splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX + 1, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                                       splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ + 1,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

             
            const float savedMidZ=((float)(midZ));
            if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1) &&
                intersectRay(nextLevel, childX + 1, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitVerticalRay(splitX1, splitY1, splitZ1, savedMidZ,
                             splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX, childZ + 1,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

        if ((((midX))>=((toX))))
        {
            if (!((midZ)>((fromZ))))
            {
                if (((midZ)>((toZ))))
                {
                    if (splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                         splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }
                return intersectRay(nextLevel, childX, childZ + 1,
                                    fromX, fromY, fromZ, toX, toY, toZ, twoSided);
            }

            if (!((midZ)>=((toZ))))
            {
                splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                 splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ + 1,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }
            return intersectRay(nextLevel, childX, childZ,
                                fromX, fromY, fromZ, toX, toY, toZ, twoSided);
        }

        if (!((midZ)>((fromZ))))
        {
            if (!((midZ)>((toZ))))
            {
                splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX + 1, childZ + 1,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }

            if (heightmap_ray_arithmetic::crossesAbove(midX,fromX,fromZ,m_rayDzOverDx,midZ))
            {
                 
                const float savedMidZ=((float)(midZ));
                splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitVerticalRay(splitX1, splitY1, splitZ1, savedMidZ,
                                     splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX + 1, childZ,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

            if (splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                                 splitX1, splitY1, splitZ1) &&
                intersectRay(nextLevel, childX, childZ + 1,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                               splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

        if (((midZ)>=((toZ))))
        {
            splitHorizontalRay(fromX, fromY, fromZ, midX,
                               splitX1, splitY1, splitZ1);
            if (intersectRay(nextLevel, childX, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ,
                                splitX1, splitY1, splitZ1,
                                toX, toY, toZ, twoSided);
        }

        if (heightmap_ray_arithmetic::crossesAbove(midX,fromX,fromZ,m_rayDzOverDx,midZ))
        {
            splitVerticalRay(fromX, fromY, fromZ, ((float)(midZ)),
                             splitX1, splitY1, splitZ1);
            if (intersectRay(nextLevel, childX, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                               splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ + 1,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ + 1,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

         
        const float savedMidZ=((float)(midZ));
        splitHorizontalRay(fromX, fromY, fromZ, midX,
                           splitX1, splitY1, splitZ1);
        if (intersectRay(nextLevel, childX, childZ,
                         fromX, fromY, fromZ,
                         splitX1, splitY1, splitZ1, twoSided))
            return true;
        splitVerticalRay(splitX1, splitY1, splitZ1, savedMidZ,
                         splitX2, splitY2, splitZ2);
        if (intersectRay(nextLevel, childX + 1, childZ,
                         splitX1, splitY1, splitZ1,
                         splitX2, splitY2, splitZ2, twoSided))
            return true;
        return intersectRay(nextLevel, childX + 1, childZ + 1,
                            splitX2, splitY2, splitZ2,
                            toX, toY, toZ, twoSided);
    }

    m_rayHitKind = -1;
    if (twoSided && m_waterData)
    {
        const int waterIndex = cellX / 2 + (cellZ / 2) * ((m_sizeX - 1) / 2);
        const float waterLevel = m_waterData[waterIndex];
        if (((((fromY))>((waterLevel))) && (((waterLevel))>=((toY)))) ||
            ((((waterLevel))>((fromY))) && (((toY))>=((waterLevel)))))
        {
            const float fraction=(((1))-((((((toY))-((waterLevel))))/((((toY))-((fromY)))))));
            m_rayWaterHitPoint.x=((float)((((((((toX))-((fromX))))*(fraction)))+((fromX)))));
            m_rayWaterHitPoint.y=((float)((((m_invScale.x))*((waterLevel)))));
            m_rayWaterHitPoint.z=((float)((((((((toZ))-((fromZ))))*(fraction)))+((fromZ)))));
            m_rayWaterHitNormal=Vec3(0,1,0);
            m_rayHitKind=1;
            m_rayHitPoint.y=-FLT_MAX;
        }
    }

    int h00 = 0;
    int h10 = 0;
    int h11 = 0;
    int h01 = 0;
    const int heightIndex = cellX + m_sizeX * cellZ;
    if (m_bitResolution == 8)
    {
        const unsigned char* heights = static_cast<const unsigned char*>(m_heightData) + heightIndex;
        h00 = heights[0];
        h10 = heights[1];
        h11 = heights[m_sizeX + 1];
        h01 = heights[m_sizeX];
    }
    else if (m_bitResolution == 16)
    {
        const unsigned short* heights = static_cast<const unsigned short*>(m_heightData) + heightIndex;
        h00 = heights[0];
        h10 = heights[1];
        h11 = heights[m_sizeX + 1];
        h01 = heights[m_sizeX];
    }
    else
    {
        Debug(DEBUGTYPE_6, "Physics/Heightmap.cpp", 1217, __FUNCTION__)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
    }

    return heightmap_ray_arithmetic::leaf(cellX,cellZ,Vec3(fromX,fromY,fromZ),Vec3(toX,toY,toZ),
        m_scale.y,m_invScale.x,h00,h10,h11,h01,m_rayHitPoint,m_rayHitNormal,m_rayHitFraction,
        s_heightmapRayInsideCount,s_heightmapRayCrossingCount) || m_rayHitKind==1;
#else
    if (level != m_quadTreeLevels)
    {
        const int dimension = 1 << level;
        const int nodeIndex = cellX + dimension * cellZ;
        float maximumHeight = static_cast<float>(m_quadTree[level][nodeIndex] << 8);
        if (m_waterQuadTree)
        {
            int waterMaximum;
            if (level == m_quadTreeLevels - 1)
            {
                const int waterDimension = dimension / 2;
                waterMaximum = m_waterQuadTree[level - 1]
                    [cellX / 2 + waterDimension * (cellZ / 2)] << 8;
            }
            else
            {
                waterMaximum = m_waterQuadTree[level][nodeIndex] << 8;
            }
            const float waterMaximumHeight = static_cast<float>(waterMaximum);
            if (maximumHeight <= waterMaximumHeight)
                maximumHeight = waterMaximumHeight;
        }
        maximumHeight *= m_scale.y;
        if (fromY > maximumHeight && toY > maximumHeight)
            return false;

        const int span = 1 << (m_quadTreeLevels - level);
        const float midX = (static_cast<float>(cellX) + 0.5f) * static_cast<float>(span);
        const float midZ = (static_cast<float>(cellZ) + 0.5f) * static_cast<float>(span);
        const int nextLevel = level + 1;
        const int childX = 2 * cellX;
        const int childZ = 2 * cellZ;
        float splitX1, splitY1, splitZ1;
        float splitX2, splitY2, splitZ2;

        if (fromX >= midX)
        {
            if (toX >= midX)
            {
                if (fromZ >= midZ)
                {
                    if (toZ < midZ)
                    {
                        if (splitVerticalRay(fromX, fromY, fromZ, midZ,
                                             splitX1, splitY1, splitZ1) &&
                            intersectRay(nextLevel, childX + 1, childZ + 1,
                                         fromX, fromY, fromZ,
                                         splitX1, splitY1, splitZ1, twoSided))
                            return true;
                        return intersectRay(nextLevel, childX + 1, childZ,
                                            splitX1, splitY1, splitZ1,
                                            toX, toY, toZ, twoSided);
                    }
                    return intersectRay(nextLevel, childX + 1, childZ + 1,
                                        fromX, fromY, fromZ, toX, toY, toZ, twoSided);
                }

                if (toZ > midZ)
                {
                    splitVerticalRay(fromX, fromY, fromZ, midZ,
                                     splitX1, splitY1, splitZ1);
                    if (intersectRay(nextLevel, childX + 1, childZ,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX + 1, childZ + 1,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }
                return intersectRay(nextLevel, childX + 1, childZ,
                                    fromX, fromY, fromZ, toX, toY, toZ, twoSided);
            }

            if (fromZ >= midZ)
            {
                if (toZ >= midZ)
                {
                    if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                           splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX + 1, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ + 1,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }

                const float zAtMidX = (midX - fromX) * m_rayDzOverDx + fromZ;
                if (zAtMidX >= midZ)
                {
                    if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                           splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX + 1, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    if (splitVerticalRay(splitX1, splitY1, splitZ1, midZ,
                                         splitX2, splitY2, splitZ2) &&
                        intersectRay(nextLevel, childX, childZ + 1,
                                     splitX1, splitY1, splitZ1,
                                     splitX2, splitY2, splitZ2, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ,
                                        splitX2, splitY2, splitZ2,
                                        toX, toY, toZ, twoSided);
                }

                if (splitVerticalRay(fromX, fromY, fromZ, midZ,
                                     splitX1, splitY1, splitZ1) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                                       splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

            if (toZ <= midZ)
            {
                if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                       splitX1, splitY1, splitZ1) &&
                    intersectRay(nextLevel, childX + 1, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }

            const float zAtMidX = (midX - fromX) * m_rayDzOverDx + fromZ;
            if (zAtMidX >= midZ)
            {
                splitVerticalRay(fromX, fromY, fromZ, midZ,
                                 splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX + 1, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                                       splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ + 1,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

            if (splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1) &&
                intersectRay(nextLevel, childX + 1, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitVerticalRay(splitX1, splitY1, splitZ1, midZ,
                             splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX, childZ + 1,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

        if (toX <= midX)
        {
            if (fromZ >= midZ)
            {
                if (toZ < midZ)
                {
                    if (splitVerticalRay(fromX, fromY, fromZ, midZ,
                                         splitX1, splitY1, splitZ1) &&
                        intersectRay(nextLevel, childX, childZ + 1,
                                     fromX, fromY, fromZ,
                                     splitX1, splitY1, splitZ1, twoSided))
                        return true;
                    return intersectRay(nextLevel, childX, childZ,
                                        splitX1, splitY1, splitZ1,
                                        toX, toY, toZ, twoSided);
                }
                return intersectRay(nextLevel, childX, childZ + 1,
                                    fromX, fromY, fromZ, toX, toY, toZ, twoSided);
            }

            if (toZ > midZ)
            {
                splitVerticalRay(fromX, fromY, fromZ, midZ,
                                 splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX, childZ + 1,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }
            return intersectRay(nextLevel, childX, childZ,
                                fromX, fromY, fromZ, toX, toY, toZ, twoSided);
        }

        if (fromZ >= midZ)
        {
            if (toZ >= midZ)
            {
                splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                return intersectRay(nextLevel, childX + 1, childZ + 1,
                                    splitX1, splitY1, splitZ1,
                                    toX, toY, toZ, twoSided);
            }

            const float zAtMidX = (midX - fromX) * m_rayDzOverDx + fromZ;
            if (zAtMidX >= midZ)
            {
                splitHorizontalRay(fromX, fromY, fromZ, midX,
                                   splitX1, splitY1, splitZ1);
                if (intersectRay(nextLevel, childX, childZ + 1,
                                 fromX, fromY, fromZ,
                                 splitX1, splitY1, splitZ1, twoSided))
                    return true;
                if (splitVerticalRay(splitX1, splitY1, splitZ1, midZ,
                                     splitX2, splitY2, splitZ2) &&
                    intersectRay(nextLevel, childX + 1, childZ + 1,
                                 splitX1, splitY1, splitZ1,
                                 splitX2, splitY2, splitZ2, twoSided))
                    return true;
                return intersectRay(nextLevel, childX + 1, childZ,
                                    splitX2, splitY2, splitZ2,
                                    toX, toY, toZ, twoSided);
            }

            if (splitVerticalRay(fromX, fromY, fromZ, midZ,
                                 splitX1, splitY1, splitZ1) &&
                intersectRay(nextLevel, childX, childZ + 1,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                               splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

        if (toZ <= midZ)
        {
            splitHorizontalRay(fromX, fromY, fromZ, midX,
                               splitX1, splitY1, splitZ1);
            if (intersectRay(nextLevel, childX, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ,
                                splitX1, splitY1, splitZ1,
                                toX, toY, toZ, twoSided);
        }

        const float zAtMidX = (midX - fromX) * m_rayDzOverDx + fromZ;
        if (zAtMidX >= midZ)
        {
            splitVerticalRay(fromX, fromY, fromZ, midZ,
                             splitX1, splitY1, splitZ1);
            if (intersectRay(nextLevel, childX, childZ,
                             fromX, fromY, fromZ,
                             splitX1, splitY1, splitZ1, twoSided))
                return true;
            splitHorizontalRay(splitX1, splitY1, splitZ1, midX,
                               splitX2, splitY2, splitZ2);
            if (intersectRay(nextLevel, childX, childZ + 1,
                             splitX1, splitY1, splitZ1,
                             splitX2, splitY2, splitZ2, twoSided))
                return true;
            return intersectRay(nextLevel, childX + 1, childZ + 1,
                                splitX2, splitY2, splitZ2,
                                toX, toY, toZ, twoSided);
        }

        splitHorizontalRay(fromX, fromY, fromZ, midX,
                           splitX1, splitY1, splitZ1);
        if (intersectRay(nextLevel, childX, childZ,
                         fromX, fromY, fromZ,
                         splitX1, splitY1, splitZ1, twoSided))
            return true;
        splitVerticalRay(splitX1, splitY1, splitZ1, midZ,
                         splitX2, splitY2, splitZ2);
        if (intersectRay(nextLevel, childX + 1, childZ,
                         splitX1, splitY1, splitZ1,
                         splitX2, splitY2, splitZ2, twoSided))
            return true;
        return intersectRay(nextLevel, childX + 1, childZ + 1,
                            splitX2, splitY2, splitZ2,
                            toX, toY, toZ, twoSided);
    }

    m_rayHitKind = -1;
    if (twoSided && m_waterData)
    {
        const int waterIndex = cellX / 2 + (cellZ / 2) * ((m_sizeX - 1) / 2);
        const float waterLevel = m_waterData[waterIndex];
        if ((fromY > waterLevel && toY <= waterLevel) ||
            (fromY < waterLevel && toY >= waterLevel))
        {
            const float fraction = 1.0f - (toY - waterLevel) / (toY - fromY);
            m_rayWaterHitPoint.x = fromX + (toX - fromX) * fraction;
            m_rayWaterHitPoint.y = m_invScale.x * waterLevel;
            m_rayWaterHitPoint.z = fromZ + (toZ - fromZ) * fraction;
            m_rayWaterHitNormal.x = 0.0f;
            m_rayWaterHitNormal.y = 1.0f;
            m_rayWaterHitNormal.z = 0.0f;
            m_rayHitKind = 1;
            m_rayHitPoint.y = -FLT_MAX;
        }
    }

    int h00 = 0;
    int h10 = 0;
    int h11 = 0;
    int h01 = 0;
    const int heightIndex = cellX + m_sizeX * cellZ;
    if (m_bitResolution == 8)
    {
        const unsigned char* heights = static_cast<const unsigned char*>(m_heightData) + heightIndex;
        h00 = heights[0];
        h10 = heights[1];
        h11 = heights[m_sizeX + 1];
        h01 = heights[m_sizeX];
    }
    else if (m_bitResolution == 16)
    {
        const unsigned short* heights = static_cast<const unsigned short*>(m_heightData) + heightIndex;
        h00 = heights[0];
        h10 = heights[1];
        h11 = heights[m_sizeX + 1];
        h01 = heights[m_sizeX];
    }
    else
    {
        Debug(DEBUGTYPE_6, "Physics/Heightmap.cpp", 1217, __FUNCTION__)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
    }

    const float cellOriginX = static_cast<float>(cellX);
    const float cellOriginZ = static_cast<float>(cellZ);
    const float localX = fromX - cellOriginX;
    const float localZ = fromZ - cellOriginZ;
    const float heightScale = m_scale.y * m_invScale.x;
    const float terrainFromY = fromY * m_invScale.x;
    const float terrainToY = toY * m_invScale.x;
    const float deltaX = toX - fromX;
    const float deltaY = terrainToY - terrainFromY;
    const float deltaZ = toZ - fromZ;
    const float endSum = (toX - cellOriginX) + (toZ - cellOriginZ);

    const float height00 = static_cast<float>(h00) * heightScale;
    const float height10 = static_cast<float>(h10) * heightScale;
    const float height11 = static_cast<float>(h11) * heightScale;
    const float height01 = static_cast<float>(h01) * heightScale;

    if (localX + localZ < 1.0f)
    {
        m_rayHitNormal.x = height00 - height10;
        m_rayHitNormal.y = 1.0f;
        m_rayHitNormal.z = height00 - height01;
        normalizeHeightmapRayNormal(m_rayHitNormal);
        m_rayHitFraction = (toX - (cellOriginX + 1.0f)) * m_rayHitNormal.x
                         + (terrainToY - height10) * m_rayHitNormal.y
                         + (toZ - cellOriginZ) * m_rayHitNormal.z;
        if (m_rayHitFraction <= 0.0f)
        {
            const float deltaDot = deltaX * m_rayHitNormal.x
                                 + deltaY * m_rayHitNormal.y
                                 + deltaZ * m_rayHitNormal.z;
            if (m_rayHitFraction <= deltaDot)
            {
                m_rayHitPoint.x = fromX;
                m_rayHitPoint.y = height00
                                + (height10 - height00) * localX
                                + (height01 - height00) * localZ;
                m_rayHitPoint.z = fromZ;
                ++s_heightmapRayInsideCount;
            }
            else
            {
                const float fraction = m_rayHitFraction / deltaDot;
                m_rayHitPoint.x = toX - deltaX * fraction;
                m_rayHitPoint.y = terrainToY - deltaY * fraction;
                m_rayHitPoint.z = toZ - deltaZ * fraction;
                ++s_heightmapRayCrossingCount;
            }
            if ((m_rayHitPoint.x - cellOriginX) +
                (m_rayHitPoint.z - cellOriginZ) <= 1.0f)
                return true;
        }
        if (endSum < 1.0f)
            return m_rayHitKind == 1;

        m_rayHitNormal.x = height01 - height11;
        m_rayHitNormal.y = 1.0f;
        m_rayHitNormal.z = height10 - height11;
        normalizeHeightmapRayNormal(m_rayHitNormal);
        m_rayHitFraction = (toX - (cellOriginX + 1.0f)) * m_rayHitNormal.x
                         + (terrainToY - height11) * m_rayHitNormal.y
                         + (toZ - (cellOriginZ + 1.0f)) * m_rayHitNormal.z;
        if (m_rayHitFraction > 0.0f)
            return m_rayHitKind == 1;

        const float deltaDot = deltaX * m_rayHitNormal.x
                             + deltaY * m_rayHitNormal.y
                             + deltaZ * m_rayHitNormal.z;
        if (m_rayHitFraction > deltaDot)
        {
            const float fraction = m_rayHitFraction / deltaDot;
            m_rayHitPoint.x = toX - deltaX * fraction;
            m_rayHitPoint.y = terrainToY - deltaY * fraction;
            m_rayHitPoint.z = toZ - deltaZ * fraction;
            ++s_heightmapRayCrossingCount;
            return true;
        }
        m_rayHitPoint.x = fromX;
        m_rayHitPoint.y = height11
                        + (height10 - height11) * (1.0f - localZ)
                        + (height01 - height11) * (1.0f - localX);
        m_rayHitPoint.z = fromZ;
        ++s_heightmapRayInsideCount;
        return true;
    }

    m_rayHitNormal.x = height01 - height11;
    m_rayHitNormal.y = 1.0f;
    m_rayHitNormal.z = height10 - height11;
    normalizeHeightmapRayNormal(m_rayHitNormal);
    m_rayHitFraction = (toX - (cellOriginX + 1.0f)) * m_rayHitNormal.x
                     + (terrainToY - height11) * m_rayHitNormal.y
                     + (toZ - (cellOriginZ + 1.0f)) * m_rayHitNormal.z;
    if (m_rayHitFraction <= 0.0f)
    {
        const float deltaDot = deltaX * m_rayHitNormal.x
                             + deltaY * m_rayHitNormal.y
                             + deltaZ * m_rayHitNormal.z;
        if (m_rayHitFraction <= deltaDot)
        {
            m_rayHitPoint.x = fromX;
            m_rayHitPoint.y = height11
                            + (height10 - height11) * (1.0f - localZ)
                            + (height01 - height11) * (1.0f - localX);
            m_rayHitPoint.z = fromZ;
            ++s_heightmapRayInsideCount;
        }
        else
        {
            const float fraction = m_rayHitFraction / deltaDot;
            m_rayHitPoint.x = toX - deltaX * fraction;
            m_rayHitPoint.y = terrainToY - deltaY * fraction;
            m_rayHitPoint.z = toZ - deltaZ * fraction;
            ++s_heightmapRayCrossingCount;
        }
        if ((m_rayHitPoint.x - cellOriginX) +
            (m_rayHitPoint.z - cellOriginZ) >= 1.0f)
            return true;
    }
    if (endSum >= 1.0f)
        return m_rayHitKind == 1;

    m_rayHitNormal.x = height00 - height10;
    m_rayHitNormal.y = 1.0f;
    m_rayHitNormal.z = height00 - height01;
    normalizeHeightmapRayNormal(m_rayHitNormal);
    m_rayHitFraction = (toX - (cellOriginX + 1.0f)) * m_rayHitNormal.x
                     + (terrainToY - height10) * m_rayHitNormal.y
                     + (toZ - cellOriginZ) * m_rayHitNormal.z;
    if (m_rayHitFraction > 0.0f)
        return m_rayHitKind == 1;

    const float deltaDot = deltaX * m_rayHitNormal.x
                         + deltaY * m_rayHitNormal.y
                         + deltaZ * m_rayHitNormal.z;
    if (m_rayHitFraction > deltaDot)
    {
        const float fraction = m_rayHitFraction / deltaDot;
        m_rayHitPoint.x = toX - deltaX * fraction;
        m_rayHitPoint.y = terrainToY - deltaY * fraction;
        m_rayHitPoint.z = toZ - deltaZ * fraction;
        ++s_heightmapRayCrossingCount;
    }
    else
    {
        m_rayHitPoint.x = fromX;
        m_rayHitPoint.y = height00
                        + (height10 - height00) * localX
                        + (height01 - height00) * localZ;
        m_rayHitPoint.z = fromZ;
        ++s_heightmapRayInsideCount;
    }
    return true;
#endif
}

void Heightmap::setSize(int x, int z)
{
    m_sizeX = x;
    m_halfSizeX = x / 2;
    m_sizeZ = z;
    m_halfSizeZ = z / 2;
}
void Heightmap::getSize(int& x, int& z) const { x = m_sizeX; z = m_sizeZ; }
void Heightmap::setPos(int x, int z) { m_posX = x; m_posZ = z; }
void Heightmap::getPos(int& x, int& z) const { x = m_posX; z = m_posZ; }

 
 
 
 
 
 
 
 
TerrainContactHeight Heightmap::getLowBoundaryX() const
{
#if DEDICATED && !defined(_MSC_VER)
    return (((static_cast<float>(m_posX)))-((((static_cast<float>(m_halfSizeX)))*((m_scale.x)))));
#else
    return static_cast<float>(m_posX) - static_cast<float>(m_halfSizeX) * m_scale.x;
#endif
}
TerrainContactHeight Heightmap::getHighBoundaryX() const
{
#if DEDICATED && !defined(_MSC_VER)
    return (((static_cast<float>(m_posX)))+((((static_cast<float>(m_halfSizeX)))*((m_scale.x)))));
#else
    return static_cast<float>(m_posX) + static_cast<float>(m_halfSizeX) * m_scale.x;
#endif
}
TerrainContactHeight Heightmap::getLowBoundaryZ() const
{
#if DEDICATED && !defined(_MSC_VER)
    return (((static_cast<float>(m_posZ)))-((((static_cast<float>(m_halfSizeZ)))*((m_scale.z)))));
#else
    return static_cast<float>(m_posZ) - static_cast<float>(m_halfSizeZ) * m_scale.z;
#endif
}
TerrainContactHeight Heightmap::getHighBoundaryZ() const
{
#if DEDICATED && !defined(_MSC_VER)
    return (((static_cast<float>(m_posZ)))+((((static_cast<float>(m_halfSizeZ)))*((m_scale.z)))));
#else
    return static_cast<float>(m_posZ) + static_cast<float>(m_halfSizeZ) * m_scale.z;
#endif
}

void Heightmap::setBitResolution(int bits) { m_bitResolution = bits; }
int  Heightmap::getBitResolution() const   { return m_bitResolution; }

 
void Heightmap::setScale(const Vec3& scale)
/* RECON: different 33:17048 */ {
    m_scale = scale;
    m_invScale.x = (m_scale.x == 0.0f) ? 0.0f : 1.0f / m_scale.x;
    m_invScale.y = (m_scale.y == 0.0f) ? 0.0f : 1.0f / m_scale.y;
    m_invScale.z = (m_scale.z == 0.0f) ? 0.0f : 1.0f / m_scale.z;
}
const Vec3& Heightmap::getScale() const { return m_scale; }

void Heightmap::setSeaWaterLevel(float level) { m_seaWaterLevel = level; }
float Heightmap::getSeaWaterLevel() { return m_seaWaterLevel; }

int  Heightmap::getMaterialScale() const  { return m_materialScale; }
static inline void touchScratchBuffer(const void*) /* RECON: unverified */ {}
static int stub_64(int*) /* RECON: stub 33:65316 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_64(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_64(a); } return x+y+z; }
void Heightmap::setMaterialScale(int scale)
{
    unsigned char scratch[0x138];
    touchScratchBuffer(scratch);
    m_materialScale = scale;
}

 
 
bool Heightmap::loadMaterialData(const std::string& name)
{
    char message[320];

    if (m_materialData)
        delete[] m_materialData;

    io::IStream* f = io::fileManager->open(name, (io::IFileSystem::FileMode)2,
                                           (io::IFileSystem::FileAccess)0, 0);
    const unsigned int bytes = m_sizeX * m_sizeZ * m_materialScale * m_materialScale;
    m_materialData = new unsigned char[bytes];
    f->read(m_materialData, bytes);
    f->release();
}

bool Heightmap::saveMaterialData(const std::string&) const { return false; }


bool Heightmap::loadHeightData(const std::string& name)
{
    char message[320];

    if (m_heightData)
        delete[] static_cast<unsigned char*>(m_heightData);
    m_name.assign(name);

    io::IStream* f = io::fileManager->open(name, (io::IFileSystem::FileMode)2,
                                           (io::IFileSystem::FileAccess)0, 0);
    const int bytes = m_sizeX * m_sizeZ * m_bitResolution / 8;
    m_heightData = new unsigned char[bytes];
    f->read(m_heightData, bytes);
    f->release();

    if (m_bitResolution == 16)
    {
        unsigned short* samples = static_cast<unsigned short*>(m_heightData);
        for (int i = 0; i < bytes / 2; ++i)
            if (samples[i] > 0xFF00u)
                samples[i] = 0xFF00u;
    }

    createQuadTree(m_sizeX);

    if (!m_materialData)
    {
        const unsigned int matBytes = m_sizeX * m_sizeZ * m_materialScale * m_materialScale;
        m_materialData = new unsigned char[matBytes];
        memset(m_materialData, 0, matBytes);
    }
}

bool Heightmap::saveHeightData(const std::string&) const { return false; }
bool Heightmap::createEmpty(const std::string& name)
/* RECON: different 33:59900 */ {
    if (m_heightData)
        delete[] static_cast<unsigned char*>(m_heightData);
    m_name.assign(name);

    const int bytes = m_sizeX * m_sizeZ * m_bitResolution / 8;
    m_heightData = new unsigned char[bytes];
    memset(m_heightData, 0, bytes);

    if (m_materialData)
    {
        delete[] m_materialData;
        m_materialData = 0;
    }
}

 
 
int Heightmap::getHeightFromGrid(int x, int z) const
/* RECON: different 33:57412 */ {
    int height = 0;
    if (m_bitResolution == 8)
        height = ((const unsigned char*)m_heightData)[(z + m_halfSizeZ) * m_sizeX + (x + m_halfSizeX)];
    else if (m_bitResolution == 16)
        height = ((const unsigned short*)m_heightData)[(z + m_halfSizeZ) * m_sizeX + (x + m_halfSizeX)];
    else
        Debug(DEBUGTYPE_6, "Physics/Heightmap.cpp", 462)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
    return height;
}

 
 
 
static inline int next(int value)
/* RECON: unverified */ {
    const uint32_t word=static_cast<uint32_t>(value)+1u;
    int result; std::memcpy(&result,&word,sizeof(result)); return result;
}

TerrainContactHeight Heightmap::getHeightInLocalCoords(float x, float z) const // [CHOSEN, not recovered] existing return alias and parameter names
{
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] existing platform split retained
    float fx = m_invScale.x * x; // [CHOSEN, not recovered] mutable coordinates follow getPhongInterpolation
    float fz = m_invScale.z * z; // [CHOSEN, not recovered] mutable coordinates follow getPhongInterpolation
    const int ix = static_cast<int>(floorf(fx)); // [CHOSEN, not recovered] cast spelling and index name
    const int iz = static_cast<int>(floorf(fz)); // [CHOSEN, not recovered] cast spelling and index name
    fx -= static_cast<float>(ix); // [CHOSEN, not recovered] compound assignment follows getPhongInterpolation
    fz -= static_cast<float>(iz); // [CHOSEN, not recovered] compound assignment follows getPhongInterpolation

    float height; // [CHOSEN, not recovered] shared height local inferred from stores
    float blend = 0.0f; // [CHOSEN, not recovered] initialization before fraction tests inferred
    BF_ASSERT(fx >= 0.0f && fz >= 0.0f); // [CHOSEN, not recovered] removed diagnostic, text guessed
    if (fx > 0.0f) // [CHOSEN, not recovered] positive test nesting inferred
    {
        if (fz > 0.0f) // [CHOSEN, not recovered] positive test nesting inferred
        {
            const float inverseX = 1.0f - fx; // [CHOSEN, not recovered] complement held in named local
            if (inverseX > fz) // [CHOSEN, not recovered] comparison spelling follows nearby triangle test
            {
                height = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] base assignment and cast spelling
                const float first = (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - height) * fz; // [CHOSEN, not recovered] direct increment and named product inferred
                blend = (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - height) * fx + first; // [CHOSEN, not recovered] direct increment and product grouping inferred
            }
            else // [CHOSEN, not recovered] opposite triangle branch form inferred
            {
                height = static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)); // [CHOSEN, not recovered] direct increments follow nearby grid queries
                const float inverseZ = 1.0f - fz; // [CHOSEN, not recovered] complement held in named local
                const float first = (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - height) * inverseZ; // [CHOSEN, not recovered] direct increment and named product inferred
                blend = (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - height) * inverseX + first; // [CHOSEN, not recovered] direct increment and product grouping inferred
            }
        }
        else // [CHOSEN, not recovered] horizontal edge branch form inferred
        {
            height = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] base assignment and cast spelling
            blend = (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - height) * fx; // [CHOSEN, not recovered] direct increment and product grouping inferred
        }
    }
    else if (fz > 0.0f) // [CHOSEN, not recovered] vertical edge branch form inferred
    {
        height = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] base assignment and cast spelling
        blend = (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - height) * fz; // [CHOSEN, not recovered] direct increment and product grouping inferred
    }
    else // [CHOSEN, not recovered] separate grid vertex branch inferred
    {
        height = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] base assignment and cast spelling
    }

    height = static_cast<float>(blend + height); // [CHOSEN, not recovered] sum cast folded into height assignment
    height = static_cast<float>(height * m_scale.y); // [CHOSEN, not recovered] scale cast folded into height assignment
    return height; // [CHOSEN, not recovered] return through shared height local
#else // [CHOSEN, not recovered] existing alternate platform form retained
    const float gx = m_invScale.x * x; // [CHOSEN, not recovered] existing alternate platform form retained
    const float gz = m_invScale.z * z; // [CHOSEN, not recovered] existing alternate platform form retained
    const int ix = static_cast<int>(floorf(gx)); // [CHOSEN, not recovered] existing alternate platform form retained
    const int iz = static_cast<int>(floorf(gz)); // [CHOSEN, not recovered] existing alternate platform form retained
    const float fx = gx - static_cast<float>(ix); // [CHOSEN, not recovered] existing alternate platform form retained
    const float fz = gz - static_cast<float>(iz); // [CHOSEN, not recovered] existing alternate platform form retained

    float base, blend; // [CHOSEN, not recovered] existing alternate platform form retained
    if (fx <= 0.0f) // [CHOSEN, not recovered] existing alternate platform form retained
    {
        if (fz <= 0.0f) // [CHOSEN, not recovered] existing alternate platform form retained
        {
            base = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] existing alternate platform form retained
            blend = 0.0f; // [CHOSEN, not recovered] existing alternate platform form retained
        }
        else // [CHOSEN, not recovered] existing alternate platform form retained
        {
            base = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] existing alternate platform form retained
            blend = (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - base) * fz; // [CHOSEN, not recovered] existing alternate platform form retained
        }
    }
    else if (fz <= 0.0f) // [CHOSEN, not recovered] existing alternate platform form retained
    {
        base = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] existing alternate platform form retained
        blend = (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - base) * fx; // [CHOSEN, not recovered] existing alternate platform form retained
    }
    else // [CHOSEN, not recovered] existing alternate platform form retained
    {
        const float gxInv = 1.0f - fx; // [CHOSEN, not recovered] existing alternate platform form retained
        if (gxInv <= fz) // [CHOSEN, not recovered] existing alternate platform form retained
        {
            const float fzInv = 1.0f - fz; // [CHOSEN, not recovered] existing alternate platform form retained
            base = static_cast<float>(getHeightFromGrid(ix + 1, iz + 1)); // [CHOSEN, not recovered] existing alternate platform form retained
            blend = (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - base) * fzInv // [CHOSEN, not recovered] existing alternate platform form retained
                  + (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - base) * gxInv; // [CHOSEN, not recovered] existing alternate platform form retained
        }
        else // [CHOSEN, not recovered] existing alternate platform form retained
        {
            base = static_cast<float>(getHeightFromGrid(ix, iz)); // [CHOSEN, not recovered] existing alternate platform form retained
            blend = (static_cast<float>(getHeightFromGrid(ix, iz + 1)) - base) * fz // [CHOSEN, not recovered] existing alternate platform form retained
                  + (static_cast<float>(getHeightFromGrid(ix + 1, iz)) - base) * fx; // [CHOSEN, not recovered] existing alternate platform form retained
        }
    }
    return (blend + base) * m_scale.y; // [CHOSEN, not recovered] existing alternate platform form retained
#endif // [CHOSEN, not recovered] existing alternate platform form retained
}

 
 
template <class T> // [CHOSEN, not recovered] by-value helper template inferred
static inline T waterMaximum(T a, T b) // [CHOSEN, not recovered] helper name and parameters guessed
/* RECON: unverified */ { return a > b ? a : b; } // [CHOSEN, not recovered] comparison form for inlined maximum

template <class T> // [CHOSEN, not recovered] by-value helper template inferred
static inline T waterMinimum(T a, T b) // [CHOSEN, not recovered] helper name and parameters guessed
/* RECON: unverified */ { return a < b ? a : b; } // [CHOSEN, not recovered] comparison form for inlined minimum

void Heightmap::createWaterQuadTree() // [CHOSEN, not recovered] void inferred, placement before grid getter guessed
/* RECON: different 33:14901 */ {
    const int levels = m_quadTreeLevels - 1; // [CHOSEN, not recovered] name for decremented level count
    if (!m_waterQuadTree)
    {
        m_waterQuadTree = new unsigned char*[levels];
        BF_ASSERT(m_waterQuadTree); // [CHOSEN, not recovered] removed diagnostic, text guessed
        for (int i = 0; i < levels; ++i) // [CHOSEN, not recovered] counted loop syntax inferred
            m_waterQuadTree[i] = 0;
    }

    for (int level = levels - 1; level >= 0; --level) // [CHOSEN, not recovered] countdown loop syntax inferred
    {
        const int dim = 1 << level; // [CHOSEN, not recovered] local name for shifted dimension
        if (!m_waterQuadTree[level])
            m_waterQuadTree[level] = new unsigned char[dim * dim];
        for (int cz = 0; cz < dim; ++cz) // [CHOSEN, not recovered] row loop syntax inferred
        {
            for (int cx = 0; cx < dim; ++cx) // [CHOSEN, not recovered] column loop syntax inferred
            {
                if (level == levels - 1) // [CHOSEN, not recovered] first level comparison expression inferred
                {
                    float best = 0.0f; // [CHOSEN, not recovered] local name for floating maximum
                    for (int m = 0; m < 4; ++m) // [CHOSEN, not recovered] four samples, loop syntax inferred
                    {
                        const int x = m % 2 + 2 * cx - m_halfSizeX / 2; // [CHOSEN, not recovered] local follows horizontal calculation order
                        const int z = m / 2 + 2 * cz - m_halfSizeZ / 2; // [CHOSEN, not recovered] local follows vertical calculation order
                        const float w = getWaterLevelFromGrid(x, z); // [CHOSEN, not recovered] temporary for returned sample
                        if (!(w < best)) // [CHOSEN, not recovered] unordered comparison follows floating select
                            best = w;
                    }
#if DEDICATED && !defined(_MSC_VER)
                    int q=((int)(((float)((((best))*((m_invScale.y))))))); // [CHOSEN, not recovered] retained dedicated cast spelling
#else
                    int q = static_cast<int>(best * m_invScale.y); // [CHOSEN, not recovered] other platform conversion retained
#endif
                    q = waterMaximum(0, q); // [CHOSEN, not recovered] inferred lower clamp helper call
                    q = waterMinimum(q, 65280); // [CHOSEN, not recovered] inferred upper clamp helper call
                    if (q & 255) // [CHOSEN, not recovered] low byte test form inferred
                        q += 256;
                    q >>= 8; // [CHOSEN, not recovered] in-place signed shift inferred
                    m_waterQuadTree[level][cz * dim + cx] = static_cast<unsigned char>(q); // [CHOSEN, not recovered] separate leaf store inferred
                }
                else
                {
                    unsigned char best = 0; // [CHOSEN, not recovered] local name for child maximum
                    for (int m = 0; m < 4; ++m) // [CHOSEN, not recovered] four children, loop syntax inferred
                    {
                        const int x = 2 * cx + m % 2; // [CHOSEN, not recovered] child column local inferred
                        const int z = m / 2 + 2 * cz; // [CHOSEN, not recovered] child row local inferred
                        const unsigned char h = m_waterQuadTree[level + 1][x + z * dim * 2]; // [CHOSEN, not recovered] child sample and multiplication grouping inferred
                        best = waterMaximum(best, h); // [CHOSEN, not recovered] inferred by-value maximum call
                    }
                    m_waterQuadTree[level][cz * dim + cx] = best; // [CHOSEN, not recovered] separate parent store inferred
                }
            }
        }
    }
}

TerrainContactHeight Heightmap::getHeightInWorldCoords(float x, float z) const
{
    return getHeightInLocalCoords(x - static_cast<float>(m_posX),
                                  z - static_cast<float>(m_posZ));
}
TerrainContactHeight Heightmap::getHeightInLocalCoords(const Vec3& p) const
{ return getHeightInLocalCoords(p.x, p.z); }
TerrainContactHeight Heightmap::getHeightInWorldCoords(const Vec3& p) const
/* RECON: different 33:56173 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    return getHeightInLocalCoords(p.x - static_cast<float>(m_posX), p.z - static_cast<float>(m_posZ));
#else
    return getHeightInWorldCoords(p.x, p.z);
#endif
}

 
 
 
float Heightmap::getWaterLevelFromGrid(int x, int z) const
{
    int index = m_halfSizeX / 2 + x;
    int row = m_halfSizeZ / 2 + z;
    int width = (m_sizeX - 1) / 2;
    index += row * width;
    return m_waterData[index];
}

float Heightmap::getWaterLevelInLocalCoords(float x, float z) const
/* RECON: different 33:52694 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!m_waterData)
        return m_seaWaterLevel;

    const int gx=((int)(m_invScale.x*x));
    const int gz=((int)(m_invScale.z*z));
    return getWaterLevelFromGrid(gx / 2, gz / 2);
#else
    if (m_waterData)
    {
        const int gx = static_cast<int>(m_invScale.x * x);    
        const int gz = static_cast<int>(m_invScale.z * z);
        return getWaterLevelFromGrid(gx / 2, gz / 2);
    }
#endif
    return m_seaWaterLevel;
}
float Heightmap::getWaterLevelInWorldCoords(float x, float z) const
{
    return getWaterLevelInLocalCoords(x - static_cast<float>(m_posX),
                                      z - static_cast<float>(m_posZ));
}
float Heightmap::getWaterLevelInLocalCoords(const Vec3& p) const
{ return getWaterLevelInLocalCoords(p.x, p.z); }
float Heightmap::getWaterLevelInWorldCoords(const Vec3& p) const
/* RECON: different 33:51104 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    return getWaterLevelInLocalCoords(p.x - static_cast<float>(m_posX), p.z - static_cast<float>(m_posZ));
#else
    return getWaterLevelInWorldCoords(p.x, p.z);
#endif
}

 
 
 
void Heightmap::createQuadTree(int size) // [CHOSEN, not recovered] void inferred from missing result setup
{
    int span = size - 1; // [CHOSEN, not recovered] local name, placed before count reset
    m_quadTreeLevels = 0;
    if (span > 1) // [CHOSEN, not recovered] existing guarded loop form retained
    {
        int levels = 0; // [CHOSEN, not recovered] existing level counter local retained
        do { span >>= 1; ++levels; } while (span > 1); // [CHOSEN, not recovered] existing loop form retained
        m_quadTreeLevels = levels; // [CHOSEN, not recovered] existing separate count store retained
    }

    if (!m_quadTree)
    {
        m_quadTree = new unsigned char*[m_quadTreeLevels];
        BF_ASSERT(m_quadTree); // [CHOSEN, not recovered] removed diagnostic, text guessed
        for (int i = 0; i < m_quadTreeLevels; ++i) // [CHOSEN, not recovered] counted loop syntax inferred
            m_quadTree[i] = 0;
    }

    for (int level = m_quadTreeLevels - 1; level >= 0; --level) // [CHOSEN, not recovered] countdown loop syntax inferred
    {
        const int dim = 1 << level; // [CHOSEN, not recovered] local name for shifted dimension
        if (!m_quadTree[level])
            m_quadTree[level] = new unsigned char[dim * dim];

        for (int cz = 0; cz < dim; ++cz) // [CHOSEN, not recovered] row loop syntax inferred
        {
            for (int cx = 0; cx < dim; ++cx) // [CHOSEN, not recovered] column loop syntax inferred
            {
                if (level == m_quadTreeLevels - 1) // [CHOSEN, not recovered] first level comparison expression inferred
                {
                    unsigned int best = 0; // [CHOSEN, not recovered] local name for height maximum
                    for (int k = 0; k < 9; ++k) // [CHOSEN, not recovered] nine samples, loop syntax inferred
                    {
                        const int x = k % 3 + 2 * cx - m_halfSizeX; // [CHOSEN, not recovered] local follows horizontal calculation order
                        const int z = k / 3 + 2 * cz - m_halfSizeZ; // [CHOSEN, not recovered] local follows vertical calculation order
                        const unsigned int h = getHeightFromGrid(x, z); // [CHOSEN, not recovered] unsigned temporary for returned sample
                        best = waterMaximum(best, h); // [CHOSEN, not recovered] inferred by-value maximum call
                    }
                    const int shift = m_bitResolution - 8; // [CHOSEN, not recovered] local name for shift count
                    best += (1 << shift) - 1; // [CHOSEN, not recovered] in-place rounding addition inferred
                    best >>= shift; // [CHOSEN, not recovered] in-place shift inferred
                    m_quadTree[level][cz * dim + cx] = static_cast<unsigned char>(best); // [CHOSEN, not recovered] separate leaf store inferred
                }
                else
                {
                    unsigned char best = 0; // [CHOSEN, not recovered] local name for child maximum
                    for (int m = 0; m < 4; ++m) // [CHOSEN, not recovered] four children, loop syntax inferred
                    {
                        const int x = 2 * cx + m % 2; // [CHOSEN, not recovered] child column local inferred
                        const int z = m / 2 + 2 * cz; // [CHOSEN, not recovered] child row local inferred
                        const unsigned char h = m_quadTree[level + 1][x + z * dim * 2]; // [CHOSEN, not recovered] child sample and multiplication grouping inferred
                        best = waterMaximum(best, h); // [CHOSEN, not recovered] inferred by-value maximum call
                    }
                    m_quadTree[level][cz * dim + cx] = best; // [CHOSEN, not recovered] separate parent store inferred
                }
            }
        }
    }
}

 
 
 
 
 
template <typename T> // [CHOSEN, not recovered] helper invented, out reference fits branch layout
inline void fetchInterface(const IBase* object, unsigned int iid, T*& result) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    result = static_cast<T*>(object->queryInterface(iid)); // [CHOSEN, not recovered] body of the invented helper
}

void Heightmap::compileWaterMeshesIntoHeightmap(std::vector<IObject*>& waterObjects)
/* RECON: different 33:51849 */ {
    const int n = m_sizeX - 1;
    std::vector<IObject*> objects;
    float minHeight = 0.0f; // [CHOSEN, not recovered] zero set outside the loops, name guessed
    float maxHeight = 65280.0f * m_scale.y;
    const int waterCells = n * (n / 2) / 2;
    if (!m_waterData)
        m_waterData = new float[waterCells];
    BF_ASSERT(m_waterData); // [CHOSEN, not recovered] removed diagnostic, text guessed
    for (int i = 0; i < waterCells; ++i)
        m_waterData[i] = m_seaWaterLevel;

    for (int z = -n / 2; z < n / 2; z += 2)
    {
        for (int x = -n / 2; x < n / 2; x += 2)
        {
            Vec3 start(static_cast<float>(x + 1) * m_scale.x, maxHeight,
                       static_cast<float>(z + 1) * m_scale.z);
            Vec3 dir(0.0f, minHeight - maxHeight, 0.0f);

            objects.resize(0);
            ObjectFlagPredicator predicator(0x1000100u);
            BF_ASSERT(objectManager); // [CHOSEN, not recovered] removed diagnostic, text guessed
            objectManager->getObjectsFromGrid(start, dir, objects, &predicator, false, 0, false);

            const int numObjects = objects.size();
            for (int o = 0; o < numObjects; ++o)
            {
                IObject* object = objects[o];
                BF_ASSERT(object); // [CHOSEN, not recovered] compiled-out check for frame, condition guessed
                IObjectTemplate* objectTemplate;
                fetchInterface(object->getTemplate(), IID_IObjectTemplate, objectTemplate); // [CHOSEN, not recovered] call of the invented helper
                if (!objectTemplate)
                    continue;


                const std::vector<std::pair<std::string, unsigned int> >* materials =
                    objectTemplate->getMaterialVector();
                const int numMaterials = materials->size();
                bool namesWater = false;
                for (int k = 0; k < numMaterials; ++k)
                {
                    const unsigned int materialId = (*materials)[k].second;
                    Material* material = static_cast<MaterialManager*>(materialManager)
                                             ->getMaterialPtr(materialId);
                    if (material->getHasWaterPhysics() == 1)           
                    {
                        namesWater = true;
                        break;
                    }
                }
                if (!namesWater)
                    continue;
                if (!object->hasCollisionLod(0))
                    continue;

                ICollisionMesh* mesh = static_cast<ICollisionMesh*>(
                    object_detail::LayoutAccess::collisionMesh(object));       
                Vec3 hitNormal;
                Vec3 hitPosition;
                float planeDist, along;
                int hitMaterial;
                int attempt = 0;
                while (attempt < 100 &&
                       mesh->getDistance(0, false, object->getAbsoluteTransformation(),
                                         object->getInvAbsoluteTransformation(), start, dir,
                                         hitNormal, hitPosition, planeDist, along, &hitMaterial,
                                         0, true, false) == true)
                {
                    Material* material = static_cast<MaterialManager*>(materialManager)
                                             ->getMaterialPtr(static_cast<unsigned int>(hitMaterial));
                    BF_ASSERT(material); // [CHOSEN, not recovered] compiled-out check for frame, condition guessed
                    if (material->getHasWaterPhysics() == 1)
                    {

                        bool known = false;
                        const unsigned int numWaterObjects = waterObjects.size();
                        for (unsigned int w = 0; w < numWaterObjects && !known; ++w)
                            if (waterObjects[w] == object)
                                known = true;
                        if (!known)
                            waterObjects.push_back(object);


                        const int cell = (x + m_halfSizeX) / 2 + (z + m_halfSizeZ) / 2 * (n / 2);
                        m_waterData[cell] = hitPosition.y;
                        for (int row = -1; row <= 1; ++row)
                        {
                            for (int col = -1; col <= 1; ++col)
                            {
                                const int j = row * (n / 2) + col + cell;
                                if (j >= 0 && j < waterCells && m_waterData[cell] > m_waterData[j])
                                    m_waterData[j] = m_waterData[cell];
                            }
                        }
                        break;
                    }
                     
#if DEDICATED && !defined(_MSC_VER)
                     
                    const float newDirY=((float)((((dir.y))-((((start.y))-((hitPosition.y)))))));
#else
                    const float newDirY = dir.y - (start.y - hitPosition.y);
#endif
                    start.y = hitPosition.y - 0.001f;
                    dir.y = newDirY;
                    ++attempt;
                }
            }
        }
    }
    createWaterQuadTree();
}

 
 
 
}  
}  
}  
