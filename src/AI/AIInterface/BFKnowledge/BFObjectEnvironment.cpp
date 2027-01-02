/* RECON: partial 33:4190 */ #line 1 "AI/AIInterface/BFKnowledge/BFObjectEnvironment.cpp"
 
 
#include <iostream>
#include "BFObjectEnvironment.h"


#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/AIUtils/IAimerHelper.h"
#include "../../../Core/ClassManager.h"
#include "../SingletonServer.h"    
#include <cstring>
#include <set>
#include "IAIObject.h"
#include "IAIObjectPlugIn.h"                          
#include "../../../Scene/Object/PlayerManager.h"    
#include "../../../Core/Ids.h"                      
#include "../../../Game/Objects/IObject.h"          
#include "../../../Game/Objects/IObjectTemplate.h"  
#include "../../../Game/Objects/IPlayer.h"          
#include "../../../Game/Objects/Game/PlayerControlObject.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Game/IGameLogic.h"                                   
#include "../../../Game/Objects/GameLogicComp/IArmorGLComp.h"           
#include "../../../Game/Objects/GameLogicComp/ArmorGLCompTemplate.h"    
#include "../../../Scene/Object/ObjectManager.h"    
#include "BFTerrain.h"                                                  
#include "BFTimer.h"                                                    
#include "../../../Game/GameLogic/CombatArea.h"                          
#include "../../../Game/GameLogic/CombatAreaManager.h"
#include "../../../Game/Objects/DestroyableObjectTemplate.h"
#include "../../../Game/Objects/ObjectSpawnerTemplate.h"
#include "../../../Game/Objects/Game/TargetObject.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Game/IGame.h"
#include "../../../Core/Debug.h"
#include "../../../Math/LocalBoundingBox.h"
#include "AITemplate.h"
#include "AITemplateManager.h"
#include <cmath>
#include "IWeapon.h"                                                    
#include "BFPhysics.h"                                                  
#include "../../../Core/Random.h"                                       
#include "../../../Game/Objects/Game/Soldier.h"                         
#include "../../../Game/Objects/ICameraObject.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"                
#include "../../../Physics/ICollisionMesh.h"                            
#include "../../../Physics/MaterialManager.h"                           
#include "../../../Physics/IPhysicsNode.h"                              
#include "../../../Physics/Material.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include <cfloat>

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace world { extern IBase* materialManager; }    

namespace ai {

 
template<class T> void insert_in_triple(triple<T, T, T>& value, int index, const T& element)
{
    switch (index)
    {
    case 0: value.first = element; break;
    case 1: value.second = element; break;
    case 2: value.third = element; break;
    default: break;
    }
}

static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
TargetData::TargetData(unsigned int idValue, const Vec3& positionValue, IAIObject* objectValue)
    : id(idValue), position(positionValue), object(objectValue)
{
}

 
TargetData::TargetData(const TargetData& other)
    : id(other.id), position(other.position), object(other.object)
{
}

 
TargetData& TargetData::operator=(const TargetData& other)
{
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/BFObjectEnvironment.cpp", 75)
        << "This does not work!";
    id = other.id;
    object = other.object;
    return *this;
}

namespace {

 
class DestroyableObjectsPredicate : public world::ObjectPredicator
{
public:
    virtual bool predicate(world::IObject* object)
    /* RECON: different 33:55931 */ {
        world::IObjectTemplate* const objectTemplate = static_cast<world::IObjectTemplate*>(
            object->getTemplate()->queryInterface(world::IID_IObjectTemplate));
        if (!objectTemplate)
            return false;
        if (objectTemplate->getClassID() != world::CID_DestroyableObjectTemplate)
            return false;
        return static_cast<world::DestroyableObjectTemplate*>(objectTemplate)->usedByAi;
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }
};

 
class NoMobilePredicate : public world::ObjectPredicator
{
public:
    virtual bool predicate(world::IObject* object)
    /* RECON: different 33:18089 */ {
        if (!object->hasCollisionLod(0))
            return false;
        world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(
            world::object_detail::LayoutAccess::physicsNode(object));
        if (node && node->getIsMobile())
            return false;
        return true;
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }
};

 
class ObjectSpawnerPredicate : public world::ObjectPredicator
{
public:
    virtual bool predicate(world::IObject* object)
    {
        return object->getTemplate()->getClassID() == world::CID_ObjectSpawnerTemplate;
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }
};

 
struct Edge
{
    int first, second, index;
    Edge(int a, int b, int i)  // [CHOSEN, not recovered] constructor inferred from single temporary, names chosen
        : first(b < a ? b : a), second(b < a ? a : b), index(i) /* RECON: unverified */ {}  // [CHOSEN, not recovered] comparison spelling chosen by operand order
    bool operator<(const Edge& other) const
    /* RECON: unverified */ {
        return first == other.first ? second < other.second : first < other.first;
    }
};



IAIObject* getIAIObject(world::IObject* object)
{
    IAIObject* aiObject = static_cast<IAIObject*>(object->getAIComponent());    
    if (aiObject)
        return aiObject;

    if (object->getTemplate()->getClassID() == world::CID_LadderContainerTemplate)
    {
        world::IObject* const occupying =
            static_cast<world::PlayerControlObject*>(object)->getOccupingObject();    
        if (occupying)
            aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
    }
    if (object->getTemplate()->getClassID() == world::CID_ParachuteTemplate)
    {
        world::IPlayerControlObject* const control = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        world::IObject* const occupying = control->getOccupingObject();              
        if (occupying)
            aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
    }
    if (object->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate)
    {
        world::IObject* const occupying =
            static_cast<world::PlayerControlObject*>(object)->getOccupingObject();
        if (occupying)
            aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
    }
    if (object->getTemplate()->getClassID() == world::CID_GrapplingHookRopeContainerTemplate)
    {
        world::IObject* const occupying =
            static_cast<world::PlayerControlObject*>(object)->getOccupingObject();
        if (occupying)
            aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
    }
    return aiObject;
}

 
class IObjectPredicate
{
public:
    virtual bool predicate(world::IObject* object) = 0;    
};

 
class CollisionPredicate : public IObjectPredicate
{
public:
    virtual bool predicate(world::IObject* object) { return object->hasCollisionLod(0); }
};

 
 
 
void getAllChildren(world::IObject* object, std::vector<world::IObject*>& out, IObjectPredicate* filter)
{
    if (!filter || filter->predicate(object))
        out.push_back(object);
    for (world::IObject* child = object->getChild(); child; child = child->getChild())
        getAllChildren(child, out, filter);
}

// getAllChildren with its first level expanded in the caller.
inline void getObjectAndChildren(world::IObject* object, std::vector<world::IObject*>& out, IObjectPredicate* filter)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    if (!filter || filter->predicate(object))
        out.push_back(object);
    for (world::IObject* child = object->getChild(); child; child = child->getChild())
        getAllChildren(child, out, filter);
}

 
 
 
 
 
inline Vec3 difference(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    Vec3 result;
    const Vec3 lhs(a.x, a.y, a.z);
    const Vec3 rhs(b.x, b.y, b.z);
    result.x = lhs.x - rhs.x;
    result.y = lhs.y - rhs.y;
    result.z = lhs.z - rhs.z;
    return result;
}

class RayCastStopPredicate : public world::ObjectPredicator
{
public:
    RayCastStopPredicate(const std::vector<IAIObject*>& ignore, bool seeThroughStops, const Vec3& from)
        : m_ignore(&ignore)
        , m_seeThroughStops(seeThroughStops)
        , m_nearestSeeThroughSq(FLT_MAX)
    /* RECON: unverified */ {
        m_from.x = from.x;
        m_from.y = from.y;
        m_from.z = from.z;
    }

    virtual bool predicate(world::IObject* object)
    {
        IAIObject* const aiObject = getIAIObject(object);
        if (aiObject)
        {
            for (std::vector<IAIObject*>::const_iterator it = m_ignore->begin(); it != m_ignore->end(); ++it)
                if (aiObject == *it)
                    return false;
        }
        m_object = object;
        return true;
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }
    virtual bool predicateSurface(int surface)
    /* RECON: different 33:31689 */ {
        world::Material* const material = static_cast<world::MaterialManager*>(world::materialManager)
            ->getMaterialPtr(static_cast<unsigned int>(surface));                        
        if (!m_seeThroughStops || !material->getIsSeeThrough())                           
            return true;
        const Vec3 delta = difference(m_from, m_object->getAbsolutePosition());
        const float distanceSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (m_nearestSeeThroughSq > distanceSq)
            m_nearestSeeThroughSq = distanceSq;
        return false;
    }

