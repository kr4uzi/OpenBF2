/* RECON: partial 33:3673 */ #line 1 "Physics/HeightmapCluster.cpp"
 

#include "HeightmapCluster.h" // [CHOSEN, not recovered] retained cluster declaration include
#include "../Platform/X87Compat.h"

#include <cmath>
#include <iostream>      
#include <string> // [CHOSEN, not recovered] retained standard string include
#include <vector>

#include "../Core/ClassManager.h" // [CHOSEN, not recovered] retained factory declaration include
#include "../Core/Debug.h" // [CHOSEN, not recovered] assumed assertion header location
#include "../Core/EventManager.h"
#include "../Core/Ids.h" // [CHOSEN, not recovered] retained interface identifier include
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/IPlayer.h"
#include "../Game/Objects/ICameraObject.h"
#include "../Game/Utility/Vars.h"
#include "../Math/Intersect.h"
#include "../Math/Vec3.h"
#include "../Scene/Object/ObjectManager.h"
#include "../Scene/Object/PlayerManager.h"
#include "CollisionStats.h"           

namespace {

int* hc_freeze = dice::hfe::Vars::getInt("hc_freeze", 0);

}

namespace dice {
namespace hfe {

extern ClassManager* classManager;       
 

namespace world {

 
 
namespace {

int gVerticalRayCount = 0;

}

Vec3 g_freezedPlayerPosition;
Vec3 g_freezedPlayerDirection;

 
 
HeightmapCluster::HeightmapCluster()
    : m_refCount(1)                                        
{
    init();                                                
}

 
 
HeightmapCluster::~HeightmapCluster()
/* RECON: different 33:34858 33:51856 33:61120 */ {
    cleanup();
}

 

 
 
 
 
void HeightmapCluster::init()
{
    eventManager->registerEventHandler(ECCore, this, 0);   

    m_activeHeightmap  = 0;
    m_primaryHeightmap = 0;
    m_clusterSize      = 0;
    m_heightmaps       = 0;
    m_heightmapSize    = 0.0f;                             
}

 

 
 
void HeightmapCluster::cleanup()
{
    for (int i = 0; i < m_clusterSize * m_clusterSize; ++i)
    {
        IHeightmap* heightmap = m_heightmaps[i];
        if (heightmap)
            heightmap->release();
    }

    if (m_heightmaps != 0)
        delete[] m_heightmaps;

    eventManager->unregisterEventHandler(ECCore, this);    
}


void HeightmapCluster::reset()
{
    cleanup();                                             
    init();                                                
}

 
 
 
void HeightmapCluster::setClusterSize(int size)
/* RECON: different 33:51819 */ {
    m_clusterSize = size;
    if ((m_clusterSize & 1) == 0)                          
        m_clusterSize = size + 1;

     
     
    const int count = m_clusterSize * m_clusterSize;
    m_heightmaps = new IHeightmap*[count]();               
}

 
 
 

 
 
 
void HeightmapCluster::addRef()
{
    ++m_refCount;
}

 


 
 
int HeightmapCluster::getRef()
{
    return m_refCount;
}


 
 
int HeightmapCluster::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (count == 0)
        delete this;                                       
    return count;
}

 
 
 
void* HeightmapCluster::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<HeightmapCluster*>(this);
    if (iid == IID_IHeightmapCluster)
        return const_cast<HeightmapCluster*>(this);
    return 0;
}

 

 
 
int HeightmapCluster::getClusterSize() const
{
    return m_clusterSize;
}


void HeightmapCluster::setHeightmapSize(int size)
{
    m_heightmapSize = static_cast<float>(size);
}


 
 
 
 
static int stub_12(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
IBase* HeightmapCluster::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)                                        
        return 0;

    HeightmapCluster* self = new HeightmapCluster();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (result == 0)
        self->release();
    return result;
}


int HeightmapCluster::getHeightmapSize() const
{
#if DEDICATED && !defined(_MSC_VER)
     
    return ((int)((m_heightmapSize)));
#else
    return static_cast<int>(m_heightmapSize);              
#endif
}

 
int HeightmapCluster::getWorldSize() const
{
#if DEDICATED && !defined(_MSC_VER)
     
    const unsigned size = static_cast<unsigned>(((int)((m_heightmapSize))));
    const unsigned product = size * static_cast<unsigned>(m_clusterSize);
    int result;
    std::memcpy(&result, &product, sizeof(result));
    return result;
#else
    return static_cast<int>(m_heightmapSize) * m_clusterSize;
#endif
}

 
 
