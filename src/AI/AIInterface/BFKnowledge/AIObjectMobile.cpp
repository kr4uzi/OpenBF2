/* RECON: partial 33:4292 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectMobile.cpp"
#include "AIObjectMobile.h"

#include <cmath>

#include "AITemplateMobile.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"
#include "../../../Scene/Object/WorldObjTemplPortal/PortalEvent.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/ISoldier.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"         
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

}  

 
 
 
AIObjectMobile::AIObjectMobile(IAIObject* object, AITemplateMobile* aiTemplate)
    : IAIObjectMobile(object), m_unknown08(0), m_unknown0C(0), m_unknown10(0),
      m_template(aiTemplate), m_worldObject(object->getObject())
/* RECON: different 33:19491 33:43678 */ {
    m_portalCallback = checkPointer(new PortalEventCallback(this));
}

 
 
 
AIObjectMobile::~AIObjectMobile()
/* RECON: different 33:18733 33:38324 33:43330 */ {
    if (m_worldObject->queryComponent(world::IID_IPortalPassing, world::IID_IPortalPassing))    
    {
        world::IPortalManager* const portals = static_cast<world::IPortalManager*>(world::portalManager);
        portals->unSubscribePortalPassingObjectEvents(static_cast<world::PortalEventType>(0),
                                                      m_worldObject, m_portalCallback);    
        portals->unSubscribePortalPassingObjectEvents(static_cast<world::PortalEventType>(1),
                                                      m_worldObject, m_portalCallback);
    }
    delete m_portalCallback;
}

int AIObjectMobile::getId() const
{
    return AIOFMobile;
}

void AIObjectMobile::createInformationPlugIn(unsigned int handle, bool real)
/* RECON: different 33:54268 */ {
    static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
        ->requestInformationPlugin(handle, getId(), real);                          
}

 
void AIObjectMobile::init()
/* RECON: different 33:45412 */ {
    m_physicsNode = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(m_worldObject));            
    informationCourier()->updateCurrentPolygon(m_object);                            
}

 
void AIObjectMobile::update()
{
}

 
const Vec3& AIObjectMobile::getSpeed()
{
    return m_physicsNode->getLinearIntegrationVelocity();
}

const Vec3& AIObjectMobile::getRotationalSpeed()
{
    return m_physicsNode->getRotationalSpeed();
}

 
float AIObjectMobile::getSpeedMagnitude()
/* RECON: different 33:55320 */ {
    const Vec3& speed = getSpeed();                                                  
    return static_cast<float>(std::sqrt(static_cast<double>(speed.x) * speed.x +
                                        static_cast<double>(speed.y) * speed.y +
                                        static_cast<double>(speed.z) * speed.z));
}

 
int AIObjectMobile::getVehicleNumber() const
{
    return m_template->m_vehicleNumber;
}

float AIObjectMobile::getMaxSpeed() const
{
    return m_template->m_maxSpeed;
}

float AIObjectMobile::getTurnRadius() const
{
    return m_template->m_turnRadius;
}

 
 
float AIObjectMobile::getDrag() const
{
    return m_template->m_drag;
}

float AIObjectMobile::getCoverSearchRadius() const
{
    return m_template->m_coverSearchRadius;
}

float AIObjectMobile::getLodHeight() const
{
    return m_template->m_lodHeight;
}

float AIObjectMobile::getAvoidCollisionLookAhead() const
{
    return m_template->m_avoidCollisionLookAhead;
}

bool AIObjectMobile::isTurnable() const
{
    return m_template->m_isTurnable;
}

 
float AIObjectMobile::getSoundSphereRadiusMax() const
{
    return m_template->m_soundSphereRadius2;
}

float AIObjectMobile::getSoundSphereRadiusMin() const
{
    return m_template->m_soundSphereRadius1;
}

float AIObjectMobile::getHearingProbabilityMax() const
{
    return m_template->m_hearingProbability2;
}

float AIObjectMobile::getHearingProbabilityMin() const
{
    return m_template->m_hearingProbability1;
}

 
 
float AIObjectMobile::getSoundSphereRadius() const
/* RECON: different 33:21775 */ {
    const Vec3& velocity = m_physicsNode->getPositionalSpeed();                      
    const double speed = std::sqrt((static_cast<double>(velocity.x) * velocity.x +
                                    static_cast<double>(velocity.y) * velocity.y) +
                                   static_cast<double>(velocity.z) * velocity.z);
    const double maxSpeed = m_template->m_maxSpeed;
    if (!(speed >= maxSpeed))
    {
        const double ratio = speed / maxSpeed;
        return static_cast<float>(ratio * m_template->m_soundSphereRadius2 +
                                  (1.0 - ratio) * m_template->m_soundSphereRadius1);
    }
    return m_template->m_soundSphereRadius2;
}

 
 
IAIObject* AIObjectMobile::getSector() const
/* RECON: different 33:44546 */ {
    world::IPortalPassing* const passing = static_cast<world::IPortalPassing*>(
        m_worldObject->queryComponent(world::IID_IPortalPassing, world::IID_IPortalPassing));
    if (passing)
    {
        world::IObject* const sector = passing->getSector();                         
        if (sector)
            return static_cast<IAIObject*>(sector->getAIComponent());
    }
    return 0;
}

int AIObjectMobile::getLastPassedPortal() const
{
    return m_lastPassedPortal;
}

 
void AIObjectMobile::positionChanged()
/* RECON: different 33:27211 */ {
    informationCourier()->updateCurrentPolygon(m_object);                            
}

 
 
float AIObjectMobile::getSprintStamina() const
{
    IBase* const soldier = static_cast<IBase*>(
        m_object->getObject()->queryInterface(world::IID_ISoldier));
    if (soldier)
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            soldier->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco->getSprintStamina();                                          
    }
    return 0.0f;
}

 
void AIObjectMobile::PortalEventCallback::handleEvent(world::PortalEvent* event)
/* RECON: different 33:21449 */ {
    if (event->getType() == world::PORTAL_EVENT_ENTER_SECTOR)
        m_owner->m_lastPassedPortal = static_cast<int>(event->getPortalId());
    else if (event->getType() == world::PORTAL_EVENT_LEAVE_SECTOR)
        m_owner->m_lastPassedPortal = -1;
    else
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AIObjectMobile.cpp", 57)
            << "Unwanted event sent to callback";
}

}  
}  
}  