      const std::vector<IAIObject*>* m_ignore;
      bool m_seeThroughStops;
      world::IObject* m_object;           
      float m_nearestSeeThroughSq;
      Vec3 m_from;
};

 
 
 
class SphereExcludeFilter : public world::ObjectPredicator
{
public:
    SphereExcludeFilter(const std::vector<IAIObject*>& ignore, bool flag)
        : m_ignore(&ignore)
        , m_flag(flag)
    /* RECON: unverified */ {
    }

    virtual bool predicate(world::IObject* object)
    {
        IAIObject* const aiObject = getIAIObject(object);
        if (aiObject)
        {
            for (std::vector<IAIObject*>::const_iterator it = m_ignore->begin(); it != m_ignore->end(); ++it)
            {
                if (*it && aiObject == (*it)->getPrimaryObject())
                    return false;
            }
        }
        return true;
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }

      const std::vector<IAIObject*>* m_ignore;
      bool m_flag;
};

 
 
class AIPredWrapper : public world::ObjectPredicator
{
public:
    AIPredWrapper(AIObjectPredicate* filter, bool noAIObject)
        : m_filter(filter)
        , m_noAIObject(noAIObject)
    /* RECON: unverified */ {
    }

    virtual bool predicate(world::IObject* object)
    {
        IAIObject* const aiObject = getIAIObject(object);
        if (!aiObject)
            return m_noAIObject;
        if (!m_filter)
            return true;
        return m_filter->predicate(aiObject);
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }

      AIObjectPredicate* m_filter;
      bool m_noAIObject;
};

 
 
class AISeeingPredWrapper : public world::ObjectPredicator
{
public:
    AISeeingPredWrapper(AIObjectPredicate* filter, bool noAIObject)
        : m_filter(filter)
        , m_noAIObject(noAIObject)
    /* RECON: unverified */ {
    }

    virtual bool predicate(world::IObject* object)
    {
        IAIObject* const aiObject = getIAIObject(object);
        if (!aiObject)
            return m_noAIObject;
        if (!m_filter)
            return true;
        return m_filter->predicate(aiObject);
    }
    virtual unsigned int getFlags() const { return 0x1000000; }
    virtual bool performCulling(world::IObject*) { return true; }
    virtual bool predicateSurface(int surface)
    {
        world::Material* const material = static_cast<world::MaterialManager*>(world::materialManager)
            ->getMaterialPtr(static_cast<unsigned int>(surface));                        
        if (material->getIsSeeThrough())
            return false;
        return true;
    }

      AIObjectPredicate* m_filter;
      bool m_noAIObject;
};

 
 
inline int nextRandom()  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    int seed = static_cast<int>(Rand.m_seed);
    int low = (seed & 0xffff) * 24112;
    int high = (seed >> 16) * 24112 + (low >> 16);
    seed = ((low & 0xffff) - 0x7fffffff) + ((high & 0x7fff) << 16) + (high >> 15);
    if (seed < 0)
        seed += 0x7fffffff;
    low = (seed & 0xffff) * 26143;
    high = (seed >> 16) * 26143 + (low >> 16);
    seed = ((low & 0xffff) - 0x7fffffff) + ((high & 0x7fff) << 16) + (high >> 15);
    if (seed < 0)
        seed += 0x7fffffff;
    Rand.m_seed = static_cast<unsigned int>(seed);
    return seed;
}

inline float randomUnit()  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return static_cast<float>(((nextRandom() >> 7) | 1) + 1) * 5.9604645e-08f;
}

inline float randomRange(float lo, float hi)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return lo + randomUnit() * (hi - lo);
}

inline unsigned int randomIndex(float hi)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return static_cast<unsigned int>(static_cast<long long>(randomRange(0.0f, hi) + 0.5f));
}

 
 
inline Vec3 transformPoint(const Vec3& p, const Mat4& m)
/* RECON: unverified */ {
    Vec3 out;
    out.x = p.x * m.m[0] + p.y * m.m[4] + p.z * m.m[8] + m.m[12];
    out.y = p.x * m.m[1] + p.y * m.m[5] + p.z * m.m[9] + m.m[13];
    out.z = p.x * m.m[2] + p.y * m.m[6] + p.z * m.m[10] + m.m[14];
    return out;
}

inline void setVector(float* v, float x, float y, float z)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

// The same transformation with all three coordinates computed before the first is stored.
inline void transformTo(Vec3& out, const Vec3& p, const Mat4& m)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    setVector(&out.x,
              m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12],
              m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
              m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]);
}

inline Vec3 transformed(const Vec3& p, const Mat4& m)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    Vec3 out;
    transformTo(out, p, m);
    return out;
}

inline Vec3 edgeVector(const Vec3& to, const Vec3& from)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return Vec3(to.x - from.x, to.y - from.y, to.z - from.z);
}

inline void assignVector(Vec3& to, const Vec3& from)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    setVector(&to.x, from.x, from.y, from.z);
}

inline void setRow(float* row, float x, float y, float z, float w)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

// A matrix copy made row by row; the rows are cleared before they are set.
class RowMatrix  // [CHOSEN, not recovered] file-local helper class, name chosen
{
public:
    RowMatrix(const Mat4& source)
    /* RECON: unverified */ {
        setRow(&m_rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]);
        setRow(&m_rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]);
        setRow(&m_rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]);
        setRow(&m_rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]);
    }

    Mat4& matrix() /* RECON: unverified */ { return reinterpret_cast<Mat4&>(*this); }

private:
    Vec4 m_rows[4];
};

struct MeshFace  // [CHOSEN, not recovered] file-local helper struct, name chosen
{
    unsigned short a, b, c;
    unsigned short material;
};


void appendBoxTopology(IAIObjectEnvironment::Mesh& mesh)
/* RECON: unverified */ {
    static const int edges[18][2] = {
        {0, 1}, {0, 2}, {0, 4}, {0, 6}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {2, 3},
        {2, 6}, {2, 7}, {3, 5}, {3, 7}, {4, 5}, {4, 6}, {4, 7}, {5, 7}, {6, 7}
    };
    static const triple<int, int, int> faces[] = {
        {12, 10, 8}, {10, 17, 9}, {9, 3, 1}, {3, 14, 2}, {2, 6, 0}, {13, 7, 6},
        {17, 15, 14}, {15, 16, 13}, {16, 12, 11}, {11, 5, 7}, {8, 4, 5}, {4, 1, 0}
    };
    mesh.edges.reserve(18);
    for (unsigned int i = 0; i < 18; ++i)
        mesh.edges.push_back(std::make_pair(edges[i][0], edges[i][1]));
    for (unsigned int i = 0; i < 12; ++i)
        mesh.faces.push_back(make_triple(faces[i].first, faces[i].second, faces[i].third));
}

}  

static int stub_11(int*) /* RECON: stub 33:46919 */ { int a[40]; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; }  
BFObjectEnvironment::BFObjectEnvironment()
{
    m_byte28 = 0;                                 
    m_lastSevereDamageTime = 0.0;                 
}

BFObjectEnvironment::~BFObjectEnvironment()
{
}

 
 
