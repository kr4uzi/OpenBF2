/* RECON: partial 33:4299 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateMobile.cpp"
 

#include "AITemplateMobile.h"

#include "AIObjectMobile.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"

#include "../../AIDLL/AI/Main/BFPathfindingCourier.h"    
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

namespace dice {
namespace hfe {
namespace ai {

 
AITemplateMobile::AITemplateMobile(int vehicleNumber, float maxSpeed, float turnRadius,
                                   float coverSearchRadius)
    : m_vehicleNumber(vehicleNumber), m_maxSpeed(maxSpeed), m_turnRadius(turnRadius),
      m_coverSearchRadius(coverSearchRadius), m_lodHeight(0.75f), m_soundSphereRadius2(30.0f),
      m_soundSphereRadius1(0.0f), m_hearingProbability2(0.1f), m_hearingProbability1(0.01f),
      m_avoidCollisionLookAhead(2.0f), m_isTurnable(false)
{
}

 
AITemplateMobile::AITemplateMobile()
    : m_vehicleNumber(-1), m_maxSpeed(0.0f), m_turnRadius(0.0f), m_coverSearchRadius(0.0f),
      m_lodHeight(0.75f), m_soundSphereRadius2(30.0f), m_soundSphereRadius1(0.0f),
      m_hearingProbability2(0.1f), m_hearingProbability1(0.01f), m_avoidCollisionLookAhead(2.0f),
      m_isTurnable(false)
{
}

 
AITemplateMobile::~AITemplateMobile()
/* RECON: different 33:33016 33:42697 33:51689 */ {
}

 
IAIObjectPlugIn* AITemplateMobile::createPlugIn(IAIObject* object, AITemplate*  )
/* RECON: different 33:54947 */ {
    return checkPointer(new AIObjectMobile(object, this));
}

 
int AITemplateMobile::getId()
{
    return 3;
}

void AITemplateMobile::setCoverSearchRadius(float radius)
{
    m_coverSearchRadius = radius;
}

 
void AITemplateMobile::setSoundSphereRadius(float first, float second)
{
    m_soundSphereRadius1 = first;
    m_soundSphereRadius2 = second;
}

 
void AITemplateMobile::setHearingProbability(float first, float second)
{
    m_hearingProbability1 = first;
    m_hearingProbability2 = second;
}

 
void AITemplateMobile::setPathfindingMap(const std::string& name)
/* RECON: unverified 33:29080 */ {
    m_vehicleNumber = static_cast<IAIPathfindingCourier*>(CommonSingletonServer::m_iaiPathfindingCourier)
                          ->getVehicleNumberFromName(name);
}

}  
}  
}  
