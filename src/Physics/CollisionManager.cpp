/* RECON: partial 33:3714 */ #line 1 "Physics/CollisionManager.cpp"
 
 
 


#include "CollisionManager.h"
#include "ResponseArithmetic.h"
#include "ModulePhysics.h"

#include "CollisionMesh.h"            
#include "ICollisionMesh.h"            
#include "HeightmapCluster.h"          
#include "Heightmap.h"                 
#include "PhysicsUtil.h"               
#include "../Core/ClassManager.h"      
#include "../Core/ConsoleObjectMacro.h"  
#include "../Core/Debug.h"            
#include "../Core/EventManager.h"     
#include "../Core/Ids.h"              
#include "../GeomMisc/DebugLineDrawer.h"  
#include "../Core/StringUtil.h"       
#include "../Game/Objects/ICameraObject.h"       
#include "../Game/Objects/IObject.h"             
#include "../Game/Objects/IPlayer.h"             
#include "../Game/Objects/ObjectLayoutAccess.h"  
#include "../Game/Utility/Vars.h"                 
#include "../IO/Console/Console.h"    
#include "../IO/File/FileManager.h"   
#include <cstdio>                     
#include <cstdlib>                    
#include <stdint.h>
#include <cmath>
#include <cfloat>
#include "../Scene/Object/ObjectManager.h"       
#include "../Scene/Object/ObjectUtil.h"          
#include "../Scene/Object/ObjectPredicator.h"    
#include "../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"   
#include "../Scene/Object/PlayerManager.h"

namespace std {
// A vertex enters a vertex list component by component.
template <>
inline void _Construct(dice::hfe::Vec3* p, const dice::hfe::Vec3& value)  // [CHOSEN, not recovered] invented specialization for Vec3 copies
/* RECON: unverified */ {
    const float* const v = &value.x;
    new (static_cast<void*>(p)) dice::hfe::Vec3(v[0], v[1], v[2]);
}
}

namespace {

int   hc_normals_value           = 0;
int*  hc_normals                 = &hc_normals_value;
int   hc_water_value             = 0;
int*  hc_water                   = &hc_water_value;
float g_coll_draw_line_with_value = 0.01f;
float* g_coll_draw_line_with     = &g_coll_draw_line_with_value;

}

namespace dice {
namespace hfe {

extern ClassManager* classManager;                

namespace world {

extern IBase* heightmapCluster;                   

extern std::vector<Vec3> testedFaces;
extern std::vector<Vec3> intersectFaces;

CollisionManager::CollisionManager()
    : m_refCount(1)                      
    , m_useDeferredLoading(true)         
    , m_unknown25(false)
    , m_activeLod(0)
    , m_geometry(false)
    , m_drawDistance(200.0f)
    , m_drawOnlyRoot(false)
    , m_drawMeshes(false)
    , m_drawBoundingBoxes(false)
    , m_drawPivots(false)
    , m_drawNormals(false)
    , m_drawTestedFaces(false)
    , m_drawIntersectFaces(false)
    , m_drawSoldierMesh(false)
    , m_drawPrimitives(false)
    , m_drawForces(false)
{
     
     
    eventManager->registerEvent(ECPhysics, 0, "ECPhysicsEDrawDebugPrimitives");

    if (!eventManager->registerEventHandler(ECPhysics, this, 0))
    {
        Debug(DEBUGTYPE_6, "Physics/CollisionManager.cpp", 91).getStream()
            << "Failed to register CollisionManager as event handler for ECPhysics.";
    }

    if (!eventManager->registerEventHandler(ECCore, this, 0))
    {
        Debug(DEBUGTYPE_6, "Physics/CollisionManager.cpp", 95).getStream()
            << "Failed to register CollisionManager as event handler for ECCore.";
    }
}


ICollisionManager::~ICollisionManager() {}
CollisionManager::~CollisionManager()
{
    eventManager->unregisterEvent(ECPhysics, 0); // [CHOSEN, not recovered] retain event category spelling
    eventManager->unregisterEventHandler(ECPhysics, this); // [CHOSEN, not recovered] retain implicit listener conversion
    eventManager->unregisterEventHandler(ECCore, this); // [CHOSEN, not recovered] retain implicit listener conversion

    for (std::map<std::string, std::vector<CollisionMeshTemplate*>, // [CHOSEN, not recovered] retain explicit map type
                  NoCaseStringCompare>::iterator it = m_collisionMeshTemplates.begin(); // [CHOSEN, not recovered] keep iterator declaration in loop
         it != m_collisionMeshTemplates.end(); ++it) // [CHOSEN, not recovered] retain prefix iterator increment
    {
        const int count = static_cast<int>(it->second.size()); // [CHOSEN, not recovered] separate signed count like deleteCollisionMesh
        for (int i = 0; i < count; ++i) // [CHOSEN, not recovered] keep index name and prefix increment
        {
            BF_ASSERT(i < static_cast<int>(it->second.size())); // [CHOSEN, not recovered] removed diagnostic, text guessed
            delete it->second[i]; // [CHOSEN, not recovered] retain direct indexed delete
        }
    }
}


void CollisionManager::init()
{
    m_geometry           = false;
    m_activeLod          = 0;
    m_drawDistance       = 200.0f;
    m_drawOnlyRoot       = false;
    m_drawMeshes         = false;
    m_drawBoundingBoxes  = false;
    m_drawPivots         = false;
    m_drawNormals        = false;
    m_drawTestedFaces    = false;
    m_drawIntersectFaces = false;
    m_drawSoldierMesh    = false;
    m_drawPrimitives     = false;
    m_drawForces         = false;

    m_postFrameUpdate.resize(0);
}

 

 
void CollisionManager::preLevelLoad()
{
    init();                                                          

    std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator it = 0;
    for (it = m_collisionMeshTemplates.begin();
         it != m_collisionMeshTemplates.end(); it++)
    {

        it->second[0]->m_loadRequested = 0;
    }
}

 
void CollisionManager::addRef()
{
    ++m_refCount;
}

 
int CollisionManager::getRef()
{
    return m_refCount;
}

 
 
int CollisionManager::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;