void HeightmapCluster::addHeightmap(const std::string& name, int sectorX, int sectorZ) // [CHOSEN, not recovered] retained parameter names and definition position
{
    BF_ASSERT(m_heightmaps != 0); // [CHOSEN, not recovered] removed diagnostic, text guessed
    IHeightmap** slot = &m_heightmaps[getGridIndex(sectorX, sectorZ)]; // [CHOSEN, not recovered] slot pointer form and name

    std::string base; // [CHOSEN, not recovered] retained local string name
    base.assign(name.substr(0, name.rfind("Editable"))); // [CHOSEN, not recovered] retained substring and assignment spelling
#if defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR // [CHOSEN, not recovered] retained editor guard outside dedicated build
     
     
     
     
     
    base += "Editable"; // [CHOSEN, not recovered] retained editor suffix outside dedicated build
#endif // [CHOSEN, not recovered] retained end of editor guard

    std::string className = "dice.hfe.world." + base; // [CHOSEN, not recovered] retained local name and initialization form
    IHeightmap* heightmap = static_cast<IHeightmap*>( // [CHOSEN, not recovered] retained local name and cast form
        classManager->createInstance(className, IID_IHeightmap, 0)); // [CHOSEN, not recovered] retained explicit null outer argument

    *slot              = heightmap; // [CHOSEN, not recovered] retained separate slot assignment
    m_activeHeightmap  = heightmap; // [CHOSEN, not recovered] retained separate active assignment
    if (sectorX == 0 && sectorZ == 0) // [CHOSEN, not recovered] retained combined origin test
        m_primaryHeightmap = heightmap; // [CHOSEN, not recovered] retained direct primary assignment

    BF_ASSERT(heightmap != 0); // [CHOSEN, not recovered] removed diagnostic, text guessed
    heightmap->setPos(static_cast<int>(sectorX * m_heightmapSize), // [CHOSEN, not recovered] retained explicit coordinate cast spelling
                      static_cast<int>(sectorZ * m_heightmapSize)); // [CHOSEN, not recovered] retained explicit coordinate cast spelling
}


IHeightmap* HeightmapCluster::getPrimaryHeightmap() const
/* RECON: different 33:42302 */ {
    return m_primaryHeightmap;
}


IHeightmap* HeightmapCluster::getHeightmapInSector(int sectorX, int sectorZ) const
{
    if (isSectorValid(sectorX, sectorZ))
    {
        IHeightmap* heightmap = m_heightmaps[getGridIndex(sectorX, sectorZ)];
        if (heightmap != 0)
            return heightmap;
    }
    return 0;
}

 
bool HeightmapCluster::getSectorOfHeightmap(const IHeightmap* heightmap,
                                            int& sectorX, int& sectorZ) const
/* RECON: different 33:59267 */ {
    const int half = m_clusterSize / 2;

    for (sectorZ = -(m_clusterSize / 2); sectorZ <= half; ++sectorZ)
    {
        for (sectorX = -(m_clusterSize / 2); sectorX <= half; ++sectorX)
        {
            if (getHeightmapInSector(sectorX, sectorZ) == heightmap)      
                return true;
        }
    }
    return false;
}

 
 
void HeightmapCluster::setActiveHeightmap(IHeightmap* heightmap)
{
    m_activeHeightmap = heightmap;
}


 
 
IHeightmap* HeightmapCluster::getActiveHeightmap() const
{
    return m_activeHeightmap;
}


 
 
