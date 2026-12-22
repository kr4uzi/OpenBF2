/* RECON: partial 33:1347 */ #line 1 "Game/Objects/Game/Ladder.cpp"
 
 

#include "Ladder.h"
#include "LadderCollisionArithmetic.h"
#include "TraversalArithmetic.h"
#include "LadderContainer.h"
#include "Soldier.h"

#include "../../../Core/Ids.h"
#include "../../../Game/IGame.h"
#include "../../../Game/IGameLogic.h"
#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../IPlayer.h"
#include "../ISoldier.h"
#include "../ICameraObject.h"
#include "../ObjectLayoutAccess.h"
#include "../TemplateLeaves.h"                     
#include "../../../Math/Mat4.h"
#include "../../../Math/Vec3.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/PhysicsUtil.h"
#include "../../../Physics/ResponseArithmetic.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectUtil.h"     
#include "../../Utility/Vars.h"

#include <cfloat>
#include <cmath>

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                     

namespace {

float dot(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void normalizeLikeEngine(Vec3& v)
/* RECON: unverified */ {
    const float lenSq = dot(v, v);
    if (std::fabs(lenSq - 1.0f) >= FLT_EPSILON)
    {
        if (std::fabs(lenSq) >= FLT_EPSILON)
        {
            const float invLength = 1.0f / std::sqrt(lenSq);
            v.x *= invLength;
            v.y *= invLength;
            v.z *= invLength;
        }
        else
        {
            v.x = v.y = v.z = 0.0f;
        }
    }
}

Vec3 getObjectRotation(IObject* object)
/* RECON: unverified */ {
    const bool hasParent = object_detail::LayoutAccess::parent(object) != 0;
    const Mat4& transform = hasParent
        ? object->getRelativeTransformation()
        : object->getAbsoluteTransformation();
    float z, x, y;
    getRotationZXY(transform, z, x, y);
    Vec3 out( -y, -x, -z );
    return out;
}

void setObjectRotation(IObject* object, const Vec3& rotation)
/* RECON: unverified */ {
    const bool hasParent = object_detail::LayoutAccess::parent(object) != 0;
    Mat4 transform = hasParent
        ? object->getRelativeTransformation()
        : object->getAbsoluteTransformation();
    setRotationZXY(transform, -rotation.z, -rotation.y, -rotation.x);
    if (hasParent)
        object->setRelativeTransformation(transform);
    else
        object->setAbsoluteTransformation(transform);
}

}  

 
int Ladder::globalLadderId = 1;

 
std::map<int, Ladder*> ladderMap;

namespace ladder_detail {
 
 
 
float* ladderOffsetTop        = Vars::getFloat("ladder-offset-top",           0.36f);
float* ladderSoldierStartGetoff = Vars::getFloat("ladder-soldier-start-getoff", 1.8f);
float* ladderTopExitOffset    = Vars::getFloat("ladder-top-exit-offset",      0.75f);
float* ladderExitOffset       = Vars::getFloat("ladder-exit-offset",          0.75f);
float* ladderBottomMarginal   = Vars::getFloat("ladder-bottom-marginal",      0.05f);
float* ladderStepSize         = Vars::getFloat("ladder-step-size",            0.3f);
float* ladderSkidSpeedMod     = Vars::getFloat("ladder-skid-speed-mod",       4.0f);
float* ladderClimbSpeedMod    = Vars::getFloat("ladder-climb-speed-mod",      0.045f);
float* ladderEndCameraOffset  = Vars::getFloat("ladder-end-camera-offset",    0.4f);
float* ladderWaterLimit       = Vars::getFloat("ladder-water-limit",          1.2f);
float* ladderGetoffSpeedMod   = Vars::getFloat("ladder-getoff-speed-mod",     1.15f);
float* ladderSoldierDist      = Vars::getFloat("ladder-soldier-dist",         0.6f);
float* ladderDownAngleLimit   = Vars::getFloat("ladder-down-angle-limit",     35.0f);
float* ladderDownRayMag       = Vars::getFloat("ladder-down-ray-mag",         0.2f);
float* ladderDownRayMagSkid   = Vars::getFloat("ladder-down-ray-mag-skid",    0.3f);
float* ladderUpRayMagSkid     = Vars::getFloat("ladder-up-ray-mag-skid",      1.7f);
float* ladderGetoffRayMin     = Vars::getFloat("ladder-getoff-ray-min",       0.3f);
int*   ladderRayDebug         = Vars::getInt  ("ladder-ray-debug",            0);
int*   ladderRayDebug2        = Vars::getInt  ("ladder-ray-debug2",           0);
}  

using namespace ladder_detail;

 
 
 
Ladder::Ladder(const LadderTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
/* RECON: different 33:30594 33:42452 */ {
    m_template = objectTemplate;                      
    m_ladderHeight = 2.0f;                            
    m_refCount = 1;                                   
    m_boundsDirty = true;                             
    m_absoluteTop = 0.0f;                             
    m_absoluteBottom = 0.0f;                          
    m_absoluteBottomReal = 0.0f;                      
    m_ladderId = globalLadderId++;                    
    ladderMap.insert(std::make_pair(m_ladderId, this));
}

 
 
 
 
 
Ladder::~Ladder()
/* RECON: different 33:39266 33:48300 33:53403 */ {
    ladderMap.erase(m_ladderId);
    if (ladderMap.empty())
        globalLadderId = 1;
}

 
void Ladder::addRef()  { ++m_refCount; }
int  Ladder::getRef()  { return m_refCount; }
int  Ladder::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
void* Ladder::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<Ladder*>(this);
    if (iid == IID_IObject) return const_cast<Ladder*>(this);
    return 0;
}

 
 
void Ladder::initNetworkableComp() {}

 
float Ladder::getLadderHeight()       { if (m_boundsDirty) recalcBounds(); return m_ladderHeight; }
float Ladder::getAbsoluteTop()        { if (m_boundsDirty) recalcBounds(); return m_absoluteTop; }
float Ladder::getAbsoluteBottom()     { if (m_boundsDirty) recalcBounds(); return m_absoluteBottom; }
float Ladder::getAbsoluteBottomReal() { if (m_boundsDirty) recalcBounds(); return m_absoluteBottomReal; }

 
 
 
float Ladder::getCurrentState(ISoldier* soldier)
/* RECON: different 33:61622 */ {
    IObject* object = static_cast<IObject*>(
        reinterpret_cast<IBase*>(soldier)->queryInterface(IID_IObject));
    IObject* root = getRootParent(object);
    if (!root)
        return 0.0f;
    const float y = root->getAbsolutePosition().y;
    const float bottom = getAbsoluteBottom();
#if DEDICATED && !defined(_MSC_VER)
    return traversal_arithmetic::ladderState(y,bottom,getLadderHeight());
#else
    const float state = (y - bottom) / getLadderHeight();
    if (state < 0.0f) return 0.0f;
    if (state > 1.0f) return 1.0f;
    return state;
#endif
}

 
void Ladder::setCurrentState(ISoldier* soldier, float state)
/* RECON: different 33:42445 */ {
    IObject* object = static_cast<IObject*>(
        reinterpret_cast<IBase*>(soldier)->queryInterface(IID_IObject));
    IObject* root = getRootParent(object);
    if (!root)
        return;
    const float bottom = getAbsoluteBottom();
#if DEDICATED && !defined(_MSC_VER)
    const float y=traversal_arithmetic::ladderPosition(bottom,getLadderHeight(),state);
#else
    const float y = getLadderHeight() * state + bottom;
#endif
    const Vec3& current = root->getAbsolutePosition();       
    Vec3 position;
    position.x = current.x;
    position.y = y;
    position.z = current.z;
    root->setAbsolutePosition(position);                      
}

 
 
void Ladder::attachSoldier(ISoldier* soldier)
/* RECON: different 33:31744 */ {
    IPlayer* player = soldier->getOccupingPlayer();
    if (!player)
        return;

    if (soldier->getOccupingPlayer()->getDefaultVehicle() !=
        soldier->getOccupingPlayer()->getVehicle())
        return;

    const unsigned int oldId = soldier->getLadderId();
    if (oldId == static_cast<unsigned int>(m_ladderId))
        return;

    if (oldId)
        ladderMap[static_cast<int>(oldId)]->detachSoldier(soldier);  

    IObjectTemplate* objectTemplate =
        objectTemplateManager->getTemplate(std::string("LadderContainer"));
    objectTemplate->queryInterface(IID_IPlayerControlObjectTemplate);  
    LadderContainer* container = static_cast<LadderContainer*>(objectTemplate->createObject());
    container->setAbsoluteTransformation(getAbsoluteTransformation());
    container->m_ladder = this;

    if (!game->queryInterface(IID_IGameClient) || !soldier->getOccupingPlayer()->getIsRemote())
        disablePhysics(container, false);

    container->init();
    container->updateFlags(0x100, 0);
    container->_enter(soldier->getOccupingPlayer());
    soldier->setLadderId(static_cast<unsigned int>(m_ladderId));
}

 
 
 
 
void Ladder::detachSoldier(ISoldier* soldier)
/* RECON: different 33:48682 */ {
    if (!soldier)
        return;

    const unsigned int id = soldier->getLadderId();

    if (!gameLogic->isServer())
    {
        if (soldier->getOccupingPlayer() && soldier->getOccupingPlayer()->getCamera())
        {
            IObject* camera = static_cast<IObject*>(
                soldier->getOccupingPlayer()->getCamera()->queryInterface(IID_IObject));
            Vec3 rotation = getObjectRotation(camera);
            rotation.x = static_cast<Soldier*>(soldier)->m_float214;
            setObjectRotation(camera, rotation);
        }
    }

    if (id == static_cast<unsigned int>(m_ladderId))
    {
        IObject* object = static_cast<IObject*>(soldier->queryInterface(IID_IObject));
        LadderContainer* container = static_cast<LadderContainer*>(
            object_detail::LayoutAccess::parent(object));
        container->_exit();
        container->destroy(true);

        if (!game->queryInterface(IID_IGameClient) || !soldier->getOccupingPlayer()->getIsRemote())
            disablePhysics(object, false);
        soldier->setLadderId(0);
    }
}

 
 
 
Vec3 Ladder::snapSoldierPosToLadder(const Vec3& position)
/* RECON: different 33:43403 */ {
    Vec3 out = position;
#if DEDICATED && !defined(_MSC_VER)
    const float bottom=getAbsoluteBottom();
    const float lower=ladder_collision_arithmetic::snapLower(bottom,*ladderBottomMarginal);
    const float dropped=ladder_collision_arithmetic::snapDropped(position.y);
    const float top=getAbsoluteTop();
    out.y=ladder_collision_arithmetic::snapHeight(lower,dropped,top);
#else
    const float lower = getAbsoluteBottom() + *ladderBottomMarginal;
    const float dropped = position.y - 1.0f;
    const float top = getAbsoluteTop();
    const float upper = (dropped > top) ? top : dropped;
    out.y = (upper > lower) ? upper : lower;
#endif
    return out;
}

 
 
void Ladder::recalcBounds()
/* RECON: different 33:22468 */ {
    const LocalBoundingBox* bounds = static_cast<const LocalBoundingBox*>(
        static_cast<ICollisionMesh*>(m_collisionMesh)->getBoundingBox(2));
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 position = getAbsolutePosition();
#else
    const Vec3& position = getAbsolutePosition();
#endif

    m_ladderHeight = bounds->m_max.y - bounds->m_min.y;
    m_absoluteTop = position.y + bounds->m_max.y;
    m_absoluteBottomReal = getAbsolutePosition().y + bounds->m_min.y;
    m_absoluteBottom = m_absoluteBottomReal;

    IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
#if DEDICATED && !defined(_MSC_VER)
    const float terrain = ((float)(cluster->getHeightInWorldCoords(position.x, position.z)));  
#else
    const float terrain = cluster->getHeightInWorldCoords(position.x, position.z);
#endif
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float water=(((cluster->getWaterLevelInWorldCoords(position.x,position.z)))-((*ladderWaterLimit)));
    float floorHeight=((water)>((terrain))) ? water : (terrain);
    if (!((floorHeight)>((m_absoluteBottom)))) floorHeight=(m_absoluteBottom);
    m_absoluteBottom=((float)(floorHeight));
#else
    const float water = cluster->getWaterLevelInWorldCoords(position.x, position.z) - *ladderWaterLimit;
    float floorHeight = water > terrain ? water : terrain;
    if (floorHeight < m_absoluteBottom)
        floorHeight = m_absoluteBottom;
    m_absoluteBottom = floorHeight;
#endif

    const Mat4& transform = getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
     
    const float scale = *ladderSoldierDist;
    const float offsetX = transform.m[8] * scale;
    const float offsetZ = scale * transform.m[10];
    Vec3 from( transform.m[12] - offsetX, m_absoluteTop, transform.m[14] - offsetZ );
    Vec3 to( transform.m[12] - offsetX, m_absoluteBottom, transform.m[14] - offsetZ );
#else
    Vec3 offset( transform.m[8] * *ladderSoldierDist,
                    transform.m[9] * *ladderSoldierDist,
                    transform.m[10] * *ladderSoldierDist );
    Vec3 from( transform.m[12] - offset.x, m_absoluteTop,
                  transform.m[14] - offset.z );
    Vec3 to( transform.m[12] - offset.x, m_absoluteBottom,
                transform.m[14] - offset.z );
#endif
    Vec3 direction( to.x - from.x, to.y - from.y, to.z - from.z );

    ObjectFlagPredicatorEx predicator(0x100, 8);
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart = 0;
    objectManager->setOverrideLineTestLod(2);
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                 from, direction, &predicator, true, false, false, true, 0);
    objectManager->setOverrideLineTestLod(-1);