    if (refs == 0)
        delete this;                 

    return refs;
}

 

 
 
void* CollisionManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<CollisionManager*>(this);

    if (iid == IID_ICollisionManager)                            
        return const_cast<CollisionManager*>(this);

    return 0;
}

 
static int stub_8(int*) /* RECON: stub */ { int a[40]; stub_8(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_8(a); } return x+y+z; }  
IBase* CollisionManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    CollisionManager* self = new CollisionManager();     
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

namespace {
 
int  s_collisionConfigValue = 0;                             
int* s_collisionConfigPtr   = &s_collisionConfigValue;       
}

 
 
 
 
 
void CollisionManager::postLevelLoad()
/* RECON: different 33:66216 */ {
    typedef std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare> Registry;

    if (!m_useDeferredLoading)
        return;

    eventManager->postEvent(static_cast<EventCategory>(2), 7u,
                            const_cast<char*>("Loading Collision Meshes.."), 0.0f);

     
    for (Registry::iterator it = m_collisionMeshTemplates.begin();
         it != m_collisionMeshTemplates.end(); )
        it = erase(it);

     
    std::map<std::string, Registry::iterator, NoCaseStringCompare> byFolder;
    for (Registry::iterator it = m_collisionMeshTemplates.begin();
         it != m_collisionMeshTemplates.end(); ++it)
    {
        CollisionMeshTemplate* first = it->second[0];              
        std::string folder = getLowerCase(getFixPath(first->m_directory, '/') + first->m_name);
        goUpInPath(folder);
        byFolder.insert(std::make_pair(folder, it));
    }

     
     
    {
        struct LoadProgress { int count; float fraction; const char* label; } progress;
        progress.count    = static_cast<int>(byFolder.size());
        progress.fraction = 0.5f;
        progress.label    = "Collision";
        eventManager->postEvent(static_cast<EventCategory>(5), 4u, &progress, 0.0f);
    }

     
    for (std::map<std::string, Registry::iterator, NoCaseStringCompare>::iterator g = byFolder.begin();
         g != byFolder.end(); ++g)
        load(g->second->second);                                    

     
    if (*s_collisionConfigPtr)
        std::exit(0);
}

 
 
std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator
CollisionManager::erase(
    std::_Rb_tree_iterator<std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >, std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >&, std::pair<std::basic_string<char, std::char_traits<char>, std::allocator<char> > const, std::vector<dice::hfe::world::CollisionMeshTemplate*, std::allocator<dice::hfe::world::CollisionMeshTemplate*> > >*>& it)
/* RECON: different 33:11686 */ {
    std::vector<CollisionMeshTemplate*>& parts = it->second;
    if (parts[0]->m_loadRequested)                                  
        return ++it;
    for (unsigned int i = 0; i < parts.size(); ++i)
        delete parts[i];                                            
    std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator next = it;
    ++next;
    m_collisionMeshTemplates.erase(it);
    return next;
}

 

 
 
void CollisionManager::handleEvent(EventCategory category, unsigned int id,
                                   EventNode* node, void* userData)
{
    (void)node;
    (void)userData;

    if (category == ECPhysics)
    {
        if (id == 0)
        {
            drawDebugPrimitives();               
            drawDebugCollisionMeshes();          
        }
    }
    else if (category == ECCore)
    {
        if (id == 2)
            preLevelLoad();
        else if (id == 3)
            postLevelLoad();
    }
}

void CollisionManager::drawLine(const Vec3& a, const Vec3& b, unsigned int color)
{
    m_lineVertices.push_back(a);
    m_lineVertices.push_back(b);
    m_lineColors.push_back(color);
}

void CollisionManager::drawTriangle(const Vec3& a, const Vec3& b, const Vec3& c, unsigned int color)
{
    m_triangleVertices.push_back(a);
    m_triangleVertices.push_back(b);
    m_triangleVertices.push_back(c);
    m_triangleColors.push_back(color);
}

void debugWater(std::vector<Vec3>& out, int extent);

void CollisionManager::drawDebugPrimitives()
/* RECON: different 33:42032 */ {
    std::vector<Vec3> waterVertices;
    std::vector<Vec3> heightmapVertices;
    std::vector<unsigned int> colors;

    geom::IDebugLineDrawer* const drawer = static_cast<geom::IDebugLineDrawer*>(
        classManager->getSingleton(std::string("DebugLineDrawer")));

    if (m_drawTestedFaces == true)
    {
        colors.resize(0);
        colors.push_back(0xFF00FF00u);
        drawer->drawTriangles(testedFaces, colors, true);
    }

    if (m_drawIntersectFaces == true)
    {
        colors.resize(0);
        colors.push_back(0xFFFF00FFu);
        drawer->drawTriangles(intersectFaces, colors, true);
    }

    if (m_drawPrimitives == true)
    {
        drawer->drawLineList(m_lineVertices, m_lineColors, *g_coll_draw_line_with, false);
        drawer->drawTriangles(m_triangleVertices, m_triangleColors, false);
    }

    if (*hc_normals > 0)
    {
        colors.resize(0);
        heightmapVertices.resize(0);
        colors.push_back(0xFFFF00FFu);
        debugHeightmap(heightmapVertices, *hc_normals);
        drawer->drawLineList(heightmapVertices, colors, 0.01f, false);
    }

    if (*hc_water > 0)
    {
        colors.resize(0);
        waterVertices.resize(0);
        colors.push_back(0xFF0000FFu);
        debugWater(waterVertices, *hc_water);
        drawer->drawTriangles(waterVertices, colors, true);
    }

    m_lineVertices.resize(0);
    m_lineColors.resize(0);
    m_triangleVertices.resize(0);
    m_triangleColors.resize(0);
}















































 
 
 
void CollisionManager::create(const std::string& name)
/* RECON: different 33:11648 */ {
    if (m_collisionMeshTemplates.find(name) != m_collisionMeshTemplates.end())
        return;                                              

    CollisionMeshTemplate* meshTemplate = new CollisionMeshTemplate;
    meshTemplate->m_name = name;
    meshTemplate->m_directory = io::mainConsole->getWorkingPath() + std::string("Meshes/");
    meshTemplate->m_ownerTemplate = objectTemplateManager->getActiveObjectTemplate();
    if (*s_collisionConfigPtr)
        meshTemplate->m_loadRequested = 1;

    std::vector<CollisionMeshTemplate*> entry;
    entry.push_back(meshTemplate);
    std::map<std::string, std::vector<CollisionMeshTemplate*>,
             NoCaseStringCompare>::iterator inserted =
        m_collisionMeshTemplates.insert(std::make_pair(name, entry)).first;

    if (!m_useDeferredLoading)
    {
        meshTemplate->m_loadRequested = 1;
        load(inserted->second);
    }
}



static int stub_14(int*) /* RECON: stub 33:11648 */ { int a[40]; a[0] = 0; a[1] = 0; stub_14(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_14(a); } return x+y+z; }  
CollisionMeshTemplate* CollisionManager::getCollisionMeshTemplate(const std::string& name)
{
    std::map<std::string, std::vector<CollisionMeshTemplate*>,
             NoCaseStringCompare>::iterator it = m_collisionMeshTemplates.find(name);

    if (it != m_collisionMeshTemplates.end())
        return it->second[0];

    return 0;
}

 
 

 

 

     
     
     
void CollisionManager::deleteCollisionMesh(const std::string& name)
{
    const __typeof__(m_collisionMeshTemplates.find(name)) found = m_collisionMeshTemplates.find(name);
    if (found == m_collisionMeshTemplates.end())
        return;
    const int count = static_cast<int>(found->second.size());
    for (int i = 0; i < count; ++i)
        delete found->second[i];
    m_collisionMeshTemplates.erase(found);
}

ICollisionMesh* CollisionManager::getCollisionMeshPart(const std::string& name, int part)
/* RECON: different 33:58945 */ {
    if (part < 0)
        return 0;

    std::map<std::string, std::vector<CollisionMeshTemplate*>,
             NoCaseStringCompare>::iterator it = m_collisionMeshTemplates.find(name);
    std::vector<CollisionMeshTemplate*>& parts = it->second;

    if (part >= static_cast<int>(parts.size()))
        parts.resize(part + 1);

    CollisionMeshTemplate*& slot = parts[static_cast<unsigned int>(part)];
    if (!slot)
        slot = new CollisionMeshTemplate();

    slot->m_loadRequested = 1;
    return new CollisionMesh(slot);
}

void CollisionManager::drawDebugCollisionMeshes()
/* RECON: different 33:49725 */ {
    if (!m_drawMeshes && !m_drawBoundingBoxes && !m_drawPivots)
        return;
    if (*Vars::getInt("coll-load-debugmeshes", 1) == 0)
        return;

    Vec3 centre( 0.0f, 0.0f, 0.0f );

    IBase* const base = classManager->getSingleton(std::string("PlayerManager"));
    IObject* excludedVehicle = 0;
    if (base)
    {
        PlayerManager* const manager =
            static_cast<PlayerManager*>(static_cast<void*>(base));
        IPlayer* const player = manager->getLocalHumanPlayer();
        if (player)
        {
            if (!m_drawSoldierMesh)
                excludedVehicle = player->getVehicle();

            ICameraObject* const camera = player->getCamera();
            if (camera)
            {
                const Mat4& transform = camera->getTransformation(0.0f);
                centre = *reinterpret_cast<const Vec3*>(&transform.m[12]);
            }
        }
    }

    ObjectFlagPredicator predicator(0x01000100u);
    std::vector<IObject*> objects;
    objectManager->getObjectsFromGrid(centre, m_drawDistance, objects, &predicator);

    for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        if (*it != excludedVehicle)
            drawDebugCollisionMeshRecursive(*it);
    }
}