void BFObjectEnvironment::getWorldPlayerOccupiedObjects(std::vector<IAIObject*>& out, AIObjectPredicate* filter) const  // [CHOSEN, not recovered] position for registers, parameter names from header
/* RECON: different 33:16369 */ {
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();  // [CHOSEN, not recovered] local name follows sibling
    std::set<IAIObject*> primaries;  // [CHOSEN, not recovered] retained descriptive set name
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)  // [CHOSEN, not recovered] iterator spelling follows sibling
    {
        world::IPlayer* const player = *it;  // [CHOSEN, not recovered] local name and constness retained
        if (!player || !player->getIsAlive() || player->getIsManDown() || !player->getVehicle())  // [CHOSEN, not recovered] combined guard follows sibling
            continue;  // [CHOSEN, not recovered] early continue follows sibling

        IAIObject* aiObject = static_cast<IAIObject*>(player->getVehicle()->getAIComponent());  // [CHOSEN, not recovered] local name and cast follow sibling
        if (!aiObject)  // [CHOSEN, not recovered] fallback nesting follows sibling
        {
            const unsigned int classId = (*it)->getVehicle()->getTemplate()->getClassID();  // [CHOSEN, not recovered] retained named class identifier
            if (classId == world::CID_LadderContainerTemplate)  // [CHOSEN, not recovered] comparison uses retained local
            {
                world::IObject* const occupying =  // [CHOSEN, not recovered] local name and constness retained
                    static_cast<world::PlayerControlObject*>((*it)->getVehicle())->getOccupingObject();  // [CHOSEN, not recovered] cast spelling follows sibling
                if (occupying)  // [CHOSEN, not recovered] null check uses named local
                    aiObject = static_cast<IAIObject*>(occupying->getAIComponent());  // [CHOSEN, not recovered] cast spelling follows sibling
            }
            else if ((*it)->getVehicle()->getTemplate()->getClassID() == world::CID_ParachuteTemplate)  // [CHOSEN, not recovered] branch form follows sibling
            {
                world::IPlayerControlObject* const control = static_cast<world::IPlayerControlObject*>(  // [CHOSEN, not recovered] local name and constness retained
                    (*it)->getVehicle()->queryInterface(world::IID_IPlayerControlObject));  // [CHOSEN, not recovered] interface result kept in local
                BF_ASSERT(control);  // [CHOSEN, not recovered] removed diagnostic, text guessed
                aiObject = static_cast<IAIObject*>(control->getOccupingObject()->getAIComponent());  // [CHOSEN, not recovered] cast spelling follows sibling
            }
            else if ((*it)->getVehicle()->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate  // [CHOSEN, not recovered] combined comparison follows sibling
                     || (*it)->getVehicle()->getTemplate()->getClassID()  // [CHOSEN, not recovered] combined comparison follows sibling
                            == world::CID_GrapplingHookRopeContainerTemplate)  // [CHOSEN, not recovered] shared branch follows sibling
            {
                world::IObject* const occupying =  // [CHOSEN, not recovered] local name and constness retained
                    static_cast<world::PlayerControlObject*>((*it)->getVehicle())->getOccupingObject();  // [CHOSEN, not recovered] cast spelling follows sibling
                if (occupying)  // [CHOSEN, not recovered] null check uses named local
                    aiObject = static_cast<IAIObject*>(occupying->getAIComponent());  // [CHOSEN, not recovered] cast spelling follows sibling
            }
            if (!aiObject)  // [CHOSEN, not recovered] guard placement follows sibling
                continue;  // [CHOSEN, not recovered] early continue follows sibling
        }

        if (aiObject->isPrimary())  // [CHOSEN, not recovered] retained primary branch nesting
        {
            if (filter)  // [CHOSEN, not recovered] filter nesting follows sibling
            {
                if (filter->predicate(aiObject))  // [CHOSEN, not recovered] predicate nesting follows sibling
                    out.push_back(aiObject);  // [CHOSEN, not recovered] separate append follows sibling
            }
            else  // [CHOSEN, not recovered] separate unfiltered branch follows sibling
            {
                out.push_back(aiObject);  // [CHOSEN, not recovered] separate append follows sibling
            }
        }
        else  // [CHOSEN, not recovered] retained nonprimary branch nesting
        {
            primaries.insert(aiObject->getPrimaryObject());  // [CHOSEN, not recovered] retained direct insertion expression
        }
    }

    for (std::set<IAIObject*>::const_iterator it = primaries.begin(); it != primaries.end(); ++it)  // [CHOSEN, not recovered] iterator name and form retained
    {
        IAIObject* const primary = *it;  // [CHOSEN, not recovered] local name and constness retained
        if (!primary->getUnit()->isOccupied())  // [CHOSEN, not recovered] nested test matches branch direction
        {
            if (filter)  // [CHOSEN, not recovered] filter nesting follows sibling
            {
                if (filter->predicate(primary))  // [CHOSEN, not recovered] predicate nesting follows sibling
                    out.push_back(primary);  // [CHOSEN, not recovered] separate append follows sibling
            }
            else  // [CHOSEN, not recovered] separate unfiltered branch follows sibling
            {
                out.push_back(primary);  // [CHOSEN, not recovered] separate append follows sibling
            }
        }
    }
}

void BFObjectEnvironment::getWorldFrustumObjects(std::vector<IAIObject*>& out, const Frustum& frustum, AIObjectPredicate* filter) const
{
    m_senseObjects.resize(0);
    AIPredWrapper wrapper(filter, false);
    world::objectManager->getObjectsFromGrid(frustum, m_senseObjects, &wrapper, true, 0.0f, 0.0f);    
    pushAIObjects(out, m_senseObjects);
}

 
void BFObjectEnvironment::getWorldSphereObjects(std::vector<IAIObject*>& out, const Vec3& centre, float radius, AIObjectPredicate* filter) const
{
    m_senseObjects.resize(0);
    AIPredWrapper wrapper(filter, false);
    world::objectManager->getObjectsFromGrid(centre, radius, m_senseObjects, &wrapper);
    pushAIObjects(out, m_senseObjects);
}

 
 
void BFObjectEnvironment::getAllWorldObjects(std::vector<IAIObject*>& out, AIObjectPredicate* filter) const
{
    m_senseObjects.resize(0);
    AIPredWrapper wrapper(filter, false);
    world::objectManager->getObjectsFromGrid(m_senseObjects, &wrapper);
    pushAIObjects(out, m_senseObjects);
}

 
void BFObjectEnvironment::getWorldPlayerIds(std::vector<int>& out) const
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
        out.push_back((*it)->getId());
}

 
void BFObjectEnvironment::getWorldPlayerOccupiedObjectsWithIds(std::vector<std::pair<int, IAIObject*> >& out, AIObjectPredicate* filter) const
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();

    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* player = *it;

        if (!player || !player->getIsAlive() || player->getIsManDown() || !player->getVehicle())
            continue;

        IAIObject* aiObject = static_cast<IAIObject*>(player->getVehicle()->getAIComponent());

        if (!aiObject)
        {
            if ((*it)->getVehicle()->getTemplate()->getClassID() == world::CID_LadderContainerTemplate)
            {
                world::IObject* occupying =
                    static_cast<world::PlayerControlObject*>(player->getVehicle())->getOccupingObject();
                if (occupying)
                    aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
            }
            else if ((*it)->getVehicle()->getTemplate()->getClassID() == world::CID_ParachuteTemplate)
            {
                world::IPlayerControlObject* control = static_cast<world::IPlayerControlObject*>(
                    player->getVehicle()->queryInterface(world::IID_IPlayerControlObject));
                aiObject = static_cast<IAIObject*>(control->getOccupingObject()->getAIComponent());
            }
            else if ((*it)->getVehicle()->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate ||
                     (*it)->getVehicle()->getTemplate()->getClassID() == world::CID_GrapplingHookRopeContainerTemplate)
            {
                world::IObject* occupying =
                    static_cast<world::PlayerControlObject*>(player->getVehicle())->getOccupingObject();
                if (occupying)
                    aiObject = static_cast<IAIObject*>(occupying->getAIComponent());
            }

            if (!aiObject)
                continue;
        }

        if (filter)
        {
            if (filter->predicate(aiObject))
                out.push_back(std::make_pair((*it)->getId(), aiObject));
        }
        else
        {
            out.push_back(std::make_pair((*it)->getId(), aiObject));
        }
    }
}

 
void BFObjectEnvironment::getAllDestroyableObjects(std::vector<DestroyableObject>& out) const  // [CHOSEN, not recovered] placement for template order, parameter name retained
{
    DestroyableObjectsPredicate predicate;  // [CHOSEN, not recovered] predicate local name retained
    world::objectManager->getObjectsFromGrid(m_senseObjects, &predicate);  // [CHOSEN, not recovered] direct mutable member follows sibling
    for (std::vector<world::IObject*>::const_iterator it = m_senseObjects.begin(); it != m_senseObjects.end(); ++it)  // [CHOSEN, not recovered] iterator spelling follows sibling
    {
        world::IObject* const object = *it;  // [CHOSEN, not recovered] retain object across both calls
        world::DestroyableObjectTemplate* const objectTemplate =  // [CHOSEN, not recovered] template name and constness retained
            static_cast<world::DestroyableObjectTemplate*>(static_cast<world::IObjectTemplate*>(  // [CHOSEN, not recovered] cast spelling follows predicate
                object->getTemplate()->queryInterface(world::IID_IObjectTemplate)));  // [CHOSEN, not recovered] query through named object

        DestroyableObject entry;  // [CHOSEN, not recovered] local name and constructor form
        entry.initiallyWalkable = objectTemplate->initiallyWalkable;  // [CHOSEN, not recovered] direct assignment through named template
        setVector(entry.min, objectTemplate->minCorner[0], objectTemplate->minCorner[1], objectTemplate->minCorner[2]);  // [CHOSEN, not recovered] file helper for array stores
        setVector(entry.max, objectTemplate->maxCorner[0], objectTemplate->maxCorner[1], objectTemplate->maxCorner[2]);  // [CHOSEN, not recovered] file helper for array stores
        entry.setTransform(object->getAbsoluteTransformation());  // [CHOSEN, not recovered] chosen row copy for matrix
        out.push_back(entry);  // [CHOSEN, not recovered] named entry passed to append
    }
}

 
 
 
 
 
 
