/* RECON: partial 33:3739 */ #line 1 "Physics/CollisionMeshTemplate.cpp"
 

#include "CollisionMeshTemplate.h"

#include <cfloat>                                  
#include <cmath>                                   
#include <cstdlib>                                 
#include <cstring>                                 
#include <cstdio>                                  
#include <map>                                     
#include "../Core/Debug.h"
#include "../Core/Ids.h"
#include "../Core/ClassManager.h"
#include "../GeomMisc/DebugRenderer.h"
#include "../Core/SettingsRepostitory.h"          
#include "../Game/Objects/ObjectTemplate.h"       
#include "../Game/Utility/Vars.h"                  
#include "../Geom/IGeometryTemplate.h"
#if !DEDICATED
#include "../Game/Main/Game.h"
#endif
#if !DEDICATED && defined(_M_IX86)
#include "../Geom/GeometryTemplateManager.h"
#endif
#include "../IO/Stream/IStream.h"                 
#include "CollisionManager.h"                     
#include "GeomUtil.h"                             
#include "../Platform/X87Compat.h"
#include "ResponseArithmetic.h"

namespace dice {
namespace hfe {
extern ClassManager* classManager;
#if !DEDICATED
extern IBase* g_geometryTemplateManager;            
#endif
namespace world {

 
 
 
namespace {
bool  s_debugDrawQueries      = false;
bool  s_sphereComputedNormal  = true;
bool  s_sphereExpandedEdges   = true;
bool  s_sphereFacePass        = true;
bool  s_debugDrawHitFace      = false;
float s_sphereStationarySpeed = 0.01f;
float s_edgeMaxNormalY        = 0.86602539f;
}  
std::vector<const BspNode::Face*> CollisionMeshTemplate::m_temporaryFaces;

 
 
 
std::vector<Vec3> collisionIntersectFaces;
std::vector<Vec3> testedFaces;

 
CollisionMeshTemplate::CollisionMeshTemplate()
    : m_field10(0), m_materialIndex(0), m_materialCount(0), m_field1C(0)
{
    m_ownerTemplate = 0;
    m_loaded = 0;
    m_loadRequested = 0;
    m_dataSize = 0;
    m_versionToLoad = 0;
    m_versionToLoad2 = 0;
}

 
CollisionMeshTemplate::~CollisionMeshTemplate()
{
    destroyDebugMeshes(false);
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;
        CollisionGeom& g = m_lods[geom];
        for (unsigned int lod = 0; lod < g.lods.size(); ++lod)
            delete getValidLodRaw(static_cast<int>(geom), static_cast<int>(lod));
    }
     
     
    delete m_materialIndex;
    m_materialIndex = 0;
}

 
 
void CollisionMeshTemplate::setVersionToLoad(unsigned int major, unsigned int minor)
{
    m_versionToLoad  = static_cast<short>(major);
    m_versionToLoad2 = static_cast<short>(minor);
}

 
void CollisionMeshTemplate::verifyPivot() const {}           

 
void CollisionMeshTemplate::createMaterialMapping(const IObjectTemplate* objectTemplate)
{
    if (m_materialIndex)
        return;

    std::vector<std::pair<std::string, unsigned int> >* materials =
        const_cast<ObjectTemplate*>(
            static_cast<const ObjectTemplate*>(objectTemplate))->getMaterialVector();
    if (!materials || materials->empty())
        return;

    const int count = static_cast<int>(materials->size());
    m_materialCount = count;
    m_materialIndex = new unsigned short[count];
    for (int i = 0; i < count; ++i)
        m_materialIndex[i] = static_cast<unsigned short>((*materials)[i].second);
}

 
const CollisionLod* CollisionMeshTemplate::getValidLod(int geom, int lod) const
/* RECON: different 33:13861 */ {
    const CollisionGeom& g = m_lods[geom];
    int slot = g.colRemap[lod];
    const int count = static_cast<int>(g.lods.size());
    if (slot >= count)
        slot = count - 1;
    if (slot < 0)
        slot = 0;
    return g.lods[slot];
}

 
 
 
 
 
CollisionLod* CollisionMeshTemplate::getValidLod(int geom, int lod)
/* RECON: different 33:18103 */ {
    return m_lods[geom].lods[m_lods[geom].colRemap[lod]];
}
bool CollisionMeshTemplate::isGeomValid(int geom) const
/* RECON: different 33:29680 */ {
    return static_cast<unsigned int>(geom) < m_lods.size() && !m_lods[geom].lods.empty();
}

 
bool CollisionMeshTemplate::isLodValid(int geom, int lod) const
/* RECON: different 33:56914 */ {
    const CollisionGeom& g = m_lods[geom];
    const int slot = g.colRemap[lod];
    return static_cast<unsigned int>(slot) < g.lods.size() && g.lods[slot] != 0;
}

 
void CollisionMeshTemplate::setUseCollisionAsFirstPerson()
/* RECON: different 33:57361 */ {
    const int last = static_cast<int>(m_lods.size()) - 1;
    for (int i = 0; i < last; ++i)
    {
        m_lods[i].lods = m_lods[i + 1].lods;
        for (int r = 0; r < 5; ++r)
            m_lods[i].colRemap[r] = m_lods[i + 1].colRemap[r];
    }
    if (last >= 0)
        m_lods.resize(last);
}

void CollisionMeshTemplate::addVertex(int geom, int lod, const Vec3& v)
/* RECON: different 33:34275 */ {
    CollisionLod* l = getValidLod(geom, lod);
    l->vertices.push_back(v);
    LocalBoundingBox& bb = l->boundingBox;                     
    if (v.x < bb.m_min.x) bb.m_min.x = v.x;  if (v.x > bb.m_max.x) bb.m_max.x = v.x;
    if (v.y < bb.m_min.y) bb.m_min.y = v.y;  if (v.y > bb.m_max.y) bb.m_max.y = v.y;
    if (v.z < bb.m_min.z) bb.m_min.z = v.z;  if (v.z > bb.m_max.z) bb.m_max.z = v.z;
    bb.m_derivedDataDirty = true;
}

 
 
 
void CollisionMeshTemplate::addFace(int geom, int lod, unsigned int a, unsigned int b,
                                    unsigned int c, unsigned short material)
/* RECON: different 33:26213 */ {
    CollisionFace f;
    f.v0 = static_cast<short>(a);
    f.v1 = static_cast<short>(b);
    f.v2 = static_cast<short>(c);
    f.material = material;
    getValidLod(geom, lod)->faces.push_back(f);
}

 
 
 
 
 
 
namespace {
bool  s_keepAINavRead = false;                    
bool  s_keepAINav     = false;                    

inline void readU32(io::INonlinearStream* s, unsigned int& out) /* RECON: unverified */ { s->read(&out, 4); }
inline void skip(io::INonlinearStream* s, int bytes)            /* RECON: unverified */ { s->seek(static_cast<io::SeekOrigin>(1), bytes); }
}  

bool CollisionMeshTemplate::load(io::INonlinearStream* stream, const IObjectTemplate*  ,
                                 bool fromFile)
/* RECON: different 33:33021 */ {
    const bool v7  = m_versionToLoad || m_versionToLoad2 > 6;
    const bool v8  = m_versionToLoad || m_versionToLoad2 > 7;
    const bool v9  = m_versionToLoad || m_versionToLoad2 > 8;
    const bool v10 = m_versionToLoad || m_versionToLoad2 > 9;

    if (!fromFile)
    {
         
         
         
         
        m_lods.resize(1);
        CollisionGeom& g = m_lods[0];
        g.lods.resize(2);
        g.lods[0] = new CollisionLod();
        g.lods[1] = new CollisionLod();
        g.colRemap[0] = g.colRemap[1] = g.colRemap[2] = g.colRemap[3] = 0;
        g.colRemap[4] = -1;

        static const float kVerts[17][3] = {
            { 0.0f, -1.0f, 0.0f }, {-0.2f, -0.6f, -0.2f}, { 0.2f, -0.6f, -0.2f},
            { 0.2f, -0.6f,  0.2f}, {-0.2f, -0.6f,  0.2f}, {-0.4f,  0.0f, -0.2f},
            {-0.2f,  0.0f, -0.4f}, { 0.2f,  0.0f, -0.4f}, { 0.4f,  0.0f, -0.2f},
            { 0.4f,  0.0f,  0.2f}, { 0.2f,  0.0f,  0.4f}, {-0.2f,  0.0f,  0.4f},
            {-0.4f,  0.0f,  0.2f}, { 0.0f,  0.8f, -0.4f}, { 0.4f,  0.8f,  0.0f},
            { 0.0f,  0.8f,  0.4f}, {-0.4f,  0.8f,  0.0f} };
        for (int i = 0; i < 17; ++i)
        {
            Vec3 v; v.x = kVerts[i][0]; v.y = kVerts[i][1]; v.z = kVerts[i][2];
            addVertex(0, 0, v);
        }
        static const unsigned short kFaces[30][3] = {
            {1,0,2},{2,0,3},{3,0,4},{4,0,1},{5,1,6},{6,1,7},{7,1,2},{7,2,8},{8,2,9},{9,2,3},
            {9,3,10},{10,3,11},{11,3,4},{11,4,12},{12,4,5},{5,4,1},{7,13,6},{8,13,7},{14,13,8},
            {9,14,8},{10,14,9},{15,14,10},{11,15,10},{12,15,11},{16,15,12},{5,16,12},{6,16,5},
            {13,16,6},{14,15,13},{15,16,13} };
        for (int i = 0; i < 30; ++i)
            addFace(0, 0, kFaces[i][0], kFaces[i][1], kFaces[i][2], 0x18);

         
         
        CollisionLod* const primary = g.lods[0];
        if (primary->boundingBox.m_derivedDataDirty)
            primary->boundingBox.calcRadius();
         
        primary->maxBoundingRadius = primary->boundingBox.m_radiusFromOrigin;
        *g.lods[1] = *primary;

        m_dataSize = 4096;
        m_loaded = 1;
        if (!v7)
            giveVerticesMaterial();

#if !DEDICATED
         
        const bool buildAdjacency = !isDedicated() && m_versionToLoad == 0 &&
            static_cast<unsigned short>(m_versionToLoad2) < 10;
#endif
        const int loadDebugMeshes = *hfe::Vars::getInt("coll-load-debugmeshes", 0);
        const int forceOffDebugMeshes = *hfe::Vars::getInt("coll-forceOff-debugmeshes", 0);
        if (loadDebugMeshes && !forceOffDebugMeshes)
            buildDebugMeshes(false);
#if !DEDICATED
         
        if (buildAdjacency && !forceOffDebugMeshes)
            buildDebugMeshes(true);
#endif
        return true;
    }

     
    if (!s_keepAINavRead)
    {
        const bool def = false;
        s_keepAINav = settings->boolGet(std::string("keepAINav"), def);
        s_keepAINavRead = true;
    }

    const int startPos = stream->getPosition();
    int skippedNav = 0;

    unsigned int geomCount = 0;
    readU32(stream, geomCount);
    m_lods.resize(geomCount);

    for (unsigned int gi = 0; gi < geomCount; ++gi)
    {
        CollisionGeom& g = m_lods[gi];
        unsigned int lodCount = 0;
        readU32(stream, lodCount);
        for (int r = 0; r < 5; ++r) g.colRemap[r] = -1;

        if (!v9)
        {
            g.lods.resize(lodCount);
            for (unsigned int s = 0; s < g.lods.size(); ++s)
                g.lods[s] = new CollisionLod();
        }

        int lastCreated = -1;
        for (unsigned int k = 0; k < lodCount; ++k)
        {
            unsigned int colType = k;
            if (v9) readU32(stream, colType);
            g.colRemap[colType] = static_cast<int>(colType);

            if (!s_keepAINav && colType == 3)
            {
                 
                g.colRemap[3] = -1;
                const int navStart = stream->getPosition();
                unsigned int n = 0;
                readU32(stream, n); skip(stream, 8 * n);
                readU32(stream, n); skip(stream, 12 * n);
                if (v7) skip(stream, 2 * n);
                skip(stream, 24);
                if (v8)
                {
                    unsigned char flag = '0';
                    stream->read(&flag, 1);
                    if (flag == '1')
                    {
                        skip(stream, 24);
                        readU32(stream, n); skip(stream, 16 * n);
                        readU32(stream, n); skip(stream, 2 * n);
                    }
                }
                if (v10) { readU32(stream, n); skip(stream, 4 * n); }
                if (!v9) g.lods[k] = 0;
                skippedNav = stream->getPosition() - navStart;
                continue;
            }

            CollisionLod* lod;
            if (v9)
            {
                if (g.lods.size() < colType + 1) g.lods.resize(colType + 1);
                for (int m = lastCreated + 1; m < static_cast<int>(colType); ++m) g.lods[m] = 0;
                g.lods[colType] = new CollisionLod();
                lastCreated = static_cast<int>(colType);
                lod = g.lods[colType];
            }
            else
            {
                lod = g.lods[k];
            }

            unsigned int faceCount = 0;
            readU32(stream, faceCount);
            lod->faces.resize(faceCount);
            if (faceCount) stream->read(&lod->faces[0], 8 * faceCount);

            unsigned int vertCount = 0;
            readU32(stream, vertCount);
            lod->vertices.resize(vertCount);
            if (vertCount) stream->read(&lod->vertices[0], 12 * vertCount);

            if (v7)
            {
                lod->materials.resize(vertCount);               
                if (vertCount) stream->read(&lod->materials[0], 2 * vertCount);
            }

            stream->read(&lod->boundingBox, 24);                
            lod->boundingBox.calcRadius();
            if (lod->boundingBox.m_derivedDataDirty)
                lod->boundingBox.calcRadius();                  
             
             
             
            lod->maxBoundingRadius = lod->boundingBox.m_radiusFromOrigin;

            if (!v8)
                std::abort();                                   

            unsigned char bspFlag = '0';
            stream->read(&bspFlag, 1);
            if (bspFlag == '1')
            {
                lod->bsp.load(stream, &lod->vertices, &lod->faces);    
                if (v10)
                {
                    unsigned int n = 0;                         
                    readU32(stream, n);
                    lod->faceAdjacency = new unsigned short[n];
                    int* raw = new int[n];
                    if (n) stream->read(raw, 4 * n);
                    for (unsigned int i = 0; i < n; ++i)
                    {
                        if (raw[i] == -1)
                            lod->faceAdjacency[i] = 0xFFFF;
                        else if (static_cast<unsigned int>(raw[i]) >= faceCount)
                            std::abort();                       
                        else
                            lod->faceAdjacency[i] = static_cast<unsigned short>(raw[i]);
                    }
                    delete[] raw;
                }
            }
        }

         
         
         
         
        if (g.colRemap[2] == -1) g.colRemap[2] = g.colRemap[1];
        if (g.colRemap[3] == -1) g.colRemap[3] = g.colRemap[2];
    }

     
    m_dataSize = stream->getPosition() - startPos - skippedNav;

     
    m_loaded = 1;                                        

    if (!v7)
        giveVerticesMaterial();                          

#if !DEDICATED
     
    const bool buildAdjacency = !isDedicated() && m_versionToLoad == 0 &&
        static_cast<unsigned short>(m_versionToLoad2) < 10;
#endif
    const int loadDebugMeshes  = *hfe::Vars::getInt("coll-load-debugmeshes", 0);
    const int forceOffDebugMeshes = *hfe::Vars::getInt("coll-forceOff-debugmeshes", 0);
    if (loadDebugMeshes && !forceOffDebugMeshes)
        buildDebugMeshes(false);
#if !DEDICATED
     
    if (buildAdjacency && !forceOffDebugMeshes)
        buildDebugMeshes(true);
#endif

    return true;
}

 
 
void CollisionMeshTemplate::debugInfoToLog(int) const
/* RECON: different 33:35435 */ {
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (isGeomValid(static_cast<int>(geom)))
        {
            const CollisionGeom& data = m_lods[geom];
            for (unsigned int lod = 0; lod < data.lods.size(); ++lod)
                isLodValid(static_cast<int>(geom), static_cast<int>(lod));
        }
    }
}

 
 
void CollisionMeshTemplate::giveVerticesMaterial()
/* RECON: different 33:28353 */ {
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;

        CollisionGeom& g = m_lods[geom];
        for (unsigned int lod = 0; lod < g.lods.size(); ++lod)
        {
            if (!isLodValid(static_cast<int>(geom), static_cast<int>(lod)))
                continue;

            CollisionLod* l = getValidLod(static_cast<int>(geom), static_cast<int>(lod));
            l->materials.resize(l->vertices.size());             

            for (unsigned int f = 0; f < l->faces.size(); ++f)
            {
                const CollisionFace& face = l->faces[f];
                l->materials[face.v0] = face.material;
                l->materials[face.v1] = face.material;
                l->materials[face.v2] = face.material;
            }
        }
    }
}

 
void CollisionMeshTemplate::buildDebugMeshes(bool wreck)
{
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;

        CollisionGeom& g = m_lods[geom];
        for (unsigned int lod = 0; lod < g.lods.size(); ++lod)
        {
            if (!isLodValid(static_cast<int>(geom), static_cast<int>(lod)))
                continue;
            if (!getValidLod(static_cast<int>(geom), static_cast<int>(lod))->debugMesh)    
                buildDebugMesh(static_cast<int>(geom), static_cast<int>(lod), wreck);
        }
    }
}