void CollisionManager::drawDebugCollisionMeshRecursive(IObject* root)
{
    ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(root));
    if (mesh)
    {
        mesh->drawDebugMesh(m_geometry, m_activeLod,
                            root->getAbsoluteTransformation(),
                            m_drawMeshes, m_drawBoundingBoxes, m_drawPivots);
    }

    for (IObject* child = root->getChild(); child; child = child->getSibling())
        drawDebugCollisionMeshRecursive(child);
}
 

void CollisionManager::setUseDeferredLoading(bool on)
{
    m_useDeferredLoading = on;
}

 
bool CollisionManager::getUseDeferredLoading() const
{
    return m_useDeferredLoading;
}

 
void CollisionManager::setGeometry(bool on)
{
    m_geometry = on;
}

 
 
void CollisionManager::setActiveLod(int lod)
{
    m_activeLod = lod;
}

 
void CollisionManager::setDrawDistance(float distance)
{
    m_drawDistance = distance;
}

 
void CollisionManager::drawOnlyRoot(bool on)
{
    m_drawOnlyRoot = on;
}

 
void CollisionManager::drawMeshes(bool on)
{
    m_drawMeshes = on;
}

 
void CollisionManager::drawPivots(bool on)
{
    m_drawPivots = on;
}

 
void CollisionManager::drawBoundingBoxes(bool on)
{
    m_drawBoundingBoxes = on;
}

 
void CollisionManager::drawNormals(bool on)
{
    m_drawNormals = on;
}

 
void CollisionManager::drawTestedFaces(bool on)
{
    m_drawTestedFaces = on;
}

 

 
 