IHeightmap* HeightmapCluster::getHeightmapInWorldCoords(float x, float z) const
/* RECON: different 33:19212 */ {
    if (m_heightmaps == 0)
        return 0;

#if DEDICATED && !defined(_MSC_VER)
     
    
    const float size=(m_heightmapSize),half=((size)*((0.5f)));
    const float bound=(((static_cast<float>(m_clusterSize)))*(half));
    if (((-bound)>=((x))) || (((x))>=(bound)) ||
        ((-bound)>=((z))) || (((z))>=(bound))) return 0;
    int sectorX=0,sectorZ=0;
    float px=(x),pz=(z);
    if ((((0))>(px))) {
        while (((-half)>(px))) { px=((px)+(size)); --sectorX; }
    } else {
        while (((px)>=(half))) { px=((px)-(size)); ++sectorX; }
    }
    if ((((0))>(pz))) {
        while (((-half)>(pz))) { pz=((pz)+(size)); --sectorZ; }
    } else {
        while (((pz)>=(half))) { pz=((pz)-(size)); ++sectorZ; }
    }
    return m_heightmaps[getGridIndex(sectorX,sectorZ)];
#else
    const float half  = 0.5f * m_heightmapSize;
    const float bound = std::fabs(static_cast<float>(m_clusterSize)) * half;

    if (-bound >= x || x >= bound)
        return 0;
    if (-bound >= z || z >= bound)
        return 0;

    int sectorX = 0;
    if (x >= 0.0f)
    {
        for (float v = x; v >= half; v -= m_heightmapSize)
            ++sectorX;
    }
    else
    {
        for (float v = x; -half > v; v += m_heightmapSize)
            --sectorX;
    }

    int sectorZ = 0;
    if (z >= 0.0f)
    {
        for (float v = z; v >= half; v -= m_heightmapSize)
            ++sectorZ;
    }
    else
    {
        for (float v = z; -half > v; v += m_heightmapSize)
            --sectorZ;
    }

    return m_heightmaps[getGridIndex(sectorX, sectorZ)];
#endif
}

 
 
void HeightmapCluster::getSectorOfWorldCoords(float x, float z, int* sectorX, int* sectorZ) const
/* RECON: different 33:66341 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float half=(((0.5f))*((m_heightmapSize)));
    *sectorX=0;
    float px=(x);
    if ((((0))>(px))) {
        if ((((-((float)(half))))>(px)))
            do { --*sectorX; px=((px)+((m_heightmapSize))); } while (((-half)>(px)));
    } else {
        while (((px)>=(half))) { ++*sectorX; px=((px)-((m_heightmapSize))); }
    }
    *sectorZ=0;
    float pz=(z);
    if ((((0))>(pz))) {
        if ((((-((float)(half))))>(pz)))
            do { --*sectorZ; pz=((pz)+((m_heightmapSize))); } while (((-half)>(pz)));
    } else {
        while (((pz)>=(half))) { ++*sectorZ; pz=((pz)-((m_heightmapSize))); }
    }
#else
    const float half = 0.5f * m_heightmapSize;

    *sectorX = 0;
    if (x >= 0.0f)
    {
        for (float v = x; v >= half; v -= m_heightmapSize)
            ++*sectorX;
    }
    else if (-half > x)
    {
        for (float v = x; -half > v; v += m_heightmapSize)
            --*sectorX;
    }

    *sectorZ = 0;
    if (z >= 0.0f)
    {
        for (float v = z; v >= half; v -= m_heightmapSize)
            ++*sectorZ;
    }
    else if (-half > z)
    {
        for (float v = z; -half > v; v += m_heightmapSize)
            --*sectorZ;
    }
#endif
}

 

 
 
const Vec3& HeightmapCluster::getPrimaryScale() const
{
    if (m_primaryHeightmap != 0)
        return m_primaryHeightmap->getScale();                            
    return Vec3::getZero();
}

 
 
 
const Vec3& HeightmapCluster::getSecondaryScale() const
{
    for (int i = 0; i < m_clusterSize * m_clusterSize; ++i)
    {
        IHeightmap* heightmap = m_heightmaps[i];
        if (heightmap != 0 && heightmap != m_primaryHeightmap)
            return heightmap->getScale();                                 
    }
    return Vec3::getZero();
}

 


 
 
 
void HeightmapCluster::setSeaWaterLevel(float level)
{
    for (int i = 0; i < m_clusterSize * m_clusterSize; ++i)
        m_heightmaps[i]->setSeaWaterLevel(level);                         
}

 
 
float HeightmapCluster::getSeaWaterLevel()
{
    if (m_primaryHeightmap != 0)
        return m_primaryHeightmap->getSeaWaterLevel();                    
    return -10000.0f;                                                     
}

 
 


 
 
 
 
 
int HeightmapCluster::getHeightFromGrid(int  , int  ) const
/* RECON: different 33:59439 */ {
    return 0;
}


TerrainContactHeight HeightmapCluster::getHeightInWorldCoords(float x, float z) const
{
    if (isInsideHeightmapCluster(x, z) != true)                           
        return 0.0f;
    IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);              
    if (heightmap == 0)
        return 0.0f;
    return heightmap->getHeightInWorldCoords(x, z);                       
}

 
 
