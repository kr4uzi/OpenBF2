/* RECON: partial 33:1701 */ #line 1 "Game/Objects/Game/Zipline.cpp"
 
 
 

#include "Zipline.h"
#include "WireBoxArithmetic.h"
#include "TraversalArithmetic.h"
#include "ZiplineEntryArithmetic.h"
#include "ZiplineInitArithmetic.h"

#include <cmath>

 
#include <vector>
#include "../TemplateLeaves.h"                      
#include "../IPlayerControlObjectTemplate.h"        
#include "../IPlayer.h"                             
#include "../IObject.h"                             
#include "../ObjectLayoutAccess.h"                  
#include "../ObjectTemplate.h"                      
#include "../../../Core/Ids.h"                      
#include "../../../Core/System.h"                   
#include "../../../Scene/Object/ObjectManager.h"    
#include "../../../Scene/Object/ObjectPredicator.h" 
#include "Soldier.h"                                
#include "Ladder.h"                                 
#include "GrapplingHookRope.h"                      
#include "ZiplineContainer.h"                       
#include "ZiplineRope.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/PhysicsUtil.h"
#include "../../../Physics/ZiplineMotionArithmetic.h"
#include "../GameLogicComp/ArmorGLComp.h"
#include "../Projectiles/GenericProjectile.h"
#include "../../../Scene/Object/ObjectUtil.h"        
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../GameLogic/Player.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../../Python/PyRef.h"
#include "../../Python/PythonHost.h"
#include "../../Utility/Vars.h"
#if !DEDICATED
#include "../../../Sound/BfSound.h"
#endif

