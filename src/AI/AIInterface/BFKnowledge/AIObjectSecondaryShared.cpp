/* RECON: partial 33:4375 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectSecondaryShared.cpp"
 

#include "AIObjectSecondaryShared.h"

#include "IAIObjectPlugIn.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

}  

AIObjectSecondaryShared::AIObjectSecondaryShared(AITemplate* aiTemplate, int side,
                                                 world::IObject* object)
    : AIObjectShared(aiTemplate, side, object), m_refCount(1), m_primaryObject(0)
{
}

AIObjectSecondaryShared::AIObjectSecondaryShared(AITemplate* aiTemplate, int side,
                                                 world::IObject* object, IAIObject* primary)
    : AIObjectShared(aiTemplate, side, object), m_refCount(1), m_primaryObject(primary)
{
}

void AIObjectSecondaryShared::init()
{
    if (!isLocked())
        AIObjectShared::init();
}

 
 
 
AIObjectSecondaryShared::~AIObjectSecondaryShared()
/* RECON: different 33:13283 33:50792 33:55108 */ {
    m_primaryObject->unregisterSecondaryPosition(this);                              
    if (informationCourier()->getInformation(m_handle))                              
        informationCourier()->freeInformation(m_handle);                             
}

 
void AIObjectSecondaryShared::createInfoPlugins(unsigned int handle, bool real, int side)
/* RECON: unverified 33:49020 */ {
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

 
void AIObjectSecondaryShared::setSide(int side)
{
    if (m_side != side)
    {
        AIObjectShared::setSide(side);
        m_primaryObject->setSide(side);                                              
    }
}

bool AIObjectSecondaryShared::isPrimary() const
{
    return false;
}

IAIObject* AIObjectSecondaryShared::getPrimaryObject()
{
    return m_primaryObject;
}

void AIObjectSecondaryShared::setPrimaryObject(IAIObject* primary)
/* RECON: different 33:62429 */ {
    m_primaryObject = primary;
}

 
void AIObjectSecondaryShared::addRef()
{
    ++m_refCount;
}

int AIObjectSecondaryShared::getRef()
{
    return m_refCount;
}

int AIObjectSecondaryShared::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

void* AIObjectSecondaryShared::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AIObjectSecondaryShared*>(this);
    if (iid == IID_IAIObject)
        return const_cast<AIObjectSecondaryShared*>(this);
    return 0;
}

 
void AIObjectSecondaryShared::addInformationToGrid(int  )
{
}

void AIObjectSecondaryShared::removeFromGrid()
{
}

void AIObjectSecondaryShared::reInsertInGrid()
{
}

}  
}  
}  