TerrainContactHeight HeightmapCluster::getHeightInWorldCoords(const Vec3& p) const
{
    return getHeightInWorldCoords(p.x, p.z);
}

 
TerrainContactHeight HeightmapCluster::getWorldScaledHeightInWorldCoords(float x, float z) const
{
    if (isInsideHeightmapCluster(x, z) != true)
        return 0.0f;
    IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
    if (heightmap == 0)
        return 0.0f;
    return heightmap->getWorldScaledHeightInWorldCoords(x, z);            
}


TerrainContactHeight HeightmapCluster::getWorldScaledHeightInWorldCoords(const Vec3& p) const
{
    return getWorldScaledHeightInWorldCoords(p.x, p.z);                   
}


 
 
 
void HeightmapCluster::getNormalInWorldCoords(float x, float z, Vec3& normal) const
{
    if (isInsideHeightmapCluster(x, z) == true)
    {
        IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
        if (heightmap != 0)
        {
            heightmap->getNormalInWorldCoords(x, z, normal);              
            return;
        }
    }
    normal.x = 0.0f;
    normal.y = 1.0f;
    normal.z = 0.0f;
}


void HeightmapCluster::getNormalInWorldCoords(const Vec3& p, Vec3& normal) const
{
    getNormalInWorldCoords(p.x, p.z, normal);                             
}


 
 

 
 
TerrainContactHeight HeightmapCluster::getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                        unsigned char& material) const
{
    ++collisionStatsData->unknown30;

    if (isInsideHeightmapCluster(x, z) == true)
    {
        IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
        if (heightmap != 0)
            return heightmap->getHeightAndNormalInWorldCoords(x, z, normal, material);   
    }

    normal.x = 0.0f;
    normal.y = 1.0f;
    normal.z = 0.0f;
    return 0.0f;
}


 
 
 
bool HeightmapCluster::getTriangleAndNormalAndMaterialInWorldCoords(
        float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
        Vec3& v2, unsigned char& material) const
{
    IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);              
    if (heightmap == 0)
        return false;

    heightmap->getTriangleAndNormalAndMaterialInWorldCoords(
        x, z, normal, v0, v1, v2, material);                              
    return true;
}


bool HeightmapCluster::getSquareInWorldCoords(float x, float z, Vec3* corners, bool& flipped) const
{
    IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);              
    if (heightmap == 0)
        return false;

    heightmap->getSquareInWorldCoords(x, z, corners, flipped);            
    return true;
}

 
 
 
bool HeightmapCluster::intersectRayInWorldCoords(const Vec3& from, const Vec3& to,
                                                 Vec3& hitPoint, float& hitFraction,
                                                 Vec3& hitNormal, unsigned char& material,
                                                 bool twoSided) const
