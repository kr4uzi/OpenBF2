/* RECON: partial 33:4207 */ #line 1 "AI/AIInterface/BFKnowledge/BFTerrain.cpp"
 
#include <iostream>
#include "BFTerrain.h"
#include "CameraArithmetic.h"
#include "../../../Platform/X87Compat.h"

#include "../../../Core/Debug.h"
#include "../../AIDLL/AI/Main/IAIPathfinding.h"
#include <cfloat>
#include <cmath>
#include "AIPlayer.h"
#include "../../../Physics/Heightmap.h"
#include "../../../Game/GameLogic/CombatAreaManager.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../SingletonServer.h"    
#include "../../../Physics/HeightmapCluster.h"    

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace memory {
void set_max_alloc_size(unsigned int size);
}

namespace ai {

namespace {

int edgesSize(int x, int z)
/* RECON: unverified */ {
    return (x - 1) * z + (z - 1) * x + (x - 1) * (z - 1);
}

inline unsigned int largestSize(unsigned int a, unsigned int b)
/* RECON: unverified */ {
    return a >= b ? a : b;
}

inline float clampValue(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}
}

 
BFTerrain::BFTerrain()
{
    m_heightmapCluster = classManager->getSingleton(std::string("HeightmapCluster"));

    m_worldSizeX = static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getHeightmapSize();
    m_worldSizeZ = static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getHeightmapSize();

    m_worldMinX = static_cast<int>(0.0f - static_cast<float>(m_worldSizeX) * 0.5f);
    m_worldMinZ = static_cast<int>(0.0f - 0.5f * static_cast<float>(m_worldSizeZ));
    m_worldMaxX = m_worldMinX + m_worldSizeX;
    m_worldMaxZ = m_worldMinZ + m_worldSizeZ;
}

BFTerrain::~BFTerrain()
{
}

 
float BFTerrain::getHeight(float x, float z) const
{
     
    return static_cast<float>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
               ->getHeightInWorldCoords(x, z));
}

