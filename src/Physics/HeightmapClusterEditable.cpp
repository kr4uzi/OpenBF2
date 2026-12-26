/* RECON: partial 33:3683 */ #line 1 "Physics/HeightmapClusterEditable.cpp"
 
 
#include <iostream>
#include "HeightmapClusterEditable.h"
#include "../Platform/X87Compat.h"

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "../Core/ClassManager.h"
#include "../Core/Debug.h"
#include "../Core/EventManager.h"
#include "../Core/Ids.h"
#include "../Core/Random.h"
#include "../Core/SettingsRepostitory.h"
#include "../Game/IEventListener.h"
#include "../Geom/HeightmapEventNode.h"
#include "../IO/File/File.h"
#include "../IO/File/FileManager.h"
#include "../IO/File/IFileSystem.h"
#include "../IO/Stream/IStream.h"
#include "Heightmap.h"
#include "HeightmapEditable.h"

namespace dice {
namespace hfe {

extern SettingsRepostitory* settings;      

namespace world {

namespace {

#if DEDICATED && !defined(_MSC_VER)
 
 
int brushWord(uint32_t word)
/* RECON: unverified */ { int value; std::memcpy(&value,&word,4); return value; }
int brushAdd(int a,int b)
/* RECON: unverified */ { return brushWord(static_cast<uint32_t>(a)+static_cast<uint32_t>(b)); }
int brushSub(int a,int b)
/* RECON: unverified */ { return brushWord(static_cast<uint32_t>(a)-static_cast<uint32_t>(b)); }
struct BrushBox { int x0,x1,z0,z1; };
BrushBox brushBox(int count,int size,int x,int z,float radius)
/* RECON: unverified */ {
    const int extent=brushWord(static_cast<uint32_t>(count)*static_cast<uint32_t>(size))/2;
    const int low=brushSub(0,extent),r=((int)(radius));
    const int x0=brushSub(x,r),x1=brushAdd(x,r),z0=brushSub(z,r),z1=brushAdd(z,r);
    { BrushBox ret_={x0>low?x0:low,x1>extent?extent:x1,z0>low?z0:low,z1>extent?extent:z1}; return ret_; }
}
int brushCount(int delta,float step)
/* RECON: unverified */ { return ((int)(((float)((((static_cast<float>(delta)))/((step))))))); }
float brushRoot(float square)
/* RECON: unverified */ {
    const __typeof__(sqrtf(square)) root = sqrtf(square);
    return ((root)!=(root))?(::sqrtf(((float)(square)))):root;
}
float brushWeight(float distance,float inverse)
/* RECON: unverified */ {
    
    const float weight=(cosf(((float)(((((distance)*((inverse))))*((1.5707964f)))))));  
    return ((weight)>((0)))?weight:0.0f;
}
#endif

struct BoundaryClamp
{
    BoundaryClamp(float lowLimit, float highLimit) : low(lowLimit), high(highLimit) /* RECON: unverified */ {}
    float operator()(float value) const
    /* RECON: unverified */ {
        const float clamped = (value > low) ? value : low;
        return (clamped < high) ? clamped : high;
    }
    float low;
    float high;
};

 
 
 
void postHeightmapModified(float x0, float z0, float x1, float z1)
/* RECON: unverified */ {
    geom::HeightmapEventNode* node = new geom::HeightmapEventNode(100);
    Vec4 area;
    area.x = x0;
    area.y = z0;
    area.z = x1;
    area.w = z1;
    node->setAffectedArea(area);
    eventManager->postEvent(ECEditor, node, 0.0f);
}

 
 
 
 
float randomRange(Random& random, float lo, float hi)
/* RECON: unverified */ {
    const float u = static_cast<float>(((random.getRaw() >> 7) | 1u) + 1u) * 0.000000059604645f;
    return (hi - lo) * u + lo;
}

}  

 

 
 
HeightmapClusterEditable::HeightmapClusterEditable()
    : m_disabled(false)
    , m_simulateWater(false)
    , m_simulatedWaterDepth(1.0f)
{
}

 
 
IHeightmapClusterEditable::~IHeightmapClusterEditable()
{
}

HeightmapClusterEditable::~HeightmapClusterEditable()
{
}

 
IBase* HeightmapClusterEditable::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    HeightmapClusterEditable* self = new HeightmapClusterEditable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 

void HeightmapClusterEditable::addRef() { ++m_refCount; }
int  HeightmapClusterEditable::getRef() { return m_refCount; }

 
 
int HeightmapClusterEditable::release()
{
    HeightmapCluster* cluster = static_cast<HeightmapCluster*>(this);
    int refs = m_refCount;
    --refs;
    m_refCount = refs;
    if (refs == 0)
    {
        delete cluster;
    }
    return refs;
}

 
 
void* HeightmapClusterEditable::queryInterface(unsigned int iid) const
{
    if (iid == IID_IHeightmapClusterEditable)
        return static_cast<IHeightmapClusterEditable*>(const_cast<HeightmapClusterEditable*>(this));
    HeightmapCluster* cluster = const_cast<HeightmapCluster*>(static_cast<const HeightmapCluster*>(this));
    if (iid == IID_IBase)
        return static_cast<IHeightmapCluster*>(cluster);
    if (iid == IID_IHeightmapCluster)
        return static_cast<IHeightmapCluster*>(cluster);
    return 0;
}

 

bool  HeightmapClusterEditable::isDisabled()                       { return m_disabled; }
void  HeightmapClusterEditable::setSimulateWater(bool simulate)    { m_simulateWater = simulate; }
bool  HeightmapClusterEditable::getSimulateWater()                 { return m_simulateWater; }
void  HeightmapClusterEditable::setSimulatedWaterDepth(float depth){ m_simulatedWaterDepth = depth; }
float HeightmapClusterEditable::getSimulatedWaterDepth()           { return m_simulatedWaterDepth; }

 
 
 
 
void HeightmapClusterEditable::disable(bool disabled)
/* RECON: different 33:20748 */ {
    m_disabled = disabled;
    if (!disabled && m_primaryHeightmap)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const float lowX = ((float)(m_primaryHeightmap->getLowBoundaryX()));
        const float lowZ = ((float)(m_primaryHeightmap->getLowBoundaryZ()));
        const float highX = ((float)(m_primaryHeightmap->getHighBoundaryX()));
        const float highZ = ((float)(m_primaryHeightmap->getHighBoundaryZ()));
        postHeightmapModified(lowX, lowZ, highX, highZ);
#else
        postHeightmapModified(static_cast<float>(m_primaryHeightmap->getLowBoundaryX()),
                              static_cast<float>(m_primaryHeightmap->getLowBoundaryZ()),
                              static_cast<float>(m_primaryHeightmap->getHighBoundaryX()),
                              static_cast<float>(m_primaryHeightmap->getHighBoundaryZ()));
#endif
    }
}

 

 
IHeightmap* HeightmapClusterEditable::getHeightmapInSector(int sectorX, int sectorZ) const
{
    if (!isSectorValid(sectorX, sectorZ))
        return 0;
    return m_heightmaps[getGridIndex(sectorX, sectorZ)];
}


IHeightmap* HeightmapClusterEditable::getHeightmapInWorldCoords(float x, float z) const
{
    if (m_disabled)
        return 0;
    return HeightmapCluster::getHeightmapInWorldCoords(x, z);
}


TerrainContactHeight HeightmapClusterEditable::getHeightInWorldCoords(float x, float z) const
{
    if (m_disabled)
        return 0.0f;
    return HeightmapCluster::getHeightInWorldCoords(x, z);
}


TerrainContactHeight HeightmapClusterEditable::getWorldScaledHeightInWorldCoords(float x, float z) const
{
    if (m_disabled)
        return 0.0f;
    return HeightmapCluster::getWorldScaledHeightInWorldCoords(x, z);
}

 
TerrainContactHeight HeightmapClusterEditable::getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                                unsigned char& material) const
{
    if (!m_disabled)
        return HeightmapCluster::getHeightAndNormalInWorldCoords(x, z, normal, material);
    normal.x = 0.0f;
    normal.y = 1.0f;
    normal.z = 0.0f;
    material = 0;
    return 0.0f;
}

 
bool HeightmapClusterEditable::intersectRayInWorldCoords(const Vec3& from, const Vec3& to,
                                                         Vec3& hitPoint, float& hitFraction,
                                                         Vec3& hitNormal,
                                                         unsigned char& material) const
{
    if (m_disabled)
        return false;
    return HeightmapCluster::intersectRayInWorldCoords(from, to, hitPoint, hitFraction, hitNormal,
                                                       material, true);
}

 
 
float HeightmapClusterEditable::getWaterLevelInWorldCoords(float x, float z) const
{
    if (m_simulateWater)
    {
        if (m_disabled)
            return m_simulatedWaterDepth;
    }
    else if (m_disabled)
    {
        return -10000.0f;
    }
    return HeightmapCluster::getWaterLevelInWorldCoords(x, z);
}


bool HeightmapClusterEditable::isInsideHeightmapCluster(float x, float z) const
{
    if (m_disabled)
        return true;
    return HeightmapCluster::isInsideHeightmapCluster(x, z);
}

 
 
int HeightmapClusterEditable::getUsedGridSize() const
{
    int used = 0;
    const int half = m_clusterSize / 2;
    for (int z = -(m_clusterSize / 2); z <= half; ++z)
    {
        for (int x = -half; x <= half; ++x)
        {
            if (getHeightmapInSector(x, z))
            {
                if (used < std::abs(x))
                    used = std::abs(x);
                if (used < std::abs(z))
                    used = std::abs(z);
            }
        }
    }
    return 2 * used + 1;
}

 


void HeightmapClusterEditable::setHeightInWorldCoords(float x, float z, float height)
{
    _setHeight(x, z, height);
}

 
void HeightmapClusterEditable::addHeightInWorldCoords(float x, float z, float delta)
{
#if DEDICATED && !defined(_MSC_VER)
     
    const __typeof__(getHeightInWorldCoords(x,z)) height = getHeightInWorldCoords(x,z);
    setHeightInWorldCoords(x,z,((float)(((height)+((delta))))));
#else
    setHeightInWorldCoords(x, z, getHeightInWorldCoords(x, z) + delta);
#endif
}

 
 
 
void HeightmapClusterEditable::setWorldScaledHeightInWorldCoords(float x, float z, float height,
                                                                 int flags)
{
    if (isInsideHeightmapCluster(x, z) == true)
    {
        IHeightmap* tile = getHeightmapInWorldCoords(x, z);
        if (tile)
            static_cast<HeightmapEditable*>(tile)->setWorldScaledHeightInWorldCoords(x, z, height,
                                                                                     flags);
    }
}


void HeightmapClusterEditable::addWorldScaledHeightInWorldCoords(float x, float z, float delta,
                                                                 int flags)
{
#if DEDICATED && !defined(_MSC_VER)
     
    const __typeof__(getWorldScaledHeightInWorldCoords(x,z)) height = getWorldScaledHeightInWorldCoords(x,z);
    setWorldScaledHeightInWorldCoords(x,z,((float)(((height)+((delta))))),flags);
#else
    setWorldScaledHeightInWorldCoords(x, z, getWorldScaledHeightInWorldCoords(x, z) + delta, flags);
#endif
}

 
 
 
 
 
 
void HeightmapClusterEditable::_setHeight(float x, float z, float height)
/* RECON: different 33:57736 */ {
    const int half = m_clusterSize / 2;
    for (int sectorZ = -(m_clusterSize / 2); sectorZ <= half; ++sectorZ)
    {
        for (int sectorX = -half; sectorX <= half; ++sectorX)
        {
            Heightmap* tile = static_cast<Heightmap*>(getHeightmapInSector(sectorX, sectorZ));
            const Vec3 scale = tile->getScale();
            int sizeX, sizeZ;
            tile->getSize(sizeX, sizeZ);
#if DEDICATED && !defined(_MSC_VER)
             
             
            
            const int cellsX=((int)(static_cast<int64_t>(sizeX)-1));
            const int cellsZ=((int)(static_cast<int64_t>(sizeZ)-1));
            const int width=((int)((((float)((((static_cast<float>(cellsX)))*((scale.x))))))));
            const int depth=((int)((((float)((((static_cast<float>(cellsZ)))*((scale.z))))))));
            int posX,posZ; tile->getPos(posX,posZ);
            const float u=(((((((static_cast<float>(width/2)))+((x))))-((static_cast<float>(posX)))))/((static_cast<float>(width))));
            const float v=(((((((static_cast<float>(depth/2)))+((z))))-((static_cast<float>(posZ)))))/((static_cast<float>(depth))));
            if (((u)>=((0))) && ((u)<=((1))) && ((v)>=((0))) && ((v)<=((1)))) {
                const float savedU=((float)(u));
                const int row=((int)((static_cast<float>(std::floor(((double)((((((static_cast<float>(cellsZ)))*(v)))+((0.5f))))))))));
                const int column=((int)((static_cast<float>(std::floor(((double)((((((static_cast<float>(cellsX)))*((savedU))))+((0.5f))))))))));
                const int index=((int)(static_cast<int64_t>(column)+static_cast<int64_t>(sizeX)*row));
                if (tile->m_bitResolution==8)
                    static_cast<unsigned char*>(tile->m_heightData)[index]=static_cast<unsigned char>(((int)((((float)((((height))/((scale.y)))))))));
                else if (tile->m_bitResolution==16)
                    static_cast<unsigned short*>(tile->m_heightData)[index]=static_cast<unsigned short>(((int)((((float)((((height))/((scale.y)))))))));
                else Debug(DEBUGTYPE_6,"Physics/HeightmapClusterEditable.cpp",445,__FUNCTION__)
                    << "Heightmap bit depth of " << tile->m_bitResolution << " is not supported.";
            }
#else
            const int width = static_cast<int>(static_cast<float>(sizeX - 1) * scale.x);
            const int depth = static_cast<int>(static_cast<float>(sizeZ - 1) * scale.z);
            const int halfWidth = width / 2;
            const int halfDepth = depth / 2;
            int posX, posZ;
            tile->getPos(posX, posZ);

            const float u = (static_cast<float>(halfWidth) + x - static_cast<float>(posX))
                            / static_cast<float>(width);
            const float v = (static_cast<float>(halfDepth) + z - static_cast<float>(posZ))
                            / static_cast<float>(depth);
            if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f)
            {
                const int row = static_cast<int>(static_cast<float>(
                    std::floor(static_cast<double>(v * static_cast<float>(sizeZ - 1)) + 0.5)));
                const int column = static_cast<int>(static_cast<float>(
                    std::floor(static_cast<double>(u * static_cast<float>(sizeX - 1)) + 0.5)));
                const int index = column + sizeX * row;
                if (tile->m_bitResolution == 8)
                    static_cast<unsigned char*>(tile->m_heightData)[index] =
                        static_cast<unsigned char>(static_cast<int>(height / scale.y));
                else if (tile->m_bitResolution == 16)
                    static_cast<unsigned short*>(tile->m_heightData)[index] =
                        static_cast<unsigned short>(static_cast<int>(height / scale.y));
                else
                    Debug(DEBUGTYPE_6, "Physics/HeightmapClusterEditable.cpp", 445, __FUNCTION__)
                        << "Heightmap bit depth of " << tile->m_bitResolution << " is not supported.";
            }
#endif
        }
    }
}

 
 