/* RECON: different 33:27838 */ {
    if (!m_primaryHeightmap)
        return false;

    Vec3 direction;
#if DEDICATED && !defined(_MSC_VER)
    
     
    const float dx=(((to.x))-((from.x))),dz=(((to.z))-((from.z)));
    direction=Vec3(((float)(dx)),((float)((((to.y))-((from.y))))),((float)(dz)));
    if (((((((dx)*(dx)))+(((dz)*(dz)))))<((0.00000001f))))
#else
    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    if (direction.x * direction.x + direction.z * direction.z < 0.00000001f)
#endif
    {
        IHeightmap* fromHeightmap = getHeightmapInWorldCoords(from.x, from.z);
        if (fromHeightmap == getHeightmapInWorldCoords(to.x, to.z))
        {
            ++gVerticalRayCount;
#if DEDICATED && !defined(_MSC_VER)
            const float terrainHeight = ((float)(getHeightAndNormalInWorldCoords(to.x, to.z, hitNormal, material)));  
#else
            const float terrainHeight = static_cast<float>(
                getHeightAndNormalInWorldCoords(to.x, to.z, hitNormal, material));
#endif
            const float waterHeight = getWaterLevelInWorldCoords(to.x, to.z);
#if DEDICATED && !defined(_MSC_VER)
            if (twoSided && (((waterHeight))>((terrainHeight))) && !(((from.y))<((waterHeight))))
#else
            if (twoSided && waterHeight > terrainHeight && from.y >= waterHeight)
#endif
            {
#if DEDICATED && !defined(_MSC_VER)
                if (!(((waterHeight))<((to.y))))
#else
                if (waterHeight >= to.y)
#endif
                {
                    hitPoint.x = to.x;
                    hitPoint.y = waterHeight;
                    hitPoint.z = to.z;
                    hitNormal.x = 0.0f;
                    hitNormal.y = 1.0f;
                    hitNormal.z = 0.0f;
                    hitFraction = to.y - waterHeight;
                    material = 1;
                    return true;
                }
            }
#if DEDICATED && !defined(_MSC_VER)
            else if (!(((terrainHeight))<((to.y))))
#else
            else if (terrainHeight >= to.y)
#endif
            {
                hitPoint.x = to.x;
                hitPoint.y = terrainHeight;
                hitPoint.z = to.z;
                hitFraction = to.y - terrainHeight;
                return true;
            }
            return false;
        }
    }

    ++collisionStatsData->unknown34;
    const Vec3& scale = getPrimaryScale();
#if DEDICATED && !defined(_MSC_VER)
    const float horizontalBound=((float)((((((((0.5f))*((m_heightmapSize))))*((static_cast<float>(m_clusterSize)))))-((1)))));
#else
    const float horizontalBound =
        0.5f * m_heightmapSize * static_cast<float>(m_clusterSize) - 1.0f;
#endif
    Vec3 boxMinimum;
    boxMinimum.x = -horizontalBound;
    boxMinimum.y = 0.0f;
    boxMinimum.z = -horizontalBound;
    Vec3 boxMaximum;
    boxMaximum.x = horizontalBound;
    boxMaximum.y = 65536.0f * scale.y;
    boxMaximum.z = horizontalBound;

    float firstFraction;
    float lastFraction;
    if (!rayIntersectsAABB(from, direction, boxMinimum, boxMaximum,
                           firstFraction, lastFraction))
        return false;

    Vec3 segmentFrom;
#if DEDICATED && !defined(_MSC_VER)
    const bool keepFrom = firstFraction < 0.0f;
    const bool keepTo = lastFraction > 1.0f;
    if (keepFrom)
        segmentFrom = from;
    else
        segmentFrom = Vec3((float)(direction.x * firstFraction + from.x),
                           (float)(direction.y * firstFraction + from.y),
                           (float)(direction.z * firstFraction + from.z));
    Vec3 segmentTo;
    if (keepTo)
        segmentTo = to;
    else
        segmentTo = Vec3((float)(direction.x * lastFraction + from.x),
                         (float)(direction.y * lastFraction + from.y),
                         (float)(direction.z * lastFraction + from.z));
#else
    if (firstFraction >= 0.0f)
    {
        segmentFrom.x = from.x + direction.x * firstFraction;
        segmentFrom.y = from.y + direction.y * firstFraction;
        segmentFrom.z = from.z + direction.z * firstFraction;
    }
    else
    {
        segmentFrom = from;
    }

    Vec3 segmentTo;
    if (lastFraction <= 1.0f)
    {
        segmentTo.x = from.x + direction.x * lastFraction;
        segmentTo.y = from.y + direction.y * lastFraction;
        segmentTo.z = from.z + direction.z * lastFraction;
    }
    else
    {
        segmentTo = to;
    }
#endif

    if (!(firstFraction < 0.0f && lastFraction > 1.0f))
    {
        direction.x = segmentTo.x - segmentFrom.x;
        direction.y = segmentTo.y - segmentFrom.y;
        direction.z = segmentTo.z - segmentFrom.z;
    }

    int sectorX = 0;
    int sectorZ = 0;
    getSectorOfWorldCoords(segmentFrom.x, segmentFrom.z, &sectorX, &sectorZ);
    for (;;)
    {
        int endSectorX = 0;
        int endSectorZ = 0;
        getSectorOfWorldCoords(segmentTo.x, segmentTo.z, &endSectorX, &endSectorZ);
        IHeightmap* heightmap = getHeightmapInSector(sectorX, sectorZ);
        if (sectorX == endSectorX && sectorZ == endSectorZ)
            return heightmap->intersectRayInWorldCoords(segmentFrom, segmentTo, hitPoint,
                                                        hitFraction, hitNormal, material, twoSided);
        if (!heightmap)
            return false;

#if DEDICATED && !defined(_MSC_VER)
        const bool positiveX=(((direction.x))>((0))),positiveZ=(((direction.z))>((0)));
        const float boundaryX=((float)(positiveX?heightmap->getHighBoundaryX():heightmap->getLowBoundaryX()));
        const float boundaryZ=((float)(positiveZ?heightmap->getHighBoundaryZ():heightmap->getLowBoundaryZ()));
        const float distanceX=(((boundaryX))-((segmentFrom.x))),distanceZ=(((boundaryZ))-((segmentFrom.z)));
        float boundaryOrder=(((((direction.x))*(distanceZ)))-((((direction.z))*(distanceX))));
        if (((distanceZ)<((0)))!=((distanceX)<((0)))) boundaryOrder=-boundaryOrder;
        Vec3 next;
        if (((boundaryOrder)>((0)))) {
            const float fraction=((distanceX)/((direction.x)));
            next=Vec3(boundaryX,((float)((((((direction.y))*(fraction)))+((segmentFrom.y))))),
                ((float)(((((fraction)*((direction.z))))+((segmentFrom.z))))));
            sectorX+=positiveX?1:-1;
        } else {
            const float fraction=((distanceZ)/((direction.z)));
            next=Vec3(((float)((((((direction.x))*(fraction)))+((segmentFrom.x))))),
                ((float)(((((fraction)*((direction.y))))+((segmentFrom.y))))),boundaryZ);
            sectorZ+=positiveZ?1:-1;
        }
#else
        const float boundaryX = direction.x <= 0.0f
                              ? heightmap->getLowBoundaryX()
                              : heightmap->getHighBoundaryX();
        const float boundaryZ = direction.z <= 0.0f
                              ? heightmap->getLowBoundaryZ()
                              : heightmap->getHighBoundaryZ();
        const float distanceX = boundaryX - segmentFrom.x;
        const float distanceZ = boundaryZ - segmentFrom.z;
        float boundaryOrder = direction.x * distanceZ - direction.z * distanceX;
        if ((distanceZ < 0.0f) != (distanceX < 0.0f))
            boundaryOrder = -boundaryOrder;

        Vec3 next;
        if (boundaryOrder <= 0.0f)
        {
            const float fraction = distanceZ / direction.z;
            next.x = segmentFrom.x + direction.x * fraction;
            next.y = segmentFrom.y + direction.y * fraction;
            next.z = boundaryZ;
            sectorZ += direction.z <= 0.0f ? -1 : 1;
        }
        else
        {
            const float fraction = distanceX / direction.x;
            next.x = boundaryX;
            next.y = segmentFrom.y + direction.y * fraction;
            next.z = segmentFrom.z + direction.z * fraction;
            sectorX += direction.x <= 0.0f ? -1 : 1;
        }
#endif

        direction.x = next.x - segmentFrom.x;
        direction.y = next.y - segmentFrom.y;
        direction.z = next.z - segmentFrom.z;
        if (heightmap->intersectRayInWorldCoords(segmentFrom, next, hitPoint, hitFraction,
                                                 hitNormal, material, twoSided))
            return true;
        segmentFrom = next;
    }
}