bool BFObjectEnvironment::collideLineWithWorld(const Vec3& from, const Vec3& to, const std::vector<IAIObject*>& ignore, bool a, float b, bool c, bool& hit)
/* RECON: different 33:49699 */ {
    const Vec3 direction(to.x - from.x, to.y - from.y, to.z - from.z);
    Vec3 terrainNormal;
    Vec3 terrainHit(0.0f, 0.0f, 0.0f);
    terrainNormal.x = 0.0f;
    terrainNormal.y = 0.0f;
    terrainNormal.z = 0.0f;
    float distance;
    if (static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain)
            ->intersectTerrain(from, to, terrainHit, distance, terrainNormal))            
        return true;
    return collideLineWithObjects(from, to, ignore, a, b, c, hit) != 0;                   
}

 
bool BFObjectEnvironment::getMaxHeight(const Vec3& from, const Vec3& to, AIObjectPredicate* filter, float& height)
{
    Vec3 hitPoint;
    Vec3 normal;
    AIPredWrapper wrapper(filter, true);
    world::IObject* hitObject;
    int hitPart;
    float distance;
    if (world::objectManager->intersectLine(hitObject, hitPoint, normal, hitPart, from,
                                            Vec3(to.x - from.x, to.y - from.y, to.z - from.z),
                                            filter ? &wrapper : 0, true, false, false, true, 0))
    {
        height = hitPoint.y;
        return true;
    }
    if (static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain)
            ->intersectTerrain(from, to, hitPoint, distance, normal))
    {
        height = hitPoint.y;
        return true;
    }
    return false;
}

 
bool BFObjectEnvironment::collideLineWithWorld(const Vec3& from, const Vec3& to, AIObjectPredicate* filter, Vec3* hit)
/* RECON: different 33:30179 */ {
    const Vec3 delta(to.x - from.x, to.y - from.y, to.z - from.z);
    Vec3 normal;
    Vec3 localHit;
    localHit.x = 0.0f;
    localHit.y = 0.0f;
    localHit.z = 0.0f;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 0.0f;
    Vec3& hitPoint = hit ? *hit : localHit;
    AISeeingPredWrapper wrapper(filter, true);
    const Vec3 direction(delta.x, delta.y, delta.z);
    world::IObject* hitObject;
    int hitPart;
    if (world::objectManager->intersectLine(hitObject, hitPoint, normal, hitPart, from, direction,
                                            filter ? &wrapper : 0, true, false, false, true, 0))    
        return true;
    float distance;
    return static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain)
               ->intersectTerrain(from, to, hitPoint, distance, normal) != 0;             
}

 
 
bool BFObjectEnvironment::collideLineWithObjects(const Vec3& from, const Vec3& to, const std::vector<IAIObject*>& ignore, bool useSpheres, float sphereRadius, bool seeThroughStops, bool& hitBeyondSeeThrough)
/* RECON: different 33:34529 */ {
    Vec3 hitPoint;
    hitPoint.x = 0.0f;
    hitPoint.y = 0.0f;
    hitPoint.z = 0.0f;
    Vec3 unused;                                    
    unused.x = 0.0f;
    unused.y = 0.0f;
    unused.z = 0.0f;
    (void)unused;
    Vec3 hitNormal;
    hitNormal.x = 0.0f;
    hitNormal.y = 0.0f;
    hitNormal.z = 0.0f;
    RayCastStopPredicate stop(ignore, seeThroughStops, from);
    world::IObject* hitObject;
    int hitPart;
    bool result;
    if (!useSpheres)
    {
        const Vec3 direction(to.x - from.x, to.y - from.y, to.z - from.z);
        result = world::objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, from,
                                                     direction, &stop, true, false, false, true, 0);    
    }
    else
    {
        const Vec3 direction(to.x - from.x, to.y - from.y, to.z - from.z);
        SphereExcludeFilter exclude(ignore, seeThroughStops);
        result = world::objectManager->intersectLineWithSpheres(hitObject, hitPoint, hitNormal, hitPart,
                                                                from, direction, &exclude, &stop,
                                                                sphereRadius);               
    }
    const Vec3 d = difference(hitPoint, from);
    hitBeyondSeeThrough = d.x * d.x + d.y * d.y + d.z * d.z > stop.m_nearestSeeThroughSq;
    return result;
}

 
 