void HeightmapClusterEditable::modifyHeight(int x, int z, float radius, float strength, int flags)
/* RECON: different 33:42358 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const int count=getClusterSize(),size=getHeightmapSize();
    const BrushBox box=brushBox(count,size,x,z,radius);
    const float step=m_primaryHeightmap->getScale().x;
    const int rows=brushCount(brushSub(box.z1,box.z0),step),columns=brushCount(brushSub(box.x1,box.x0),step);
    const float inverse=((float)((((1))/((radius)))));
    const float startX=static_cast<float>(box.x0),startZ=static_cast<float>(box.z0);
    float sz=startZ;
    for (int row=0;row<rows;++row) {
        float sx=startX;
        const float dz=(((sz))-((static_cast<float>(z))));
        const float dz2=((float)(((dz)*(dz))));
        for (int column=columns;column>0;--column) {
            const float dx=(((sx))-((static_cast<float>(x))));
            const float distance=brushRoot(((((dx)*(dx)))+((dz2))));
            if ((((radius))>=(distance)))
                addWorldScaledHeightInWorldCoords(sx,sz,((float)(((brushWeight(distance,inverse))*((strength))))),flags);
            sx=((float)((((sx))+((step)))));
        }
        sz=((float)((((sz))+((step)))));
    }
    postHeightmapModified(startX,startZ,static_cast<float>(box.x1),static_cast<float>(box.z1));
#else
    const int extent = getHeightmapSize() * getClusterSize() / 2;
    const int r = static_cast<int>(radius);
    const int x0 = (-extent < x - r) ? x - r : -extent;
    const int x1 = (x + r > extent) ? extent : x + r;
    const int z0 = (-extent < z - r) ? z - r : -extent;
    const int z1 = (z + r <= extent) ? z + r : extent;

    const float step = m_primaryHeightmap->getScale().x;
    const int countZ = static_cast<int>(static_cast<float>(z1 - z0) / step);
    const int countX = static_cast<int>(static_cast<float>(x1 - x0) / step);
    const float startX = static_cast<float>(x0);
    const float startZ = static_cast<float>(z0);

    float sampleZ = startZ;
    for (int iz = 0; iz < countZ; ++iz)
    {
        float sampleX = startX;
        const float dz = sampleZ - static_cast<float>(z);
        const float dz2 = dz * dz;
        for (int ix = countX; ix > 0; --ix)
        {
            const float dx = sampleX - static_cast<float>(x);
            const float distance = sqrtf(dx * dx + dz2);
            if (radius >= distance)
            {
                float weight = cosf(distance * (1.0f / radius) * 1.5707964f);
                if (weight <= 0.0f)
                    weight = 0.0f;
                addWorldScaledHeightInWorldCoords(sampleX, sampleZ, weight * strength, flags);
            }
            sampleX = sampleX + step;
        }
        sampleZ = sampleZ + step;
    }

    postHeightmapModified(startX, startZ, static_cast<float>(x1), static_cast<float>(z1));
#endif
}

 
 
 
 
void HeightmapClusterEditable::setHeight(int x, int z, float radius, float strength, float height,
                                         int flags)
/* RECON: different 33:14000 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const int count=getClusterSize(),size=getHeightmapSize();
    const BrushBox box=brushBox(count,size,x,z,radius);
    const float step=m_primaryHeightmap->getScale().x;
    const int rows=brushCount(brushSub(box.z1,box.z0),step),columns=brushCount(brushSub(box.x1,box.x0),step);
    const float cx=static_cast<float>(x),cz=static_cast<float>(z);
    if (!getHeightmapInWorldCoords(cx,cz)) return;
    float target=height;
    if ((((FLT_EPSILON))>=(fabsf((((float)((((height))-((-1))))))))))
        target=((float)(getWorldScaledHeightInWorldCoords(cx,cz)));
    const float inverse=((float)((((1))/((radius)))));
    const float startX=static_cast<float>(box.x0),startZ=static_cast<float>(box.z0);
    float sz=startZ;
    for (int row=0;row<rows;++row) {
        float sx=startX;
        const float dz=(((sz))-((cz)));
        const float dz2=((float)(((dz)*(dz))));
        for (int column=columns;column>0;--column) {
            const float dx=(((sx))-((cx)));
            const float distance=brushRoot(((((dx)*(dx)))+((dz2))));
            if ((((radius))>=(distance))) {
                const float savedDistance=((float)(distance));
                if (getHeightmapInWorldCoords(sx,sz)) {
                    const float amount=((float)(((brushWeight((savedDistance),inverse))*((strength)))));
                    const float current=getWorldScaledHeightInWorldCoords(sx,sz);
                    float value;
                    if (((current)>((target)))) {
                        value=((current)-((amount)));
                        if (!((value)>((target)))) value=(target);
                    } else {
                        value=((current)+((amount)));
                        if (((value)>((target)))) value=(target);
                    }
                    setWorldScaledHeightInWorldCoords(sx,sz,((float)(value)),flags);
                }
            }
            sx=((float)((((sx))+((step)))));
        }
        sz=((float)((((sz))+((step)))));
    }
    postHeightmapModified(startX,startZ,static_cast<float>(box.x1),static_cast<float>(box.z1));
#else
    const int extent = getHeightmapSize() * getClusterSize() / 2;
    const int r = static_cast<int>(radius);
    const int x0 = (-extent >= x - r) ? -extent : x - r;
    const int x1 = (x + r > extent) ? extent : x + r;
    const int z0 = (-extent < z - r) ? z - r : -extent;
    const int z1 = (z + r <= extent) ? z + r : extent;

    const float step = m_primaryHeightmap->getScale().x;
    const int countZ = static_cast<int>(static_cast<float>(z1 - z0) / step);
    const int countX = static_cast<int>(static_cast<float>(x1 - x0) / step);
    const float centreX = static_cast<float>(x);
    const float centreZ = static_cast<float>(z);

    if (!getHeightmapInWorldCoords(centreX, centreZ))
        return;

    float target = height;
    if (fabsf(height - -1.0f) <= 0.00000011920929f)
        target = getWorldScaledHeightInWorldCoords(centreX, centreZ);

    const float startX = static_cast<float>(x0);
    const float startZ = static_cast<float>(z0);
    float sampleZ = startZ;
    for (int iz = 0; iz < countZ; ++iz)
    {
        float sampleX = startX;
        const float dz = sampleZ - centreZ;
        const float dz2 = dz * dz;
        for (int ix = countX; ix > 0; --ix)
        {
            const float dx = sampleX - centreX;
            const float distance = sqrtf(dx * dx + dz2);
            if (radius >= distance && getHeightmapInWorldCoords(sampleX, sampleZ))
            {
                float weight = cosf(distance * (1.0f / radius) * 1.5707964f);
                if (weight <= 0.0f)
                    weight = 0.0f;
                const float amount = weight * strength;
                const float current = getWorldScaledHeightInWorldCoords(sampleX, sampleZ);
                float value;
                if (current <= target)
                {
                    value = amount + current;
                    if (value > target)
                        value = target;
                }
                else
                {
                    value = current - amount;
                    if (value <= target)
                        value = target;
                }
                setWorldScaledHeightInWorldCoords(sampleX, sampleZ, value, flags);
            }
            sampleX = sampleX + step;
        }
        sampleZ = sampleZ + step;
    }

    postHeightmapModified(startX, startZ, static_cast<float>(x1), static_cast<float>(z1));
#endif
}

 
 
 
 
 
void HeightmapClusterEditable::smooth(int x, int z, float radius, float strength, int flags)
/* RECON: different 33:16580 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
     
    
    const int count=getClusterSize(),size=getHeightmapSize();
    const BrushBox box=brushBox(count,size,x,z,radius);
    const float step=m_primaryHeightmap->getScale().x;
    const int rows=brushCount(brushSub(box.z1,box.z0),step),columns=brushCount(brushSub(box.x1,box.x0),step);
    const float inverse=((float)((((1))/((radius)))));
    const int cells=brushWord(static_cast<uint32_t>(rows)*static_cast<uint32_t>(columns));
    float* moves=new float[cells];
    const float startX=static_cast<float>(box.x0),startZ=static_cast<float>(box.z0);
    int index=0; float sz=startZ;
    for (int row=0;row<rows;++row) {
        const float nextZ=((float)((((sz))+((step)))));
        float sx=startX;
        const float dz=(((sz))-((static_cast<float>(z))));
        const float dz2=((float)(((dz)*(dz))));
        for (int column=0;column<columns;++column) {
            const float dx=(((sx))-((static_cast<float>(x))));
            const float distance=((float)(brushRoot(((((dx)*(dx)))+((dz2))))));
            if ((((radius))>=((distance)))) {
                const float centre=((float)(getWorldScaledHeightInWorldCoords(sx,sz)));
                const float prevZ=((float)((((sz))-((step)))));
                const float prevX=((float)((((sx))-((step)))));
                float sum=((float)(((getWorldScaledHeightInWorldCoords(prevX,prevZ))+((centre)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(prevX,sz))+((sum)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(prevX,nextZ))+((sum)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(sx,prevZ))+((sum)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(sx,nextZ))+((sum)))));
                const float nextX=((float)((((sx))+((step)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(nextX,prevZ))+((sum)))));
                sum=((float)(((getWorldScaledHeightInWorldCoords(nextX,sz))+((sum)))));
                const float last=getWorldScaledHeightInWorldCoords(nextX,nextZ);
                const float delta=((float)(((((((((last)+((sum))))/((9))))-((centre))))*((strength)))));
                moves[index++]=((float)(((brushWeight((distance),inverse))*((delta)))));
            } else moves[index++]=0;
            sx=((float)((((sx))+((step)))));
        }
        sz=nextZ;
    }
    index=0; sz=startZ;
    for (int row=rows;row>0;--row) {
        float sx=startX;
        for (int column=columns;column>0;--column) {
            addWorldScaledHeightInWorldCoords(sx,sz,moves[index++],flags);
            sx=((float)((((sx))+((step)))));
        }
        sz=((float)((((sz))+((step)))));
    }
    delete[] moves;
    postHeightmapModified(startX,startZ,static_cast<float>(box.x1),static_cast<float>(box.z1));
#else
    const int extent = getHeightmapSize() * getClusterSize() / 2;
    const int r = static_cast<int>(radius);
    const int x0 = (-extent < x - r) ? x - r : -extent;
    const int x1 = (x + r > extent) ? extent : x + r;
    const int z0 = (-extent < z - r) ? z - r : -extent;
    const int z1 = (z + r <= extent) ? z + r : extent;

    const float step = m_primaryHeightmap->getScale().x;
    const int countZ = static_cast<int>(static_cast<float>(z1 - z0) / step);
    const int countX = static_cast<int>(static_cast<float>(x1 - x0) / step);
    float* moves = new float[countZ * countX];

    const float startX = static_cast<float>(x0);
    const float startZ = static_cast<float>(z0);
    int index = 0;
    float sampleZ = startZ;
    for (int iz = 0; iz < countZ; ++iz)
    {
        const float nextZ = sampleZ + step;
        float sampleX = startX;
        const float dz = sampleZ - static_cast<float>(z);
        const float dz2 = dz * dz;
        for (int ix = 0; ix < countX; ++ix)
        {
            const float nextX = sampleX + step;
            const float dx = sampleX - static_cast<float>(x);
            const float distance = sqrtf(dx * dx + dz2);
            if (radius >= distance)
            {
                const float centre = getWorldScaledHeightInWorldCoords(sampleX, sampleZ);
                const float prevZ = sampleZ - step;
                const float prevX = sampleX - step;
                float sum = getWorldScaledHeightInWorldCoords(prevX, prevZ) + centre;
                sum = getWorldScaledHeightInWorldCoords(prevX, sampleZ) + sum;
                sum = getWorldScaledHeightInWorldCoords(prevX, nextZ) + sum;
                sum = getWorldScaledHeightInWorldCoords(sampleX, prevZ) + sum;
                sum = getWorldScaledHeightInWorldCoords(sampleX, nextZ) + sum;
                sum = getWorldScaledHeightInWorldCoords(nextX, prevZ) + sum;
                sum = getWorldScaledHeightInWorldCoords(nextX, sampleZ) + sum;
                const float delta =
                    ((getWorldScaledHeightInWorldCoords(nextX, nextZ) + sum) / 9.0f - centre) * strength;
                float weight = cosf(distance * (1.0f / radius) * 1.5707964f);
                if (weight <= 0.0f)
                    weight = 0.0f;
                moves[index++] = weight * delta;
            }
            else
            {
                moves[index++] = 0.0f;
            }
            sampleX = nextX;
        }
        sampleZ = nextZ;
    }

    index = 0;
    sampleZ = startZ;
    for (int iz = countZ; iz > 0; --iz)
    {
        float sampleX = startX;
        for (int ix = countX; ix > 0; --ix)
        {
            addWorldScaledHeightInWorldCoords(sampleX, sampleZ, moves[index++], flags);
            sampleX = sampleX + step;
        }
        sampleZ = sampleZ + step;
    }
    delete[] moves;

    postHeightmapModified(startX, startZ, static_cast<float>(x1), static_cast<float>(z1));
#endif
}

 
 
 
void HeightmapClusterEditable::random(int x, int z, float radius, float strength, int flags)
/* RECON: different 33:29449 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const int count=getClusterSize(),size=getHeightmapSize();
    const BrushBox box=brushBox(count,size,x,z,radius);
    const float step=m_primaryHeightmap->getScale().x;
    const int rows=brushCount(brushSub(box.z1,box.z0),step),columns=brushCount(brushSub(box.x1,box.x0),step);
    Random generator; generator.m_seed=static_cast<unsigned int>(time(0))&0x7FFFFFFFu;
    const float startX=static_cast<float>(box.x0),startZ=static_cast<float>(box.z0);
    float sz=startZ;
    for (int row=0;row<rows;++row) {
        float sx=startX;
        const float dz=(((sz))-((static_cast<float>(z))));
        const float dz2=((float)(((dz)*(dz))));
        for (int column=columns;column>0;--column) {
            const float dx=(((sx))-((static_cast<float>(x))));
            const float distance=brushRoot(((((dx)*(dx)))+((dz2))));
            if ((((radius))>=(distance))) {
                const float span=(((((strength))+((strength))))-((0)));
                const float raw=static_cast<float>(((generator.getRaw()>>7)|1u)+1u);
                const float u=(((raw))*((0.000000059604645f)));
                const float offset=((((((span)*(u)))+((0))))-((strength)));
                addWorldScaledHeightInWorldCoords(sx,sz,((float)(offset)),flags);
            }
            sx=((float)((((sx))+((step)))));
        }
        sz=((float)((((sz))+((step)))));
    }
    postHeightmapModified(startX,startZ,static_cast<float>(box.x1),static_cast<float>(box.z1));
#else
    const int extent = getHeightmapSize() * getClusterSize() / 2;
    const int r = static_cast<int>(radius);
    const int x0 = (-extent < x - r) ? x - r : -extent;
    const int x1 = (x + r > extent) ? extent : x + r;
    const int z0 = (-extent < z - r) ? z - r : -extent;
    const int z1 = (z + r <= extent) ? z + r : extent;

    const float step = m_primaryHeightmap->getScale().x;
    const int countZ = static_cast<int>(static_cast<float>(z1 - z0) / step);
    const int countX = static_cast<int>(static_cast<float>(x1 - x0) / step);

    Random generator;
    generator.m_seed = static_cast<unsigned int>(time(0)) & 0x7FFFFFFFu;

    const float startX = static_cast<float>(x0);
    const float startZ = static_cast<float>(z0);
    float sampleZ = startZ;
    for (int iz = 0; iz < countZ; ++iz)
    {
        float sampleX = startX;
        const float dz = sampleZ - static_cast<float>(z);
        const float dz2 = dz * dz;
        for (int ix = countX; ix > 0; --ix)
        {
            const float dx = sampleX - static_cast<float>(x);
            if (radius >= sqrtf(dx * dx + dz2))
                addWorldScaledHeightInWorldCoords(
                    sampleX, sampleZ, randomRange(generator, 0.0f, strength + strength) - strength,
                    flags);
            sampleX = sampleX + step;
        }
        sampleZ = sampleZ + step;
    }

    postHeightmapModified(startX, startZ, static_cast<float>(x1), static_cast<float>(z1));
#endif
}

 
 
void HeightmapClusterEditable::stitchEdges()
/* RECON: different 33:59159 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
    IHeightmap* primary=getHeightmapInSector(0,0);
    int size;
    primary->getSize(size,size);
    const int scale=((int)(primary->getScale().x));
    const int extent=brushWord(static_cast<uint32_t>(brushSub(size,1))*static_cast<uint32_t>(scale));
    const float half=static_cast<float>(extent/2),step=primary->getScale().x,low=-half;
    for (int side=0;side<4;++side)
        for (float p=low;(((p))<=((half)));p=((float)((((p))+((step)))))) {
            const float x=side<2?(side==0?low:half):p;
            const float z=side<2?p:(side==2?low:half);
            _setHeight(x,z,((float)(primary->getHeightInWorldCoords(x,z))));
        }
    const float coarse=getHeightmapInSector(-1,-1)->getScale().x;
    for (int side=0;side<4;++side) {
        const float fixed=side==0||side==2?low:half;
        float previous=((float)(primary->getHeightInWorldCoords(side<2?fixed:low,side<2?low:fixed)));
        for (float p=((float)((((low))+((coarse)))));(((p))<=((half)));p=((float)((((p))+((coarse)))))) {
            const float current=primary->getHeightInWorldCoords(side<2?fixed:p,side<2?p:fixed);
            const float saved=((float)(current));
             
            const float difference=((float)(((side==3?(saved):current)-((previous)))));
            for (float t=(step);((t)<((coarse)));) {
                const float savedT=((float)(t));
                const float height=((float)(((((((t)/((step))))*((difference))))+((previous)))));
                const float along=((float)(((t)+((p)))));
                _setHeight(side<2?fixed:along,side<2?along:fixed,height);
                t=(((savedT))+((step)));
            }
            previous=saved;
        }
    }
#else
    IHeightmap* primary = getHeightmapInSector(0, 0);
    int size;
    primary->getSize(size, size);
    const float half = static_cast<float>((size - 1) * static_cast<int>(primary->getScale().x) / 2);
    const float step = primary->getScale().x;
    const float low = -half;

    for (float z = low; z <= half; z = z + step)
        _setHeight(low, z, primary->getHeightInWorldCoords(low, z));
    for (float z = low; z <= half; z = z + step)
        _setHeight(half, z, primary->getHeightInWorldCoords(half, z));
    for (float x = low; x <= half; x = x + step)
        _setHeight(x, low, primary->getHeightInWorldCoords(x, low));
    for (float x = low; x <= half; x = x + step)
        _setHeight(x, half, primary->getHeightInWorldCoords(x, half));

    const float coarse = getHeightmapInSector(-1, -1)->getScale().x;

     
    float previous = primary->getHeightInWorldCoords(low, low);
    for (float z = low + coarse; z <= half; z = z + coarse)
    {
        const float current = primary->getHeightInWorldCoords(low, z);
        for (float t = step; t < coarse; t = t + step)
            _setHeight(low, t + z, t / step * (current - previous) + previous);
        previous = current;
    }
     
    previous = primary->getHeightInWorldCoords(half, low);
    for (float z = low + coarse; z <= half; z = z + coarse)
    {
        const float current = primary->getHeightInWorldCoords(half, z);
        for (float t = step; t < coarse; t = t + step)
            _setHeight(half, t + z, t / step * (current - previous) + previous);
        previous = current;
    }
     
    previous = primary->getHeightInWorldCoords(low, low);
    for (float x = low + coarse; x <= half; x = x + coarse)
    {
        const float current = primary->getHeightInWorldCoords(x, low);
        for (float t = step; t < coarse; t = t + step)
            _setHeight(t + x, low, t / step * (current - previous) + previous);
        previous = current;
    }
     
    previous = primary->getHeightInWorldCoords(low, half);
    for (float x = low + coarse; x <= half; x = x + coarse)
    {
        const float current = primary->getHeightInWorldCoords(x, half);
        for (float t = step; t < coarse; t = t + step)
            _setHeight(t + x, half, t / step * (current - previous) + previous);
        previous = current;
    }
#endif
}

 
 
 
void HeightmapClusterEditable::smoothEdges(int width, float amplitude, float falloff)
/* RECON: different 33:46633 */ {
    const float band = static_cast<float>(width);
    IHeightmap* primary = getHeightmapInSector(0, 0);
    int size;
    primary->getSize(size, size);
#if DEDICATED && !defined(_MSC_VER)
    size=brushWord(static_cast<uint32_t>(brushSub(size,1))*
        static_cast<uint32_t>(((int)(primary->getScale().x))));
#else
    --size;
    size *= static_cast<int>(primary->getScale().x);
#endif
    const float half = static_cast<float>(size / 2);
#if DEDICATED && !defined(_MSC_VER)
#if defined(BF2X87_SOFT_EXTENDED)
    const float negativeHalf=-(half);
#else
     
    volatile float negativeHalf=-(half);
#endif
    const float lo=((float)(((negativeHalf)-((band)))));
    const float hi=((float)((((half))+((band)))));
    const float innerLow=((float)((((band))-((half)))));
    const float innerHigh=((float)((((half))-((band)))));
#else
    const float lo = -half - band;
    const float hi = half + band;
    const float innerLow = band - half;
    const float innerHigh = half - band;
#endif
    const BoundaryClamp clampBoundary(innerLow, innerHigh);

    std::vector<Vec3> outer;
    std::vector<Vec3> inner;
    Vec3 a;
    Vec3 b;

    for (float z = lo; z <= hi; z = z + 1.0f)                    
    {
        a.x = lo;
#if DEDICATED && !defined(_MSC_VER)
        a.y = ((float)(getHeightInWorldCoords(lo, z)));  
#else
        a.y = static_cast<float>(getHeightInWorldCoords(lo, z));
#endif
        a.z = z;
        const float clamped = clampBoundary(z);
        b.x = innerLow;
#if DEDICATED && !defined(_MSC_VER)
        b.y = ((float)(getHeightInWorldCoords(innerLow, clamped)));  
#else
        b.y = static_cast<float>(getHeightInWorldCoords(innerLow, clamped));
#endif
        b.z = clamped;
        outer.push_back(a);
        inner.push_back(b);
    }
    for (float z = lo; z <= hi; z = z + 1.0f)                    
    {
        a.x = hi;
#if DEDICATED && !defined(_MSC_VER)
        a.y = ((float)(getHeightInWorldCoords(hi, z)));  
#else
        a.y = static_cast<float>(getHeightInWorldCoords(hi, z));
#endif
        a.z = z;
        const float clamped = clampBoundary(z);
        b.x = innerHigh;
#if DEDICATED && !defined(_MSC_VER)
        b.y = ((float)(getHeightInWorldCoords(innerHigh, clamped)));  
#else
        b.y = static_cast<float>(getHeightInWorldCoords(innerHigh, clamped));
#endif
        b.z = clamped;
        outer.push_back(a);
        inner.push_back(b);
    }
    for (float x = lo; x <= hi; x = x + 1.0f)                    
    {
        a.x = x;
#if DEDICATED && !defined(_MSC_VER)
        a.y = ((float)(getHeightInWorldCoords(x, hi)));  
#else
        a.y = static_cast<float>(getHeightInWorldCoords(x, hi));
#endif
        a.z = hi;
        const float clamped = clampBoundary(x);
        b.x = clamped;
#if DEDICATED && !defined(_MSC_VER)
        b.y = ((float)(getHeightInWorldCoords(clamped, innerHigh)));  
#else
        b.y = static_cast<float>(getHeightInWorldCoords(clamped, innerHigh));
#endif
        b.z = innerHigh;
        outer.push_back(a);
        inner.push_back(b);
    }
    for (float x = lo; x <= hi; x = x + 1.0f)                    
    {
        a.x = x;
#if DEDICATED && !defined(_MSC_VER)
        a.y = ((float)(getHeightInWorldCoords(x, lo)));  
#else
        a.y = static_cast<float>(getHeightInWorldCoords(x, lo));
#endif
        a.z = lo;
        const float clamped = clampBoundary(x);
        b.x = clamped;
#if DEDICATED && !defined(_MSC_VER)
        b.y = ((float)(getHeightInWorldCoords(clamped, innerLow)));  
#else
        b.y = static_cast<float>(getHeightInWorldCoords(clamped, innerLow));
#endif
        b.z = innerLow;
        outer.push_back(a);
        inner.push_back(b);
    }

    for (unsigned int i = 0; i < outer.size(); ++i)
    {
        const Vec3& from = outer[i];
        const Vec3& to = inner[i];
#if DEDICATED && !defined(_MSC_VER)
        
         
         
        const float dx=(((to.x))-((from.x))),dy=(((to.y))-((from.y))),dz=(((to.z))-((from.z)));
        const float length=brushRoot(((((dz)*(dz)))+(((((dy)*(dy)))+(((dx)*(dx)))))));
        const float dirX=((float)((((((from.x))-((to.x))))/(length))));
        const float dirY=((float)((((((from.y))-((to.y))))/(length))));
        const float dirZ=((float)((((((from.z))-((to.z))))/(length))));
        const double savedLength=((double)(length));
        for (float t=(0.01f);(((((savedLength))-((0.01))))>(t));) {
            const float px=(((from.x))-((((dirX))*(t))));
            const float py=(((from.y))-((((dirY))*(t))));
            const float pz=(((from.z))-((((dirZ))*(t))));
            float offset;
            if (falloff==0.0f) {
#if defined(BF2X87_SOFT_EXTENDED)
                const float low=-(amplitude);
#else
                volatile float low=-(amplitude);
#endif
                const float span=(((amplitude))-(low));
                const float draw=static_cast<float>(((Rand.getRaw()>>7)|1u)+1u);
                offset=((((span)*((((draw))*((0x1p-24f))))))+(low));
            } else {
                const float ratio=((((fabsf((((from.y))-((to.y)))))-((falloff))))/((falloff)));
                offset=((ratio)<((1)))?ratio:1.0f;
            }
            const float savedT=((float)(t));
            _setHeight(((float)(px)),((float)(pz)),((float)(((offset)+(py)))));
            t=(((savedT))+((0.01f)));
        }
#else
        const float dx = to.x - from.x;
        const float dy = to.y - from.y;
        const float dz = to.z - from.z;
        const float length = sqrtf(dx * dx + dy * dy + dz * dz);
        const float dirX = (from.x - to.x) / length;
        const float dirY = (from.y - to.y) / length;
        const float dirZ = (from.z - to.z) / length;

        for (float t = 0.01f; t < length - 0.01; t = t + 0.01f)
        {
            const float px = from.x - dirX * t;
            const float py = from.y - dirY * t;
            const float pz = from.z - dirZ * t;
            float offset;
            if (falloff == 0.0f)
            {
                offset = randomRange(Rand, -amplitude, amplitude);
            }
            else
            {
                offset = (fabsf(from.y - to.y) - falloff) / falloff;
                if (!(offset < 1.0f))
                    offset = 1.0f;
            }
            _setHeight(px, pz, offset + py);
        }
#endif
    }
}

 

 
 
 
 
 
 
 
bool HeightmapClusterEditable::importSurroundingRawHeightMap(std::string fileName)
/* RECON: different 33:36603 */ {
    io::File file;
    file.open(fileName, (io::IFileSystem::FileMode)2, (io::IFileSystem::FileAccess)0, 0);
    if (!file.isOpen())
    {
        Debug(DEBUGTYPE_6, "Physics/HeightmapClusterEditable.cpp", 300, __FUNCTION__)
            << "TBM: File not found!";
        return false;
    }

    const int half = m_clusterSize / 2;
    IHeightmap* first = 0;
    for (int z = -(m_clusterSize / 2); z <= half && !first; ++z)
        for (int x = -half; x <= half && !first; ++x)
            if (x || z)
                first = getHeightmapInSector(x, z);

    int size;
    first->getSize(size, size);
    const int side = 3 * size - 2;
    const int expected = side * side;
    const unsigned int fileSize = static_cast<unsigned int>(file.getSize());
    if (fileSize != static_cast<unsigned int>(expected))
    {
        Debug(DEBUGTYPE_6, "Physics/HeightmapClusterEditable.cpp", 323, __FUNCTION__)
            << "TBM: file dont have the right size!, file size: " << fileSize
            << " : expected size: " << expected << " (" << side << "*" << side << ")";
        return false;
    }

    unsigned char* raw = new unsigned char[fileSize];
    file.read(raw, fileSize);

    for (int z = -half; z <= half; ++z)
    {
        for (int x = -half; x <= half; ++x)
        {
            if (!x && !z)
                continue;
            Heightmap* tile = static_cast<Heightmap*>(getHeightmapInSector(x, z));
            const int columnBase = (size - 1) * (half + x);
            const int rowBase = (half + z) * (size - 1);
            for (int row = 0; row < size; ++row)
            {
                const unsigned char* source = raw + columnBase + side * (row + rowBase);
                for (int column = 0; column < size; ++column)
                    static_cast<unsigned char*>(tile->m_heightData)[column + size * row] = source[column];
            }
        }
    }

    file.close();
    delete[] raw;
    return true;
}

 
 
 
 
 
 
 
 
 
bool HeightmapClusterEditable::save(const std::string& path)
/* RECON: different 33:42299 */ {
    std::string levelPath(path);
    if (levelPath.length() != 0)
    {
        const char last = levelPath[levelPath.length() - 1];
        if (last != '/' && last != '\\')
            levelPath.append(std::string("/"));
    }
    std::string conName(levelPath);
    conName.append(std::string("Heightdata.con"));

    std::string saveRoot(settings->stringGet(std::string("Editor_LevelSavePath"), std::string(" ERROR ")));
    saveRoot.append("/");

    std::ostringstream out;
    out << "heightmapcluster.create HeighmapCluster" << std::endl;
    out << "heightmapcluster.setClusterSize " << getUsedGridSize() << std::endl;
     
#if DEDICATED && !defined(_MSC_VER)
    out << "heightmapcluster.setHeightmapSize " << ((int)(m_heightmapSize)) << std::endl;
#else
    out << "heightmapcluster.setHeightmapSize " << static_cast<int>(m_heightmapSize) << std::endl;
#endif
    out << std::endl;

    int sizeX, sizeZ;
    m_primaryHeightmap->getSize(sizeX, sizeZ);
    out << "rem --- primary ---" << std::endl;
    out << "heightmapcluster.addHeightmap Heightmap 0 0" << std::endl;
    out << "heightmap.setSize " << sizeX << " " << sizeZ << std::endl;
    const Vec3& primaryScale = getPrimaryScale();
    out << "heightmap.setScale " << primaryScale.x << '/' << primaryScale.y << '/' << primaryScale.z
        << std::endl;
    out << "heightmap.setBitResolution " << m_primaryHeightmap->getBitResolution() << std::endl;
    out << "heightmap.setModified 1" << std::endl;
    std::string fileName = levelPath + "HeightmapPrimary.raw";
    out << "heightmap.loadHeightData " << fileName << std::endl;
    m_primaryHeightmap->saveHeightData(saveRoot + fileName);
    out << "heightmap.setMaterialScale " << m_primaryHeightmap->getMaterialScale() << std::endl;
    fileName.assign(levelPath + std::string("HeightmapPrimary.mat"));
    out << "heightmap.loadMaterialData " << fileName << std::endl;
    m_primaryHeightmap->saveMaterialData(saveRoot + fileName);

    const int used = getUsedGridSize() / 2;
    if (used > 0)
        out << std::endl << "rem --- secondary ---";
    for (int sectorZ = -used; sectorZ <= used; ++sectorZ)
    {
        out << std::endl;
        for (int sectorX = -used; sectorX <= used; ++sectorX)
        {
            if ((sectorX == 0 && sectorZ == 0) || !getHeightmapInSector(sectorX, sectorZ))
                continue;

            std::string name = levelPath + std::string("HeightmapSecondary_");
            char digit[2] = { static_cast<char>((sectorX < 0 ? -sectorX : sectorX) + '0'), 0 };
            if (sectorX < 0)
                name.append(std::string("L") + std::string(digit));
            else if (sectorX > 0)
                name.append(std::string("R") + std::string(digit));
            digit[0] = static_cast<char>((sectorZ < 0 ? -sectorZ : sectorZ) + '0');
            if (sectorZ < 0)
                name.append(std::string("U") + std::string(digit));
            else if (sectorZ > 0)
                name.append(std::string("D") + std::string(digit));

            IHeightmap* tile = getHeightmapInSector(sectorX, sectorZ);
            int tileX, tileZ;
            tile->getSize(tileX, tileZ);
            const bool modified = tile->getModified();
            out << "heightmapcluster.addHeightmap Heightmap " << sectorX << " " << sectorZ << std::endl;
            out << "heightmap.setSize " << tileX << " " << tileZ << std::endl;
            const Vec3& secondaryScale = getSecondaryScale();
            out << "heightmap.setScale " << secondaryScale.x << '/' << secondaryScale.y << '/'
                << secondaryScale.z << std::endl;
            out << "heightmap.setBitResolution "
                << getHeightmapInSector(sectorX, sectorZ)->getBitResolution() << std::endl;
            out << "heightmap.setModified " << modified << std::endl;
            out << "heightmap.loadHeightData " << name << std::string(".raw") << std::endl;
            tile->saveHeightData(saveRoot + name + std::string(".raw"));
        }
    }
    out << std::endl << "heightmapcluster.setSeaWaterLevel " << getSeaWaterLevel() << std::endl;

    io::IStream* stream = io::fileManager->open(saveRoot + conName, (io::IFileSystem::FileMode)0,
                                                (io::IFileSystem::FileAccess)2, 0);
    const std::string text = out.str();
    const bool complete = stream->write(text.c_str(), static_cast<unsigned int>(text.length()))
                          == out.str().length();
    stream->release();
    return complete;
}

}  
}  
}  