float HeightmapCluster::getWaterLevelInWorldCoords(float x, float z) const
{
    if (isInsideHeightmapCluster(x, z) != true)
        return 0.0f;
    IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
    if (heightmap == 0)
        return 0.0f;
    return heightmap->getWaterLevelInWorldCoords(x, z);                   
}

 
 
float HeightmapCluster::getWaterLevelInWorldCoords(const Vec3& p) const
{
    return getWaterLevelInWorldCoords(p.x, p.z);                          
}


unsigned char HeightmapCluster::getMaterialInWorldCoords(float x, float z) const
/* RECON: different 33:30361 */ {
    if (isInsideHeightmapCluster(x, z) == true)
    {
        IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
        if (heightmap != 0)
            return heightmap->getMaterialInWorldCoords(x, z);
    }
    return 0;
}


 
 
bool HeightmapCluster::isInsideHeightmapCluster(float x, float z) const
/* RECON: different 33:40565 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float half = 0.5f * (static_cast<float>(m_clusterSize) * m_heightmapSize);
    if (half < std::fabs(x))
        return false;
    if (half < fabsf(z))
        return false;
    return true;
#else
    const float half = 0.5f * m_heightmapSize * std::fabs(static_cast<float>(m_clusterSize));

    if (half < std::fabs(x))
        return false;
    if (half < std::fabs(z))
        return false;
    return true;
#endif
}

 
 
static inline void vec3Assign(Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] helper and its name are invented
/* RECON: unverified */ {
    const float* values = &rhs.x; // [CHOSEN, not recovered] form as in Vec2; loads stay behind stores
    self.set(values[0], values[1], values[2]); // [CHOSEN, not recovered] form; listing loads all, then stores
}