void CollisionManager::drawIntersectFaces(bool on)
{
    m_drawIntersectFaces = on;
}

 
 
void CollisionManager::drawSoldierMesh(bool on)
{
    m_drawSoldierMesh = on;
}

 
 
 

void CollisionManager::drawPrimitives(bool on)
{
    m_drawPrimitives = on;
}

 
 
void CollisionManager::drawForces(bool on)
{
    m_drawForces = on;
}

 
 
namespace {

const char* const kCollisionManagerConsoleTag = "world.physics.collisionManager";
typedef unsigned int U32;
typedef unsigned int uint;

}  

BF2_CONSOLE_OBJECT("CollisionManager", 2, 0)
BF2_CONSOLE_METHOD_1(createTemplate, collisionManager_createTemplate, std::string,
                     kCollisionManagerConsoleTag)

namespace /* RECON: unverified */ {
void consoleGetNameOfObjectInFocus() { collisionManager->getNameOfObjectInFocus(); }
void consoleIdentityRotateObjectInFocus() { collisionManager->identityRotateObjectInFocus(); }
void consoleBuildDebugCollisionMeshes() { collisionManager->buildDebugCollisionMeshes(); }
void consoleCollisionCreate(std::string name) { collisionManager->create(name); }
void consoleSetActiveLod(int value) { collisionManager->setActiveLod(value); }
void consoleSetGeometry(bool value) { collisionManager->setGeometry(value); }
void consoleSetDrawDistance(float value) { collisionManager->setDrawDistance(value); }
void consoleDrawOnlyRoot(float value) { collisionManager->drawOnlyRoot(value != 0.0f); }
void consoleDrawMeshes(bool value) { collisionManager->drawMeshes(value); }
void consoleDrawBoundingBoxes(bool value) { collisionManager->drawBoundingBoxes(value); }
void consoleDrawPivots(bool value) { collisionManager->drawPivots(value); }
void consoleDrawNormals(bool value) { collisionManager->drawNormals(value); }
void consoleDrawTestedFaces(bool value) { collisionManager->drawTestedFaces(value); }
void consoleDrawIntersectFaces(bool value) { collisionManager->drawIntersectFaces(value); }
void consoleDrawSoldierMesh(bool value) { collisionManager->drawSoldierMesh(value); }
void consoleDrawPrimitives(bool value) { collisionManager->drawPrimitives(value); }
void consoleDrawForces(bool value) { collisionManager->drawForces(value); }
void consoleUpdateFlagsOfObjectInFocus(U32 set, U32 clear)
{ collisionManager->updateFlagsOfObjectInFocus(set, clear); }
void consoleSetSleepinessOfObjectInFocus(int value)
{ collisionManager->setSleepinessOfObjectInFocus(value); }
void consoleRotateObjectInFocusAroundAxis(uint axis, float degrees)
{ collisionManager->rotateObjectInFocusAroundAxis(axis, degrees); }
void consoleRotateObjectInFocusAroundVector(Vec3 axis, float degrees)
{ collisionManager->rotateObjectInFocusAroundVector(axis, degrees); }
}
 