namespace dice {
namespace hfe {
namespace world {

typedef object_detail::LayoutAccess L;

 
std::map<int, Zipline*> ziplineMap;

 
extern IBase* heightmapCluster;





const Vec3 Zipline::positionsToCheck[24] = { // [CHOSEN, not recovered] const and element count kept
    Vec3(  1.0f,  0.0f,  0.0f ), Vec3( -1.0f,  0.0f,  0.0f ),
    Vec3(  0.0f,  0.0f,  1.0f ), Vec3(  0.0f,  0.0f, -1.0f ),
    Vec3(  1.0f,  0.0f,  1.0f ), Vec3(  1.0f,  0.0f, -1.0f ),
    Vec3( -1.0f,  0.0f,  1.0f ), Vec3( -1.0f,  0.0f, -1.0f ),
    Vec3(  1.0f,  1.0f,  0.0f ), Vec3( -1.0f,  1.0f,  0.0f ),
    Vec3(  0.0f,  1.0f,  1.0f ), Vec3(  0.0f,  1.0f, -1.0f ),
    Vec3(  1.0f,  1.0f,  1.0f ), Vec3(  1.0f,  1.0f, -1.0f ),
    Vec3( -1.0f,  1.0f,  1.0f ), Vec3( -1.0f,  1.0f, -1.0f ),
    Vec3(  1.0f, -1.0f,  0.0f ), Vec3( -1.0f, -1.0f,  0.0f ),
    Vec3(  0.0f, -1.0f,  1.0f ), Vec3(  0.0f, -1.0f, -1.0f ),
    Vec3(  1.0f, -1.0f,  1.0f ), Vec3(  1.0f, -1.0f, -1.0f ),
    Vec3( -1.0f, -1.0f,  1.0f ), Vec3( -1.0f, -1.0f, -1.0f )
};

namespace {
void normalizeZiplineVector(Vec3& value)
/* RECON: unverified */ {
    const float lengthSq = value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(lengthSq - 1.0f) < 1.1920929e-7f)
        return;
    if (std::fabs(lengthSq) < 1.1920929e-7f)
    {
        value.x = value.y = value.z = 0.0f;
        return;
    }
    const float inverseLength = 1.0f / std::sqrt(lengthSq);
    value.x *= inverseLength;
    value.y *= inverseLength;
    value.z *= inverseLength;
}
}  

 
 
 
Zipline::Zipline(const ZiplineTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
    , m_refCount(1)
    , m_soldiers()
    , m_soldierIterator()
    , m_rope(0)
    , m_boundsDirty(true)
    , m_ziplineHeight(2.0f)
    , m_absoluteTop(0.0f)
    , m_absoluteBottom(0.0f)
    , m_startPoint()
    , m_endPoint()
    , _byte17C(false)
    , _byte17D(false)
    , m_timeout(0.0f)
    , m_riderCount(0)
    , _byte18C(false)
/* RECON: different 33:22301 33:52829 */ {
    m_template = objectTemplate;
    m_networkableId = 0;
    updateFlags(0x1900u, 0u);
}

 
 
Zipline::~Zipline()
/* RECON: different 33:10666 33:11081 33:27490 */ {
    ziplineMap.erase(m_networkableId);
}

void Zipline::addRef() { ++m_refCount; }
int Zipline::getRef() { return m_refCount; }
int Zipline::release()
{
    int left = m_refCount; --left; m_refCount = left;
    if (left == 0)
        delete this;
    return left;
}

 
void* Zipline::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<Zipline*>(this);
    return iid == IID_IObject ? const_cast<Zipline*>(this) : 0;
}

 
 
 
 
void Zipline::init()
/* RECON: different 33:39874 */ {
    IPlayer* player = m_template->m_player;
    Mat4& transformation = const_cast<Mat4&>(getAbsoluteTransformation());

    if (gameLogic->isServer() && player)
    {
        IObject* soldierObject = player->getVehicle();
        const Vec3 soldierPosition = soldierObject->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        transformation.m[12]=((float)((((soldierPosition.x))+((0)))));
        transformation.m[13]=((float)((((soldierPosition.y))+((-1)))));
        transformation.m[14]=((float)((((soldierPosition.z))+((0)))));
#else
        transformation.m[12] = soldierPosition.x;
        transformation.m[13] = soldierPosition.y - 1.0f;
        transformation.m[14] = soldierPosition.z;
#endif
        soldierObject->setAbsolutePosition(
            getNewSoldierPosition(soldierPosition, soldierPosition));
        _dword180 = static_cast<Soldier*>(soldierObject)->getZiplineId();
    }

    const Vec3 endpoint(
        transformation.m[4], transformation.m[5], transformation.m[6]
    );
    transformation.m[4] = 0.0f;
    transformation.m[5] = 1.0f;
    transformation.m[6] = 0.0f;

#if DEDICATED && !defined(_MSC_VER)
    const Vec3 direction=zipline_init_arithmetic::direction(endpoint,
        Vec3(transformation.m[12],transformation.m[13],transformation.m[14]));
#else
    Vec3 direction(
        endpoint.x - transformation.m[12],
        endpoint.y - transformation.m[13],
        endpoint.z - transformation.m[14]
    );
    normalizeZiplineVector(direction);
#endif
    transformation.m[8] = direction.x;
    transformation.m[9] = direction.y;
    transformation.m[10] = direction.z;
    reinterpret_cast<Vec3*>(&transformation.m[0])->makeOrthonormalBasis(
        *reinterpret_cast<Vec3*>(&transformation.m[4]),
        *reinterpret_cast<Vec3*>(&transformation.m[8]));
    setAbsoluteTransformation(transformation);

     
    Mat4 ropeTransformation = getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
    const float endpointLength=drag_arithmetic::root(zipline_init_arithmetic::endpointSquared(endpoint));
#else
    const float endpointLength = std::sqrt(endpoint.x * endpoint.x +
                                           endpoint.y * endpoint.y +
                                           endpoint.z * endpoint.z);
#endif
    if (endpointLength > 0.5f)
    {
        if (gameLogic->isServer())
        {
            python::PyRef args = python::buildArgs(player);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(9), args.get());
        }

        _byte17D = true;
        m_endPoint = endpoint;

#if !DEDICATED
         
         
        ISound* const sound = g_bfSound->getSound(std::string("S_ZiplineAttached"));
        if (sound)
            sound->playAt(endpoint);
#endif

#if DEDICATED && !defined(_MSC_VER)
        const Vec3 ropeDirection=zipline_init_arithmetic::direction(m_endPoint,
            Vec3(ropeTransformation.m[12],ropeTransformation.m[13],ropeTransformation.m[14]));
#else
        Vec3 ropeDirection(
            m_endPoint.x - ropeTransformation.m[12],
            m_endPoint.y - ropeTransformation.m[13],
            m_endPoint.z - ropeTransformation.m[14]
        );
        normalizeZiplineVector(ropeDirection);
#endif
        ropeTransformation.m[8] = ropeDirection.x;
        ropeTransformation.m[9] = ropeDirection.y;
        ropeTransformation.m[10] = ropeDirection.z;
        reinterpret_cast<Vec3*>(&ropeTransformation.m[0])->makeOrthonormalBasis(
            *reinterpret_cast<Vec3*>(&ropeTransformation.m[4]),
            *reinterpret_cast<Vec3*>(&ropeTransformation.m[8]));

        const Vec3 oldThirdRow(
            ropeTransformation.m[8], ropeTransformation.m[9], ropeTransformation.m[10]
        );
        ropeTransformation.m[8] = ropeTransformation.m[0];
        ropeTransformation.m[9] = ropeTransformation.m[1];
        ropeTransformation.m[10] = ropeTransformation.m[2];
        ropeTransformation.m[0] = -oldThirdRow.x;
        ropeTransformation.m[1] = -oldThirdRow.y;
        ropeTransformation.m[2] = -oldThirdRow.z;

#if DEDICATED && !defined(_MSC_VER)
        const zipline_init_arithmetic::Vector liveStart=zipline_init_arithmetic::start(
            Vec3(ropeTransformation.m[12],ropeTransformation.m[13],ropeTransformation.m[14]));
        m_startPoint=zipline_init_arithmetic::stored(liveStart);
        Vec3 span;
        const Vec3 midpoint=zipline_init_arithmetic::midpoint(m_endPoint,liveStart,m_startPoint,span);
        ropeTransformation.m[0]=span.x;
        ropeTransformation.m[1]=span.y;
        ropeTransformation.m[2]=span.z;
        ropeTransformation.m[12]=midpoint.x;
        ropeTransformation.m[13]=midpoint.y;
        ropeTransformation.m[14]=midpoint.z;
        const float scaleLength=zipline_init_arithmetic::scaleLength(m_endPoint,m_startPoint);
#else
        m_startPoint.x = ropeTransformation.m[12];
        m_startPoint.y = ropeTransformation.m[13] + 1.6f;
        m_startPoint.z = ropeTransformation.m[14];

        Vec3 span(
            m_endPoint.x - m_startPoint.x,
            m_endPoint.y - m_startPoint.y,
            m_endPoint.z - m_startPoint.z
        );
        const float spanLength = std::sqrt(span.x * span.x + span.y * span.y + span.z * span.z);
        normalizeZiplineVector(span);
        ropeTransformation.m[0] = span.x;
        ropeTransformation.m[1] = span.y;
        ropeTransformation.m[2] = span.z;
        const float halfLength = spanLength * 0.5f;
        ropeTransformation.m[12] = m_startPoint.x + span.x * halfLength;
        ropeTransformation.m[13] = m_startPoint.y + span.y * halfLength;
        ropeTransformation.m[14] = m_startPoint.z + span.z * halfLength;

        const Vec3 scaleSpan(
            m_endPoint.x - m_startPoint.x,
            m_endPoint.y - m_startPoint.y,
            m_endPoint.z - m_startPoint.z
        );
        const float scaleLength = std::sqrt(scaleSpan.x * scaleSpan.x +
                                            scaleSpan.y * scaleSpan.y +
                                            scaleSpan.z * scaleSpan.z);
#endif

        ZiplineRopeTemplate* ropeTemplate = static_cast<ZiplineRopeTemplate*>(
            objectTemplateManager->getTemplate(std::string("ZiplineRope")));
        Vec3 scaledAxis(
            ropeTransformation.m[0], ropeTransformation.m[1], ropeTransformation.m[2]
        );
#if DEDICATED && !defined(_MSC_VER)
        scaledAxis=zipline_init_arithmetic::normalised(scaledAxis,
            zipline_init_arithmetic::squared(zipline_init_arithmetic::load(scaledAxis)));
        float ropeScale;
        const Vec3 scaled=zipline_init_arithmetic::scaleAxis(scaledAxis,scaleLength,ropeTemplate->m_lengthScale,ropeScale);
        ropeTransformation.m[0]=scaled.x;
        ropeTransformation.m[1]=scaled.y;
        ropeTransformation.m[2]=scaled.z;
#else
        normalizeZiplineVector(scaledAxis);
        const float ropeScale = scaleLength * ropeTemplate->m_lengthScale;
        ropeTransformation.m[0] = scaledAxis.x * ropeScale;
        ropeTransformation.m[1] = scaledAxis.y * ropeScale;
        ropeTransformation.m[2] = scaledAxis.z * ropeScale;
#endif

        ZiplineRope* rope = static_cast<ZiplineRope*>(ropeTemplate->createObject());
        if (rope)
        {
            rope->init();
            objectManager->setActiveObject(rope);
            m_rope = rope;
            rope->setAbsoluteTransformation(ropeTransformation);
            rope->m_boundingRadiusModifier = ropeScale;
        }
    }

