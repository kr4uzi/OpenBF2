/* RECON: partial 33:4369 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectSecondaryReal.cpp"
 
#include <iostream>
#include "AIObjectSecondaryReal.h"

#include "IAIObjectPlugIn.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"              
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAISettings* settings() /* RECON: unverified */ { return static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings); }

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

}  

AIObjectSecondaryReal::AIObjectSecondaryReal(AITemplate* aiTemplate, int side,
                                             world::IObject* object)
    : AIObjectReal(aiTemplate, side, object), m_refCount(1), m_primaryObject(0)
{
}

AIObjectSecondaryReal::AIObjectSecondaryReal(AITemplate* aiTemplate, int side,
                                             world::IObject* object, IAIObject* primary)
    : AIObjectReal(aiTemplate, side, object), m_refCount(1), m_primaryObject(primary)
{
}

void AIObjectSecondaryReal::init()
{
    if (!isLocked())
        AIObjectReal::init();
}

 
 
AIObjectSecondaryReal::~AIObjectSecondaryReal()
/* RECON: different 33:14474 33:38123 33:46703 */ {
    if (m_primaryObject)
        m_primaryObject->unregisterSecondaryPosition(this);                          

    const int count = settings()->getNSides() + 1;                                   
    for (int side = 0; side < count; ++side)
    {
        if (m_handles[side] != 0xFFFFFFFFu &&
            informationCourier()->getInformation(m_handles[side]))                   
            informationCourier()->freeInformation(m_handles[side]);                  
    }
}

 
 
 
void AIObjectSecondaryReal::setSide(int side)
{
    if (m_side != side)
    {
        if (m_primaryObject->getSide() == m_side)                                    
            m_primaryObject->setSide(side);                                          
        else
            AIObjectReal::setSide(side);
    }
}

bool AIObjectSecondaryReal::isPrimary() const
{
    return false;
}

IAIObject* AIObjectSecondaryReal::getPrimaryObject()
{
    return m_primaryObject;
}

void AIObjectSecondaryReal::setPrimaryObject(IAIObject* primary)
/* RECON: different 33:48062 */ {
    m_primaryObject = primary;
}

 
 
void AIObjectSecondaryReal::createInfoPlugins(unsigned int handle, bool real, int side)
{
    IInformationFactory* const factory =
        static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory);

    if (m_plugIns[AIOFArmament])
        factory->requestInformationPlugin(handle, AIOFArmament, real);               
    if (m_plugIns[AIOFControlInfo])
        factory->requestInformationPlugin(handle, AIOFControlInfo, real);
    if (m_plugIns[AIOFCover])
        factory->requestInformationPlugin(handle, AIOFCover, real);
    else if (m_primaryObject->getCover())                                            
        factory->requestInformationPlugin(m_primaryObject->getInformation(side),     
                                          handle, AIOFCover, real);                  
    if (m_plugIns[AIOFMobile])
        factory->requestInformationPlugin(handle, AIOFMobile, real);
    if (m_plugIns[AIOFPhysical])
        factory->requestInformationPlugin(handle, AIOFPhysical, real);
    else if (m_primaryObject->getPhysical())                                         
        factory->requestInformationPlugin(m_primaryObject->getInformation(side),
                                          handle, AIOFPhysical, real);
    if (m_plugIns[AIOFUnit])
        factory->requestInformationPlugin(handle, AIOFUnit, real);
}

 
void AIObjectSecondaryReal::addRef()
{
    ++m_refCount;
}

int AIObjectSecondaryReal::getRef()
{
    return m_refCount;
}

int AIObjectSecondaryReal::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

void* AIObjectSecondaryReal::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AIObjectSecondaryReal*>(this);
    if (iid == IID_IAIObject)
        return const_cast<AIObjectSecondaryReal*>(this);
    if (iid == world::IID_IObjectComponent)
        return const_cast<AIObjectSecondaryReal*>(this);
    return 0;
}

 
void AIObjectSecondaryReal::addInformationToGrid(int  )
{
}

void AIObjectSecondaryReal::removeFromGrid()
{
}

void AIObjectSecondaryReal::reInsertInGrid()
{
}

}  
}  
}  