    if (hitObject)
    {
        if ((hitObject->getTemplate()->getSpecialMaterials() & 2) != 0)
        {
#if DEDICATED && !defined(_MSC_VER)
            const float candidate=(((hitPoint.y))-((*ladderWaterLimit)));
            m_absoluteBottom=((float)(((candidate)>((m_absoluteBottom))) ? candidate : (m_absoluteBottom)));
#else
            const float candidate = hitPoint.y - *ladderWaterLimit;
            if (candidate > m_absoluteBottom)
                m_absoluteBottom = candidate;
#endif
        }
        else
        {
            m_absoluteBottom = hitPoint.y + 0.01f;
        }
    }
    m_boundsDirty = false;
}

 
LadderExitType Ladder::checkLimits(const Mat4& transform, bool climbingUp, bool climbingDown)
/* RECON: different 33:26014 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    LadderExitType result=LadderExitNone;
    if ((((transform.m[13]))>((((getAbsoluteTop()))-((*ladderOffsetTop))))) && climbingUp) result=LadderExitTop;
    if ((((((getAbsoluteBottom()))-((*ladderBottomMarginal))))>((transform.m[13]))) && climbingDown) result=LadderExitBottom;
    IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
    const float terrain=((float)((cluster->getHeightInWorldCoords(transform.m[12],transform.m[14]))));
    float surface=(((cluster->getWaterLevelInWorldCoords(transform.m[12],transform.m[14])))-((*ladderWaterLimit)));
    if (!((surface)>((terrain)))) surface=(terrain);
    return ((surface)>((transform.m[13]))) ? LadderExitSide : result;
#else
    LadderExitType result = LadderExitNone;
    if (transform.m[13] > getAbsoluteTop() - *ladderOffsetTop)
        result = climbingUp ? LadderExitTop : LadderExitNone;
    if (getAbsoluteBottom() - *ladderBottomMarginal > transform.m[13] && climbingDown)
        result = LadderExitBottom;

    IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
    const float terrain = cluster->getHeightInWorldCoords(transform.m[12], transform.m[14]);
    float surface = cluster->getWaterLevelInWorldCoords(transform.m[12], transform.m[14])
                  - *ladderWaterLimit;
    if (surface <= terrain)
        surface = terrain;
    if (surface > transform.m[13])
        return LadderExitSide;
    return result;
#endif
}

 
 
class LadderCollisionPredicator : public ObjectFlagPredicator
{
public:
    explicit LadderCollisionPredicator(unsigned int flags) : ObjectFlagPredicator(flags) /* RECON: unverified */ {}
    virtual bool predicate(IObject* object)
    {
        if (object->queryInterface(IID_ISoldier))
            return false;
        return ObjectFlagPredicator::predicate(object);
    }
};

 
 
 
int Ladder::checkCollision(const Mat4& transform, LadderContainer* container)
/* RECON: different 33:22253 */ {
    static Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    static Vec3 hitNormal( 0.0f, 0.0f, 0.0f );

    int result = 0;
#if DEDICATED && !defined(_MSC_VER)
    Vec3 down=ladder_collision_arithmetic::down(*(container && container->m_skidding?ladderDownRayMagSkid:ladderDownRayMag));
#else
    Vec3 down( 0.0f,
                  -*(container && container->m_skidding ? ladderDownRayMagSkid : ladderDownRayMag),
                  0.0f );
#endif
    const Vec3 start( transform.m[12], transform.m[13], transform.m[14] );
#if DEDICATED && !defined(_MSC_VER)
    using namespace response_arithmetic;
    Vec3 away=ladder_collision_arithmetic::away(Vec3(transform.m[8],transform.m[9],transform.m[10]),*ladderExitOffset);
#else
    Vec3 away( -transform.m[8], -transform.m[9], -transform.m[10] );
    normalizeLikeEngine(away);
    away.x *= *ladderExitOffset;
    away.y *= *ladderExitOffset;
    away.z *= *ladderExitOffset;
#endif

    LadderCollisionPredicator predicator(0x108);
    IObject* hitObject = 0;
    int hitPart = 0;
    objectManager->setOverrideLineTestLod(2);

    if (!container || container->m_climbingDown || container->m_skidding || *ladderRayDebug)
    {
        Vec3 from( start.x + away.x, start.y + away.y, start.z + away.z );
        if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         from, down, &predicator,
                                         true, false, false, true, 0) ||
            objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         start, away, &predicator,
                                         true, false, false, true, 0))
            result = 1;

        if (*ladderRayDebug)
        {
#if DEDICATED && !defined(_MSC_VER)
            const Vector base=plus(load(away),load(start));stored(base);stored(base);
            stored(plus(base,load(down)));  
#else
            Vec3 debugEnd( from.x + down.x, from.y + down.y, from.z + down.z );
            (void)debugEnd;
#endif
        }
    }

    if (!container || container->m_climbingUp || *ladderRayDebug)
    {
#if DEDICATED && !defined(_MSC_VER)
        Vec3 rayStart,direction;
        ladder_collision_arithmetic::upRay(start,away,*ladderUpRayMagSkid,container!=0,rayStart,direction);
#else
        Vec3 rayStart( start.x + away.x, start.y + away.y, start.z + away.z );
        if (container)
            rayStart.y += *ladderUpRayMagSkid;
        Vec3 target( start.x + away.x,
                        start.y + away.y + *ladderUpRayMagSkid + 0.2f,
                        start.z + away.z );
        Vec3 direction( target.x - rayStart.x, target.y - rayStart.y,
                           target.z - rayStart.z );
#endif
        if (!objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                          rayStart, direction, &predicator,
                                          true, false, false, true, 0))
        {
#if DEDICATED && !defined(_MSC_VER)
            Vec3 secondStart=ladder_collision_arithmetic::secondStart(start,*ladderUpRayMagSkid);
#else
            Vec3 secondStart( start.x, start.y + *ladderUpRayMagSkid, start.z );
#endif
            objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         secondStart, away, &predicator,
                                         true, false, false, true, 0);
        }

        if (hitObject)
        {
            result = 2;
        }
        else
        {
#if DEDICATED && !defined(_MSC_VER)
            const float distanceToTop=((float)((((getAbsoluteTop()))-((transform.m[13])))));
#else
            const float distanceToTop = getAbsoluteTop() - start.y;
#endif
#if DEDICATED && !defined(_MSC_VER)
            if((((*ladderSoldierStartGetoff))>((0))) && (((*ladderSoldierStartGetoff))>((distanceToTop))))
#else
            if (*ladderSoldierStartGetoff > 0.0f &&
                *ladderSoldierStartGetoff > distanceToTop)
#endif
            {
                bool validTopExit = false;
                if (container && container->getOccupingObject())
                {
                    ISoldier* soldier = static_cast<ISoldier*>(
                        container->getOccupingObject()->queryInterface(IID_ISoldier));
#if DEDICATED && !defined(_MSC_VER)
                    static Mat4 topExitTransform=ladder_collision_arithmetic::exitTransform(getAbsoluteTransformation());
#else
                    static Mat4 topExitTransform = getAbsoluteTransformation();
#endif
                    const Vec3 topExit = LadderContainer::_getExitPosition(
                        this, container->getAbsolutePosition(), LadderExitTop);
                    topExitTransform.m[12] = topExit.x;
                    topExitTransform.m[13] = topExit.y;
                    topExitTransform.m[14] = topExit.z;
                    validTopExit = soldier->testIfValidTransformation(
                        SoldierPose_Stand, topExitTransform, true);
                }

                if (!validTopExit)
                {
                    Vec3 fallback = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
                    const float factor=ladder_collision_arithmetic::fallbackFactor(distanceToTop,*ladderSoldierStartGetoff,*ladderGetoffRayMin);
#else
                    float factor = 1.0f - distanceToTop / *ladderSoldierStartGetoff;
                    if (factor <= *ladderGetoffRayMin)
                        factor = *ladderGetoffRayMin;
#endif
                    fallback.y = getAbsoluteTop() + factor;

                    const Mat4& ladderTransform = getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
                    Vec3 fallbackDirection=ladder_collision_arithmetic::fallbackDirection(ladderTransform,away,factor,*ladderTopExitOffset);
#else
                    const float scale = factor * *ladderTopExitOffset;
                    Vec3 scaledForward( ladderTransform.m[8] * scale,
                                           ladderTransform.m[9] * scale,
                                           ladderTransform.m[10] * scale );
                    Vec3 fallbackDirection( scaledForward.x - away.x,
                                               scaledForward.y - away.y,
                                               scaledForward.z - away.z );
#endif
                    if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                                     fallback, fallbackDirection, &predicator,
                                                     true, false, false, true, 0))
                        result = 2;

                    if (*ladderRayDebug)
                    {
#if DEDICATED && !defined(_MSC_VER)
                        stored(plus(load(away),load(fallback)));  
                        const Mat4& debugTransform=getAbsoluteTransformation();  
                        const float scale=(((factor))*((*ladderTopExitOffset)));
                        const Vector forward={(((debugTransform.m[8]))*(scale)),(((debugTransform.m[9]))*(scale)),((scale)*((debugTransform.m[10])))};
                        stored(forward);stored(plus(forward,load(fallback)));
#else
                        Vec3 debugA( fallback.x + away.x, fallback.y + away.y,
                                        fallback.z + away.z );
                        Vec3 debugB( fallback.x + scaledForward.x,
                                        fallback.y + scaledForward.y,
                                        fallback.z + scaledForward.z );
                        (void)debugA; (void)debugB;
#endif
                    }
                }
            }
        }
    }

    objectManager->setOverrideLineTestLod(-1);
    return result;
}

 
 