    SimpleObject::init();
}

 
 
 
 
void Zipline::destroy(bool  )
/* RECON: different 33:59393 */ {
    if (m_armorComponent)
        static_cast<IArmorGLComp*>(m_armorComponent)->ClearEffects();

    if (m_rope)
    {
        objectManager->destroyObject(m_rope);
        m_rope = 0;
    }

    m_soldierIterator = m_soldiers.begin();
    while (m_soldierIterator != m_soldiers.end())
    {
        ISoldier* soldier = *m_soldierIterator;
        if (detachSoldier(soldier))
            m_soldierIterator = m_soldiers.begin();
        else
            ++m_soldierIterator;
    }

    while (getChild())
    {
        IObject* child = getChild();
        IProjectileCollisionComp* collision = static_cast<IProjectileCollisionComp*>(
            child->queryComponent(IID_IProjectileCollisionComp,
                                  IID_IProjectileCollisionComp));
        collision->resetProjectile(false);
    }

    SimpleObject::destroy(true);
}

 
float Zipline::getEntryRadius() const          { return m_template->m_entryRadius; }           
float Zipline::getCollisionStartRadius() const { return m_template->m_collisionStartRadius; }   

 
 
 
 
bool Zipline::wireBoxCheckForCollision(const Vec3& position, const float& radius,
                                       const float& up)
/* RECON: different 33:24219 */ {
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
#if DEDICATED && !defined(_MSC_VER)
    int hitPart;
#else
    int hitPart = 0;
#endif
    Vec3 direction( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] local name and constructor form chosen
    const Vec3 vertical( 0.0f, up, 0.0f ); // [CHOSEN, not recovered] statement order chosen, function not exact
    Vec3 from( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] local name and constructor form chosen
    ObjectFlagPredicator predicator(0x100);

    for (int directionIndex = 0; directionIndex <= 8; ++directionIndex)
    {
        const Vec3& basis = positionsToCheck[directionIndex]; // [CHOSEN, not recovered] reference local chosen
        direction.set(basis.x * radius, basis.y * radius, basis.z * radius); // [CHOSEN, not recovered] set call form chosen
        if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         Vec3(direction.x + position.x, // [CHOSEN, not recovered] temporary sum form chosen
                                              direction.y + position.y, // [CHOSEN, not recovered] temporary sum form chosen
                                              direction.z + position.z), // [CHOSEN, not recovered] temporary sum form chosen
                                         vertical, &predicator,
                                         false, false, true, true, 0))
            return true;
    }

    for (int heightIndex = 0; heightIndex <= 4; ++heightIndex)
    {
        from.set( // [CHOSEN, not recovered] set call form chosen
            position.x,
#if DEDICATED && !defined(_MSC_VER)
            wire_box_arithmetic::height(position.y,heightIndex,up),
#else
            position.y + static_cast<float>(heightIndex) * 0.25f * up,
#endif
            position.z
        );
        for (int directionIndex = 0; directionIndex <= 8; ++directionIndex)
        {
            const Vec3& basis = positionsToCheck[directionIndex]; // [CHOSEN, not recovered] reference local chosen
            direction = Vec3( // [CHOSEN, not recovered] assignment from temporary, form chosen
                basis.x * radius,
                basis.y * radius,
                basis.z * radius
            );
            if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                             from, direction, &predicator,
                                             false, false, true, true, 0))
                return true;
        }
    }
    return false;
}

 
 
 
 
