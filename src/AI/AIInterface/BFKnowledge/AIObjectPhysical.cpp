/* RECON: partial 33:4321 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectPhysical.cpp"
 
#include <iostream>
#include "AIObjectPhysical.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "AITemplatePhysical.h"
#include "BFGame.h"                                           

#include "../IAIEventCourier.h"                               
#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/DestroyableObjectTemplate.h"  
#include "../../../Game/Objects/GameLogicComp/IArmorGLComp.h"
#include "../../../Game/Objects/GameLogicComp/ArmorGLCompTemplate.h"    
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/IPlayer.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Math/BoundingBox.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/IResponsePhysics.h"
#include "../../../Physics/PhysicsUtil.h"                     
#include "../../../Physics/SoldierResponse.h"                 
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace world {

const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

}
}
}

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }

IInformationFactory* informationFactory()
/* RECON: unverified */ {
    return static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory);
}

inline world::ICollisionMesh* collisionMesh(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::ICollisionMesh*>(world::object_detail::LayoutAccess::collisionMesh(object));
}

inline world::IResponsePhysics* responsePhysics(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IResponsePhysics*>(
        world::object_detail::LayoutAccess::responsePhysics(object));
}

}  

 
 
 
IAIObjectPhysical::IAIObjectPhysical(IAIObject* object)
    : m_object(object)
/* RECON: different 33:11762 33:45629 */ {
}

IAIObjectPhysical::~IAIObjectPhysical()
{
}

AIObjectPhysical::AIObjectPhysical(IAIObject* object, AITemplatePhysical* aiTemplate)
    : IAIObjectPhysical(object), m_template(aiTemplate), m_physicsNode(0), m_mapPosId(-1)
{
}

 
 
void AIObjectPhysical::init()
/* RECON: different 33:16623 */ {
    m_maxHealth = m_template->m_maxHealth;
    m_physicsNode = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(m_object->getObject()));    
    if (!m_template->m_initialized)
        m_template->initFromObject(m_object);

    if (m_template->m_affectsPathfinding && !game()->getIsPrecaching())              
    {
        const world::DestroyableObjectTemplate* const objectTemplate =
            static_cast<const world::DestroyableObjectTemplate*>(m_object->getObject()->getTemplate());
        const Mat4& transformation = m_object->getTransformation();                  
        BFSingletonServer::m_iaiEventCourier->event_retrievePathfindingMapId(
            m_mapPosId, objectTemplate->initiallyWalkable,
            *reinterpret_cast<const Vec3*>(objectTemplate->minCorner),
            *reinterpret_cast<const Vec3*>(objectTemplate->maxCorner), transformation);    
        BFSingletonServer::m_iaiEventCourier->event_bridgeCreated(m_object);         
    }
}

 
AIObjectPhysical::~AIObjectPhysical()
{
    if (m_template->m_affectsPathfinding)
        BFSingletonServer::m_iaiEventCourier->event_pathfindingMapIdRestoreOriginalMaterials(
            m_mapPosId, m_object);                                                   
}

 
 
 
void AIObjectPhysical::createInformationPlugIn(unsigned int handle, bool real)
/* RECON: different 33:28172 */ {
    informationFactory()->requestInformationPlugin(handle, getId(), real);          
}

 
 
 
 
 
 
 
 
float AIObjectPhysical::getMaxHealth() const
{
    return m_template->m_maxHealth;
}

 
 
float AIObjectPhysical::getMass() const
{
    return m_template->m_mass;
}

 
 
float AIObjectPhysical::getRadius() const
{
    if (!m_object->getObject()->hasCollisionLod(1))                                  
        return 0.0f;
    return collisionMesh(m_object->getObject())->getBoundingRadius(1);               
}

 
 
float AIObjectPhysical::getVolume() const
{
    return m_template->m_volume;
}

 
float AIObjectPhysical::getArmour(const Vec3&  ) const
{
    return 1.0f;
}

 
float AIObjectPhysical::getBestArmour() const
{
    return m_template->m_bestArmour;
}

 
int AIObjectPhysical::getStrType() const
{
    return m_template->m_strType;
}

 
int AIObjectPhysical::getId() const
{
    return AIOFPhysical;
}

 
 
bool AIObjectPhysical::disablePhysics(int side)
{
    if (side != m_object->getSide())
        return false;
    if (hasPhysicsEnabled())
    {
        m_physicsNode->setEnabled(false);
        responsePhysics(m_physicsNode->getObject())->setEnabled(false);
    }
    return true;
}

 
 
 
bool AIObjectPhysical::enablePhysics(int side)
{
    if (side != m_object->getSide())                                                 
        return false;
    if (!hasPhysicsEnabled())                                                        
    {
        m_physicsNode->setEnabled(true);                                             
        responsePhysics(m_physicsNode->getObject())->setEnabled(true);               
        resetPhysics(m_object->getObject(), true);
    }
    return true;
}

 
bool AIObjectPhysical::hasPhysicsEnabled()
{
    return m_physicsNode->getEnabled();                                              
}

 
float AIObjectPhysical::getSubSpheres2d(std::vector<Vec2>& out) const
/* RECON: different 33:26392 */ {
    const LocalBoundingBox* const minimum = getLocalBoundingBox();
    const LocalBoundingBox* const maximum = getLocalBoundingBox();
    const float minX = minimum->m_min.x;
    const float minZ = minimum->m_min.z;
    const float width = maximum->m_max.x - minX;
    const float depth = maximum->m_max.z - minZ;
    if (depth > width)
    {
        if (width != 0.0f)
        {
            const float count = depth / width;
            if (count > 1.0f)
            {
                Vec2 position( minX + width * 0.5f, minZ );
                const float step = depth / (count + 1.0f);
                for (int i = 0; static_cast<float>(i) < count; ++i)
                {
                    position.y += step;
                    out.push_back(position);
                }
                return step;
            }
        }
    }
    else if (width > depth && depth != 0.0f)
    {
        const float count = width / depth;
        if (count > 1.0f)
        {
            Vec2 position( minX, minZ + depth * 0.5f );
            const float step = width / (count + 1.0f);
            for (int i = 0; static_cast<float>(i) < count; ++i)
            {
                position.x += step;
                out.push_back(position);
            }
            return step;
        }
    }
     
    const float x = getSphereLocalOffset().x;
    const float z = getSphereLocalOffset().x;
    out.push_back(Vec2(x, z));
    return getSmallestRadius();
}

 
 