bool BFObjectEnvironment::hasIndirectLineOfFire(IWeapon* weapon, const Vec3& from, const Vec3& to, const std::vector<IAIObject*>& ignore)
/* RECON: different 33:16925 */ {
    static Vec3 zero( 0.0f, 0.0f, 0.0f );
    (void)zero;
    const float gravity = static_cast<IAIPhysics*>(CommonSingletonServer::m_iaiPhysics)->getGravity();    
    Vec3 predictedTarget(0.0f, 0.0f, 0.0f);
    Vec3 velocity(0.0f, 0.0f, 0.0f);
    Vec3 apex(0.0f, 0.0f, 0.0f);
    const Vec3& weaponPosition = weapon->getPosition();                                   
    Vec3 delta(to.x - from.x, to.y - from.y, to.z - from.z);
    const float scaledGravity = weapon->getGravityModifier() * gravity;                   
    const float drag = weapon->getDrag();                                                 
    const float exitVelocity = weapon->getExitVelocity();                                 
    if (!static_cast<IAimerHelper*>(CommonSingletonServer::m_iAimerHelper)->unimplementedAimerSlot2(
            &exitVelocity, &drag, &scaledGravity, &delta, &weaponPosition, &predictedTarget, &velocity, &apex))
        return false;
    bool hit;
    const bool blocked = collideLineWithWorld(from, apex, ignore, false, 0.0f, false, hit);
    bool result = false;
    if (blocked != true)
    {
        if (!collideLineWithWorld(apex, to, ignore, false, 0.0f, false, hit))
            result = true;
    }
    return result;
}

 
void BFObjectEnvironment::pickRandomSensePosition(Vec3& position, Vec3& localPosition, Vec3 hint, IAIObject* object)
{
    world::IObject* const root = object->getObject();                                     
    m_senseObjects.resize(0);

    CollisionPredicate collision;
    getObjectAndChildren(root, m_senseObjects, &collision);

    if (!m_senseObjects.empty() == true)
    {
        RowMatrix rootInverse(root->getAbsoluteTransformation());
        rootInverse.matrix().setInverse(RowMatrix(rootInverse.matrix()).matrix());

        world::ICollisionMesh* mesh = 0;
        world::IObject* chosen = 0;
        while (!mesh)
        {
            if (m_senseObjects.size() > 1)
            {
                chosen = m_senseObjects[randomIndex(static_cast<float>(m_senseObjects.size()) - 1.0f)];
                if (chosen->hasCollisionLod(0) == true)
                    mesh = static_cast<world::ICollisionMesh*>(world::object_detail::LayoutAccess::collisionMesh(chosen));
            }
            else
            {
                chosen = m_senseObjects[0];
                if (chosen->hasCollisionLod(0) == true)
                    mesh = static_cast<world::ICollisionMesh*>(world::object_detail::LayoutAccess::collisionMesh(chosen));
                break;
            }
        }
        BF_ASSERT(mesh);  // [CHOSEN, not recovered] compiled-out check guessed

        const unsigned int faceCount = static_cast<unsigned int>(mesh->getFaceCount(0));
        const unsigned int vertexCount = mesh->getVertexCount(0);
        if (faceCount)
        {
            const unsigned int face = randomIndex(static_cast<float>(faceCount) - 1.0f);
            float u = randomUnit();
            float v = randomUnit();
            if (u + v > 1.0f)
            {
                u = 1.0f - u;
                v = 1.0f - v;
            }
            const MeshFace* const faces = static_cast<const MeshFace*>(mesh->getFaceVector(0));
            const Vec3* const vertices = static_cast<const Vec3*>(mesh->getVertexVector(0));
            const Vec3 edge1 = edgeVector(vertices[faces[face].b], vertices[faces[face].a]);
            const Vec3 edge2 = edgeVector(vertices[faces[face].c], vertices[faces[face].a]);
            assignVector(localPosition, vertices[faces[face].a].plus(edge1.scaledBy(u)).plus(edge2.scaledBy(v)));
            assignVector(position, transformed(localPosition, chosen->getAbsoluteTransformation()));
            transformTo(localPosition, position, rootInverse.matrix());
            return;
        }
        if (vertexCount)
        {
            const unsigned int vertex = randomIndex(static_cast<float>(vertexCount - 1));
            assignVector(localPosition, static_cast<const Vec3*>(mesh->getVertexVector(0))[vertex]);
            assignVector(position, transformed(localPosition, chosen->getAbsoluteTransformation()));
            transformTo(localPosition, position, rootInverse.matrix());
            return;
        }
    }

    // Nothing to aim at: the position of the object itself.
    object->getBoundingRadius();
    assignVector(localPosition, Vec3(0.0f, 0.0f, 0.0f));
    assignVector(position, object->getPosition());
}

 
bool BFObjectEnvironment::pickSoldierRandomSensePosition(Vec3& position, Vec3& localPosition, IAIObject* object, unsigned int& part)
/* RECON: different 33:31905 */ {
    if (!object->getObject() || !object || !object->isOfType(ITSoldier))                  
        return false;
    world::IObject* const soldier = object->getObject();
    if (!const_cast<world::IObjectTemplate*>(soldier->getTemplate())
             ->queryImplementation(world::CID_SoldierTemplate))                           
        return false;

    world::ICameraObject* const camera =
        static_cast<world::Soldier*>(soldier)->getCameras()->begin()->second;             
    world::IObject* cameraObject = 0;
    if (camera)
        cameraObject = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
    position = cameraObject->getAbsolutePosition();                                       
    localPosition = cameraObject->getRelativePosition();                                  
    return true;
}

 
bool BFObjectEnvironment::getSoldierSensePosition(Vec3& position, Vec3& localPosition, IAIObject* object, unsigned int part)
/* RECON: different 33:29960 */ {
    if (!object->getObject())
        return false;
    if (!object || !object->isOfType(ITSoldier))
        return false;

    world::IObject* const soldier = object->getObject();
    if (const_cast<world::IObjectTemplate*>(soldier->getTemplate())
            ->queryImplementation(world::CID_SoldierTemplate))
    {
        world::ICameraObject* const camera =
            static_cast<world::Soldier*>(soldier)->getCameras()->begin()->second;
        world::IObject* cameraObject = 0;
        if (camera)
            cameraObject = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
        Vec3 absolutePosition(cameraObject->getAbsolutePosition());
        position = absolutePosition;
        Vec3 relativePosition(cameraObject->getRelativePosition());
        localPosition = relativePosition;
        return true;
    }
    return false;
}

 
 
 
int BFObjectEnvironment::getHeightAndNormalForObject(IAIObject* object, const Vec3& position, float& height, Vec3& normal, float& slope)
/* RECON: different 33:64422 */ {
    const float radius = object->getPhysical()->getSmallestRadius();
    slope = radius;
    const Vec3& currentPosition = object->getPosition();
    const Vec3 objectPosition(currentPosition.x, currentPosition.y, currentPosition.z);
    object->isOfType(ITSoldier);                                                          
    const Vec3 probeFrom(position.x, radius + objectPosition.y, position.z);
    const Vec3 probeDelta(0.0f, radius * -2.0f, 0.0f);
    Vec3 hitPoint;
    Vec3 terrainNormal;
    unsigned char material;
    height = static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain)
                 ->getHeightAndNormal(position.x, position.z, terrainNormal, material);    
    normal = terrainNormal;
    return 0;
}

 
 
 
 
IAIObject* BFObjectEnvironment::getLocalPlayerObject() const
/* RECON: different 33:50441 */ {
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();           
    if (!player)
        return 0;
    world::IObject* const vehicle = player->getVehicle();                                 
    if (!vehicle)
        return 0;
    return static_cast<IAIObject*>(vehicle->getAIComponent());
}

 
 
 
bool BFObjectEnvironment::getLocalPlayerPosition(Vec3& position) const
/* RECON: different 33:32547 */ {
    if (!world::playerManager)
        return false;
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    if (!player)
        return false;
    world::ICameraObject* const camera = player->getCamera();                             
    if (!camera)
        return false;
    world::IObject* const object = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
    const Mat4& transform = object->getAbsoluteTransformation();
    position.x = transform.m[12];
    position.y = transform.m[13];
    position.z = transform.m[14];
    return true;
}

 
 
 
bool BFObjectEnvironment::getLocalPlayerCameraTransformation(Mat4& transform) const
/* RECON: different 33:46026 */ {
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    if (!player)
        return false;
    world::ICameraObject* const camera = player->getCamera();
    if (!camera)
        return false;
    world::IObject* const object = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
    transform = object->getAbsoluteTransformation();
    return true;
}

 
 
 
int BFObjectEnvironment::getLocalPlayerId() const
{
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    return player ? player->getId() : 0;
}

 
 
 
 
 
 
 
 
const std::vector<int>& BFObjectEnvironment::getActivePlayerIds() const
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();       
    m_activePlayerIds.resize(0);
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        if (!(*it)->getIsAIPlayer() && (*it)->getIsConnected())                           
            m_activePlayerIds.push_back((*it)->getId());
    }
    return m_activePlayerIds;
}

 
 
 
 
 
bool BFObjectEnvironment::isValidPlayerId(int id) const
{
    return world::playerManager->getPlayerFromId(id) != 0;
}

 
 
int BFObjectEnvironment::getNextPlayerId(int id) const
/* RECON: different 33:62900 */ {
    world::IPlayer* player = world::playerManager->getNextPlayerFromId(id);
    world::IPlayer* const first = player;
    if (player)
    {
        do
        {
            if (!player->getIsAIPlayer() && player->getIsConnected())
                return player->getId();
            player = world::playerManager->getNextPlayerFromId(id);
        } while (player != first);
    }
    return -1;
}

 
 
 
 