namespace {
 
 
 
template <typename Fn>
Fn collisionDebugSlot(void* object, unsigned int ordinal)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[ordinal]));
}

IBase* collisionDebugManager()
/* RECON: unverified */ {
#if DEDICATED
     
     
     
    IBase* const manager = 0;
    return manager;
#else
    return ::dice::hfe::g_geometryTemplateManager;
#endif
}

typedef geom::DebugXMeshFaceColorInfo DebugFaceColor;
static int collisionDebugMeshNumber = 0;
static const Vec3 collisionDebugColors[10] = {
    Vec3(.66f, .66f, .185f), Vec3(.185f, .66f, .185f), Vec3(.185f, .185f, .66f),
    Vec3(.185f, .66f, .66f), Vec3(.66f, .185f, .185f), Vec3(.66f, .66f, .66f),
    Vec3(.66f, .185f, .66f), Vec3(.185f, .185f, .185f), Vec3(1.f, 1.f, 1.f), Vec3(0.f, 0.f, 0.f)
};

}  

 
void CollisionMeshTemplate::createDebugMesh(geom::IGeometry** output, const std::string& name, int vertexCount,
                             int faceCount, unsigned char* vertices, unsigned short* indices,
                             std::vector<DebugFaceColor> colors)
/* RECON: different 33:10807 */ {
    char suffix[8];                                
    std::sprintf(suffix, "%d", collisionDebugMeshNumber);
    const std::string templateName = name + suffix;
    IBase* manager = collisionDebugManager();
#if !DEDICATED && defined(_M_IX86)
    geom::IGeometryTemplate* meshTemplate =
        static_cast<geom::IGeometryTemplateManager*>(manager)->createTemplate(
            geom::CID_DebugXMeshTemplate, templateName);
#else
     
    typedef IBase* (*CreateTemplate)(IBase*, unsigned int, const std::string&);
    geom::IGeometryTemplate* meshTemplate = static_cast<geom::IGeometryTemplate*>(
        collisionDebugSlot<CreateTemplate>(manager, 5)(
            manager, geom::CID_DebugXMeshTemplate, templateName));
#endif
    *output = static_cast<geom::IGeometry*>(meshTemplate->createInstance());
#if defined(_WIN32)
    const unsigned int setNameOrdinal = 26;        
#else
    const unsigned int setNameOrdinal = 27;
#endif
     
    typedef void (*SetName)(geom::IGeometry*, const std::string&);
    collisionDebugSlot<SetName>(*output, setNameOrdinal)(*output, std::string("collisionMesh"));
     
     
    typedef bool (*Build)(IBase*, int, int, int, unsigned char*, unsigned short*,
                                    bool, void*);
    if (collisionDebugSlot<Build>(meshTemplate, 54)(meshTemplate, vertexCount, 3 * faceCount,
                                                   24, vertices, indices, false, 0))
    {
        typedef void (*SetColors)(IBase*, const DebugFaceColor*, int);
        collisionDebugSlot<SetColors>(meshTemplate, 55)(meshTemplate, &colors[0],
                                                       static_cast<int>(colors.size()));
    }
    else
        *output = 0;                              
}

 
 
 
void CollisionMeshTemplate::extractAdjacencyFromDebugMesh(const std::string&, int vertexCount, int faceCount,
                                   unsigned char* vertices, unsigned short* indices,
                                   std::vector<DebugFaceColor>, unsigned short** output)