bool Ladder::handleCollision(IObject* other, const Vec3& a, const Vec3& b, const Vec3& c,
                             int d, int e, CollisionFaceInfo* f, CollisionFaceInfo* g)
/* RECON: different 33:65355 */ {
    ISoldier* soldier = static_cast<ISoldier*>(other->queryInterface(IID_ISoldier));
#if DEDICATED && !defined(_MSC_VER)
    
    bool below=false;
    if (soldier) {
        const Vec3& position=other->getAbsolutePosition();
        below=(((getAbsoluteBottom()))>((position.y)));
    }
    if (!soldier || below)
#else
    if (!soldier || getAbsoluteBottom() > other->getAbsolutePosition().y)
#endif
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);

    Mat4 candidate = other->getAbsoluteTransformation();
    Vec3 snappedInput( candidate.m[12], candidate.m[13], candidate.m[14] );
    const Vec3 snapped = snapSoldierPosToLadder(snappedInput);
    candidate.m[12] = getAbsolutePosition().x;
    candidate.m[13] = snapped.y;
    candidate.m[14] = getAbsolutePosition().z;

#if DEDICATED && !defined(_MSC_VER)
     
    Soldier* primary=static_cast<Soldier*>(static_cast<ISoldier*>(other->queryInterface(IID_ISoldier)));
    soldier=primary;
    IPlayerControlObject* pco=primary;