IAIObject* BFObjectEnvironment::getObjectFromName(const std::string& name)
{
    world::IObject* const object = world::objectManager->getObjectFromNameHash(name);
    return object ? static_cast<IAIObject*>(object->getAIComponent()) : 0;
}

 
bool BFObjectEnvironment::getAllStaticCollisionMeshes(std::list<MeshAndBoundingBox>& meshes, std::list<WaterMesh>& water, std::map<const IAIObject*, DestroyableAddOnMesh>& addOns, std::list<MeshAndBoundingBox>& more, std::pair<Vec2, Vec2>& bounds, unsigned char team) const
/* RECON: different 33:62113 */ {
    IAITerrain* const terrain = static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain);
    const float minX = static_cast<float>(terrain->getPrimaryWorldMinX());
    const float minZ = static_cast<float>(terrain->getPrimaryWorldMinZ());
    const Vec2 min(minX, minZ);
    const float maxX = static_cast<float>(terrain->getPrimaryWorldMaxX());
    const float maxZ = static_cast<float>(terrain->getPrimaryWorldMaxZ());
    return getAllStaticCollisionMeshesWithinBoundary(min, Vec2(maxX, maxZ), meshes, water, addOns, more, bounds, team);
}

 
void BFObjectEnvironment::getVehicleSpawnerPositions(std::vector<Vec3>& out, unsigned char  ) const
/* RECON: different 33:60610 */ {
    const std::map<unsigned int, world::IObject*> objects = world::objectManager->getAllObjectsFromGrid();
    for (std::map<unsigned int, world::IObject*>::const_iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* const object = it->second;
        if (object->getNotInAI() || object->getTemplate()->getClassID() != world::CID_ObjectSpawnerTemplate)
            continue;
        const world::ObjectSpawnerTemplate* const spawner =
            static_cast<const world::ObjectSpawnerTemplate*>(object->getTemplate());
        for (unsigned int slot = 0; slot <= 2; ++slot)
        {
            const std::string name = spawner->getObjectTemplate(slot);
            world::IObjectTemplate* const objectTemplate = world::objectTemplateManager->getTemplate(name);
            if (!objectTemplate)
                break;
            world::SimpleObjectTemplate* const simple = static_cast<world::SimpleObjectTemplate*>(
                objectTemplate->queryImplementation(world::CID_SimpleObjectTemplate));
            if (!simple)
                continue;
            const std::string aiName = simple->m_aiTemplate;
            if (aiName.empty())
                continue;
            AITemplate* const aiTemplate = AITemplateManager::m_instance->getTemplate(aiName);
            if (aiTemplate)
            {
                if (aiTemplate->m_types & 4)
                    break;
                if (aiTemplate->isMobile())
                    out.push_back(object->getAbsolutePosition());
            }
        }
    }
}

 
 
bool BFObjectEnvironment::getAllStaticCollisionMeshesWithinBoundary(const Vec2& min, const Vec2& max, std::list<MeshAndBoundingBox>& meshes, std::list<WaterMesh>& water, std::map<const IAIObject*, DestroyableAddOnMesh>& addOns, std::list<MeshAndBoundingBox>& more, std::pair<Vec2, Vec2>& bounds, unsigned char team) const
/* RECON: different 33:67161 */ {
     
    (void)team;
    std::vector<world::IObject*> objects;
    NoMobilePredicate noMobile;
    ObjectSpawnerPredicate spawners;
    Vec3 boxMin(0.0f, 0.0f, 0.0f), boxMax(0.0f, 0.0f, 0.0f);
    vec2ToVec3XZ(min, boxMin);
    vec2ToVec3XZ(max, boxMax);
    world::objectManager->getObjectsInBoxFromGrid(boxMin, boxMax, objects, &noMobile);
    world::objectManager->getObjectsInBoxFromGrid(boxMin, boxMax, objects, &spawners);
    std::pair<Vec2, Vec2> combatBounds;
    createBoundingBoxFromCombatAreas(combatBounds);
    std::memcpy(&bounds, &combatBounds, sizeof(bounds));  // [CHOSEN, not recovered] plain copy; original spelling not proven

    for (std::vector<world::IObject*>::const_iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* object = *it;
        BF_ASSERT(object);  // [CHOSEN, not recovered] assertion condition guessed
        world::IObjectTemplate* const objectTemplate = static_cast<world::IObjectTemplate*>(
            object->getTemplate()->queryInterface(world::IID_IObjectTemplate));
        if (!objectTemplate)
            continue;
        const std::string& name = objectTemplate->getName();
        objectTemplate->getClassID();  
        if (object->getNotInAI())
            continue;
        if (object->getTemplate()->getClassID() == world::CID_ObjectSpawnerTemplate)
        {
            const world::ObjectSpawnerTemplate* const spawner =
                static_cast<const world::ObjectSpawnerTemplate*>(object->getTemplate());
            bool valid[3] = {false, false, false};
            Mesh slotMeshes[3];
            bool rejected = false;
            world::IObject* const spawnerObject = object;
            for (unsigned int slot = 0; slot <= 2; ++slot)
            {
                std::string templateName = spawner->getObjectTemplate(slot);
                world::IObjectTemplate* const spawnedTemplate = world::objectTemplateManager->getTemplate(templateName);
                if (spawnedTemplate)
                {
                    object = gameLogic->spawnObject(spawnedTemplate, Vec3::getZero(), Vec3::getZero(), 0);
                    BF_ASSERT(object);  // [CHOSEN, not recovered] assertion condition guessed
                    if (object->queryInterface(world::IID_IPlayerControlObject))
                    {
                        world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(
                            world::object_detail::LayoutAccess::physicsNode(object));
                        if (node && node->getIsMobile())
                        {
                            game->destroyObject(object);
                            rejected = true;
                            break;
                        }
                    }
                    world::IObjectTemplate* const spawnedObjectTemplate = static_cast<world::IObjectTemplate*>(
                        object->getTemplate()->queryInterface(world::IID_IObjectTemplate));
                    if (spawnedObjectTemplate->getClassID() == world::CID_DestroyableObjectTemplate
                        && static_cast<world::DestroyableObjectTemplate*>(spawnedObjectTemplate)->usedByAi)
                    {
                        game->destroyObject(object);
                        rejected = true;
                        break;
                    }
                    const Mat4& transform = spawnerObject->getAbsoluteTransformation();
                    if (!object->hasCollisionLod(3))
                    {
                        game->destroyObject(object);
                        continue;
                    }
                    world::ICollisionMesh* const collision = static_cast<world::ICollisionMesh*>(
                        world::object_detail::LayoutAccess::collisionMesh(object));
                    const LocalBoundingBox* const box = collision->getBoundingBox(3);
                    createBoundingBoxFromLocalCoordinates(box->m_min, box->m_max, transform, slotMeshes[slot]);
                    game->destroyObject(object);
                    valid[slot] = true;
                }
            }
            if (rejected || (!valid[0] && !valid[1] && !valid[2]))
                continue;
            meshes.push_back(MeshAndBoundingBox(name));
            MeshAndBoundingBox& entry = meshes.back();
            entry.object = 0;
            Vec3 low(100000.0f, 100000.0f, 100000.0f);
            Vec3 high(-100000.0f, -100000.0f, -100000.0f);
            for (unsigned int slot = 0; slot <= 2; ++slot)
            {
                if (!valid[slot])
                    continue;
                for (unsigned int i = 0; i < slotMeshes[slot].vertices.size(); ++i)
                {
                    if (low.x > slotMeshes[slot].vertices[i].x) low.x = slotMeshes[slot].vertices[i].x;
                    if (low.y > slotMeshes[slot].vertices[i].y) low.y = slotMeshes[slot].vertices[i].y;
                    if (low.z > slotMeshes[slot].vertices[i].z) low.z = slotMeshes[slot].vertices[i].z;
                    if (slotMeshes[slot].vertices[i].x > high.x) high.x = slotMeshes[slot].vertices[i].x;
                    if (slotMeshes[slot].vertices[i].y > high.y) high.y = slotMeshes[slot].vertices[i].y;
                    if (slotMeshes[slot].vertices[i].z > high.z) high.z = slotMeshes[slot].vertices[i].z;
                }
            }
            createBoundingBoxFromWorldCoordinates(low, high, entry.boundingBox);
            createBoundingBoxFromWorldCoordinates(low, high, entry.mesh);
        }
        else
        {
            if (hasOnlyInfantryCollMesh(object) || !objectOverlapsCombatAreas(object, bounds))
                continue;
            const Mat4& transform = object->getAbsoluteTransformation();
            world::ICollisionMesh* collision;
            if (object->hasCollisionLod(3) != true)
            {
                if (object->hasCollisionLod(0))
                {
                    collision = static_cast<world::ICollisionMesh*>(
                        world::object_detail::LayoutAccess::collisionMesh(object));
                    std::vector<std::pair<std::string, unsigned int> >* const materials = objectTemplate->getMaterialVector();
                    const int count = static_cast<int>(materials->size());
                    bool hasWater = false;
                    for (int i = 0; i < count; ++i)  // [CHOSEN, not recovered] loop without break, form unconfirmed
                    {
                        const unsigned int materialId = (*materials)[i].second;
                        world::Material* const material = static_cast<world::MaterialManager*>(world::materialManager)
                            ->getMaterialPtr(materialId);
                        if (material->getHasWaterPhysics() == true)
                            hasWater = true;
                    }
                    if (hasWater == true)
                    {
                        WaterMesh entry;
                        createMeshFromObject(collision, 0, transform, entry.mesh);
                        water.push_back(entry);
                    }
                }
            }
            else
            {
                collision = static_cast<world::ICollisionMesh*>(
                    world::object_detail::LayoutAccess::collisionMesh(object));
                if (objectTemplate->getClassID() == world::CID_DestroyableObjectTemplate)
                {
                    world::DestroyableObjectTemplate* const destroyable =
                        static_cast<world::DestroyableObjectTemplate*>(objectTemplate);
                    if (destroyable->usedByAi)
                    {
                        DestroyableAddOnMesh entry;
                        entry.name = object->getTemplate()->getName();
                        entry.initiallyWalkable = destroyable->initiallyWalkable;
                        const Vec3& minCorner = *reinterpret_cast<const Vec3*>(destroyable->minCorner);
                        const Vec3& maxCorner = *reinterpret_cast<const Vec3*>(destroyable->maxCorner);
                        createBoundingBoxFromLocalCoordinates(minCorner, maxCorner, transform, entry.mesh);
                        const IAIObject* const aiObject = static_cast<IAIObject*>(object->getAIComponent());
                        addOns.insert(std::make_pair(aiObject, entry));
                    }
                    if (!destroyable->initiallyWalkable)
                        continue;
                }
                BF_ASSERT(collision);  // [CHOSEN, not recovered] assertion condition guessed
                const bool ladder = objectTemplate->getClassID() == world::CID_LadderTemplate;
                if (ladder)
                    more.push_back(MeshAndBoundingBox(name));
                else
                    meshes.push_back(MeshAndBoundingBox(name));
                MeshAndBoundingBox& entry = ladder ? more.back() : meshes.back();
                entry.object = static_cast<IAIObject*>(object->getAIComponent());
                createMeshFromObject(collision, 3, transform, entry.mesh);
                const LocalBoundingBox* const box = collision->getBoundingBox(3);
                const Vec3& minCorner = box->m_min;
                const Vec3& maxCorner = box->m_max;
                createBoundingBoxFromLocalCoordinates(minCorner, maxCorner, transform, entry.boundingBox);
            }
  
        }
    }
    bounds.first.x -= 3.0f;
    bounds.first.y -= 3.0f;
    bounds.second.x += 3.0f;
    bounds.second.y += 3.0f;
    return true;
}