Vec3 Zipline::getNewSoldierPosition(const Vec3& start, const Vec3& fallback)
/* RECON: different 33:53618 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "ZiplinePositionSearch.inl"
#else
    static const float radius = 0.3f;   
    static const float up = 1.5f;       

    Vec3 result = fallback;
    Vec3 shelf = start;
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart = 0;
    ObjectFlagPredicator predicator(0x100);

    for (int shelfIndex = 0; shelfIndex <= 1; ++shelfIndex)
    {
        const Vec3 shelfStep(
            0.0f, static_cast<float>(shelfIndex) * 0.5f, 0.0f
        );
        if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         shelf, shelfStep, &predicator,
                                         false, false, true, true, 0))
            break;
        shelf.x += shelfStep.x;
        shelf.y += shelfStep.y;
        shelf.z += shelfStep.z;

        const Vec3 floorProbe(
            0.0f, static_cast<float>(-shelfIndex) - 1.0f, 0.0f
        );
        for (int radiusIndex = 0; radiusIndex <= 3; ++radiusIndex)
        {
            const float scale = static_cast<float>(radiusIndex + 1) * 0.4f;
            for (int directionIndex = 0; directionIndex <= 23; ++directionIndex)
            {
                const Vec3& basis = positionsToCheck[directionIndex];
                Vec3 direction(
                    basis.x * scale, basis.y * scale, basis.z * scale
                );
#if DEDICATED && !defined(_MSC_VER)
                direction = zipline_motion_arithmetic::searchDirection(basis,radiusIndex);
#endif
                if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                                 shelf, direction, &predicator,
                                                 false, false, true, true, 0))
                    continue;

                Vec3 candidate(
                    shelf.x + direction.x,
                    shelf.y + direction.y,
                    shelf.z + direction.z
                );
                if (!objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                                  candidate, floorProbe, &predicator,
                                                  false, false, true, true, 0) ||
#if DEDICATED && !defined(_MSC_VER)
                    !(hitNormal.y > 0.5f) ||
#else
                    hitNormal.y <= 0.5f ||
#endif
                    wireBoxCheckForCollision(candidate, radius, up))
                    continue;

                std::vector<IObject*> objects;
                objectManager->getObjectsFromGrid(candidate, 0.6f,
                                                              objects, &predicator);
                bool besideLadder = false;
                for (std::vector<IObject*>::iterator it = objects.begin();
                     it != objects.end(); ++it)
                {
                    if ((*it)->getTemplate()->getClassID() != CID_LadderTemplate)
                        continue;
                    const Vec3& ladderPosition = (*it)->getAbsolutePosition();
                    const float dx = candidate.x - ladderPosition.x;
                    const float dz = candidate.z - ladderPosition.z;
#if DEDICATED && !defined(_MSC_VER)
                    if (zipline_motion_arithmetic::besideLadder(shelf,direction,ladderPosition))
#else
                    if (std::sqrt(dx * dx + dz * dz) < 0.6f)
#endif
                    {
                        besideLadder = true;
                        break;
                    }
                }
                if (!besideLadder)
                {
#if DEDICATED && !defined(_MSC_VER)
                    return zipline_motion_arithmetic::searchPosition(shelf,direction,true);
#else
                    result = candidate;
                    result.y += 0.9f;
                    return result;
#endif
                }
            }
        }
    }

    shelf = start;
    for (int shelfIndex = 0; shelfIndex <= 1; ++shelfIndex)
    {
        const Vec3 shelfStep(
            0.0f, static_cast<float>(shelfIndex) * 0.5f, 0.0f
        );
        if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         shelf, shelfStep, &predicator,
                                         false, false, true, true, 0))
            break;
        shelf.x += shelfStep.x;
        shelf.y += shelfStep.y;
        shelf.z += shelfStep.z;

        for (int radiusIndex = 0; radiusIndex <= 3; ++radiusIndex)
        {
            const float scale = static_cast<float>(radiusIndex + 1) * 0.4f;
            for (int directionIndex = 0; directionIndex <= 23; ++directionIndex)
            {
                const Vec3& basis = positionsToCheck[directionIndex];
                Vec3 direction(
                    basis.x * scale, basis.y * scale, basis.z * scale
                );
#if DEDICATED && !defined(_MSC_VER)
                direction = zipline_motion_arithmetic::searchDirection(basis,radiusIndex);
#endif
                if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                                 shelf, direction, &predicator,
                                                 false, false, true, true, 0))
                    continue;

                Vec3 candidate(
                    shelf.x + direction.x,
                    shelf.y + direction.y,
                    shelf.z + direction.z
                );
                if (wireBoxCheckForCollision(candidate, radius, up))
                    continue;

                std::vector<IObject*> objects;
                objectManager->getObjectsFromGrid(candidate, 0.6f,
                                                              objects, &predicator);
                bool besideLadder = false;
                for (std::vector<IObject*>::iterator it = objects.begin();
                     it != objects.end(); ++it)
                {
                    if ((*it)->getTemplate()->getClassID() != CID_LadderTemplate)
                        continue;
                    const Vec3& ladderPosition = (*it)->getAbsolutePosition();
                    const float dx = candidate.x - ladderPosition.x;
                    const float dz = candidate.z - ladderPosition.z;
#if DEDICATED && !defined(_MSC_VER)
                    if (zipline_motion_arithmetic::besideLadder(shelf,direction,ladderPosition))
#else
                    if (std::sqrt(dx * dx + dz * dz) < 0.6f)
#endif
                    {
                        besideLadder = true;
                        break;
                    }
                }
                if (!besideLadder)
                {
#if DEDICATED && !defined(_MSC_VER)
                    return zipline_motion_arithmetic::searchPosition(shelf,direction,true);
#else
                    result = candidate;
                    result.y += 0.9f;
                    return result;
#endif
                }
            }
        }
    }
    return result;
#endif
}

 
void Zipline::destroyZipline()
{
    objectManager->destroyObject(this);
}

 
 
 
 
 
void Zipline::attachSoldier(ISoldier* soldier)
/* RECON: different 33:52334 */ {
    if (!soldier->getOccupingPlayer())
        return;
    if (!_byte17D && gameLogic->isServer())
        return;
    if (!m_networkableId)
        return;
    if (!_byte18C && m_timeout < 1.0f)
        return;

    _byte18C = true;
    Soldier* concreteSoldier = static_cast<Soldier*>(soldier);
    const Vec3 soldierPosition = concreteSoldier->getAbsolutePosition();

    const Vec3& objectPosition = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    _byte17C = zipline_motion_arithmetic::reversed(objectPosition,m_endPoint,soldierPosition);
#else
    const float originX = objectPosition.x - soldierPosition.x;
    const float originY = objectPosition.y - soldierPosition.y;
    const float originZ = objectPosition.z - soldierPosition.z;
    const float endpointX = m_endPoint.x - soldierPosition.x;
    const float endpointY = m_endPoint.y - soldierPosition.y;
    const float endpointZ = m_endPoint.z - soldierPosition.z;
    _byte17C = originX * originX + originY * originY + originZ * originZ >
               endpointX * endpointX + endpointY * endpointY + endpointZ * endpointZ;
#endif

    const unsigned int oldId = soldier->getZiplineId();
    const Vec3& lineOrigin = getAbsolutePosition();
    const float lineStartX = lineOrigin.x;
    const float lineHeight = getZiplineHeight();
    const float lineStartZ = lineOrigin.z;
#if DEDICATED && !defined(_MSC_VER)
    const float lineStartY = (((((lineHeight))*((0.94999999f))))+((lineOrigin.y)));
    Vec3 lineStart(lineStartX,0,lineStartZ);
    float endpointDeltaY;
    Vec3 candidate=zipline_motion_arithmetic::attachment(lineStart,lineStartY,m_endPoint,soldierPosition,endpointDeltaY);
    if ((((0.30000001f))>(fabsf((((float)(endpointDeltaY))))))) return;
    if ((_byte17C && ((endpointDeltaY)>((0)))) ||
        (!_byte17C && (((0))>(endpointDeltaY)))) return;
#else
    const float lineStartY = lineOrigin.y + lineHeight * 0.94999999f;
    Vec3 lineStart(
        lineStartX, lineStartY, lineStartZ
    );
    const float radialX = lineStart.x - soldierPosition.x;
    const float radialY = lineStart.y - soldierPosition.y;
    const float radialZ = lineStart.z - soldierPosition.z;
    const float radialDistance = std::sqrt(
        radialX * radialX + radialY * radialY + radialZ * radialZ);

    Vec3 direction(
        m_endPoint.x - lineStart.x,
        m_endPoint.y - lineStart.y,
        m_endPoint.z - lineStart.z
    );
    normalizeZiplineVector(direction);
    Vec3 candidate(
        lineStart.x + direction.x * radialDistance,
        lineStart.y + direction.y * radialDistance,
        lineStart.z + direction.z * radialDistance
    );

    const float endpointDeltaY = candidate.y - m_endPoint.y;
    if (std::fabs(endpointDeltaY) < 0.30000001f)
        return;
    if ((_byte17C && endpointDeltaY > 0.0f) || (!_byte17C && endpointDeltaY < 0.0f))
        return;
#endif
    if (oldId == static_cast<unsigned int>(m_networkableId))
        return;

    if (oldId)
        ziplineMap[static_cast<int>(oldId)]->detachSoldier(soldier);  

    IObjectTemplate* objectTemplate =
        objectTemplateManager->getTemplate(std::string("ZiplineContainer"));
    IPlayerControlObjectTemplate* containerTemplate =
        static_cast<IPlayerControlObjectTemplate*>(
            objectTemplate->queryInterface(IID_IPlayerControlObjectTemplate));
    if (containerTemplate && !m_template->_string168.empty())
        containerTemplate->setSeatAnimationSystem(m_template->_string168);

    ZiplineContainer* container =
        static_cast<ZiplineContainer*>(objectTemplate->createObject());
    Mat4 transformation = getAbsoluteTransformation();
    if (_byte17C)
    {
        transformation.m[8] = -transformation.m[8];
        transformation.m[9] = -transformation.m[9];
        transformation.m[10] = -transformation.m[10];
        transformation.m[0] = -transformation.m[0];
        transformation.m[1] = -transformation.m[1];
        transformation.m[2] = -transformation.m[2];
    }
    container->setAbsoluteTransformation(transformation);
    container->m_zipline = this;
    ++m_riderCount;

    if (!game->queryInterface(IID_IGameClient) ||
        !soldier->getOccupingPlayer()->getIsRemote())
    {
        disablePhysics(container, false);
    }
    container->init();
    container->updateFlags(0x100u, 0u);
    container->_enter(soldier->getOccupingPlayer());
    container->m_traversalStart = candidate;
    container->m_traversalEnd = _byte17C ? lineStart : m_endPoint;
    soldier->setZiplineId(static_cast<unsigned int>(m_networkableId));
     
     
    m_soldiers.push_back(soldier);
}

 
 
 
 
 
bool Zipline::detachSoldier(ISoldier* soldier)
/* RECON: different 33:33382 */ {
    if (!soldier)
        return false;

    _byte17C = false;
    if (soldier->getZiplineId() != static_cast<unsigned int>(m_networkableId))
        return false;

    std::list<ISoldier*>::iterator found = m_soldiers.begin();
    while (found != m_soldiers.end() && *found != soldier)
        ++found;
    m_soldierIterator = found;
    m_soldiers.erase(found);

#if DEDICATED && !defined(_MSC_VER)
    Vec3 direction;
    const float lineLength=zipline_motion_arithmetic::lineLength(direction,m_startPoint,m_endPoint);
#else
    Vec3 direction(
        m_endPoint.x - m_startPoint.x,
        m_endPoint.y - m_startPoint.y,
        m_endPoint.z - m_startPoint.z
    );
    const float lineLength = std::sqrt(
        direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
#endif
    const Vec3& soldierPosition = static_cast<Soldier*>(soldier)->getAbsolutePosition();
    const Vec3 relative(
        soldierPosition.x - m_startPoint.x,
        soldierPosition.y - m_startPoint.y,
        soldierPosition.z - m_startPoint.z
    );
#if DEDICATED && !defined(_MSC_VER)
    Vec3 candidate;
    Vec3 exitPoint=zipline_motion_arithmetic::detached(candidate,direction,relative,m_startPoint,lineLength);
    const Vec3 down(0,-1.5f,0);
#else
    normalizeZiplineVector(direction);
    float projection = direction.x * relative.x +
                       direction.y * relative.y +
                       direction.z * relative.z;
    if (projection > lineLength)
        projection = lineLength;

    Vec3 candidate(
        m_startPoint.x + direction.x * projection,
        m_startPoint.y + direction.y * projection,
        m_startPoint.z + direction.z * projection
    );
    const Vec3 down( 0.0f, -1.5f, 0.0f );
    Vec3 exitPoint(
        candidate.x + down.x,
        candidate.y + down.y,
        candidate.z + down.z
    );
#endif
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart;  
    ObjectFlagPredicator predicator(0x100u);
    if (objectManager->intersectLine(
            hitObject, hitPoint, hitNormal, hitPart, candidate, down, &predicator,
            true, false, true, true, 0))
    {
        exitPoint = hitPoint;
    }

    IObject* soldierObject =
        static_cast<IObject*>(soldier->queryInterface(IID_IObject));
    ZiplineContainer* container =
        static_cast<ZiplineContainer*>(soldierObject->getParent());
    container->setExitPosition(
        getNewSoldierPosition(exitPoint, container->m_lastSoldierPosition));

    m_riderCount = m_riderCount < 1 ? 0 : m_riderCount - 1;
    container->_exit();
    container->destroy(true);
    if (!game->queryInterface(IID_IGameClient) ||
        !soldier->getOccupingPlayer()->getIsRemote())
    {
        disablePhysics(soldierObject, false);
    }
    soldier->setZiplineId(0);

    IPlayer* occupyingPlayer = soldier->getOccupingPlayer();
    if (occupyingPlayer)
    {
        static_cast< ::dice::hfe::Player*>(occupyingPlayer)->m_worldTime =
            static_cast<float>(WorldPref::getWorldTime());
    }
    return true;
}

 
 
 
static inline float clampState(float value, float low, float high)
/* RECON: unverified */ {
    if (value < low)
        return low;
    return value > high ? high : value;
}

static inline float coordinate(const float& value) /* RECON: unverified */ { return value; }

float Zipline::getCurrentState(ISoldier* soldier)
{
    IObject* object = static_cast<IObject*>(soldier->queryInterface(IID_IObject));
    IObject* root = getRootParent(object);
    if (!root)
        return 0.0f;

    ZiplineContainer* container = static_cast<ZiplineContainer*>(root);
    Vec3 start(coordinate(container->m_traversalStart.x),
               coordinate(container->m_traversalStart.y),
               coordinate(container->m_traversalStart.z));
    Vec3 end(coordinate(container->m_traversalEnd.x),
             coordinate(container->m_traversalEnd.y),
             coordinate(container->m_traversalEnd.z));
    start.y -= 0.07f;
    end.y -= 0.07f;

    const Vec3 line(end.x - start.x, end.y - start.y, end.z - start.z);
    const float length = std::sqrt(
        line.x * line.x + line.y * line.y + line.z * line.z);

    const Vec3& position = root->getAbsolutePosition();
    const Vec3 relative(position.x - start.x,
                        position.y - start.y,
                        position.z - start.z);
    const float state = std::sqrt(
        relative.x * relative.x + relative.y * relative.y +
        relative.z * relative.z) / length;
    return clampState(state, 0.0f, 1.0f);
}

 
 
void Zipline::setCurrentState(ISoldier* soldier, float state)
/* RECON: different 33:65393 */ {
    IObject* object = static_cast<IObject*>(soldier->queryInterface(IID_IObject));
    IObject* root = getRootParent(object);
    if (!root)
        return;

    ZiplineContainer* container = static_cast<ZiplineContainer*>(root);
#if DEDICATED && !defined(_MSC_VER)
    root->setAbsolutePosition(traversal_arithmetic::ziplinePosition(container->m_traversalStart,container->m_traversalEnd,state));
#else
    Vec3 start = container->m_traversalStart;
    Vec3 end = container->m_traversalEnd;
    start.y -= 0.07f;
    end.y -= 0.07f;

    Vec3 direction;
    direction.x = end.x - start.x;
    direction.y = end.y - start.y;
    direction.z = end.z - start.z;
    const float lengthSq = direction.x * direction.x + direction.y * direction.y +
                           direction.z * direction.z;
    const float distance = std::sqrt(lengthSq) * state;

    if (std::fabs(lengthSq - 1.0f) >= 1.1920929e-7f)
    {
        if (std::fabs(lengthSq) >= 1.1920929e-7f)
        {
            const float inverseLength = 1.0f / std::sqrt(lengthSq);
            direction.x *= inverseLength;
            direction.y *= inverseLength;
            direction.z *= inverseLength;
        }
        else
        {
            direction.x = direction.y = direction.z = 0.0f;
        }
    }

    Vec3 position;
    position.x = start.x + direction.x * distance;
    position.y = start.y + direction.y * distance;
    position.z = start.z + direction.z * distance;
    root->setAbsolutePosition(position);
#endif
}

 
bool Zipline::handleCollision(IObject* object, const Vec3& a, const Vec3& b, const Vec3& c,
                              int d, int e, CollisionFaceInfo* f, CollisionFaceInfo* g)
{
    if (object->queryInterface(IID_ISoldier))
    {
        ISoldier* soldier = static_cast<ISoldier*>(object->queryInterface(IID_ISoldier));
        Soldier* concrete = soldier ? static_cast<Soldier*>(soldier) : 0;
        if (concrete)
            return true;
    }
    return SimpleObject::handleCollision(object, a, b, c, d, e, f, g);
}

 
void Zipline::handleVisualUpdate(float deltaTime, float interpolation)
{
    SimpleObject::handleVisualUpdate(deltaTime, interpolation);
}

 
 
void Zipline::updateTimeOut(float deltaTime)
/* RECON: different 33:15672 */ {
    if (m_timeout >= m_template->_float17C)
    {
        if (m_riderCount > 0)
            return;

        destroyZipline();
        m_timeout = 0.0f;
    }
    else if (m_riderCount == 0)
    {
        m_timeout += deltaTime;
    }
}

 
 
 
void Zipline::handleUpdate(float deltaTime, unsigned int flags)
/* RECON: different 33:39870 */ {
    updateTimeOut(deltaTime);

    if (!m_networkableId)
    {
        io::INetworkable* networkable = getNetworkable();
        m_networkableId = networkable ? networkable->m_networkableId : 0;
        ziplineMap.insert(std::make_pair(m_networkableId, this));
    }

    Mat4& transform = const_cast<Mat4&>(getAbsoluteTransformation());
    transform.m[4] = 0.0f;
    transform.m[5] = 1.0f;
    transform.m[6] = 0.0f;

#if DEDICATED && !defined(_MSC_VER)
    const Vec3 position(transform.m[12],transform.m[13],transform.m[14]);
    const Vec3 direction=traversal_arithmetic::normalisedDifference(m_endPoint,position,false);  
#else
    Vec3 direction;
    direction.x = m_endPoint.x - transform.m[12];
    direction.y = m_endPoint.y - transform.m[13];
    direction.z = m_endPoint.z - transform.m[14];
    const float lengthSq = direction.x * direction.x + direction.y * direction.y +
                           direction.z * direction.z;
    if (std::fabs(lengthSq - 1.0f) >= 1.1920929e-7f)
    {
        if (std::fabs(lengthSq) >= 1.1920929e-7f)
        {
            const float inverseLength = 1.0f / std::sqrt(lengthSq);
            direction.x *= inverseLength;
            direction.y *= inverseLength;
            direction.z *= inverseLength;
        }
        else
        {
            direction.x = direction.y = direction.z = 0.0f;
        }
    }
#endif
    transform.m[8] = direction.x;
    transform.m[9] = direction.y;
    transform.m[10] = direction.z;

    reinterpret_cast<Vec3*>(&transform.m[0])->makeOrthonormalBasis(
        *reinterpret_cast<Vec3*>(&transform.m[4]),
        *reinterpret_cast<Vec3*>(&transform.m[8]));
    setAbsoluteTransformation(transform);
    SimpleObject::handleUpdate(deltaTime, flags);
}

float Zipline::getZiplineHeight()
{
    if (m_boundsDirty)
        recalcBounds();
    return m_ziplineHeight;
}

float Zipline::getAbsoluteTop()
{
    if (m_boundsDirty)
        recalcBounds();
    return m_absoluteTop;
}

float Zipline::getAbsoluteBottom()
{
    if (m_boundsDirty)
        recalcBounds();
    return m_absoluteBottom;
}

 
 
void Zipline::recalcBounds()
/* RECON: different 33:33641 */ {
    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(m_collisionMesh);
    const LocalBoundingBox* bounds =
        mesh && mesh->hasLod(0) ? mesh->getBoundingBox(0) : 0;

    if (bounds)
    {
        m_ziplineHeight = bounds->m_max.y - bounds->m_min.y;
        m_absoluteTop = getAbsolutePosition().y + bounds->m_max.y;
        m_absoluteBottom = getAbsolutePosition().y + bounds->m_min.y;
    }
    m_boundsDirty = false;
}

 
 
float Zipline::findStartPos(float lowerBound)
/* RECON: different 33:43727 */ {
    const Vec3 position = getAbsolutePosition();
    const float topLimit = getAbsoluteTop() - getAbsolutePosition().y -
        *Vars::getFloat("ladder-soldier-start-getoff", 2.1f);
    float result = getAbsoluteBottom() - getAbsolutePosition().y;
#if DEDICATED && !defined(_MSC_VER)
    const float terrain = ((float)(static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getHeightInWorldCoords(position.x, position.z)));  
#else
    const float terrain = static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getHeightInWorldCoords(position.x, position.z);
#endif

    if (topLimit >= result)
    {
        for (;;)
        {
            if (terrain <= position.y + result && result > lowerBound)
                return result;
            result += *Vars::getFloat("ladder-step-size", 0.3f);
            if (topLimit < result)
                break;
        }
    }

    return getAbsoluteTop() - getAbsolutePosition().y -
        *Vars::getFloat("ladder-offset-top", 0.43f);
}


 
 
void ZiplineTemplate::checkForEntry(IPlayer* player) const
/* RECON: different 33:54145 */ {
    if (!player)
        return;
    if (!player->getVehicle())                                              
        return;
    if (L::objectTemplate(player->getVehicle())->getClassID()               
            == CID_ZiplineContainerTemplate)
        return;                                                             

     
    const float searchRadius = m_searchRadius;                              
    std::vector<IObject*> candidates;
    ObjectFlagPredicator predicator(0x200);

    std::vector<IObject*>& scratch = objectManager->getObjectTempVector();   
    scratch.erase(scratch.begin(), scratch.end());                           
    objectManager->getObjectsFromGrid(player->getVehicle()->getAbsolutePosition(),    
                                      searchRadius, scratch, &predicator);            
    for (unsigned int i = 0; i < scratch.size(); ++i)
        candidates.push_back(scratch[i]);

    bool     found    = false;
    Zipline* best     = 0;
    float    bestDist = 3.4028235e38f;                                       
    IObject* soldier  = player->getVehicle();                                

     
    if (!static_cast<Soldier*>(soldier)->m_byte399)
    {
        for (unsigned int c = 0; c < candidates.size(); ++c)
        {
            IObject* const object = candidates[c];
            if (L::objectTemplate(object)->getClassID() != CID_ZiplineTemplate)    
                continue;

            Zipline* const zipline = static_cast<Zipline*>(object);
            if (!zipline || !soldier)
                continue;
            found = true;

             
            const Vec3& ziplinePos = zipline->getAbsolutePosition();         
            const Vec3& soldierPos = soldier->getAbsolutePosition();         
#if DEDICATED && !defined(_MSC_VER)
            const float originDistSq=((float)(zipline_entry_arithmetic::squaredDifference(ziplinePos,soldierPos)));
#else
            Vec3 toOrigin;
            toOrigin.x = ziplinePos.x - soldierPos.x;
            toOrigin.y = ziplinePos.y - soldierPos.y;
            toOrigin.z = ziplinePos.z - soldierPos.z;
            const float originDistSq = toOrigin.x * toOrigin.x +
                                       toOrigin.y * toOrigin.y +
                                       toOrigin.z * toOrigin.z;
#endif

             
             
            const Vec3& lineStart = zipline->getAbsolutePosition();          
            const Vec3& from      = soldier->getAbsolutePosition();          
#if DEDICATED && !defined(_MSC_VER)
            const float segmentDistSq=zipline_entry_arithmetic::segmentDistance(lineStart,zipline->m_endPoint,from);
#else
            Vec3 segment;
            segment.x = zipline->m_endPoint.x - lineStart.x;                 
            segment.y = zipline->m_endPoint.y - lineStart.y;
            segment.z = zipline->m_endPoint.z - lineStart.z;
            const float segmentLenSq = segment.x * segment.x +
                                       segment.y * segment.y +
                                       segment.z * segment.z;

            float segmentDistSq = -1.0f;                                     
            if (segmentLenSq >= 1.1920929e-7f)                               
            {
                const float t = ((from.x - lineStart.x) * (zipline->m_endPoint.x - lineStart.x) +
                                 (from.y - lineStart.y) * (zipline->m_endPoint.y - lineStart.y) +
                                 (from.z - lineStart.z) * (zipline->m_endPoint.z - lineStart.z))
                                / segmentLenSq;
                if (t >= 0.0f && t <= 1.0f)
                {
                    Vec3 closest;
                    closest.x = lineStart.x + (zipline->m_endPoint.x - lineStart.x) * t;
                    closest.y = lineStart.y + (zipline->m_endPoint.y - lineStart.y) * t;
                    closest.z = lineStart.z + (zipline->m_endPoint.z - lineStart.z) * t;
                    Vec3 toLine;
                    toLine.x = from.x - closest.x;
                    toLine.y = from.y - closest.y;
                    toLine.z = from.z - closest.z;
                    segmentDistSq = toLine.x * toLine.x +
                                    toLine.y * toLine.y +
                                    toLine.z * toLine.z;
                }
                 
            }
             
#endif

             
             
            if (segmentDistSq > m_entryRadius || 0.0f > segmentDistSq)       
            {
                 
                 
                if (originDistSq > m_entryRadius)
                    continue;
            }
#if DEDICATED && !defined(_MSC_VER)
            float score=(originDistSq);
#else
            float score = originDistSq;
#endif
            if (originDistSq > segmentDistSq)
                score = segmentDistSq;                                       
            if (bestDist > score)
            {
#if DEDICATED && !defined(_MSC_VER)
                bestDist = ((float)(score));
#else
                bestDist = score;
#endif
                best     = zipline;
            }
        }

        if (found && best && soldier)
        {
             
             
#if DEDICATED && !defined(_MSC_VER)
            if (zipline_entry_arithmetic::longEnough(best->m_startPoint,best->m_endPoint,m_minZiplineLength))
#else
            Vec3 span;
            span.x = best->m_endPoint.x - best->m_startPoint.x;              
            span.y = best->m_endPoint.y - best->m_startPoint.y;
            span.z = best->m_endPoint.z - best->m_startPoint.z;
            if (m_minZiplineLength * m_minZiplineLength <=                   
                    span.x * span.x + span.y * span.y + span.z * span.z)
#endif
            {
                 
                 
                 
                if (player->getVehicle() != player->getDefaultVehicle())     
                {
                    IObject* const body = player->getDefaultVehicle();       
                    const unsigned int currentClass =
                        L::objectTemplate(soldier)->getClassID();            

                    if (currentClass == CID_LadderContainerTemplate)
                    {
                        const unsigned int ladderId =
                            static_cast<Soldier*>(body)->getLadderId();      
                        if (ladderId)
                        {
                             
                             
                            Ladder* const ladder = ladderMap[static_cast<int>(ladderId)];
                            if (ladder)
                                ladder->detachSoldier(
                                    static_cast<ISoldier*>(static_cast<Soldier*>(body)));
                        }
                    }
                    else if (
#if DEDICATED && !defined(_MSC_VER)
                        L::objectTemplate(soldier)->getClassID()
#else
                        currentClass
#endif
                        == CID_GrapplingHookRopeContainerTemplate)
                    {
                        const unsigned int ropeId =
                            static_cast<Soldier*>(body)->getGrapplingHookId();    
                        if (ropeId)
                        {
                            GrapplingHookRope* const rope =
                                grapplingHookRopeMap[static_cast<int>(ropeId)];
                            if (rope)
                                rope->detachSoldier(
                                    static_cast<ISoldier*>(static_cast<Soldier*>(body)));
                        }
                    }
                    soldier = player->getVehicle();                          
                }

                 
                 
                best->attachSoldier(
                    static_cast<ISoldier*>(static_cast<Soldier*>(soldier)));
            }
        }
    }
}

}  
}  
}  
/* RECON: missing 33:10453 _ZThn8_N4dice3hfe5world24ZiplineContainerTemplate6addRefEv */
/* RECON: missing 33:10547 _ZThn128_NK4dice3hfe5world11ZiplineRope14queryInterfaceEj */
/* RECON: missing 33:12273 _ZThn356_N4dice3hfe5world24ZiplineContainerTemplate6addRefEv */
/* RECON: missing 33:12974 _ZThn48_N4dice3hfe5world15ZiplineTemplate6addRefEv */
/* RECON: missing 33:13301 _ZThn128_NK4dice3hfe5world16ZiplineContainer14queryInterfaceEj */
/* RECON: missing 33:14107 dice::hfe::world::ZiplineRopeTemplate::~ZiplineRopeTemplate */
/* RECON: missing 33:14966 dice::hfe::world::ZiplineContainer::addRef */
/* RECON: missing 33:15551 _ZThn48_N4dice3hfe5world15ZiplineTemplate7releaseEv */
/* RECON: missing 33:15560 dice::hfe::world::ZiplineRopeTemplate::~ZiplineRopeTemplate */
/* RECON: missing 33:16233 _ZThn380_N4dice3hfe5world24ZiplineContainerTemplate6getRefEv */
/* RECON: missing 33:17084 _ZThn356_N4dice3hfe5world24ZiplineContainerTemplate6getRefEv */
/* RECON: missing 33:17350 _ZThn316_N4dice3hfe5world16ZiplineContainer7releaseEv */
/* RECON: missing 33:17373 _ZThn316_N4dice3hfe5world16ZiplineContainer15getExitPositionERNS0_4Vec3E */
/* RECON: missing 33:17522 dice::hfe::world::ZiplineTemplate::getRef */
/* RECON: missing 33:17781 _ZThn8_N4dice3hfe5world19ZiplineRopeTemplate6addRefEv */
/* RECON: missing 33:18961 _ZThn8_NK4dice3hfe5world15ZiplineTemplate14queryInterfaceEj */
/* RECON: missing 33:19869 dice::hfe::world::ZiplineContainer::addForce */
/* RECON: missing 33:20113 dice::hfe::world::ZiplineContainer::queryInterface */
/* RECON: missing 33:20541 _ZThn380_N4dice3hfe5world24ZiplineContainerTemplate7releaseEv */
/* RECON: missing 33:20682 dice::hfe::world::ZiplineContainer::setExitPosition */
/* RECON: missing 33:23300 dice::hfe::world::ZiplineContainer::isAllowedToExit */
/* RECON: missing 33:23832 dice::hfe::world::ZiplineContainer::allowEnterOtherVehicle */
/* RECON: missing 33:24070 _ZThn8_NK4dice3hfe5world19ZiplineRopeTemplate14queryInterfaceEj */
/* RECON: missing 33:25339 dice::hfe::world::ZiplineTemplate::createObject */
/* RECON: missing 33:25513 _ZThn48_N4dice3hfe5world24ZiplineContainerTemplate6getRefEv */
/* RECON: missing 33:25601 _ZThn316_N4dice3hfe5world16ZiplineContainer15isAllowedToExitEv */
/* RECON: missing 33:27176 dice::hfe::world::ZiplineRope::release */
/* RECON: missing 33:27540 _ZThn316_NK4dice3hfe5world16ZiplineContainer14queryInterfaceEj */
/* RECON: missing 33:27818 _ZThn380_N4dice3hfe5world24ZiplineContainerTemplate6addRefEv */
/* RECON: missing 33:28009 _ZThn8_N4dice3hfe5world24ZiplineContainerTemplate7releaseEv */
/* RECON: missing 33:28188 _ZThn316_N4dice3hfe5world16ZiplineContainer5enterEPNS1_7IPlayerE */
/* RECON: missing 33:29014 _ZThn316_N4dice3hfe5world16ZiplineContainer20applyCameraAnimationERKNS0_4Mat4ERS3_ */
/* RECON: missing 33:29145 _ZThn8_N4dice3hfe5world15ZiplineTemplate6getRefEv */
/* RECON: missing 33:29318 dice::hfe::world::ZiplineTemplate::~ZiplineTemplate */
/* RECON: missing 33:29330 _ZThn8_N4dice3hfe5world19ZiplineRopeTemplate7releaseEv */
/* RECON: missing 33:29797 dice::hfe::world::ZiplineTemplate::release */
/* RECON: missing 33:29899 _ZThn48_N4dice3hfe5world24ZiplineContainerTemplate6addRefEv */
/* RECON: missing 33:30256 dice::hfe::world::ZiplineRopeTemplate::getClassID */
/* RECON: missing 33:30548 _ZThn320_N4dice3hfe5world16ZiplineContainer6getRefEv */
/* RECON: missing 33:31029 _ZThn48_N4dice3hfe5world19ZiplineRopeTemplate6addRefEv */
/* RECON: missing 33:32938 _ZThn356_N4dice3hfe5world24ZiplineContainerTemplate7releaseEv */
/* RECON: missing 33:33328 _ZThn316_N4dice3hfe5world16ZiplineContainer22allowEnterOtherVehicleEv */
/* RECON: missing 33:33529 _ZThn128_N4dice3hfe5world16ZiplineContainer7releaseEv */
/* RECON: missing 33:33715 _ZThn8_NK4dice3hfe5world24ZiplineContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:34561 dice::hfe::world::ZiplineRopeTemplate::queryInterface */
/* RECON: missing 33:35066 dice::hfe::world::ZiplineContainerTemplate::~ZiplineContainerTemplate */
/* RECON: missing 33:35469 _ZThn48_N4dice3hfe5world24ZiplineContainerTemplate7releaseEv */
/* RECON: missing 33:36001 _ZThn8_N4dice3hfe5world19ZiplineRopeTemplate6getRefEv */
/* RECON: missing 33:37036 _ZThn128_N4dice3hfe5world16ZiplineContainer6addRefEv */
/* RECON: missing 33:37865 _ZThn48_N4dice3hfe5world19ZiplineRopeTemplate6getRefEv */
/* RECON: missing 33:38675 dice::hfe::world::ZiplineTemplate::~ZiplineTemplate */
/* RECON: missing 33:38706 dice::hfe::world::ZiplineTemplate::getClassID */
/* RECON: missing 33:39788 dice::hfe::world::ZiplineContainerTemplate::queryInterface */
/* RECON: missing 33:40689 dice::hfe::world::ZiplineRopeTemplate::addRef */
/* RECON: missing 33:40710 dice::hfe::world::ZiplineRopeTemplate::release */
/* RECON: missing 33:40851 dice::hfe::world::ZiplineContainerTemplate::createObject */
/* RECON: missing 33:41343 dice::hfe::world::ZiplineContainerTemplate::queryImplementation */
/* RECON: missing 33:41369 _ZThn48_NK4dice3hfe5world15ZiplineTemplate14queryInterfaceEj */
/* RECON: missing 33:41679 _ZThn128_N4dice3hfe5world16ZiplineContainer6getRefEv */
/* RECON: missing 33:41712 _ZThn48_N4dice3hfe5world19ZiplineRopeTemplate7releaseEv */
/* RECON: missing 33:43039 dice::hfe::world::ZiplineContainerTemplate::getClassID */
/* RECON: missing 33:43527 _ZThn320_N4dice3hfe5world16ZiplineContainer6addRefEv */
/* RECON: missing 33:43846 dice::hfe::world::ZiplineContainerTemplate::addRef */
/* RECON: missing 33:44078 dice::hfe::world::ZiplineContainerTemplate::~ZiplineContainerTemplate */
/* RECON: missing 33:44813 _ZThn128_N4dice3hfe5world11ZiplineRope6addRefEv */
/* RECON: missing 33:45721 _ZThn316_N4dice3hfe5world16ZiplineContainer6getRefEv */
/* RECON: missing 33:45857 dice::hfe::world::ZiplineRopeTemplate::createObject */
/* RECON: missing 33:46833 dice::hfe::world::ZiplineContainerTemplate::getRef */
/* RECON: missing 33:47864 _ZThn380_NK4dice3hfe5world24ZiplineContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:47952 dice::hfe::world::ZiplineContainerTemplate::release */
/* RECON: missing 33:48501 dice::hfe::world::ZiplineRope::getRef */
/* RECON: missing 33:50652 _ZThn128_N4dice3hfe5world11ZiplineRope7releaseEv */
/* RECON: missing 33:51183 _ZThn356_NK4dice3hfe5world24ZiplineContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:51281 dice::hfe::world::ZiplineRope::getBoundingRadiusModifier */
/* RECON: missing 33:53146 _ZThn316_N4dice3hfe5world16ZiplineContainer4exitEv */
/* RECON: missing 33:53831 dice::hfe::world::ZiplineRope::queryInterface */
/* RECON: missing 33:53922 dice::hfe::world::ZiplineRope::addRef */
/* RECON: missing 33:54967 _ZThn48_NK4dice3hfe5world19ZiplineRopeTemplate14queryInterfaceEj */
/* RECON: missing 33:56207 _ZThn8_N4dice3hfe5world15ZiplineTemplate6addRefEv */
/* RECON: missing 33:56683 _ZThn48_NK4dice3hfe5world24ZiplineContainerTemplate14queryInterfaceEj */
/* RECON: missing 33:57107 dice::hfe::world::ZiplineContainer::release */
/* RECON: missing 33:57654 dice::hfe::world::ZiplineContainer::getRef */
/* RECON: missing 33:58323 _ZThn128_N4dice3hfe5world11ZiplineRope6getRefEv */
/* RECON: missing 33:59162 _ZThn48_N4dice3hfe5world15ZiplineTemplate6getRefEv */
/* RECON: missing 33:59306 dice::hfe::world::ZiplineTemplate::addRef */
/* RECON: missing 33:59926 dice::hfe::world::ZiplineRopeTemplate::getRef */
/* RECON: missing 33:60002 _ZThn320_N4dice3hfe5world16ZiplineContainer7releaseEv */
/* RECON: missing 33:61571 _ZThn316_N4dice3hfe5world16ZiplineContainer6addRefEv */
/* RECON: missing 33:62144 _ZThn8_N4dice3hfe5world15ZiplineTemplate7releaseEv */
/* RECON: missing 33:64174 dice::hfe::world::ZiplineTemplate::queryInterface */
/* RECON: missing 33:64385 _ZThn320_NK4dice3hfe5world16ZiplineContainer14queryInterfaceEj */
/* RECON: missing 33:65986 _ZThn8_N4dice3hfe5world24ZiplineContainerTemplate6getRefEv */