IAITerrain::IAITerrain()
/* RECON: different 33:19722 33:42838 */ {
    if (!CommonSingletonServer::m_iaiTerrain)
    {
 
        classManager->registerSimpleSingleton(std::string("IAITerrain"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 

 
IAITerrain::~IAITerrain()
{
    if (CommonSingletonServer::m_iaiTerrain == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IAITerrain"));
        BFSingletonServer::updateStaticMethods();
    }
}

 
static int stub_7(int*) /* RECON: stub 33:50106 */ { int a[40]; a[0] = 0; a[1] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
TerrainAltitudeScalar BFTerrain::getAltitude(const Vec3& position) const
{
#if DEDICATED && !defined(_MSC_VER)
     
    return static_cast<TerrainAltitudeScalar>((position.y)
        - (getTerrainAltitude(position)));
#else
    return position.y - getTerrainAltitude(position);
#endif
}

 
 
float BFTerrain::getTerrainAltitude(const Vec3& position) const
{
    return getTerrainAltitude(position.x, position.z);
}

 
float BFTerrain::getTerrainAltitude(float x, float z) const
{
    const float height = getHeight(x, z);
    const float water  = getWaterLevel(x, z);

    return water > height ? water : height;
}

 
unsigned char BFTerrain::getMaterial(float  , float  ) const
{
    Debug(DebugTypeError, std::string("AI/AIInterface/BFKnowledge/BFTerrain.cpp"), 111, std::string("")) << "Not implemented";
    return 0;
}

 
 
int BFTerrain::getMaterialToGiveDamage() const
{
    return -1;
}

 
void BFTerrain::getNormal(float x, float z, Vec3& normal) const
{
    static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getNormalInWorldCoords(x, z, normal);
}

 
float BFTerrain::getHeightAndNormal(float x, float z, Vec3& normal, unsigned char& material) const
{
    return static_cast<float>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
        ->getHeightAndNormalInWorldCoords(x, z, normal, material));
}

 
 
bf2x87::AIExtendedReturn BFTerrain::getSlope(float x, float z) const
{
    Vec3 normal;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 0.0f;
    static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getNormalInWorldCoords(x, z, normal);
    return std::acos(clampValue(normal.y, -1.0f, 1.0f));
}

 
 
float BFTerrain::getWaterLevel(float x, float z) const
{
    return static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
               ->getWaterLevelInWorldCoords(x, z);
}

 
 
float BFTerrain::getSeaWaterLevel() const
{
    return static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getSeaWaterLevel();
}

 
bool BFTerrain::findTerrainPoint(const Vec3& from, const Vec3& direction, float step, Vec3& hit) const
/* RECON: different 33:31835 */ {
    Vec3 unit = direction;
    const float lengthSq = unit.x * unit.x + unit.y * unit.y + unit.z * unit.z;
    if (!(FLT_EPSILON > std::fabs(lengthSq - 1.0f)))
    {
        if (!(FLT_EPSILON > std::fabs(lengthSq)))
        {
            const float scale = 1.0f / std::sqrt(lengthSq);
            unit.x *= scale;
            unit.y *= scale;
            unit.z *= scale;
        }
        else
            unit.x = unit.y = unit.z = 0.0f;
    }
    Vec3 to;
    to.x = step * unit.x + from.x;
    to.y = step * unit.y + from.y;
    to.z = step * unit.z + from.z;
    Vec3 normal(0.0f, 0.0f, 0.0f);
    float distance;
    unsigned char material;
    return static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
        ->intersectRayInWorldCoords(from, to, hit, distance, normal, material, true);
}

 
int BFTerrain::getWorldSizeX() const
{
    return m_worldSizeX;
}

 
 
 
 
 
 
 
int BFTerrain::getWorldSizeZ() const
{
    return m_worldSizeZ;
}

int BFTerrain::getWorldMinX() const
{
    return m_worldMinX;
}

int BFTerrain::getWorldMinZ() const
{
    return m_worldMinZ;
}

int BFTerrain::getWorldMaxX() const
{
    return m_worldMaxX;
}

int BFTerrain::getWorldMaxZ() const
{
    return m_worldMaxZ;
}

bool BFTerrain::isInsideCombatArea(IAIPlayer* player) const
{
    return CombatAreaManager::getInstance()->isPlayerInside(player->getPlayer());
}

 
int BFTerrain::getPrimaryWorldMinX() const
{
#if DEDICATED && !defined(_MSC_VER)
    return camera_arithmetic::primaryBoundary(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getLowBoundaryX(),false);
#else
    return static_cast<int>(static_cast<float>(
        std::floor(static_cast<double>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getLowBoundaryX()))));
#endif
}

 
int BFTerrain::getPrimaryWorldMinZ() const
{
#if DEDICATED && !defined(_MSC_VER)
    return camera_arithmetic::primaryBoundary(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getLowBoundaryZ(),false);
#else
    return static_cast<int>(static_cast<float>(
        std::floor(static_cast<double>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getLowBoundaryZ()))));
#endif
}

 
int BFTerrain::getPrimaryWorldMaxX() const
{
#if DEDICATED && !defined(_MSC_VER)
    return camera_arithmetic::primaryBoundary(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getHighBoundaryX(),true);
#else
    return static_cast<int>(static_cast<float>(
        std::ceil(static_cast<double>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getHighBoundaryX()))));
#endif
}

 
int BFTerrain::getPrimaryWorldMaxZ() const
{
#if DEDICATED && !defined(_MSC_VER)
    return camera_arithmetic::primaryBoundary(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getHighBoundaryZ(),true);
#else
    return static_cast<int>(static_cast<float>(
        std::ceil(static_cast<double>(static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap()->getHighBoundaryZ()))));
#endif
}

 
 
bool BFTerrain::intersectTerrain(const Vec3& from, const Vec3& to, Vec3& hit, float& distance, Vec3& normal) const
{
    unsigned char material;
    return static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
        ->intersectRayInWorldCoords(from, to, hit, distance, normal, material, true);
}

 
bool BFTerrain::getTriangle(const Vec3& position, Vec3& a, Vec3& b, Vec3& c, Vec3& normal, unsigned char& material) const
{
    return static_cast<world::IHeightmapCluster*>(m_heightmapCluster)
        ->getTriangleAndNormalAndMaterialInWorldCoords(position.x, position.z, a, b, c, normal, material);
}

 
bool BFTerrain::getTriangleNeighbour(const Vec3& a, const Vec3& b, const Vec3& c, unsigned int edge, Vec3& na, Vec3& nb, Vec3& nc, Vec3& normal, unsigned char& material) const
/* RECON: different 33:38998 */ {
    const Vec3 *first, *second, *opposite;
    switch (edge)
    {
    case 0: first = &b; second = &a; opposite = &c; break;
    case 1: first = &c; second = &b; opposite = &a; break;
    case 2: first = &a; second = &c; opposite = &b; break;
    default: return false;
    }
    Vec3 midpoint;
    midpoint.x = (first->x + second->x) * 0.5f;
    midpoint.y = (first->y + second->y) * 0.5f;
    midpoint.z = (first->z + second->z) * 0.5f;
    Vec3 position;
    position.x = (midpoint.x - opposite->x) * 0.2f + midpoint.x;
    position.y = (midpoint.y - opposite->y) * 0.2f + midpoint.y;
    position.z = (midpoint.z - opposite->z) * 0.2f + midpoint.z;
    return getTriangle(position, na, nb, nc, normal, material);
}

 
void BFTerrain::getAllTerrainPolygons(std::pair<Vec2, Vec2> bounds, std::vector<Vec3>& vertices, std::vector<std::pair<int, int> >& edges, std::list<triple<int, int, int> >& triangles) const
/* RECON: different 33:36024 */ {
    world::IHeightmap* const heightmap =
        static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap();
    Vec2 max;
    max.x = static_cast<float>(heightmap->getHighBoundaryX());
    max.y = static_cast<float>(heightmap->getHighBoundaryZ());
    Vec2 min;
    min.x = static_cast<float>(heightmap->getLowBoundaryX());
    min.y = static_cast<float>(heightmap->getLowBoundaryZ());
    getAllTerrainPolygonsWithinBoundary(bounds, min, max, vertices, edges, triangles);
}


void BFTerrain::checkUnconnectedMeshData(std::vector<Vec3>& vertices,  // [CHOSEN, not recovered] position in file chosen by register state
                                       std::vector<std::pair<int, int> >& edges,
                                       std::list<triple<int, int, int> >& triangles) const
{
    memory::set_max_alloc_size(largestSize(1000000, vertices.size()));
    std::vector<bool> usedVertices(vertices.size(), false);
    memory::set_max_alloc_size(largestSize(1000000, edges.size()));
    std::vector<bool> usedEdges(edges.size(), false);
    for (std::list<triple<int, int, int> >::const_iterator it = triangles.begin(); it != triangles.end(); ++it)
    {
        usedVertices[edges[it->first].first] = true;
        usedVertices[edges[it->first].second] = true;
        usedVertices[edges[it->second].first] = true;
        usedVertices[edges[it->second].second] = true;
        usedVertices[edges[it->third].first] = true;
        usedVertices[edges[it->third].second] = true;
        usedEdges[it->first] = true;
        usedEdges[it->second] = true;
        usedEdges[it->third] = true;
    }
    for (unsigned int i = 0; i < usedVertices.size(); ++i)
        BF_ASSERT(usedVertices[i]);  // [CHOSEN, not recovered] assertion text guessed
    for (unsigned int i = 0; i < usedEdges.size(); ++i)
        BF_ASSERT(usedEdges[i]);  // [CHOSEN, not recovered] assertion text guessed
}

 
void BFTerrain::getAllTerrainPolygonsWithinBoundary(std::pair<Vec2, Vec2> bounds, const Vec2& min, const Vec2& max, std::vector<Vec3>& vertices, std::vector<std::pair<int, int> >& edges, std::list<triple<int, int, int> >& triangles) const
/* RECON: different 33:22596 */ {
    world::IHeightmap* const heightmap =
        static_cast<world::IHeightmapCluster*>(m_heightmapCluster)->getPrimaryHeightmap();
    const Vec3& scale = heightmap->getScale();
    const float maxX = std::ceil(max.x / scale.x) * scale.x;
    const float maxZ = std::ceil(max.y / scale.z) * scale.z;
    const float minX = std::floor(min.x / scale.x) * scale.x;
    const float minZ = std::floor(min.y / scale.z) * scale.z;
    const int countX = static_cast<int>((maxX - minX) / scale.x) + 1;
    const int countZ = static_cast<int>((maxZ - minZ) / scale.z) + 1;
    const unsigned int count = static_cast<unsigned int>(countX * countZ);

     
     
     
     
    vertices.reserve(count);
    std::vector<int> vertexMap;
    vertexMap.reserve(count);
    int nextVertex = 0;
    for (float x = minX; maxX >= x; x += scale.x)
    {
        for (float z = minZ; maxZ >= z; z += scale.z)
        {
            Vec3 position;
            position.x = x;
            position.y = static_cast<float>(heightmap->getHeightInWorldCoords(x, z));
            position.z = z;
            if (pointInsideBbox(position, bounds))
            {
                vertices.push_back(position);
                vertexMap.push_back(nextVertex++);
            }
            else
                vertexMap.push_back(-1);
        }
    }

     
    const int edgeCount = edgesSize(countX, countZ);
    edges.reserve(static_cast<unsigned int>(edgeCount));
    std::vector<int> edgeMap;
    edgeMap.reserve(static_cast<unsigned int>(3 * countZ * countX));
    int nextEdge = 0;
    for (int x = 0; x < countX; ++x)
    {
        for (int z = 0; z < countZ - 1; ++z)
        {
            const int a = vertexMap[x * countZ + z];
            const int b = vertexMap[x * countZ + z + 1];
            if (a >= 0 && b >= 0)
            {
                edges.push_back(std::make_pair(a, b));
                edgeMap.push_back(nextEdge++);
            }
            else
                edgeMap.push_back(-1);
        }
    }
    for (int x = 0; x < countX - 1; ++x)
    {
        for (int z = 0; z < countZ; ++z)
        {
            const int a = vertexMap[x * countZ + z];
            const int b = vertexMap[(x + 1) * countZ + z];
            if (a >= 0 && b >= 0)
            {
                edges.push_back(std::make_pair(a, b));
                edgeMap.push_back(nextEdge++);
            }
            else
                edgeMap.push_back(-1);
        }
    }
    for (int x = 0; x < countX - 1; ++x)
    {
        for (int z = 1; z < countZ; ++z)
        {
            const int a = vertexMap[x * countZ + z];
            const int b = vertexMap[(x + 1) * countZ + z - 1];
            if (a >= 0 && b >= 0)
            {
                edges.push_back(std::make_pair(a, b));
                edgeMap.push_back(nextEdge++);
            }
            else
                edgeMap.push_back(-1);
        }
    }
    const int horizontalCount = (countZ - 1) * countX;
    const int diagonalStart = horizontalCount + countZ * (countX - 1);
    for (int x = 0; x < countX - 1; ++x)
    {
        for (int z = 0; z < countZ - 1; ++z)
        {
            const int horizontal = x * (countZ - 1) + z;
            const int vertical = horizontalCount + countZ * x + z;
            const int diagonal = diagonalStart + x * (countZ - 1) + z;
            if (edgeMap[horizontal] >= 0 && edgeMap[diagonal] >= 0 && edgeMap[vertical] >= 0)
                triangles.push_back(make_triple(edgeMap[horizontal], edgeMap[diagonal], edgeMap[vertical]));
            if (edgeMap[vertical + 1] >= 0 && edgeMap[(x + 1) * (countZ - 1) + z] >= 0 && edgeMap[diagonal] >= 0)
                triangles.push_back(make_triple(edgeMap[vertical + 1], edgeMap[(x + 1) * (countZ - 1) + z], edgeMap[diagonal]));
        }
    }
     
    checkUnconnectedMeshData(vertices, edges, triangles);
}

 
 
 
bool BFTerrain::pointInsideBbox(const Vec3& position, const std::pair<Vec2, Vec2>& bounds) const
{
    return position.x >= bounds.first.x && position.z >= bounds.first.y
        && bounds.second.x >= position.x && bounds.second.y >= position.z;
}

}  
}  
}  