static inline Vec3 vec3Difference(const Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] helper and its name are invented
/* RECON: unverified */ {
    Vec3 result; // [CHOSEN, not recovered] component order guessed from listing
    result.x = self.x - rhs.x; // [CHOSEN, not recovered] component order guessed from listing
    result.y = self.y - rhs.y; // [CHOSEN, not recovered] component order guessed from listing
    result.z = self.z - rhs.z; // [CHOSEN, not recovered] component order guessed from listing
    return result; // [CHOSEN, not recovered] form follows vec3Sum
}

static inline Vec3 vec3Cross(const Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] helper and its name are invented
/* RECON: unverified */ {
    Vec3 result; // [CHOSEN, not recovered] component order guessed from listing
    result.x = self.y * rhs.z - self.z * rhs.y; // [CHOSEN, not recovered] component order guessed from listing
    result.y = self.z * rhs.x - self.x * rhs.z; // [CHOSEN, not recovered] component order guessed from listing
    result.z = self.x * rhs.y - self.y * rhs.x; // [CHOSEN, not recovered] component order guessed from listing
    return result; // [CHOSEN, not recovered] form follows vec3Sum
}

void HeightmapCluster::intersectCameraRay()
/* RECON: different 33:50884 */ {
    Vec3 from(0.0f, 0.0f, 0.0f);
    Vec3 direction(0.0f, 0.0f, 0.0f);
    if (!*hc_freeze)
    {
        PlayerManager* const manager =
            reinterpret_cast<PlayerManager*>(classManager->getSingleton("PlayerManager"));
        if (manager)
        {
            IPlayer* const player = manager->getLocalHumanPlayer();
            if (player)
            {
                ICameraObject* const camera = player->getCamera();
                if (camera)
                {
                    const Mat4& transform = camera->getTransformation(0.0f);
                    from.set(transform.m[12], transform.m[13], transform.m[14]);
                    direction.set(transform.m[8], transform.m[9], transform.m[10]);
                    vec3Assign(g_freezedPlayerPosition, from); // [CHOSEN, not recovered] helper name; listing reuses loaded values
                    vec3Assign(g_freezedPlayerDirection, direction); // [CHOSEN, not recovered] helper name; listing reuses loaded values
                }
            }
        }
    }
    else
    {
        from = g_freezedPlayerPosition;
        direction = g_freezedPlayerDirection;
    }
    Vec3 rayFrom = from; // [CHOSEN, not recovered] local name chosen
    const float length = *Vars::getFloat("coll-ray-len", 10.0f);
    Vec3 rayTo = vec3Sum(from, Vec3(direction.x * length, direction.y * length, direction.z * length)); // [CHOSEN, not recovered] local name chosen
    Vec3 hitPoint(0.0f, 0.0f, 0.0f);
    Vec3 normal(0.0f, 0.0f, 0.0f);
    const Vec3 starts[] = {
        Vec3(749.239f, 61.0f, -491.325f), Vec3(749.239f, 61.0000114f, -491.325f),
        Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11),
        Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11),
        Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10),
        Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10),
        Vec3(11, 1, 11), Vec3(11, 1, 13), Vec3(10, 1, 13), Vec3(9, 1, 13),
        Vec3(9, 1, 11), Vec3(9, 1, 9), Vec3(10, 1, 9), Vec3(11, 1, 9),
        Vec3(13, 1, 10), Vec3(13, 1, 11), Vec3(11, 1, 11), Vec3(9, 1, 11),
        Vec3(9, 1, 10), Vec3(9, 1, 9), Vec3(11, 1, 9), Vec3(13, 1, 9)
    };
    const Vec3 ends[] = {
        Vec3(747.994f, 61.0f, -492.89f), Vec3(747.994f, 61.0f, -492.89f), // [CHOSEN, not recovered] constant -492.89f not visible in listing
        Vec3(11, 1, 11), Vec3(11, 1, 13), Vec3(10, 1, 13), Vec3(9, 1, 13),
        Vec3(9, 1, 11), Vec3(9, 1, 9), Vec3(10, 1, 9), Vec3(11, 1, 9),
        Vec3(13, 1, 10), Vec3(13, 1, 11), Vec3(11, 1, 11), Vec3(9, 1, 11),
        Vec3(9, 1, 10), Vec3(9, 1, 9), Vec3(11, 1, 9), Vec3(13, 1, 9),
        Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11),
        Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11), Vec3(10, 45, 11),
        Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10),
        Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10), Vec3(11, 45, 10)
    };
    float fraction;
    unsigned char material;
    for (int i = 0; i < 34; ++i)
    {
        vec3Assign(rayFrom, starts[i]); // [CHOSEN, not recovered] helper name; listing loads all first
        vec3Assign(rayTo, ends[i]); // [CHOSEN, not recovered] helper name; listing loads all first
        if (intersectRayInWorldCoords(rayFrom, rayTo, hitPoint, fraction, normal, material, true) == true)
        {
            Vec3 toHit = vec3Difference(hitPoint, rayFrom); // [CHOSEN, not recovered] names; value only feeds the cross product
            Vec3 ray = vec3Difference(rayTo, rayFrom); // [CHOSEN, not recovered] names; stored value has no later use
            Vec3 cross = vec3Cross(toHit, ray); // [CHOSEN, not recovered] names; stored value has no later use
            vec3Assign(toHit, vec3Difference(hitPoint, rayTo)); // [CHOSEN, not recovered] reuse of first vector, no later use
        }
    }
}

 
 
 
void HeightmapCluster::handleEvent(EventCategory category, unsigned int id,
                                   EventNode*  , void*  )
{
    if (category != ECCore)
        return;
    if (id != 7  )
        return;

    compileWaterMeshesIntoHeightmap();                                    
}

 
 