/* RECON: different 33:50320 */ {
    const std::string name("adjTempTemplate");
    IBase* manager = collisionDebugManager();
#if !DEDICATED && defined(_M_IX86)
    IBase* meshTemplate = static_cast<geom::IGeometryTemplateManager*>(manager)->createTemplate(
        geom::CID_DebugXMeshTemplate, name);
#else
    typedef IBase* (*CreateTemplate)(IBase*, unsigned int, const std::string&);
    IBase* meshTemplate = collisionDebugSlot<CreateTemplate>(manager, 5)(
        manager, geom::CID_DebugXMeshTemplate, name);
#endif
    typedef bool (*Build)(IBase*, int, int, int, unsigned char*, unsigned short*,
                                    bool, void*);
    if (collisionDebugSlot<Build>(meshTemplate, 54)(meshTemplate, vertexCount, 3 * faceCount,
                                                   24, vertices, indices, false, 0))
    {
        if (output)
        {
            typedef unsigned int (*FaceCount)(IBase*);
            const unsigned int faces = collisionDebugSlot<FaceCount>(meshTemplate, 56)(meshTemplate);
            if (faces)
            {
                const unsigned int count = 3 * faces;
                *output = new unsigned short[count];
                typedef bool (*Adjacency)(IBase*, float, unsigned short*, unsigned int);
                if (!collisionDebugSlot<Adjacency>(meshTemplate, 57)(meshTemplate, .001f, *output, count))
                {
                    delete[] *output;
                    *output = 0;
                }
            }
        }
    }
    else
        Debug(DebugTypeError, "Physics/CollisionMeshTemplate.cpp", 1807, "")
            << "Failed to generate adjacency";
    manager = collisionDebugManager();             
#if !DEDICATED && defined(_M_IX86)
    static_cast<geom::IGeometryTemplateManager*>(manager)->removeTemplate(name);
#else
    typedef void (*RemoveTemplate)(IBase*, const std::string&);
    collisionDebugSlot<RemoveTemplate>(manager, 9)(manager, name);
#endif
}

namespace {
 
void releaseCollisionDebugGeometry(geom::IGeometry* geometry)
/* RECON: unverified */ {
    reinterpret_cast<IBase*>(geometry)->release();
}

Vec3 collisionDebugCorner(const LocalBoundingBox& box, int corner)
/* RECON: unverified */ {
     
    const Vec3 result( (corner & 4) ? box.m_max.x : box.m_min.x,
                          (corner & 2) ? box.m_max.y : box.m_min.y,
                          (corner & 1) ? box.m_max.z : box.m_min.z );
    return result;
}
}  

 
 
void CollisionMeshTemplate::buildDebugMesh(int geom, int lod, bool wreck)
/* RECON: different 33:24268 */ {
    CollisionLod* data = getValidLod(geom, lod);
    std::map<int, int> materialCounts;
    std::map<int, unsigned short*> materialIndices;
    const int faceCount = getFaceCount(geom, lod);
    unsigned short* indices = new unsigned short[3 * faceCount];
    const CollisionFace* faces = getFaceVector(geom, lod);
    for (int i = 0; i < faceCount; ++i)
    {
        const int material = faces[i].material;
        if (materialCounts.find(material) == materialCounts.end())
            materialCounts.insert(std::make_pair(material, 1));
        else
            ++materialCounts[material];
    }
    std::vector<DebugFaceColor> colors(materialCounts.size());
    int colorIndex = 0;
    int firstIndex = 0;
    for (std::map<int, int>::const_iterator it = materialCounts.begin(); it != materialCounts.end(); ++it)
    {
        DebugFaceColor& color = colors[colorIndex++];
        color.color = collisionDebugColors[it->first % 10];
        color.firstIndex = firstIndex;
        color.indexCount = 3 * it->second;
        materialIndices.insert(std::make_pair(it->first, indices + firstIndex));
        firstIndex += 3 * it->second;
    }
    for (int i = 0; i < faceCount; ++i)
    {
        const int material = faces[i].material;
        materialIndices[material][0] = static_cast<unsigned short>(faces[i].v0);
        materialIndices[material][1] = static_cast<unsigned short>(faces[i].v1);
        materialIndices[material][2] = static_cast<unsigned short>(faces[i].v2);
        materialIndices[material] = materialIndices[material] + 3;
    }
    const int vertexCount = static_cast<int>(getVertexCount(geom, lod));
    Vec3* vertices = new Vec3[2 * vertexCount]();
    const Vec3* source = getVertexVector(geom, lod);
    const Vec3 up( 0.f, 1.f, 0.f );
    for (int i = 0; i < vertexCount; ++i)
    {
        vertices[2 * i] = source[i];
        vertices[2 * i + 1] = up;
    }
    if (wreck)
    {
        extractAdjacencyFromDebugMesh("_debugMesh_", vertexCount, faceCount,
            reinterpret_cast<unsigned char*>(vertices), indices, colors, &data->faceAdjacency);
        return;                                   
    }
    createDebugMesh(&data->debugMesh, "_debugMesh_", vertexCount, faceCount,
        reinterpret_cast<unsigned char*>(vertices), indices, colors);
    colors.resize(0);
    delete[] indices;
    delete[] vertices;

    std::vector<Vec3> debugVertices;
    std::vector<unsigned short> debugIndices;
    LocalBoundingBox& box = data->boundingBox;
    Vec3 centre( 0.f, 0.f, 0.f );
    for (int i = 0; i < 8; ++i)
    {
        const Vec3 corner = collisionDebugCorner(box, i);
        centre.x += corner.x;
        centre.y += corner.y;
        centre.z += corner.z;
        debugVertices.push_back(collisionDebugCorner(box, i));
        debugVertices.push_back(up);
    }
    centre.x *= .125f;
    centre.y *= .125f;
    centre.z *= .125f;
    const int quads[6][4] = { {1,5,7,3}, {2,6,4,0}, {0,1,3,2},
                              {4,6,7,5}, {0,4,5,1}, {3,7,6,2} };
    for (int i = 0; i < 6; ++i)
        for (int j = 1; j <= 2; ++j)
        {
            debugIndices.push_back(static_cast<unsigned short>(quads[i][0]));
            debugIndices.push_back(static_cast<unsigned short>(quads[i][j]));
            debugIndices.push_back(static_cast<unsigned short>(quads[i][j + 1]));
        }
    const Vec3& boxColor = collisionDebugColors[0];
    DebugFaceColor color;
    color.firstIndex = 0;
    color.indexCount = 36;
    color.color = Vec3(boxColor.x * .5f, boxColor.y * .5f, boxColor.z * .5f);
    colors.push_back(color);
    createDebugMesh(&data->dwordB0, "_debugBoundingBox_",
        static_cast<int>(debugVertices.size() / 2), static_cast<int>(debugIndices.size() / 3),
        reinterpret_cast<unsigned char*>(&debugVertices[0]), &debugIndices[0], colors);

    debugVertices.resize(48, Vec3());
    debugIndices.resize(108, 0);
    if (box.m_derivedDataDirty)
        box.calcRadius();
    const float radius = box.m_radiusFromOrigin;
#if DEDICATED && !defined(_MSC_VER)
     
    const float scaled=(((radius))*((0.01f)));
    const float capped=((scaled)<((0.1f)))?scaled:(0.1f);
    const float halfWidth=((((capped)>((0.05f)))?capped:(0.05f))*((0.5f)));
#else
    const float scaled = .01f * radius;
    const float capped = scaled < .1f ? scaled : .1f;
    const float halfWidth = (capped > .05f ? capped : .05f) * .5f;
#endif
    for (int axis = 2; axis >= 0; --axis)
        for (int i = 0; i < 12; ++i)
        {
            if (i < 8)
            {
                const Vec3& corner = debugVertices[2 * i];
                const float delta[3] = { corner.x - centre.x, corner.y - centre.y, corner.z - centre.z };
                float p[3];
                 
                p[axis] = delta[axis] >= 0.f ? radius : -radius;
                for (int j = 1; j <= 2; ++j)
                {
                    const int component = (axis + j) % 3;
#if DEDICATED && !defined(_MSC_VER)
#if defined(BF2X87_SOFT_EXTENDED)
                    const float width=delta[component]>=0.f?halfWidth:-halfWidth;
#else
                     
                    volatile float width=delta[component]>=0.f?halfWidth:-halfWidth;
#endif
                    p[component]=((float)(width));
#else
                    p[component] = delta[component] >= 0.f ? halfWidth : -halfWidth;
#endif
                }
                const Vec3 point( p[0], p[1], p[2] );
                debugVertices[2 * (i + 8 * axis)] = point;
                if (axis > 0)
                    debugVertices[2 * (i + 8 * axis) + 1] = up;
            }
            if (axis > 0)
                for (int j = 0; j < 3; ++j)
                    debugIndices[3 * (i + 12 * axis) + j] =
                        static_cast<unsigned short>(8 * axis + debugIndices[3 * i + j]);
        }
    const Vec3& firstAxisColor = collisionDebugColors[1];
    colors[0].color = Vec3(firstAxisColor.x * .5f, firstAxisColor.y * .5f, firstAxisColor.z * .5f);
    for (int axis = 1; axis <= 2; ++axis)
    {
        const Vec3& axisColor = collisionDebugColors[axis + 1];
        DebugFaceColor axisInfo;
        axisInfo.firstIndex = 36 * axis;
        axisInfo.indexCount = 36;
        axisInfo.color = Vec3(axisColor.x * .5f, axisColor.y * .5f, axisColor.z * .5f);
        colors.push_back(axisInfo);
    }
    static const int vertexVecSize = static_cast<int>(debugVertices.size() / 2);
    static const int indexVecSize = static_cast<int>(debugIndices.size() / 3);
    createDebugMesh(&data->dwordB4, "_debugPivot_", vertexVecSize, indexVecSize,
        reinterpret_cast<unsigned char*>(&debugVertices[0]), &debugIndices[0], colors);
    ++collisionDebugMeshNumber;
}

 
 