#else
    IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
        other->queryInterface(IID_IPlayerControlObject));
#endif
    if (!pco->getActiveCamera() || soldier->getIsSkyDiving())
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);

    IObject* cameraObject = static_cast<IObject*>(
        pco->getActiveCamera()->queryInterface(IID_IObject));
    const Mat4& ladderTransform = getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
    Vec3 ladderForward(ladderTransform.m[8],ladderTransform.m[9],ladderTransform.m[10]);  
#endif
#if DEDICATED && !defined(_MSC_VER)
    const Mat4& soldierTransform=primary->getAbsoluteTransformation();
#else
    const Mat4& soldierTransform = other->getAbsoluteTransformation();
#endif
#if !DEDICATED || defined(_MSC_VER)
    Vec3 ladderForward( ladderTransform.m[8], ladderTransform.m[9], ladderTransform.m[10] );
#endif
    Vec3 soldierForward( soldierTransform.m[8], soldierTransform.m[9], soldierTransform.m[10] );

    float cameraZ, cameraX, cameraY;
    getRotationZXY(cameraObject->getAbsoluteTransformation(), cameraZ, cameraX, cameraY);
    const float cameraPitch = -cameraX;

    const Vec3& soldierPosition = other->getAbsolutePosition();
    const Vec3& ladderPosition = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 toLadder=traversal_arithmetic::normalisedDifference(ladderPosition,soldierPosition);
    const bool fromFront=((traversal_arithmetic::dot(toLadder,ladderForward))>((0)));
    const bool nearTop=(((candidate.m[13]))>((((getAbsoluteTop()))-((1.2f)))));
    const float facing=traversal_arithmetic::dot(ladderForward,soldierForward);