BF2_CONSOLE_PROPERTY(useDeferredLoading, bool, collisionManager, setUseDeferredLoading,
                     getUseDeferredLoading, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(create, consoleCollisionCreate, collisionManager != 0,
                                   std::string, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setActiveLod, consoleSetActiveLod, collisionManager != 0,
                                   int, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setGeometry, consoleSetGeometry, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setDrawDistance, consoleSetDrawDistance, collisionManager != 0,
                                   float, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawOnlyRoot, consoleDrawOnlyRoot, collisionManager != 0,
                                   float, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawMeshes, consoleDrawMeshes, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawBoundingBoxes, consoleDrawBoundingBoxes, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawPivots, consoleDrawPivots, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawNormals, consoleDrawNormals, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawTestedFaces, consoleDrawTestedFaces, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawIntersectFaces, consoleDrawIntersectFaces, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawSoldierMesh, consoleDrawSoldierMesh, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawPrimitives, consoleDrawPrimitives, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(drawForces, consoleDrawForces, collisionManager != 0,
                                   bool, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(getNameOfObjectInFocus, consoleGetNameOfObjectInFocus,
                                   collisionManager != 0, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(updateFlagsOfObjectInFocus, consoleUpdateFlagsOfObjectInFocus,
                                   collisionManager != 0, U32, U32, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setSleepinessOfObjectInFocus, consoleSetSleepinessOfObjectInFocus,
                                   collisionManager != 0, int, kCollisionManagerConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(identityRotateObjectInFocus, consoleIdentityRotateObjectInFocus,
                                   collisionManager != 0, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(rotateObjectInFocusAroundAxis, consoleRotateObjectInFocusAroundAxis,
                                   collisionManager != 0, uint, float, kCollisionManagerConsoleTag)
 
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(rotateObjectInFocusAroundVector, consoleRotateObjectInFocusAroundVector,
                                   collisionManager != 0, Vec3, float, kCollisionManagerConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(buildDebugCollisionMeshes, consoleBuildDebugCollisionMeshes,
                                   collisionManager != 0, kCollisionManagerConsoleTag)

ConsoleObjectList& collisionManagerConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kCollisionManagerConsoleTag);
}

namespace {
int  s_collisionNewSuffixValue = 0;                          
int* s_collisionNewSuffixPtr   = &s_collisionNewSuffixValue;  
}  

void CollisionManager::load(std::vector<CollisionMeshTemplate*>& parts)
/* RECON: different 33:56146 */ {
    CollisionMeshTemplate* first = parts[0];
    if (first->m_loaded == 1)
        return;

    const std::string name = first->m_name;
    const IObjectTemplate* owner = first->m_ownerTemplate;

     
    if (name == "Soldier_CollisionMesh")
    {
        first->load(0, owner, false);                         
        first->m_loadRequested = 0;
        return;
    }

    std::string path = first->m_directory + name;
    path.append(".collisionMesh");
    if (*s_collisionNewSuffixPtr)
        path.append(".new");

    io::IStream* f = io::fileManager->open(path, (io::IFileSystem::FileMode)2,
                                           (io::IFileSystem::FileAccess)0, 0);
    if (!f && *s_collisionConfigPtr)
    {
        path = first->m_directory + name;
        path.append(".collisionMesh");
        f = io::fileManager->open(path, (io::IFileSystem::FileMode)2,
                                  (io::IFileSystem::FileAccess)0, 0);
    }
    if (!f)
        return;

    unsigned int major = 0, minor = 0, partCount = 0;
    f->read(&major, 4);
    f->read(&minor, 4);
    f->read(&partCount, 4);
    if (partCount > parts.size())
        parts.resize(partCount);                              

    bool anyGeom0 = false;
    int firstFailed = -1;
    for (unsigned int i = 0; i < partCount; ++i)
    {
        CollisionMeshTemplate* t = parts[i];
        if (!t)
            t = new CollisionMeshTemplate();
        t->setVersionToLoad(major, minor);
        if (!t->load(static_cast<io::INonlinearStream*>(f), owner, true))
        {
            if (firstFailed == -1) firstFailed = static_cast<int>(i);
        }
        else
        {
            firstFailed = -1;
        }
        t->m_loadRequested = 0;
        parts[i] = t;
        anyGeom0 = t->isGeomValid(0) || anyGeom0;
        if (i == 0)
            t->verifyPivot();
    }
    if (firstFailed > 0)
    {
        for (unsigned int i = firstFailed; i < partCount; ++i)
            delete parts[i];
        parts.resize(firstFailed);
        partCount = firstFailed;
    }

    f->release();

    if (!anyGeom0)
        for (unsigned int i = 0; i < partCount; ++i)
            parts[i]->setUseCollisionAsFirstPerson();

     
    if (*s_collisionConfigPtr && minor <= 7)
    {
        const std::string outputPath = std::string("mods/bf2/") + path + ".new";
        io::IStream* output = io::fileManager->open(outputPath, (io::IFileSystem::FileMode)0,
                                                   (io::IFileSystem::FileAccess)2, 0);
        const unsigned int outputMajor = 0, outputMinor = 8;
        output->write(&outputMajor, 4);
        output->write(&outputMinor, 4);
        output->write(&partCount, 4);
        for (int i = 0; i < static_cast<int>(partCount); ++i)
            parts[i]->save(static_cast<io::INonlinearStream*>(output));
        output->release();
    }

    parts[0]->buildEdgeInfo();
}

 
 
void CollisionManager::buildDebugCollisionMeshes()
/* RECON: different 33:67099 */ {
    Vars::set("coll-load-debugmeshes", "1");
    std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator it = 0;
    for (it = m_collisionMeshTemplates.begin(); it != m_collisionMeshTemplates.end(); it++)
        if (it->second[0]->m_loaded == 1)
            for (int i = 0; i < static_cast<int>(it->second.size()); ++i)
                it->second[i]->buildDebugMeshes(false);
}

 
 
void CollisionManager::destroyDebugCollisionMeshes()
{
    std::map<std::string, std::vector<CollisionMeshTemplate*>, NoCaseStringCompare>::iterator it = 0;
    for (it = m_collisionMeshTemplates.begin(); it != m_collisionMeshTemplates.end(); it++)
        for (int i = 0; i < static_cast<int>(it->second.size()); ++i)
        {
            const std::vector<CollisionMeshTemplate*> templates = it->second;
            if (templates[i])
                templates[i]->destroyDebugMeshes(false);
        }
}

 
void CollisionManager::drawForce(const Vec3& origin, const Vec3& force, unsigned int color)
/* RECON: different 33:14633 */ {
    if (m_drawForces == true && m_drawPrimitives == true)
    {
        Vec3 tip = vec3Sum(force, origin);
        drawLine(origin, tip, color);

        Vec3 neck = vec3Sum(vec3Scaled(force, 0.9f), origin);
        drawLine(neck, tip, 0xFF0000FFu);
    }
}

 
void CollisionManager::getNameOfObjectInFocus()
/* RECON: different 33:42863 */ {
    IObject* object = getObjectInFocus();
    if (!object)
    {
        (void)Vars::getFloat("coll-name-dist", 100.0f);
        return;
    }
    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(getRootParent(object)));
    char buffer[1024];
    if (mesh)
    {
        const std::string name = mesh->getPathAndName();
        std::sprintf(buffer, "Name: %s\nCreated by: %s\nLast modified by: %s\n",
                     name.c_str(), "(unknown)", "(unknown)");
    }
    else
        std::sprintf(buffer, "Name: %s\nCreated by: %s\nLast modified by: %s\n",
                     "(unknown)", "(unknown)", "(unknown)");
}

 
void CollisionManager::updateFlagsOfObjectInFocus(unsigned int mask, unsigned int value)
/* RECON: different 33:31790 */ {
    IObject* object = getObjectInFocus();
    if (object)
        updateFlagsRecursive(object, mask, value);
    else
        (void)Vars::getFloat("coll-name-dist", 100.0f);
}


void CollisionManager::setSleepinessOfObjectInFocus(int sleepiness)
/* RECON: different 33:28980 */ {
    IObject* object = getObjectInFocus();
    if (object)
        setSleepinessRecursive(object, sleepiness);
    else
        (void)Vars::getFloat("coll-name-dist", 100.0f);
}

 
void CollisionManager::identityRotateObjectInFocus()
{
    IObject* object = getObjectInFocus();
    if (object)
    {
        const Vec3 position = object->getAbsolutePosition();
        object->setAbsoluteTransformation(Mat4::getIdentity());
        object->setAbsolutePosition(position);
    }
}

 
void CollisionManager::rotateObjectInFocusAroundAxis(unsigned int axis, float degrees)
{
    IObject* object = getObjectInFocus();
    if (object)
    {
        char message[300];
        Vec3 direction(0.0f, 0.0f, 0.0f);
        char axisName[16];
        switch (axis)
        {
        case 0: direction.x = 1.0f; direction.y = 0.0f; direction.z = 0.0f; break;
        case 1: direction.x = 0.0f; direction.y = 1.0f; direction.z = 0.0f; break;
        case 2: direction.x = 0.0f; direction.y = 0.0f; direction.z = 1.0f; break;
        }
        rotateObjectAroundVector(object, direction, degrees);
    }
    else
        (void)Vars::getFloat("coll-name-dist", 100.0f);
}

 
 
void CollisionManager::rotateObjectInFocusAroundVector(const Vec3& axis, float radians)
{
    IObject* object = getObjectInFocus();                
    if (object)
        rotateObjectAroundVector(object, axis, radians); 
}

 
IObject* CollisionManager::getObjectInFocus()
/* RECON: different 33:62844 */ {
    Vec3 origin(0.0f, 0.0f, 0.0f);
    Vec3 direction(0.0f, 0.0f, 0.0f);
    PlayerManager* players = reinterpret_cast<PlayerManager*>(
        classManager->getSingleton(std::string("PlayerManager")));
    if (players)
    {
        IPlayer* player = players->getLocalHumanPlayer();
        if (player)
        {
             
            const Mat4& camera = player->getCamera()->getTransformation(0.0f);
            origin=Vec3(camera.m[12], camera.m[13], camera.m[14]);
            direction=Vec3(camera.m[8], camera.m[9], camera.m[10]);
            origin.x += direction.x;
            origin.y += direction.y;
            origin.z += direction.z;
        }
    }
    ObjectFlagPredicator predicator(0x100);
    const float distance = *Vars::getFloat("coll-name-dist", 100.0f);
    direction.x *= distance;
    direction.y *= distance;
    direction.z *= distance;
    IObject* hitObject = 0;
    Vec3 hitPoint(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal(0.0f, 0.0f, 0.0f);
    int hitPart;
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, origin, direction,
                                 &predicator, true, false, false, true, 0);
    return hitObject;
}

 
 
 
namespace {
struct MatrixRow // [CHOSEN, not recovered] invented row type, name guessed
{ // [CHOSEN, not recovered] invented row type
    float e[4]; // [CHOSEN, not recovered] array member for store order, name guessed
    MatrixRow() /* RECON: unverified */ { set(0.0f, 0.0f, 0.0f, 0.0f); } // [CHOSEN, not recovered] zero fill through set, form guessed
    void set(float x, float y, float z, float w) /* RECON: unverified */ { e[0] = x; e[1] = y; e[2] = z; e[3] = w; } // [CHOSEN, not recovered] mirrors Vec3 set form
}; // [CHOSEN, not recovered] invented row type

struct RowMatrix // [CHOSEN, not recovered] invented stand-in for Mat4 constructors
{ // [CHOSEN, not recovered] invented stand-in for Mat4 constructors
    MatrixRow rows[4]; // [CHOSEN, not recovered] four rows, member name guessed
    RowMatrix() /* RECON: unverified */ {} // [CHOSEN, not recovered] rows are zeroed by their constructor
    RowMatrix(const RowMatrix& other) // [CHOSEN, not recovered] copy constructor form guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] copy constructor form guessed
        const float* const v = other.rows[0].e; // [CHOSEN, not recovered] flat float source, name guessed
        rows[0].set(v[0], v[1], v[2], v[3]); // [CHOSEN, not recovered] copy row by row through set
        rows[1].set(v[4], v[5], v[6], v[7]); // [CHOSEN, not recovered] copy row by row through set
        rows[2].set(v[8], v[9], v[10], v[11]); // [CHOSEN, not recovered] copy row by row through set
        rows[3].set(v[12], v[13], v[14], v[15]); // [CHOSEN, not recovered] copy row by row through set
    } // [CHOSEN, not recovered] copy constructor form guessed
}; // [CHOSEN, not recovered] invented stand-in for Mat4 constructors
}

void CollisionManager::rotateObjectAroundVector(IObject* object, const Vec3& axis, float degrees)
{
    BF_ASSERT(object); // [CHOSEN, not recovered] removed diagnostic, text guessed
    RowMatrix transformation(reinterpret_cast<const RowMatrix&>(object->getAbsoluteTransformation())); // [CHOSEN, not recovered] local matrix type and cast, name guessed
    if (std::fabs(degrees) > FLT_EPSILON) // [CHOSEN, not recovered] FLT_EPSILON spelling of the tolerance
    {
        RowMatrix rotation; // [CHOSEN, not recovered] local matrix type, name guessed
        rotation.rows[0].e[0] = rotation.rows[1].e[1] = rotation.rows[2].e[2] = rotation.rows[3].e[3] = 1.0f; // [CHOSEN, not recovered] chained form for store order
        setRotateAboutLine(reinterpret_cast<Mat4&>(rotation), degrees, axis); // [CHOSEN, not recovered] cast from local matrix type
        const RowMatrix original(transformation); // [CHOSEN, not recovered] named copy, could be a temporary
        reinterpret_cast<Mat4&>(transformation).rotMult(reinterpret_cast<const Mat4&>(original), // [CHOSEN, not recovered] cast from local matrix type
                                                        reinterpret_cast<const Mat4&>(rotation)); // [CHOSEN, not recovered] cast from local matrix type
    }

    object->setAbsoluteTransformation(reinterpret_cast<const Mat4&>(transformation)); // [CHOSEN, not recovered] cast from local matrix type
}

 
void CollisionManager::postFrameUpdate()  // [CHOSEN, not recovered] position in file chosen by register state
{
    const unsigned int count = static_cast<unsigned int>(m_postFrameUpdate.size());
    for (unsigned int i = 0; i < count; ++i)
    {
        ICollisionMesh* mesh = m_postFrameUpdate[i].get();
        if (mesh)
            mesh->executeSetGeometry(false);
    }
    m_postFrameUpdate.resize(0);
}

namespace {
inline int heightmapIndex(float value)
/* RECON: unverified */ {
    return ((int)((((float)(value)))));
}
inline int heightmapCell(float position, float step)
/* RECON: unverified */ {
    return heightmapIndex((((static_cast<float>(heightmapIndex((((((position))/((step))))+((0.5f)))))))*((step))));
}

inline Vec3 heightmapDifference(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}
}

void CollisionManager::debugHeightmap(std::vector<Vec3>& out, int mode) const
{
    PlayerManager* players = reinterpret_cast<PlayerManager*>(
        classManager->getSingleton(std::string("PlayerManager")));
    if (!players)
        return;
    IPlayer* player = players->getLocalHumanPlayer();
    if (!player)
        return;
    ICameraObject* camera = player->getCamera();
    if (!camera)
        return;
    const Mat4& cameraTransform = camera->getTransformation(0.0f);
    IHeightmap* heightmap = static_cast<IHeightmapCluster*>(heightmapCluster)->getPrimaryHeightmap();
    const float step = heightmap->getScale().x;
    mode = static_cast<int>(static_cast<float>(mode) * step);
    const int centerX = static_cast<int>(static_cast<float>(
        static_cast<int>(cameraTransform.m[12] / step + 0.5f)) * step);
    const int centerZ = static_cast<int>(static_cast<float>(
        static_cast<int>(cameraTransform.m[14] / step + 0.5f)) * step);
    const float oneThird = step / 3.0f;
    const float twoThirds = (2.0f * step) / 3.0f;
    for (int x = -mode / 2; x < mode / 2; x += static_cast<int>(step))
        for (int z = -mode / 2; z < mode / 2; z += static_cast<int>(step))
        {
            Vec3 normal(0.0f, 0.0f, 0.0f);
            Vec3 a(centerX + x + oneThird, 0.0f, centerZ + z + oneThird);
            Vec3 b(centerX + x + twoThirds, 0.0f, centerZ + z + twoThirds);
            unsigned char material;

            const int mask = *Vars::getInt("hc_mask", 1);

            if (mask & 1)
            {
#if DEDICATED && !defined(_MSC_VER)
                a.y = ((float)(heightmap->getHeightAndNormalInWorldCoords(a.x, a.z, normal, material)));  
#else
                a.y = heightmap->getHeightAndNormalInWorldCoords(a.x, a.z, normal, material);
#endif
                out.push_back(a);
                out.push_back(Vec3(a.x + normal.x, a.y + normal.y, a.z + normal.z));
#if DEDICATED && !defined(_MSC_VER)
                b.y = ((float)(heightmap->getHeightAndNormalInWorldCoords(b.x, b.z, normal, material)));  
#else
                b.y = heightmap->getHeightAndNormalInWorldCoords(b.x, b.z, normal, material);
#endif
                out.push_back(b);
                out.push_back(Vec3(b.x + normal.x, b.y + normal.y, b.z + normal.z));
                 
                Vec3 point(centerX + x, 0.0f, centerZ + z);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);

                point.set(centerX + x + step, 0.0f, centerZ + z);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);
                out.push_back(point);

                point.set(centerX + x, 0.0f, centerZ + z + step);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);
                out.push_back(point);

                point.set(centerX + x, 0.0f, centerZ + z);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);

                point.set(centerX + x + step, 0.0f, centerZ + z);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);

                point.set(centerX + x, 0.0f, centerZ + z + step);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);
                out.push_back(point);

                point.set(centerX + x + step, 0.0f, centerZ + z + step);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);
                out.push_back(point);

                point.set(centerX + x + step, 0.0f, centerZ + z);
                point.y = heightmap->getHeightAndNormalInWorldCoords(
                    point.x, point.z, normal, material);
                out.push_back(point);
            }
            if (mask & 2)
            {
                Vec3 hit(0.0f, 0.0f, 0.0f);
                float fraction;
                if (heightmap->intersectRayInWorldCoords(
                        vec3Sum(a, Vec3(0.0f, 100.0f, 0.0f)),
                        heightmapDifference(a, Vec3(0.0f, 100.0f, 0.0f)),
                        hit, fraction, normal, material, true))
                {
                    out.push_back(hit);
                    out.push_back(Vec3(hit.x + normal.x, hit.y + normal.y, hit.z + normal.z));
                }

                if (heightmap->intersectRayInWorldCoords(
                        vec3Sum(b, Vec3(0.0f, 100.0f, 0.0f)),
                        heightmapDifference(b, Vec3(0.0f, 100.0f, 0.0f)),
                        hit, fraction, normal, material, true))
                {
                    out.push_back(hit);
                    out.push_back(Vec3(hit.x + normal.x, hit.y + normal.y, hit.z + normal.z));
                }
            }
        }
}