void BFObjectEnvironment::getTargetObjects(std::vector<TargetData>& out, int team) const
/* RECON: different 33:47658 */ {
    const std::map<unsigned int, world::IObject*>* const objects =
        static_cast<const std::map<unsigned int, world::IObject*>*>(gameLogic->getTargetObjectMap());
    for (std::map<unsigned int, world::IObject*>::const_iterator it = objects->begin(); it != objects->end(); ++it)
    {
        world::IObject* const object = it->second;
        world::IPlayer* const player = world::playerManager->getPlayerFromId(
            static_cast<world::TargetObject*>(object)->getTargetPlayerId());
        if (player && player->getTeam() == team)
        {
            IAIObject* const aiObject = static_cast<IAIObject*>(world::getRootParent(object)->getAIComponent());
            const Vec3& position = object->getAbsolutePosition();
            out.push_back(TargetData(it->first, position, aiObject));
        }
    }
}

 
 
bool BFObjectEnvironment::isAsleep(unsigned int id) const
{
    world::IObject* const object = world::objectManager->getObjectFromGrid(id);
    if (!object)
        return false;
    world::IPhysicsNode* const node =
        static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(object));    
    return !node || node->getIsSleeping();
}

 
bool BFObjectEnvironment::loadOvergrowthCollision(const std::string& path) const
{
    return true;
}

 
 
bool BFObjectEnvironment::initAiCombatAreas() const
{
     
    CombatAreaManager* const manager = CombatAreaManager::getInstance();
    std::vector<CombatArea*>& areas = const_cast<std::vector<CombatArea*>&>(m_combatAreas);
    areas.resize(0);
    return manager->getAiCombatAreas(areas);
}

bool BFObjectEnvironment::isAiPositionInsideCombatArea(const Vec3& position) const
{
     
    if (CombatAreaManager::getInstance()->isAiPositionInside(position, m_combatAreas))
        return true;
    return false;
}

int BFObjectEnvironment::getAiCombatAreaLayer() const
/* RECON: different 33:60658 */ {
    int layer = 255;
    if (m_combatAreas.size())
        layer = *reinterpret_cast<const unsigned char*>(&m_combatAreas[0]->m_layer);
    return layer;
}

 
 
void BFObjectEnvironment::getAICombatArea(std::list<Vec2>& out) const
{
    out.clear();
    if (m_combatAreas.empty())
        return;
    const CombatArea* const area = m_combatAreas[0];
    const std::vector<Vec2>& points = area->m_points;
    if (area->isClockwise())
        for (std::vector<Vec2>::const_iterator it = points.begin(); it != points.end(); ++it)
            out.push_back(*it);
    else
        for (std::vector<Vec2>::const_reverse_iterator it = points.rbegin(); it != points.rend(); ++it)
            out.push_back(*it);
}

 
static inline world::IPlayerControlObject* findPlayerControlObject(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* o = object; o; o = o->getParent())
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

void BFObjectEnvironment::damageSeverelyDamagedVehicles()
/* RECON: different 33:34026 */ {
    const double now = static_cast<IBFTimer*>(CommonSingletonServer::m_iBFTimer)->getGameTime();

    if (m_lastSevereDamageTime > now)
        m_lastSevereDamageTime = 0.0;

    if (!(now - m_lastSevereDamageTime > 4.0))
        return;

    m_lastSevereDamageTime = now;

    std::map<unsigned int, world::IObject*>* const pcos = gameLogic->getPcoMap();    

    for (std::map<unsigned int, world::IObject*>::iterator it = pcos->begin(); it != pcos->end(); ++it)
    {
        world::IObject* const object = it->second;

        if (object->getTemplate()->getClassID() == world::CID_SoldierTemplate)
            continue;

        if (findPlayerControlObject(object)->isOccupied())
            continue;

        world::IArmorGLComp* const armor =
            static_cast<world::IArmorGLComp*>(object->getArmorComponent());           
        world::ArmorGLCompTemplate* const armorTemplate = static_cast<world::ArmorGLCompTemplate*>(
            object->getTemplate()->getComponentFromClassID(world::CID_ArmorGLCompTemplate));

        if (!armor || !armorTemplate)
            continue;

        const float maxHitPoints = armor->getMaxHitPoints();                          

        if (!armorTemplate->getCanBeDestroyed())                                       
            continue;

        if (armor->getHitPoints() / maxHitPoints < 0.5f)                               
        {
            const Vec3 direction(0.0f, 1.0f, 0.0f);
            const Vec3 position(0.0f, 0.0f, 0.0f);

            gameLogic->giveDamage(object, maxHitPoints * 0.1f, 0, 0, 0, -1, 0, 0,      
                                  position, direction, -1, false, true, false);
        }
    }
}

 
void BFObjectEnvironment::createMeshFromObject(world::ICollisionMesh* collision, int lod,
                                               const Mat4& transform, Mesh& mesh) const
{
    const Vec3* const vertices = static_cast<const Vec3*>(collision->getVertexVector(lod));
    const int vertexCount = static_cast<int>(collision->getVertexCount(lod));
    mesh.vertices.reserve(static_cast<unsigned int>(vertexCount));
    for (int i = 0; i < vertexCount; ++i)
    {
        const Vec3& v = vertices[i];  // [CHOSEN, not recovered] local reference, name chosen
        const float x = v.x;  // [CHOSEN, not recovered] coordinate local, load order shown
        const float y = v.y;  // [CHOSEN, not recovered] coordinate local, load order shown
        const float z = v.z;  // [CHOSEN, not recovered] coordinate local, load order shown
        mesh.vertices.push_back(Vec3(  // [CHOSEN, not recovered] transformation written out, original form unknown
            transform.m[0] * x + transform.m[4] * y + transform.m[8] * z + transform.m[12],  // [CHOSEN, not recovered] operand order chosen
            transform.m[1] * x + transform.m[5] * y + transform.m[9] * z + transform.m[13],  // [CHOSEN, not recovered] operand order chosen
            transform.m[2] * x + transform.m[6] * y + transform.m[10] * z + transform.m[14]));  // [CHOSEN, not recovered] operand order chosen
    }

    std::set<Edge> uniqueEdges;
    const int faceCount = collision->getFaceCount(lod);
     
    struct ExportFace { unsigned short indices[3]; unsigned char unread[2]; };
    const ExportFace* const faces = static_cast<const ExportFace*>(collision->getFaceVector(lod));
    for (int i = 0; i < faceCount; ++i)
    {
        int previous = faces[i].indices[2];
        triple<int, int, int> triangle;
        for (int j = 0; j <= 2; ++j)
        {
            const int current = faces[i].indices[j];
            const std::pair<std::set<Edge>::iterator, bool> inserted =  // [CHOSEN, not recovered] local name and constness kept
                uniqueEdges.insert(Edge(previous, current, static_cast<int>(mesh.edges.size())));  // [CHOSEN, not recovered] unnamed temporary chosen
            if (inserted.second)
                mesh.edges.push_back(std::make_pair(inserted.first->first, inserted.first->second));
            insert_in_triple(triangle, 2 - j, inserted.first->index);
            previous = current;
        }
        mesh.faces.push_back(triangle);
    }
}

 
 
 
 
 
 
 
 