void CollisionMeshTemplate::drawDebugMesh(int geom, int lod, const Mat4& transform,
                                         bool mesh, bool bounds, bool pivot)
/* RECON: different 33:20409 */ {
    if (!isLodValid(geom, lod))
        return;
    CollisionLod* data = getValidLod(geom, lod);
    typedef void (*Transform)(geom::IGeometry*, const Mat4*);
    typedef void (*Draw)(geom::IGeometry*, void*, void*, int);
    if (mesh && data->debugMesh)
    {
        collisionDebugSlot<Transform>(data->debugMesh, 20)(data->debugMesh, &transform);
        collisionDebugSlot<Draw>(data->debugMesh, 6)(data->debugMesh, 0, 0, 1);
    }
    if (bounds && data->dwordB0)
    {
        collisionDebugSlot<Transform>(data->dwordB0, 20)(data->dwordB0, &transform);
        collisionDebugSlot<Draw>(data->dwordB0, 6)(data->dwordB0, 0, 0, 1);
    }
    if (pivot && data->dwordB4)
    {
        collisionDebugSlot<Transform>(data->dwordB4, 20)(data->dwordB4, &transform);
        collisionDebugSlot<Draw>(data->dwordB4, 6)(data->dwordB4, 0, 0, 1);
    }
}

 
static int stub_26(int*) /* RECON: stub 33:18307 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_26(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_26(a); } return x+y+z; }  
void CollisionMeshTemplate::destroyDebugMeshes(bool)
{
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;
        CollisionGeom& g = m_lods[geom];
        for (unsigned int lod = 0; lod < g.lods.size(); ++lod)
        {
            if (!isLodValid(static_cast<int>(geom), static_cast<int>(lod)))
                continue;
            CollisionLod* const data = getValidLod(static_cast<int>(geom), static_cast<int>(lod));
            if (data->debugMesh)
            {
                reinterpret_cast<IBase*>(data->debugMesh)->release();
                data->debugMesh = 0;
                if (data->dwordB0)
                    reinterpret_cast<IBase*>(data->dwordB0)->release();
                data->dwordB0 = 0;
                if (data->dwordB4)
                    reinterpret_cast<IBase*>(data->dwordB4)->release();
                data->dwordB4 = 0;
            }
        }
    }
}

 
 
 
void CollisionMeshTemplate::buildEdgeInfo()
/* RECON: different 33:59254 */ {
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;
         
         
        for (int lod = 1; lod <= 1; ++lod)
        {
            if (!isLodValid(static_cast<int>(geom), lod))
                continue;
            (void)getValidLod(static_cast<int>(geom), lod);
            bool degenerateSeen = false;
            const CollisionFace* faces = getFaceVector(static_cast<int>(geom), lod);
            const Vec3* verts = getVertexVector(static_cast<int>(geom), lod);
            const unsigned int faceCount = static_cast<unsigned int>(getFaceCount(static_cast<int>(geom), lod));
            for (unsigned int j = 0; j < faceCount; ++j)
            {
                const CollisionFace& f = faces[j];
#if DEDICATED && !defined(_MSC_VER)
                const int idx[3]={static_cast<unsigned short>(f.v0),static_cast<unsigned short>(f.v1),static_cast<unsigned short>(f.v2)};  
                const Vec3 p0=verts[idx[0]],p1=verts[idx[1]],p2=verts[idx[2]];  
#else
                const int idx[3] = { f.v0, f.v1, f.v2 };
                const Vec3& p0 = verts[idx[0]];
                const Vec3& p1 = verts[idx[1]];
                const Vec3& p2 = verts[idx[2]];
#endif
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                
                const float dx=(((p1.x))-((p0.x))),dy=(((p1.y))-((p0.y))),dz=(((p1.z))-((p0.z)));
                const Vec3 e1(((float)(dx)),((float)(dy)),((float)(dz)));
                const float sq1=((((dz)*(dz)))+(((((dy)*(dy)))+(((dx)*(dx))))));
                float len1=sqrtf(sq1);
                if (((len1)!=(len1))) len1=(::sqrtf(((float)(sq1))));
                const float ex=(((p2.x))-((p0.x))),ey=(((p2.y))-((p0.y))),ez=(((p2.z))-((p0.z)));
                const Vec3 e2(((float)(ex)),((float)(ey)),((float)(ez)));
                const float sq2=((((((ey)*(ey)))+(((ex)*(ex)))))+(((ez)*(ez))));
                float len2=sqrtf(sq2);
                if (((len2)!=(len2))) { len1=(((float)(len1))); len2=(::sqrtf(((float)(sq2)))); }
                float ny;
                if (!(((0.000099999997f))>=(len1)) && !(((0.000099999997f))>=(len2))) {
                    const float nx=(((((e1.y))*((e2.z))))-((((e1.z))*((e2.y)))));
                    const float cy=(((((e1.z))*((e2.x))))-((((e2.z))*((e1.x)))));
                    const float nz=(((((e2.y))*((e1.x))))-((((e2.x))*((e1.y)))));
                    const Vec3 normal(((float)(nx)),((float)(cy)),((float)(nz)));
                    const float l2=((((nz)*(nz)))+(((((cy)*(cy)))+(((nx)*(nx))))));
                    ny=normal.y;
                    if (!(((FLT_EPSILON))>((std::fabs(((float)(((l2)-((1)))))))))) {
                        if ((((FLT_EPSILON))>(fabsf(l2)))) ny=0;
                        else {
                            float root=sqrtf(l2);
                            if (((root)!=(root))) root=(::sqrtf(((float)(l2))));
                            const float inverse=(((1))/(root));
                            ((float)((((normal.x))*(inverse))));
                            ny=((float)((((normal.y))*(inverse))));
                            ((float)(((inverse)*((normal.z)))));
                        }
                    }
                } else { if (!degenerateSeen) degenerateSeen=true; ny=1; }
#else
                const float e1x = p1.x - p0.x, e1y = p1.y - p0.y, e1z = p1.z - p0.z;
                const float e2x = p2.x - p0.x, e2y = p2.y - p0.y, e2z = p2.z - p0.z;
                const float len1 = sqrtf(e1z * e1z + e1y * e1y + e1x * e1x);
                const float len2 = sqrtf(e2y * e2y + e2x * e2x + e2z * e2z);
                float ny;
                if (len1 > 0.000099999997f && len2 > 0.000099999997f)
                {
                    const float nx = e1y * e2z - e1z * e2y;
                    ny = e1z * e2x - e2z * e1x;
                    const float nz = e2y * e1x - e2x * e1y;
                    const float l2 = nz * nz + ny * ny + nx * nx;
                    if (fabsf(l2 - 1.0f) >= 1.1920929e-7f)
                    {
                        if (fabsf(l2) >= 1.1920929e-7f)
                            ny = ny * (1.0f / sqrtf(l2));
                        else
                            ny = 0.0f;
                    }
                }
                else
                {
                    if (!degenerateSeen) degenerateSeen = true;
                    ny = 1.0f;
                }
#endif
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                if(lod==1 && (((.866f))>=(fabsf((ny)))))
#else
                if (lod == 1 && s_edgeMaxNormalY >= fabsf(ny))
#endif
                {
                    addEdgeIndex(static_cast<int>(geom), 1, idx[0]);
                    addEdgeIndex(static_cast<int>(geom), 1, idx[1]);
                    addEdgeIndex(static_cast<int>(geom), 1, idx[1]);
                    addEdgeIndex(static_cast<int>(geom), 1, idx[2]);
                    addEdgeIndex(static_cast<int>(geom), 1, idx[2]);
                    addEdgeIndex(static_cast<int>(geom), 1, idx[0]);
                }
            }
        }
    }
}

 
unsigned int CollisionMeshTemplate::getVertexCount(int geom, int lod) const
{
    return static_cast<unsigned int>(getValidLod(geom, lod)->vertices.size());
}

 
 