bool AIObjectPhysical::isTouchingTerrain(Vec3& out) const
{
    return responsePhysics(m_object->getObject())->getIsIntersectingTerrain(out);    
}

 
 
 
bool AIObjectPhysical::isInAir() const
{
    void* const soldier = m_object->getObject()->queryInterface(world::IID_ISoldier);       
    if (m_physicsNode->getIsSleeping())                                              
        return false;
    if (soldier)
    {
        const world::SoldierResponsePhysics* const response =
            static_cast<world::SoldierResponsePhysics*>(
                world::object_detail::LayoutAccess::responsePhysics(m_object->getObject()));
        return !response->m_byteFA;
    }
    return m_physicsNode->getIsInAir();                                              
}

 
 
bool AIObjectPhysical::isInWater() const
{
    return m_physicsNode->getUnderWater() > 0.0f;                                    
}

 
float AIObjectPhysical::getHealth()
{
    world::IArmorGLComp* const armor =
        static_cast<world::IArmorGLComp*>(m_object->getObject()->getArmorComponent());    
    if (armor)
        return armor->getHitPoints();                                                
    return 1000000.0f;
}

 
const LocalBoundingBox* AIObjectPhysical::getLocalBoundingBox() const
/* RECON: different 33:51483 */ {
    if (!m_object->getObject()->hasCollisionLod(1))                                  
        std::abort();
    return collisionMesh(m_object->getObject())->getBoundingBox(1);                  
}

 
 
 
 
Vec3 AIObjectPhysical::getSphereLocalOffset() const
{
    LocalBoundingBox* const box = const_cast<LocalBoundingBox*>(getLocalBoundingBox());    
    if (box->m_derivedDataDirty)
        box->calcRadius();
    return Vec3(box->m_centre.x, box->m_centre.y, box->m_centre.z);
}

 
 
float AIObjectPhysical::getSmallestRadius() const
{
    LocalBoundingBox* const box = const_cast<LocalBoundingBox*>(getLocalBoundingBox());
    if (box->m_derivedDataDirty)
        box->calcRadius();
    return box->m_radiusFromCentre;
}

 
 
BoundingBox* AIObjectPhysical::getCurrentBoundingBox()
/* RECON: different 33:56446 */ {
    BoundingBox* const box = new BoundingBox;
    const LocalBoundingBox* const local = getLocalBoundingBox();
    const Mat4& transformation = m_object->getObject()->getAbsoluteTransformation();
    for (int i = 0; i < 8; ++i)
        box->m_corners[i] = Vec3( 0.0f, 0.0f, 0.0f );
    box->initWithLocalBoundingBox(*local);
    box->transform(transformation);
    return checkPointer(box);
}

 
 
 
BoundingBox* AIObjectPhysical::getBoundingBox(const Mat4& transformation)
/* RECON: different 33:47693 */ {
    BoundingBox* const box = new BoundingBox;
    const LocalBoundingBox* const local = getLocalBoundingBox();
    for (int i = 0; i < 8; ++i)
        box->m_corners[i] = Vec3( 0.0f, 0.0f, 0.0f );
    box->initWithLocalBoundingBox(*local);
    box->transform(transformation);
    return checkPointer(box);
}

 
 
 
 
int AIObjectPhysical::getMaterial() const
{
    m_object->getObject();
    return 0;
}

 
 
float AIObjectPhysical::getManDownTimeLeft() const
{
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        m_object->getObject()->queryInterface(world::IID_IPlayerControlObject));
    if (!pco || !pco->getOccupingPlayer())                                           
        return 0.0f;
    world::IPlayer* const player = pco->getOccupingPlayer();
    if (!player->getIsManDown())                                                     
        return 0.0f;
    return player->getManDownTimeLeft();                                             
}

 
float AIObjectPhysical::getMaxManDownTime() const
{
    world::ArmorGLCompTemplate* const armorTemplate = static_cast<world::ArmorGLCompTemplate*>(
        m_object->getObject()->getTemplate()->getComponentFromClassID(world::CID_ArmorGLCompTemplate));
    if (!armorTemplate)
        return 1.0f;
    return armorTemplate->getTimeToStayAsWreck();                                    
}

 
bool AIObjectPhysical::getManDown() const
/* RECON: different 33:60756 */ {
    bool result = false;
    world::IArmorGLComp* const armor =
        static_cast<world::IArmorGLComp*>(m_object->getObject()->getArmorComponent());
    if (armor)
        if (armor->getStatus() == 1)
            result = true;
    return result;
}

 
 
 
 
 
bool AIObjectPhysical::doesAffectPathfinding() const
{
    return m_template->m_affectsPathfinding;
}

 
int AIObjectPhysical::getMapPosId() const
{
    return m_mapPosId;
}

 
void AIObjectPhysical::update()
{
}

}  
}  
}  