void BFObjectEnvironment::createBoundingBoxFromLocalCoordinates(const Vec3& min, const Vec3& max,
                                                               const Mat4& transform, Mesh& mesh) const
/* RECON: different 33:29264 */ {
    mesh.vertices.reserve(8);
    for (unsigned int i = 0; i < 8; ++i)
    {
        const Vec3 corner((i & 4) ? max.x : min.x, (i & 2) ? max.y : min.y, (i & 1) ? max.z : min.z);
        mesh.vertices.push_back(transformPoint(corner, transform));
    }
    appendBoxTopology(mesh);
}

void BFObjectEnvironment::createBoundingBoxFromWorldCoordinates(const Vec3& min, const Vec3& max, Mesh& mesh) const
/* RECON: different 33:27991 */ {
    mesh.vertices.reserve(8);
    for (unsigned int i = 0; i < 8; ++i)
    {
        const Vec3 corner((i & 4) ? max.x : min.x, (i & 2) ? max.y : min.y, (i & 1) ? max.z : min.z);
        mesh.vertices.push_back(corner);
    }
    appendBoxTopology(mesh);
}

 
void BFObjectEnvironment::pushAIObjects(std::vector<IAIObject*>& out, std::vector<world::IObject*> objects) const
/* RECON: different 33:13610 */ {
    out.reserve(objects.size() + out.size());
    for (std::vector<world::IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        IAIObject* const aiObject = getIAIObject(*it);
        if (aiObject)
            out.push_back(aiObject);
    }
}

 
void BFObjectEnvironment::createBoundingBoxFromCombatAreas(std::pair<Vec2, Vec2>& bounds) const
{
    Vec2 low(100000.0f, 100000.0f);
    Vec2 high(-100000.0f, -100000.0f);
    for (unsigned int i = 0; i < m_combatAreas.size(); ++i)
    {
        const std::vector<Vec2>& points = m_combatAreas[i]->m_points;
        for (unsigned int j = 0; j < points.size(); ++j)
        {
            if (low.x > points[j].x) low.x = points[j].x;
            if (low.y > points[j].y) low.y = points[j].y;
            if (points[j].x > high.x) high.x = points[j].x;
            if (points[j].y > high.y) high.y = points[j].y;
        }
    }
    bounds.first.x = low.x;
    bounds.first.y = low.y;
    bounds.second.x = high.x;
    bounds.second.y = high.y;
}

 
 
inline void normalizeInPlace(Vec3& v)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (!(FLT_EPSILON > std::fabs(lengthSq - 1.0f)))
    {
        if (FLT_EPSILON > std::fabs(lengthSq))
            v.set(0.0f, 0.0f, 0.0f);
        else
        {
            const float scale = 1.0f / std::sqrt(lengthSq);
            v.x *= scale;
            v.y *= scale;
            v.z *= scale;
        }
    }
}

bool BFObjectEnvironment::objectOverlapsCombatAreas(const world::IObject* object,
                                                   std::pair<Vec2, Vec2>& bounds) const
{
    if (!object->hasCollisionLod(3))
        return false;
    world::ICollisionMesh* const collision = static_cast<world::ICollisionMesh*>(
        world::object_detail::LayoutAccess::collisionMesh(const_cast<world::IObject*>(object)));
    const LocalBoundingBox* const box = collision->getBoundingBox(3);
    CombatAreaManager* const manager = CombatAreaManager::getInstance();
    const Mat4& transform = object->getAbsoluteTransformation();
    std::vector<Vec3> points;
    Vec3 corner0(box->m_min.x, box->m_min.y, box->m_min.z);
    transformTo(corner0, corner0, transform);  // [CHOSEN, not recovered] call of a chosen helper
    Vec3 corner1(box->m_max.x, box->m_min.y, box->m_min.z);
    transformTo(corner1, corner1, transform);  // [CHOSEN, not recovered] call of a chosen helper
    Vec3 corner2(box->m_max.x, box->m_min.y, box->m_max.z);
    transformTo(corner2, corner2, transform);  // [CHOSEN, not recovered] call of a chosen helper
    Vec3 corner3(box->m_min.x, box->m_min.y, box->m_max.z);
    transformTo(corner3, corner3, transform);  // [CHOSEN, not recovered] call of a chosen helper
    points.push_back(corner0);
    points.push_back(corner1);
    points.push_back(corner2);
    points.push_back(corner3);
    for (unsigned int i = 0; i < 4; ++i)
    {
        const float* const b = &points[(i + 1) & 3].x;  // [CHOSEN, not recovered] float pointer form chosen by trial
        const float* const a = &points[i].x;  // [CHOSEN, not recovered] float pointer form chosen by trial
        Vec3 direction(b[0] - a[0], 0.0f, b[2] - a[2]);  // [CHOSEN, not recovered] float pointer form chosen by trial
        const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        normalizeInPlace(direction);  // [CHOSEN, not recovered] call of a chosen helper
        assignVector(direction, direction);  // [CHOSEN, not recovered] chosen helper, self-assignment spelling guessed
        const int count = static_cast<int>(length) + 1;
        Vec3 position = points[i];
        for (int sample = 0; sample < count; ++sample)
        {
            if (manager->isAiPositionInside(position, m_combatAreas))
            {
                for (int j = 0; j < 4; ++j)
                {
                    if (bounds.first.x > points[j].x) bounds.first.x = points[j].x;
                    if (bounds.first.y > points[j].z) bounds.first.y = points[j].z;
                    if (points[j].x > bounds.second.x) bounds.second.x = points[j].x;
                    if (points[j].z > bounds.second.y) bounds.second.y = points[j].z;
                }
                return true;
            }
            position.x += direction.x;
            position.y += direction.y;
            position.z += direction.z;
        }
    }
    return false;
}

static int stub_55(int*) /* RECON: stub 33:16183 */ { int a[40]; stub_55(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_55(a); } return x+y+z; }  
bool BFObjectEnvironment::hasOnlyInfantryCollMesh(world::IObject* object) const
{
    world::ICollisionMesh* const collision = static_cast<world::ICollisionMesh*>(
        world::object_detail::LayoutAccess::collisionMesh(object));
    if (!collision)
        return false;
    if (object->hasCollisionLod(1) == true)
        return false;
    if (!object->hasCollisionLod(2))
        return false;
    return !collision->sameInstance(0, 2, 0, 3);
}

 
IAIObjectEnvironment::IAIObjectEnvironment()
/* RECON: different 33:36504 33:45553 */ {
    if (!CommonSingletonServer::m_iaiObjectEnvironment)
    {
         
        classManager->registerSimpleSingleton(std::string("IAIObjectEnvironment"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 
IAIObjectEnvironment::~IAIObjectEnvironment()
{
    if (CommonSingletonServer::m_iaiObjectEnvironment == this)
    {
         
        classManager->unregisterSimpleSingleton("IAIObjectEnvironment");
        BFSingletonServer::updateStaticMethods();
    }
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:4199 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