void HeightmapCluster::compileWaterMeshesIntoHeightmap()
{
    std::vector<IObject*> waterObjects;                                   

    objectManager->updateObjectsInGrid();                                 

    const int n = getClusterSize();                                       
    for (int z = -n / 2; z <= n / 2; ++z)
    {
        for (int x = -n / 2; x <= n / 2; ++x)
        {
            getHeightmapInSector(x, z)                                    
                ->compileWaterMeshesIntoHeightmap(waterObjects);          
        }
    }

    const unsigned int count = static_cast<unsigned int>(waterObjects.size());
    for (unsigned int i = 0; i < count; ++i)
    {
         
        waterObjects[i]->updateFlags(0, 0x100);
    }
}


 
 
 
 
int HeightmapCluster::getGridIndex(int sectorX, int sectorZ) const
/* RECON: different 33:27233 */ {
    const int half = m_clusterSize / 2;
    return (sectorX + half) + (sectorZ + half) * m_clusterSize;
}

 
 

 
bool HeightmapCluster::isSectorValid(int sectorX, int sectorZ) const
/* RECON: different 33:52993 */ {
    const int half = m_clusterSize / 2;
    if (sectorX < -half)
        return false;
    if (sectorX > half)
        return false;
    if (sectorZ < -half)
        return false;
    return sectorZ <= half;
}

 


 
 

 
 
void HeightmapCluster::setUsePhongNormalInterpolation(bool on)
{
    m_usePhongNormalInterpolation = on;

    for (int i = 0; i < m_clusterSize * m_clusterSize; ++i)
    {
        IHeightmap* heightmap = m_heightmaps[i];
        if (heightmap != 0)
            heightmap->setUsePhongNormalInterpolation(on);                
    }
}

 
 
bool HeightmapCluster::getUsePhongNormalInterpolation() const
{
    return m_usePhongNormalInterpolation;
}

 
 
float* HeightmapCluster::clipRay(const Vec3& from, Vec3& to, float plane, int axis) const
/* RECON: different 33:27809 */ {
    float*       out = &to.x;
    const float* in  = &from.x;

    const int next = (axis + 1) % 3;
    const int prev = (axis + 2) % 3;

#if DEDICATED && !defined(_MSC_VER)
     
    
    const float base=(in[axis]),delta=(((out[axis]))-(base));
    const float numerator=(((plane))-(base));
    out[axis]=plane;
    const float t=((numerator)/(delta));
    const float nextBase=(in[next]);
    out[next]=((float)(((nextBase)+((((((out[next]))-(nextBase)))*(t))))));
    const float prevBase=(in[prev]);
    out[prev]=((float)(((prevBase)+((((((out[prev]))-(prevBase)))*(t))))));
#else
    const float base  = in[axis];
    const float delta = out[axis] - base;
    out[axis] = plane;
    const float t = (plane - base) / delta;

    out[next] = in[next] + (out[next] - in[next]) * t;
    out[prev] = in[prev] + (out[prev] - in[prev]) * t;
#endif
    return &out[prev];
}

IHeightmapCluster::~IHeightmapCluster()
{
}

}  
}  
}  