#else
    Vec3 toLadder( ladderPosition.x - soldierPosition.x,
                      ladderPosition.y - soldierPosition.y,
                      ladderPosition.z - soldierPosition.z );
    normalizeLikeEngine(toLadder);

    const bool fromFront = dot(toLadder, ladderForward) > 0.0f;
    const float facing = dot(ladderForward, soldierForward);
#endif
#if DEDICATED && !defined(_MSC_VER)
    float pitchSign=(((cameraPitch))>((0)))?1.f:0.f;
    if((((0))>((cameraPitch))))pitchSign=-1.f;
#else
    float pitchSign = cameraPitch > 0.0f ? 1.0f : 0.0f;
    if (cameraPitch < 0.0f)
        pitchSign = -1.0f;
#endif
#if !DEDICATED || defined(_MSC_VER)
    const bool nearTop = candidate.m[13] > getAbsoluteTop() - 1.2f;
#endif

#if DEDICATED && !defined(_MSC_VER)
    if(ladder_collision_arithmetic::refusesFacing(facing,fromFront))
#else
    if ((facing < 0.5f && fromFront) || (facing > -0.5f && !fromFront))
#endif
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);
    if (!nearTop)
    {
        if (!(-pitchSign > 0.0f))
            return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);
    }
#if DEDICATED && !defined(_MSC_VER)
    else if((((*ladderDownAngleLimit))>((cameraPitch))))