const Vec3* CollisionMeshTemplate::getVertexVector(int geom, int lod) const
{
    return &getValidLod(geom, lod)->vertices[0];
}
int CollisionMeshTemplate::getMaterialForVertex(int geom, int lod, int vertex) const
/* RECON: different 33:61373 */ {
    const CollisionLod* l = getValidLod(geom, lod);
    const unsigned short raw = l->materials[vertex];
    return m_materialIndex ? m_materialIndex[raw] : raw;
}
 
int CollisionMeshTemplate::getFaceCount(int geom, int lod) const
{
    return static_cast<int>(getValidLod(geom, lod)->faces.size());
}
const CollisionFace* CollisionMeshTemplate::getFaceVector(int geom, int lod) const
{
    return &getValidLod(geom, lod)->faces[0];
}
float CollisionMeshTemplate::getBoundingRadius(int geom, int lod) const
{
    const CollisionLod* l = getValidLod(geom, lod);
    if (lod == 4 && l->maxBoundingRadius < 0.0099999998f)
        return 0.30000001f;
    return l->maxBoundingRadius;
}
 
const LocalBoundingBox* CollisionMeshTemplate::getBoundingBox(int geom, int lod) const
{
    return &getValidLod(geom, lod)->boundingBox;
}
void CollisionMeshTemplate::addEdgeIndex(int geom, int lod, int index)
{
    getValidLod(geom, lod)->edgeIndices.push_back(static_cast<unsigned short>(index));
}
int CollisionMeshTemplate::getEdgeIndexVectorSize(int geom, int lod) const
{
    return static_cast<int>(getValidLod(geom, lod)->edgeIndices.size());
}
const unsigned short* CollisionMeshTemplate::getEdgeIndexVector(int geom, int lod) const
{
    return &getValidLod(geom, lod)->edgeIndices[0];
}
 
float CollisionMeshTemplate::getMaxBoundingRadius() const
/* RECON: different 33:18117 */ {
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;
        for (unsigned int lod = 0; lod < m_lods[geom].lods.size(); ++lod)
            if (isLodValid(static_cast<int>(geom), static_cast<int>(lod)))
                return getValidLod(static_cast<int>(geom), static_cast<int>(lod))->maxBoundingRadius;
    }
    return 0.0f;
}
const CollisionLod* CollisionMeshTemplate::getValidLodRaw(int geom, int lod) const
{
    const CollisionGeom& g = m_lods[geom];
    if (lod < 0 || lod >= static_cast<int>(g.lods.size()))
        return 0;
    return g.lods[lod];
}
 
 
CollisionLod* CollisionMeshTemplate::getValidLodRaw(int geom, int lod)
{
    CollisionGeom& g = m_lods[geom];
    if (lod < 0 || lod >= static_cast<int>(g.lods.size()))
        return 0;
    return g.lods[lod];
}
 
bool CollisionMeshTemplate::getBoundingBoxMinMax(Vec3& outMin, Vec3& outMax) const
/* RECON: different 33:48524 */ {
    bool first = true;
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(static_cast<int>(geom)))
            continue;
        for (unsigned int lod = 0; lod < m_lods[geom].lods.size(); ++lod)
        {
            if (!isLodValid(static_cast<int>(geom), static_cast<int>(lod)))
                continue;
            const LocalBoundingBox& bb = getValidLod(static_cast<int>(geom), static_cast<int>(lod))->boundingBox;
            if (first)
            {
                outMin = bb.m_min;
                outMax = bb.m_max;
                first = false;
            }
            else
            {
                if (outMin.x > bb.m_min.x) outMin.x = bb.m_min.x;
                if (outMin.y > bb.m_min.y) outMin.y = bb.m_min.y;
                if (outMin.z > bb.m_min.z) outMin.z = bb.m_min.z;
#if DEDICATED && !defined(_MSC_VER)
                 
                if (!(outMax.x > bb.m_max.x)) outMax.x = bb.m_max.x;
                if (!(outMax.y > bb.m_max.y)) outMax.y = bb.m_max.y;
                if (!(outMax.z > bb.m_max.z)) outMax.z = bb.m_max.z;
#else
                if (outMax.x <= bb.m_max.x) outMax.x = bb.m_max.x;
                if (outMax.y <= bb.m_max.y) outMax.y = bb.m_max.y;
                if (outMax.z <= bb.m_max.z) outMax.z = bb.m_max.z;
#endif
            }
        }
    }
    return !first;
}
 
 
bool CollisionMeshTemplate::verify() const
/* RECON: different 33:60101 */ {
    for (unsigned int geom = 0; geom < m_lods.size(); ++geom)
        if (isGeomValid(static_cast<int>(geom)) && !isLodValid(static_cast<int>(geom), 0))
            return false;
    return true;
}
 
 
bool CollisionMeshTemplate::getAdjacentCollisionFaceIndices(int geom, int lod, unsigned int face,
        BaseVector3<unsigned short, VectorTraits3<unsigned short> >& out) const
{
    const CollisionLod* l = getValidLod(geom, lod);
    if (!l->faceAdjacency)
        return false;
    unsigned short* o = reinterpret_cast<unsigned short*>(&out);
    for (unsigned int i = 0; i < 3; ++i)
        o[i] = l->faceAdjacency[3 * face + i];
    return true;
}
 
