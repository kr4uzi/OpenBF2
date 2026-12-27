/* RECON: partial 33:4292 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectMobile.cpp"
#include <iostream>
#line 1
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

namespace dice { namespace hfe { namespace world { Vec3 zeroVec; } } }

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
    : IAIObjectMobile(object), m_unknown08(),
      m_template(aiTemplate), m_worldObject(object->getObject())
/* RECON: different 33:19491 33:43678 */ {
    m_portalCallback = checkPointer(new PortalEventCallback(this));
}

 
 
 
void AIObjectMobile::init()
/* RECON: different 33:45412 */ {
    m_physicsNode = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(m_worldObject));            
    informationCourier()->updateCurrentPolygon(m_object);                            
}

AIObjectMobile::~AIObjectMobile()
/* RECON: different 33:18733 */ {
    if (!m_worldObject->queryComponent(world::IID_IPortalPassing, world::IID_IPortalPassing))
    {
        delete m_portalCallback;
        return;
    }

    static_cast<world::IPortalManager*>(world::portalManager)
        ->unSubscribePortalPassingObjectEvents(world::PORTAL_EVENT_ENTER_SECTOR,
                                               m_worldObject, m_portalCallback);
    static_cast<world::IPortalManager*>(world::portalManager)
        ->unSubscribePortalPassingObjectEvents(world::PORTAL_EVENT_LEAVE_SECTOR,
                                               m_worldObject, m_portalCallback);
    delete m_portalCallback;
}

void AIObjectMobile::createInformationPlugIn(unsigned int handle, bool real)
/* RECON: different 33:54268 */ {
    static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
        ->requestInformationPlugin(handle, getId(), real);                          
}

 
IAIObject* AIObjectMobile::getSector() const
{
    world::IPortalPassing* const passing = static_cast<world::IPortalPassing*>(
        m_worldObject->queryComponent(world::IID_IPortalPassing, world::IID_IPortalPassing));
    if (!passing)
        return 0;
    world::IObject* const sector = passing->getSector();
    if (!sector)
        return 0;
    return static_cast<IAIObject*>(sector->getAIComponent());
}

 
int AIObjectMobile::getLastPassedPortal() const
{
    return m_lastPassedPortal;
}

 
const Vec3& AIObjectMobile::getRotationalSpeed()
{
    return m_physicsNode->getRotationalSpeed();
}

float AIObjectMobile::getSoundSphereRadius() const
{
    const Vec3& velocity = m_physicsNode->getPositionalSpeed();                      
    float speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y +
                            velocity.z * velocity.z);
    float maxSpeed = m_template->m_maxSpeed;
    if (speed >= maxSpeed)
        return m_template->m_soundSphereRadius2;
    float ratio = speed / maxSpeed;
    return (1.0f - ratio) * m_template->m_soundSphereRadius1 +
           ratio * m_template->m_soundSphereRadius2;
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

 
 
void AIObjectMobile::positionChanged()
/* RECON: different 33:27211 */ {
    informationCourier()->updateCurrentPolygon(m_object);                            
}

const Vec3& AIObjectMobile::getSpeed()
{
    return m_physicsNode->getLinearIntegrationVelocity();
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
static int stub_16(int*) /* RECON: stub 33:4298 */ { int a[40]; a[0] = 0; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; }
void AIObjectMobile::update()
{
}

float AIObjectMobile::getSpeedMagnitude()
{
    const Vec3& speed = getSpeed();                                                  
    return std::sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
}

 
int AIObjectMobile::getId() const
{
    return AIOFMobile;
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

 
void AIObjectMobile::PortalEventCallback::handleEvent(world::PortalEvent* event)
{
    if (event->getType() == world::PORTAL_EVENT_ENTER_SECTOR)
        m_owner->m_lastPassedPortal = static_cast<int>(event->getPortalId());
    else if (event->getType() == world::PORTAL_EVENT_LEAVE_SECTOR)
        m_owner->m_lastPassedPortal = -1;
    else
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AIObjectMobile.cpp", 57)
            << "Unwanted event sent to callback";
}

IAIObjectMobile::~IAIObjectMobile()
{
}

}  
}  
}  