#else
    else if (*ladderDownAngleLimit > cameraPitch)
#endif
    {
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);
    }

    if (!pco->getOccupingPlayer() ||
        (!nearTop && checkLimits(candidate, false, false) != LadderExitNone))
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);
    if (checkCollision(candidate, 0) > 0)
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);

    const Vec3 exitPosition = LadderContainer::_getExitPosition(this,
        Vec3( candidate.m[12], candidate.m[13], candidate.m[14] ), LadderExitSide);
    candidate.m[12] = exitPosition.x;
    candidate.m[13] = exitPosition.y;
    candidate.m[14] = exitPosition.z;
    if (!soldier->testIfValidTransformation(SoldierPose_Stand, candidate, true) ||
        *ladderRayDebug2 > 0)
        return SimpleObject::handleCollision(other, a, b, c, d, e, f, g);

    attachSoldier(soldier);
    return false;
}

}  
}  
}  
/* RECON: missing 33:13018 dice::hfe::world::LadderTemplate::getClassID */
/* RECON: missing 33:16172 _ZThn320_NK4dice3hfe5world15LadderContainer14queryInterfaceEj */
/* RECON: missing 33:16263 dice::hfe::world::LadderTemplate::queryInterface */
/* RECON: missing 33:17334 _ZThn380_NK4dice3hfe5world23LadderContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:18323 _ZThn320_N4dice3hfe5world15LadderContainer7releaseEv */
/* RECON: missing 33:21673 _ZThn8_N4dice3hfe5world23LadderContainerTemplate6addRefEv */
/* RECON: missing 33:21996 dice::hfe::world::LadderContainer::isAllowedToExit */
/* RECON: missing 33:22574 _ZThn320_N4dice3hfe5world15LadderContainer6getRefEv */
/* RECON: missing 33:22688 _ZThn356_N4dice3hfe5world23LadderContainerTemplate7releaseEv */
/* RECON: missing 33:22750 dice::hfe::world::LadderContainerTemplate::queryInterface */
/* RECON: missing 33:23011 _ZThn356_NK4dice3hfe5world23LadderContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:24089 _ZThn8_NK4dice3hfe5world23LadderContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:25387 dice::hfe::world::LadderContainerTemplate::getClassID */
/* RECON: missing 33:26284 dice::hfe::world::LadderContainerTemplate::~LadderContainerTemplate */
/* RECON: missing 33:28036 _ZThn48_NK4dice3hfe5world14LadderTemplate14queryInterfaceEj */
/* RECON: missing 33:30241 _ZThn380_N4dice3hfe5world23LadderContainerTemplate7releaseEv */
/* RECON: missing 33:31273 _ZThn316_N4dice3hfe5world15LadderContainer22allowEnterOtherVehicleEv */
/* RECON: missing 33:32052 _ZThn316_N4dice3hfe5world15LadderContainer4exitEv */
/* RECON: missing 33:32212 _ZThn48_N4dice3hfe5world14LadderTemplate7releaseEv */
/* RECON: missing 33:35471 _ZThn316_N4dice3hfe5world15LadderContainer15getExitPositionERNS0_4Vec3E */
/* RECON: missing 33:36215 dice::hfe::world::LadderContainerTemplate::release */
/* RECON: missing 33:36862 _ZThn8_NK4dice3hfe5world14LadderTemplate14queryInterfaceEj */
/* RECON: missing 33:36909 dice::hfe::world::LadderContainer::getRef */
/* RECON: missing 33:37831 _ZThn48_N4dice3hfe5world23LadderContainerTemplate6addRefEv */
/* RECON: missing 33:38278 _ZThn128_N4dice3hfe5world15LadderContainer7releaseEv */
/* RECON: missing 33:38878 _ZThn8_N4dice3hfe5world23LadderContainerTemplate6getRefEv */
/* RECON: missing 33:39333 dice::hfe::world::LadderTemplate::release */
/* RECON: missing 33:40203 _ZThn8_N4dice3hfe5world23LadderContainerTemplate7releaseEv */
/* RECON: missing 33:40411 _ZThn380_N4dice3hfe5world23LadderContainerTemplate6addRefEv */
/* RECON: missing 33:41302 _ZThn356_N4dice3hfe5world23LadderContainerTemplate6getRefEv */
/* RECON: missing 33:41499 _ZThn48_N4dice3hfe5world23LadderContainerTemplate7releaseEv */
/* RECON: missing 33:43735 _ZThn128_N4dice3hfe5world15LadderContainer6addRefEv */
/* RECON: missing 33:43737 dice::hfe::world::LadderContainer::initNetworkableComp */
/* RECON: missing 33:44691 dice::hfe::world::LadderContainerTemplate::getRef */
/* RECON: missing 33:45070 _ZThn128_N4dice3hfe5world15LadderContainer6getRefEv */
/* RECON: missing 33:46187 _ZThn316_N4dice3hfe5world15LadderContainer6getRefEv */
/* RECON: missing 33:46398 _ZThn8_N4dice3hfe5world14LadderTemplate7releaseEv */
/* RECON: missing 33:46410 _ZThn316_N4dice3hfe5world15LadderContainer7releaseEv */
/* RECON: missing 33:47080 _ZThn48_N4dice3hfe5world23LadderContainerTemplate6getRefEv */
/* RECON: missing 33:47940 _ZThn48_N4dice3hfe5world14LadderTemplate6getRefEv */
/* RECON: missing 33:48851 _ZThn8_N4dice3hfe5world14LadderTemplate6getRefEv */
/* RECON: missing 33:48868 _ZThn316_N4dice3hfe5world15LadderContainer15isAllowedToExitEv */
/* RECON: missing 33:49644 _ZThn316_N4dice3hfe5world15LadderContainer7getTeamEv */
/* RECON: missing 33:51435 _ZThn316_N4dice3hfe5world15LadderContainer20applyCameraAnimationERKNS0_4Mat4ERS3_ */
/* RECON: missing 33:51738 dice::hfe::world::LadderContainerTemplate::~LadderContainerTemplate */
/* RECON: missing 33:52494 dice::hfe::world::LadderContainer::release */
/* RECON: missing 33:52908 dice::hfe::world::LadderTemplate::createObject */
/* RECON: missing 33:54128 dice::hfe::world::LadderContainerTemplate::addRef */
/* RECON: missing 33:54463 dice::hfe::world::LadderContainer::queryInterface */
/* RECON: missing 33:54583 dice::hfe::world::LadderContainer::addRef */
/* RECON: missing 33:54970 _ZThn48_NK4dice3hfe5world23LadderContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:55245 _ZThn8_N4dice3hfe5world14LadderTemplate6addRefEv */
/* RECON: missing 33:56376 _ZThn316_N4dice3hfe5world15LadderContainer6addRefEv */
/* RECON: missing 33:57303 dice::hfe::world::LadderTemplate::addRef */
/* RECON: missing 33:57522 dice::hfe::world::LadderContainer::addForce */
/* RECON: missing 33:58064 dice::hfe::world::LadderContainer::getTeam */
/* RECON: missing 33:58992 _ZThn316_NK4dice3hfe5world15LadderContainer14queryInterfaceEj */
/* RECON: missing 33:59697 _ZThn356_N4dice3hfe5world23LadderContainerTemplate6addRefEv */
/* RECON: missing 33:60095 _ZNSt8_Rb_treeIiSt4pairIKiPN4dice3hfe5world6LadderEESt10_Select1stIS7_ESt4lessIiESaIS7_EE4findERS1_ */
/* RECON: missing 33:60167 dice::hfe::world::LadderContainerTemplate::queryImplementation */
/* RECON: missing 33:60685 dice::hfe::world::LadderContainerTemplate::createObject */
/* RECON: missing 33:62382 dice::hfe::world::LadderContainer::allowEnterOtherVehicle */
/* RECON: missing 33:63554 _ZThn48_N4dice3hfe5world14LadderTemplate6addRefEv */
/* RECON: missing 33:63598 dice::hfe::world::LadderTemplate::getRef */
/* RECON: missing 33:64271 _ZThn128_NK4dice3hfe5world15LadderContainer14queryInterfaceEj */
/* RECON: missing 33:66666 _ZThn320_N4dice3hfe5world15LadderContainer6addRefEv */
/* RECON: missing 33:67041 _ZThn316_N4dice3hfe5world15LadderContainer5enterEPNS1_7IPlayerE */
/* RECON: missing 33:67195 _ZThn380_N4dice3hfe5world23LadderContainerTemplate6getRefEv */