bool CollisionMeshTemplate::sameInstance(int geomA, int lodA, int geomB, int lodB) const
{
    if (!isGeomValid(geomA)) return false;
    if (!isGeomValid(geomB)) return false;
    if (!isLodValid(geomA, lodA)) return false;
    if (!isLodValid(geomB, lodB)) return false;
    return m_lods[geomA].lods[lodA] == m_lods[geomB].lods[lodB];
}

 
 
 
bool CollisionMeshTemplate::getDistance(int geom, int lod, bool noFacingFilter,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& rayStart, const Vec3& rayEnd, Vec3& outNormal, Vec3& outPosition,
        float& outPlaneDist, float& outAlong, int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const
/* RECON: different 33:25363 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const CollisionLod* l=getValidLod(geom,lod);
    if (!l || !l->bsp.bspV8) return false;
    const float* o2w=objectToWorld.m;
    const float* w2o=worldToObject.m;
    const float sx=(((rayStart.x))-((o2w[12])));
    const float sy=(((rayStart.y))-((o2w[13])));
    const float sz=(((rayStart.z))-((o2w[14])));
    Vec3 localStart,localDir;
    localStart.x=((float)((((((((w2o[4]))*(sy)))+((((w2o[0]))*(sx)))))+((((w2o[8]))*(sz))))));
    localStart.y=((float)((((((((w2o[1]))*(sx)))+((((w2o[5]))*(sy)))))+((((w2o[9]))*(sz))))));
    localStart.z=((float)((((((((w2o[2]))*(sx)))+((((w2o[6]))*(sy)))))+((((w2o[10]))*(sz))))));
    const float dx=(rayEnd.x),dy=(rayEnd.y),dz=(rayEnd.z);
    localDir.x=((float)((((((((w2o[4]))*(dy)))+((((w2o[0]))*(dx)))))+((((w2o[8]))*(dz))))));
    localDir.y=((float)((((((((w2o[1]))*(dx)))+((((w2o[5]))*(dy)))))+((((w2o[9]))*(dz))))));
    localDir.z=((float)((((((((w2o[2]))*(dx)))+((((w2o[6]))*(dy)))))+((((w2o[10]))*(dz))))));
    const BspNode::Face* face=l->bsp.getClosestFace(&outPosition,&outAlong,&outPlaneDist,
        localStart,localDir,l->boundingBox,l->vertices,noFacingFilter,!frontFaces,firstHit);
    if (!face) return false;
    if (s_debugDrawHitFace) {
        const Vec3* vertices=getVertexVector(geom,lod);
        Vec3 w[3];
        const unsigned short indices[]={face->v0,face->v1,face->v2};
        for (int i=0;i<3;++i) {
            const float x=(vertices[indices[i]].x),y=(vertices[indices[i]].y),z=(vertices[indices[i]].z);
            w[i].x=((float)((((((((((o2w[4]))*(y)))+((((o2w[0]))*(x)))))+((((o2w[8]))*(z)))))+((o2w[12])))));
            w[i].y=((float)((((((((((o2w[1]))*(x)))+((((o2w[5]))*(y)))))+((((o2w[9]))*(z)))))+((o2w[13])))));
            w[i].z=((float)((((((((((o2w[2]))*(x)))+((((o2w[6]))*(y)))))+((((o2w[10]))*(z)))))+((o2w[14])))));
        }
        ICollisionManager* manager=static_cast<ICollisionManager*>(
            classManager->getSingleton(std::string("CollisionManager")));
        manager->drawTriangle(w[0],w[1],w[2],0xFF00007Fu);
    }
    const float nx=(face->normal.x),ny=(face->normal.y),nz=(face->normal.z);
    outNormal=Vec3(((float)(nx)),((float)(ny)),((float)(nz)));
    const float normalX=(((((((o2w[4]))*(ny)))+((((o2w[0]))*(nx)))))+((((o2w[8]))*(nz))));
    const float normalY=(((((((o2w[1]))*(nx)))+((((o2w[5]))*(ny)))))+((((o2w[9]))*(nz))));
    const float normalZ=(((((((o2w[2]))*(nx)))+((((o2w[6]))*(ny)))))+((((o2w[10]))*(nz))));
    outNormal=Vec3(((float)(normalX)),((float)(normalY)),((float)(normalZ)));
    const float px=(outPosition.x),py=(outPosition.y),pz=(outPosition.z);
    const float positionX=(((((((o2w[4]))*(py)))+((((o2w[0]))*(px)))))+((((o2w[8]))*(pz))));
    const float positionY=(((((((o2w[1]))*(px)))+((((o2w[5]))*(py)))))+((((o2w[9]))*(pz))));
    const float positionZ=(((((((o2w[2]))*(px)))+((((o2w[6]))*(py)))))+((((o2w[10]))*(pz))));
    outPosition=Vec3(((float)(positionX)),((float)(positionY)),((float)(positionZ)));
    outPosition.x=((float)(((positionX)+((o2w[12])))));
    outPosition.y=((float)(((positionY)+((o2w[13])))));
    outPosition.z=((float)(((positionZ)+((o2w[14])))));
    if (outMaterial) {
        const unsigned short material=face->material;
        *outMaterial=m_materialIndex ? (static_cast<int>(material)<m_materialCount ? m_materialIndex[material] : 0) : material;
    }
    if (faceInfo) {
        const int index=l->bsp.getFaceIndex(face);
        if (index>0) *reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned char*>(faceInfo)+2)=static_cast<unsigned short>(index);
    }
    return true;
#else
    const CollisionLod* l = getValidLod(geom, lod);
    if (!l || !l->bsp.bspV8)
        return false;
    const float* o2w = objectToWorld.m;
    const float* w2o = worldToObject.m;

     
    const float sx = rayStart.x - o2w[12], sy = rayStart.y - o2w[13], sz = rayStart.z - o2w[14];
    Vec3 localStart;
    localStart.x = w2o[4] * sy + w2o[0] * sx + w2o[8] * sz;
    localStart.y = w2o[9] * sz + w2o[5] * sy + w2o[1] * sx;
    localStart.z = sz * w2o[10] + sy * w2o[6] + sx * w2o[2];
    Vec3 localDir;                                               
    localDir.x = w2o[4] * rayEnd.y + w2o[0] * rayEnd.x + w2o[8] * rayEnd.z;
    localDir.y = w2o[9] * rayEnd.z + w2o[5] * rayEnd.y + w2o[1] * rayEnd.x;
    localDir.z = rayEnd.y * w2o[6] + rayEnd.x * w2o[2] + rayEnd.z * w2o[10];

     
    Vec3 point;
    const BspNode::Face* face = l->bsp.getClosestFace(&point, &outAlong, &outPlaneDist,
                                                      localStart, localDir, l->boundingBox,
                                                      l->vertices, noFacingFilter, !frontFaces,
                                                      firstHit);
    if (!face)
        return false;

     
    if (s_debugDrawHitFace)
    {
        const Vec3* verts = getVertexVector(geom, lod);
        Vec3 w[3];
        const unsigned short vi[3] = { face->v0, face->v1, face->v2 };
        for (int i = 0; i < 3; ++i)
        {
            const Vec3& v = verts[vi[i]];
            w[i].x = v.z * o2w[8] + v.y * o2w[4] + o2w[0] * v.x + o2w[12];
            w[i].y = v.y * o2w[5] + o2w[1] * v.x + v.z * o2w[9] + o2w[13];
            w[i].z = v.z * o2w[10] + v.x * o2w[2] + v.y * o2w[6] + o2w[14];
        }
         
         
        if (collisionManager)
            collisionManager->drawTriangle(w[0], w[1], w[2], 0xFF00007Fu);
    }

     
    const Vec3& n = face->normal;
    outNormal.x = o2w[4] * n.y + o2w[0] * n.x + o2w[8] * n.z;
    outNormal.y = o2w[9] * n.z + o2w[5] * n.y + o2w[1] * n.x;
    outNormal.z = n.z * o2w[10] + n.y * o2w[6] + n.x * o2w[2];
    outPosition.x = o2w[4] * point.y + o2w[0] * point.x + o2w[8] * point.z + o2w[12];
    outPosition.y = o2w[9] * point.z + o2w[5] * point.y + o2w[1] * point.x + o2w[13];
    outPosition.z = point.z * o2w[10] + point.y * o2w[6] + point.x * o2w[2] + o2w[14];

     
    if (outMaterial)
    {
        const unsigned short mat = face->material;
        if (m_materialIndex)
            *outMaterial = (static_cast<int>(mat) < m_materialCount) ? m_materialIndex[mat] : 0;
        else
            *outMaterial = mat;
    }

     
    if (faceInfo)
    {
        const int index = l->bsp.getFaceIndex(face);
        if (index > 0)
            *reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned char*>(faceInfo) + 2)
                = static_cast<unsigned short>(index);
    }
    return true;
#endif
}

 
bool CollisionMeshTemplate::save(io::INonlinearStream* stream)
/* RECON: different 33:20666 */ {
    if (!m_loaded)
        return false;
    const unsigned int geomCount = static_cast<unsigned int>(m_lods.size());
    stream->write(&geomCount, 4);
    for (unsigned int geom = 0; geom < geomCount; ++geom)
    {
        CollisionGeom& geometry = m_lods[geom];
        const unsigned int lodCount = static_cast<unsigned int>(geometry.lods.size());
        stream->write(&lodCount, 4);
        for (unsigned int lod = 0; lod < lodCount; ++lod)
        {
            CollisionLod* data = geometry.lods[lod];
            const unsigned int faceCount = static_cast<unsigned int>(data->faces.size());
            stream->write(&faceCount, 4);
            stream->write(&data->faces[0], faceCount * 8);
            const unsigned int vertexCount = static_cast<unsigned int>(data->vertices.size());
            stream->write(&vertexCount, 4);
            stream->write(&data->vertices[0], vertexCount * 12);
            stream->write(&data->materials[0], vertexCount * 2);
            stream->write(&data->boundingBox, 24);
            if (data->bsp.build(&data->vertices, &data->faces, static_cast<int>(lod)))
            {
                stream->write("1", 1);
                data->bsp.save(stream);
            }
            else
                stream->write("0", 1);
        }
    }
    return true;
}

 
 
 
#if DEDICATED && !defined(_MSC_VER)
static inline Vec3 rotateCapsuleVector(const float* o2w, const Vec3& value)
/* RECON: unverified */ {
    const float x = o2w[4] * value.y + o2w[0] * value.x + o2w[8] * value.z;
    const float y = o2w[9] * value.z + (o2w[5] * value.y + o2w[1] * value.x);
    const float z = value.z * o2w[10] + (value.y * o2w[6] + value.x * o2w[2]);
    return Vec3(x, y, z);
}
#endif

bool CollisionMeshTemplate::getDistanceToCapsules(int geom, int lod,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& p0, const Vec3& axis, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistances) const
/* RECON: different 33:35440 */ {
    const CollisionLod* l = getValidLod(geom, lod);
    if (!l->bsp.bspV8)
        return false;
    const float* o2w = objectToWorld.m;
    const float* w2o = worldToObject.m;

     
#if DEDICATED && !defined(_MSC_VER)
    
     
     
    const float sx=(((p0.x))-((o2w[12]))),sy=(((p0.y))-((o2w[13]))),sz=(((p0.z))-((o2w[14])));
    float localX=((float)((((w2o[0]))*(sx))));
    localX=((float)((((((w2o[4]))*(sy)))+((localX)))));
    localX=((float)((((((w2o[8]))*(sz)))+((localX)))));
    const float localY=(((((w2o[9]))*(sz)))+((((((w2o[5]))*(sy)))+((((w2o[1]))*(sx))))));
    const float localZ=((((sz)*((w2o[10]))))+(((((sy)*((w2o[6]))))+(((sx)*((w2o[2])))))));
    const float ax=(((((((w2o[4]))*((axis.y))))+((((w2o[0]))*((axis.x))))))+((((w2o[8]))*((axis.z)))));
    const float ay=(((((w2o[9]))*((axis.z))))+((((((w2o[5]))*((axis.y))))+((((w2o[1]))*((axis.x)))))));
    const float az=(((((axis.z))*((w2o[10]))))+((((((axis.y))*((w2o[6]))))+((((axis.x))*((w2o[2])))))));
    const Vec3 lp0(localX,((float)(localY)),((float)(localZ)));
    const Vec3 lp1(((float)(((ax)+((localX))))),((float)(((localY)+(ay)))),((float)(((localZ)+(az)))));
#else
    const float sx = p0.x - o2w[12], sy = p0.y - o2w[13], sz = p0.z - o2w[14];
    Vec3 lp0, laxis, lp1;
    lp0.x = w2o[8] * sz + w2o[4] * sy + w2o[0] * sx;
    lp0.y = w2o[9] * sz + w2o[5] * sy + w2o[1] * sx;
    lp0.z = sz * w2o[10] + sy * w2o[6] + sx * w2o[2];
    laxis.x = w2o[4] * axis.y + w2o[0] * axis.x + w2o[8] * axis.z;
    laxis.y = w2o[9] * axis.z + w2o[5] * axis.y + w2o[1] * axis.x;
    laxis.z = axis.z * w2o[10] + axis.y * w2o[6] + axis.x * w2o[2];
    lp1.x = laxis.x + lp0.x;
    lp1.y = laxis.y + lp0.y;
    lp1.z = laxis.z + lp0.z;
#endif

     
    m_temporaryFaces.resize(0);
    l->bsp.getCollidingFacesInsideCapsule(m_temporaryFaces, lp0, lp1, radius);

     
    bool anyHit = false;
    const unsigned int firstNew = static_cast<unsigned int>(outDistances.size());
    const Vec3* verts = l->vertices.empty() ? 0 : &l->vertices[0];
    for (std::vector<const BspNode::Face*>::const_iterator it = m_temporaryFaces.begin();
         it != m_temporaryFaces.end(); ++it)
    {
        const BspNode::Face* f = *it;
        Vec3 normal;   normal.x = normal.y = normal.z = 0.0f;
        Vec3 position; position.x = position.y = position.z = 0.0f;
        float distance = 0.0f;
        if (checkCapsuleEdgesCollision(verts[f->v0], verts[f->v1], verts[f->v2], f->normal,
                                       lp0, lp1, radius, position, normal, distance))
        {
            anyHit = true;
            outNormals.push_back(normal);
            outPositions.push_back(position);
            outDistances.push_back(distance);
        }
    }

     
    for (unsigned int i = firstNew; i < outDistances.size(); ++i)
    {
        Vec3& n = outNormals[i];
        const Vec3 nl = n;
#if DEDICATED && !defined(_MSC_VER)
        n = rotateCapsuleVector(o2w, nl);
        Vec3& p = outPositions[i];
        p = rotateCapsuleVector(o2w, p);
         
        p.x=((float)((((o2w[12]))+((p.x)))));
        p.y=((float)((((o2w[13]))+((p.y)))));
        p.z=((float)((((o2w[14]))+((p.z)))));
#else
        n.x = o2w[4] * nl.y + o2w[0] * nl.x + o2w[8] * nl.z;
        n.y = o2w[9] * nl.z + o2w[5] * nl.y + o2w[1] * nl.x;
        n.z = nl.z * o2w[10] + nl.y * o2w[6] + nl.x * o2w[2];
        Vec3& p = outPositions[i];
        const Vec3 pl = p;
        p.x = o2w[4] * pl.y + o2w[0] * pl.x + o2w[8] * pl.z + o2w[12];
        p.y = o2w[9] * pl.z + o2w[5] * pl.y + o2w[1] * pl.x + o2w[13];
        p.z = pl.z * o2w[10] + pl.y * o2w[6] + pl.x * o2w[2] + o2w[14];
#endif
        if (s_debugDrawQueries)
        {
             
            ICollisionManager* manager = static_cast<ICollisionManager*>(
                classManager->getSingleton(std::string("CollisionManager")));
            geom::IDebugRenderer* renderer = static_cast<geom::IDebugRenderer*>(
                classManager->getSingleton(std::string("DebugRenderer")));
            Mat4 sphere;
            std::memset(sphere.m, 0, sizeof(sphere.m));
            sphere.m[0] = sphere.m[5] = sphere.m[10] = 0.1f;
            const Vec3& spherePosition = outPositions[i];
            sphere.m[12] = spherePosition.x;
            sphere.m[13] = spherePosition.y;
            sphere.m[14] = spherePosition.z;
            sphere.m[15] = 1.0f;
            renderer->queueGeometry(geom::CID_DebugSphereMeshTemplate, sphere, std::string(""));
            const Vec3& normal = outNormals[i];
            const Vec3& position = outPositions[i];
            Vec3 tip;
            tip.x = normal.x + position.x;
            tip.y = normal.y + position.y;
            tip.z = normal.z + position.z;
            manager->drawLine(position, tip, 0xFFFFu);
        }
    }
    return anyHit;
}

 
 
 
#if DEDICATED && !defined(_MSC_VER)
static inline response_arithmetic::Vector rotateSphere(const float* m,
                                                       const response_arithmetic::Vector& v)
/* RECON: unverified */ {
    return response_arithmetic::load(Vec3(m[4] * v.y + m[0] * v.x + m[8] * v.z,
                                          m[9] * v.z + (m[5] * v.y + m[1] * v.x),
                                          v.z * m[10] + (v.y * m[6] + v.x * m[2])));
}
#endif

bool CollisionMeshTemplate::getDistanceToSphere(int geom, int lod, bool  ,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& center, const Vec3& velocity, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistancesA, std::vector<float>& outDistancesB,
        std::vector<int>* outMaterials) const
/* RECON: different 33:10387 */ {
#if defined(_WIN32)
     
     
    const CollisionGeom& collisionGeom = m_lods[geom];
    int remappedLod = collisionGeom.colRemap[lod];
    const int lodCount = static_cast<int>(collisionGeom.lods.size());
    if (remappedLod >= lodCount)
        remappedLod = lodCount - 1;
    if (remappedLod < 0)
        remappedLod = 0;
    const CollisionLod* l = collisionGeom.lods[remappedLod];
#else
    const CollisionLod* l = getValidLod(geom, lod);
#endif
    if (!l->bsp.bspV8)
        return false;

    const float* o2w = objectToWorld.m;
    const float* w2o = worldToObject.m;

#if DEDICATED && !defined(_MSC_VER)
    using namespace response_arithmetic;
    
     
     
    const Vector relative=minus(response_arithmetic::load(center),translation(objectToWorld));
    float cx=((float)((((w2o[0]))*(relative.x))));
    cx=((float)((((((w2o[4]))*(relative.y)))+((cx)))));
    cx=((float)((((((w2o[8]))*(relative.z)))+((cx)))));
    float cy=((float)((((((w2o[1]))*(relative.x)))+((((w2o[5]))*(relative.y))))));
    cy=((float)((((((w2o[9]))*(relative.z)))+((cy)))));
    const float cz=((((relative.z)*((w2o[10]))))+(((((relative.y)*((w2o[6]))))+(((relative.x)*((w2o[2])))))));
    const Vec3 localCenter(cx,cy,((float)(cz)));
    const Vector localVelocity=rotateSphere(w2o,response_arithmetic::load(velocity));
    stored(localVelocity);
    const Vec3 localEnd=stored(plus(localVelocity,response_arithmetic::load(localCenter)));
    const bool stationary=!((squaredXYZ(response_arithmetic::load(velocity)))>((((s_sphereStationarySpeed))*((s_sphereStationarySpeed)))));
#else
     
    const float sx = center.x - o2w[12];
    const float sy = center.y - o2w[13];
    const float sz = center.z - o2w[14];
    Vec3 localCenter;
    localCenter.x = w2o[4] * sy + w2o[0] * sx + w2o[8] * sz;
    localCenter.y = w2o[9] * sz + w2o[5] * sy + w2o[1] * sx;
    localCenter.z = sz * w2o[10] + sy * w2o[6] + sx * w2o[2];
    Vec3 localVelocity;
    localVelocity.x = w2o[4] * velocity.y + w2o[0] * velocity.x + w2o[8] * velocity.z;
    localVelocity.y = w2o[9] * velocity.z + w2o[5] * velocity.y + w2o[1] * velocity.x;
    localVelocity.z = velocity.z * w2o[10] + velocity.y * w2o[6] + velocity.x * w2o[2];
    Vec3 localEnd;
    localEnd.x = localCenter.x + localVelocity.x;
    localEnd.y = localCenter.y + localVelocity.y;
    localEnd.z = localCenter.z + localVelocity.z;

     
    const float stationarySpeedSquared = s_sphereStationarySpeed * s_sphereStationarySpeed;
    const bool stationary = velocity.x * velocity.x + velocity.y * velocity.y
                          + velocity.z * velocity.z <= stationarySpeedSquared;
#endif

    m_temporaryFaces.resize(0);
    if (stationary)
        l->bsp.getCollidingFacesInsideCapsule(m_temporaryFaces, localCenter, localCenter,
                                              radius * 1.5f);
    else
        l->bsp.getCollidingFacesInsideCapsule(m_temporaryFaces, localCenter, localEnd, radius);

    bool anyHit = false;
    bool faceHit = false;
    const unsigned int firstNew = static_cast<unsigned int>(outDistancesA.size());
    const Vec3* vertices = &l->vertices[0];

    if (s_sphereFacePass)
    {
        for (std::vector<const BspNode::Face*>::const_iterator it = m_temporaryFaces.begin();
             it != m_temporaryFaces.end(); ++it)
        {
            const BspNode::Face* face = *it;
            const Vec3* triangle[3] = {
                &vertices[face->v0], &vertices[face->v1], &vertices[face->v2]
            };
            Vec3 position;
            Vec3 normal;
            float distanceA = 0.0f;
            float distanceB = 0.0f;
            bool accepted;
            if (stationary)
            {
                accepted = checkSphereTriCollision(triangle, face->normal, localEnd, radius,
                                                    position, normal, distanceA)
                        && distanceA <= 0.0f;
                distanceB = distanceA;
            }
            else
            {
                normal = face->normal;
                accepted = checkShiftedFaceCollision(*triangle[0], *triangle[1], *triangle[2],
                                                      face->normal, localCenter, localEnd, radius,
                                                      position, distanceA, distanceB, objectToWorld)
                        && distanceA <= 0.0f;
            }

            if (!accepted)
                continue;
            anyHit = true;
            faceHit = true;
            outPositions.push_back(position);
            outNormals.push_back(normal);
            outDistancesA.push_back(distanceA);
            outDistancesB.push_back(distanceB);
            if (outMaterials)
                outMaterials->push_back(m_materialIndex ? m_materialIndex[face->material]
                                                        : static_cast<int>(face->material));
        }
    }

     
    for (unsigned int i = firstNew; i < outDistancesA.size(); ++i)
    {
        Vec3& normal = outNormals[i];
        const Vec3 localNormal = normal;
#if DEDICATED && !defined(_MSC_VER)
         
        normal=stored(rotateSphere(o2w,response_arithmetic::load(localNormal)));
        Vec3& position=outPositions[i];
        position=stored(rotateSphere(o2w,response_arithmetic::load(position)));
        position.x=((float)((((o2w[12]))+((position.x)))));
        position.y=((float)((((o2w[13]))+((position.y)))));
        position.z=((float)((((o2w[14]))+((position.z)))));
#else
        normal.x = o2w[4] * localNormal.y + o2w[0] * localNormal.x
                 + o2w[8] * localNormal.z;
        normal.y = o2w[9] * localNormal.z + o2w[5] * localNormal.y
                 + o2w[1] * localNormal.x;
        normal.z = localNormal.z * o2w[10] + localNormal.y * o2w[6]
                 + localNormal.x * o2w[2];

        Vec3& position = outPositions[i];
        const Vec3 localPosition = position;
        position.x = o2w[4] * localPosition.y + o2w[0] * localPosition.x
                   + o2w[8] * localPosition.z + o2w[12];
        position.y = o2w[9] * localPosition.z + o2w[5] * localPosition.y
                   + o2w[1] * localPosition.x + o2w[13];
        position.z = localPosition.z * o2w[10] + localPosition.y * o2w[6]
                   + localPosition.x * o2w[2] + o2w[14];
#endif
    }

     
    if (!stationary && !faceHit && s_sphereExpandedEdges)
    {
        for (std::vector<const BspNode::Face*>::const_iterator it = m_temporaryFaces.begin();
             it != m_temporaryFaces.end(); ++it)
        {
            const BspNode::Face* face = *it;
            Vec3 localPosition;
            Vec3 localNormal;
            float distanceA = 0.0f;
            float distanceB = 0.0f;
            if (!checkExpandedEdgesCollision(0u, vertices[face->v0], vertices[face->v1],
                                              vertices[face->v2], face->normal, localCenter,
                                              localEnd, radius, localPosition, localNormal,
                                              distanceA, distanceB, objectToWorld)
                || distanceA >= 0.0f)                   
                continue;

            Vec3 worldNormal;
#if DEDICATED && !defined(_MSC_VER)
             
             
            const Vector rotated=rotateSphere(o2w,response_arithmetic::load(localNormal));
            worldNormal=stored(rotated);
            if (((rotated.y)<((0)))) {
                worldNormal.y=0;
                const float square=((((rotated.z)*(rotated.z)))+(((((rotated.x)*(rotated.x)))+((0)))));
                if ((((FLT_EPSILON))>(square))) continue;
                if (!(((std::fabs(((float)(((square)-((1))))))))<((FLT_EPSILON)))) {
                    if (((fabsf(square))<((FLT_EPSILON)))) worldNormal=Vec3(0,0,0);
                    else worldNormal=stored(times(response_arithmetic::load(worldNormal),(((1))/(root(square)))));
                }
            }
             
            const Vec3 worldPosition=stored(plus(rotateSphere(o2w,response_arithmetic::load(localPosition)),translation(objectToWorld)));
#else
            worldNormal.x = o2w[4] * localNormal.y + o2w[0] * localNormal.x
                          + o2w[8] * localNormal.z;
            worldNormal.y = o2w[9] * localNormal.z + o2w[5] * localNormal.y
                          + o2w[1] * localNormal.x;
            worldNormal.z = localNormal.z * o2w[10] + localNormal.y * o2w[6]
                          + localNormal.x * o2w[2];
            if (worldNormal.y < 0.0f)
            {
                worldNormal.y = 0.0f;
                const float lengthSquared = worldNormal.x * worldNormal.x
                                          + worldNormal.z * worldNormal.z;
                if (lengthSquared < FLT_EPSILON)
                    continue;
                const float inverseLength = 1.0f / sqrtf(lengthSquared);
                worldNormal.x *= inverseLength;
                worldNormal.z *= inverseLength;
            }

            Vec3 worldPosition;
            worldPosition.x = o2w[4] * localPosition.y + o2w[0] * localPosition.x
                            + o2w[8] * localPosition.z + o2w[12];
            worldPosition.y = o2w[9] * localPosition.z + o2w[5] * localPosition.y
                            + o2w[1] * localPosition.x + o2w[13];
            worldPosition.z = localPosition.z * o2w[10] + localPosition.y * o2w[6]
                            + localPosition.x * o2w[2] + o2w[14];
#endif

            anyHit = true;
            outPositions.push_back(worldPosition);
             
            outNormals.push_back(s_sphereComputedNormal ? worldNormal : face->normal);
            outDistancesA.push_back(distanceA);
            outDistancesB.push_back(distanceB);
            if (outMaterials)
                outMaterials->push_back(m_materialIndex ? m_materialIndex[face->material]
                                                        : static_cast<int>(face->material));
        }
    }
    return anyHit;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3773 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:22807 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe5world21CollisionMeshTemplate4GeomESt6vectorIS6_SaIS6_EEEES6_EvT_SC_RKT0_ */
/* RECON: missing 33:28667 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe5world21CollisionMeshTemplate4GeomESt6vectorIS6_SaIS6_EEEEjS6_ET_SC_T0_RKT1_12__false_type */
/* RECON: missing 33:29840 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe5world21CollisionMeshTemplate4GeomESt6vectorIS6_SaIS6_EEEESB_ET0_T_SD_SC_12__false_type */
/* RECON: missing 33:34933 _ZSt26__uninitialized_fill_n_auxIPN4dice3hfe5world21CollisionMeshTemplate4GeomEjS4_ET_S6_T0_RKT1_12__false_type */
/* RECON: missing 33:42244 dice::hfe::world::CollisionMeshTemplate::Lod::Lod */
/* RECON: missing 33:42381 _ZSt24__uninitialized_copy_auxIPN4dice3hfe5world21CollisionMeshTemplate4GeomES5_ET0_T_S7_S6_12__false_type */
/* RECON: missing 33:43967 _ZNSt6vectorIN4dice3hfe5world21CollisionMeshTemplate4GeomESaIS4_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS4_S6_EEjRKS4_ */
/* RECON: missing 33:44689 _ZNSt6vectorIN4dice3hfe5world21CollisionMeshTemplate4GeomESaIS4_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS4_S6_EESA_ */
/* RECON: missing 33:65709 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe5world21CollisionMeshTemplate4GeomESt6vectorIS6_SaIS6_EEEES7_ET0_T_SD_SC_12__false_type */