void debugWater(std::vector<Vec3>& out, int extent) // [CHOSEN, not recovered] placement for register choice, parameter names retained
{
    IBase* const base = classManager->getSingleton(std::string("PlayerManager")); // [CHOSEN, not recovered] base pointer and explicit string temporary
    if (!base) // [CHOSEN, not recovered] null check as early exit
        return; // [CHOSEN, not recovered] early return for missing manager
    PlayerManager* const manager = static_cast<PlayerManager*>(static_cast<void*>(base)); // [CHOSEN, not recovered] typed manager cast through void pointer
    IPlayer* const player = manager->getLocalHumanPlayer(); // [CHOSEN, not recovered] named player pointer as before
    if (!player) // [CHOSEN, not recovered] null check as early exit
        return; // [CHOSEN, not recovered] early return for missing player
    ICameraObject* const camera = player->getCamera(); // [CHOSEN, not recovered] named camera pointer as before
    if (!camera) // [CHOSEN, not recovered] null check as early exit
        return; // [CHOSEN, not recovered] early return for missing camera

    const Mat4& transform = camera->getTransformation(0.0f); // [CHOSEN, not recovered] bind transform to local reference
    Vec3 centre(transform.m[12], transform.m[13], transform.m[14]); // [CHOSEN, not recovered] construct directly from translation components
    centre.y = static_cast<IHeightmapCluster*>(heightmapCluster) // [CHOSEN, not recovered] retain existing cluster cast
                   ->getWaterLevelInWorldCoords(centre); // [CHOSEN, not recovered] direct assignment to centre height
    const float distance = static_cast<float>(extent); // [CHOSEN, not recovered] named float for converted extent

    out.push_back(centre.plus(Vec3(-distance, 0.0f, -distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
    out.push_back(centre.plus(Vec3( distance, 0.0f, -distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
    out.push_back(centre.plus(Vec3(-distance, 0.0f,  distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
    out.push_back(centre.plus(Vec3( distance, 0.0f, -distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
    out.push_back(centre.plus(Vec3(-distance, 0.0f,  distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
    out.push_back(centre.plus(Vec3( distance, 0.0f,  distance))); // [CHOSEN, not recovered] append temporary using Vec3 plus
}
 
 
void CollisionManager::addToPostFrameUpdate(ICollisionMesh* mesh)
{
    m_postFrameUpdate.push_back(mesh->getWeakPtr());     
}

}  
}  
}  

 
 

 
BF2_CONSOLE_OBJECT("collisionManager", 2, 0)
static int stub_end(int*) /* RECON: stub 33:3731 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:17349 dice::hfe::WeakPtr::operator= */
