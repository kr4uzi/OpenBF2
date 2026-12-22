/* RECON: partial 33:4356 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectPrimaryShared.cpp"
 

#include "AIObjectPrimaryShared.h"

#include <algorithm>

#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"   
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/IObject.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

IAIInformationEnvironmentModifiers* informationModifiers()
/* RECON: unverified */ {
    return static_cast<IAIInformationEnvironmentModifiers*>(
        CommonSingletonServer::m_iaiInformationEnvironmentModifiers);
}

}  

 
AIObjectPrimaryShared::AIObjectPrimaryShared(AITemplate* aiTemplate, int side,
                                             world::IObject* object)
    : AIObjectShared(aiTemplate, side, object), m_refCount(1), m_secondaryObjects(),
      m_isDestroying(false), m_lastGridPosition(0.0f, -1.0e9f, 0.0f)
{
    m_secondaryObjects.resize(0);
}

 
 
 
AIObjectPrimaryShared::~AIObjectPrimaryShared()
/* RECON: different 33:30691 33:32083 33:65461 */ {
    m_isDestroying = true;
    for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
         it != m_secondaryObjects.end(); ++it)
    {
        if (*it)
            (*it)->getObject()->setComponent(IID_IAIObject, 0);                      
    }

    if (m_handle != 0xFFFFFFFFu)
    {
        if (m_ownSideInGrid)
            informationModifiers()->removeInfo(0, AIObject::isUnit(), m_handle);     
        if (informationCourier()->getInformation(m_handle))                          
            informationCourier()->freeInformation(m_handle);                         
    }
}

 
 
void AIObjectPrimaryShared::init()
/* RECON: different 33:28154 */ {
    if (isLocked())
        return;

    AIObjectShared::init();
    if (m_secondaryObjects.empty())
    {
        traverseObject(m_object->getSibling());                                      
        traverseObject(m_object->getChild());                                        
    }
}

 
void AIObjectPrimaryShared::traverseObject(world::IObject* object)
/* RECON: different 33:26582 */ {
    while (object)
    {
        IAIObject* const aiObject = static_cast<IAIObject*>(object->getAIComponent());
        if (aiObject)
        {
            if (aiObject->isPrimary())                                               
                return;
            aiObject->setPrimaryObject(this);                                        
            registrateSecondaryPosition(aiObject);                                   
        }
        traverseObject(object->getSibling());                                        
        object = object->getChild();                                                 
    }
}

bool AIObjectPrimaryShared::isPrimary() const
{
    return true;
}

bool AIObjectPrimaryShared::hasSecondaryPosition() const
/* RECON: different 33:27571 */ {
    return !m_secondaryObjects.empty();
}

void AIObjectPrimaryShared::registrateSecondaryPosition(IAIObject* secondary)
{
    m_secondaryObjects.push_back(secondary);
}

void AIObjectPrimaryShared::unregisterSecondaryPosition(IAIObject* secondary)
{
    if (!m_isDestroying)
    {
        std::vector<IAIObject*>::iterator it =
            std::find(m_secondaryObjects.begin(), m_secondaryObjects.end(), secondary);
        if (it != m_secondaryObjects.end())
            m_secondaryObjects.erase(it);
    }
}

 
void AIObjectPrimaryShared::setSide(int side)
{
    if (m_side != side)
    {
        AIObjectShared::setSide(side);
        for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
             it != m_secondaryObjects.end(); ++it)
            (*it)->setSide(side);                                                    
    }
}

 
 
IAIObject* AIObjectPrimaryShared::getSecondaryObject(int& iterator)
/* RECON: different 33:24499 */ {
    const int index = iterator;
    if (index >= 0 && static_cast<int>(m_secondaryObjects.size()) > index)
    {
        iterator = index + 1;
        return m_secondaryObjects[index];
    }
    iterator = -1;
    return 0;
}

 
IAIObject* AIObjectPrimaryShared::getFirstSecondaryObject(int& iterator)
/* RECON: different 33:66873 */ {
    if (!m_secondaryObjects.empty())
    {
        iterator = 1;
        return m_secondaryObjects[0];
    }
    iterator = -1;
    return 0;
}

const IAIObject* AIObjectPrimaryShared::getSecondaryObject(int& iterator) const
/* RECON: different 33:51170 */ {
    const int index = iterator;
    if (index >= 0 && static_cast<int>(m_secondaryObjects.size()) > index)
    {
        iterator = index + 1;
        return m_secondaryObjects[index];
    }
    iterator = -1;
    return 0;
}

const IAIObject* AIObjectPrimaryShared::getFirstSecondaryObject(int& iterator) const
/* RECON: different 33:24161 */ {
    if (!m_secondaryObjects.empty())
    {
        iterator = 1;
        return m_secondaryObjects[0];
    }
    iterator = -1;
    return 0;
}

int AIObjectPrimaryShared::getFirstSecondaryObjectIterator() const
{
    return 0;
}

 
 
void AIObjectPrimaryShared::addInformationToGrid(int  )
/* RECON: different 33:57884 */ {
    if (m_handle != 0xFFFFFFFFu && !m_ownSideInGrid)
    {
        informationModifiers()->addInfo(0, isUnit(), m_handle);                      
        m_ownSideInGrid = true;
    }
}

void AIObjectPrimaryShared::removeFromGrid()
/* RECON: different 33:14767 */ {
    if (m_handle != 0xFFFFFFFFu && m_ownSideInGrid)
    {
        informationModifiers()->removeInfo(0, isUnit(), m_handle);                   
        m_ownSideInGrid = false;
    }
}

void AIObjectPrimaryShared::reInsertInGrid()
/* RECON: different 33:62620 */ {
    if (m_handle != 0xFFFFFFFFu && !m_ownSideInGrid)
    {
        informationModifiers()->addInfo(0, isUnit(), m_handle);
        m_ownSideInGrid = true;
    }
}

 
 
void AIObjectPrimaryShared::positionChanged()
/* RECON: different 33:30893 */ {
    if (!m_ownSideInGrid || m_handle == 0xFFFFFFFFu)
        return;

    const Vec3& position = getPosition();                                            
    const double dx = static_cast<double>(position.x) - m_lastGridPosition.x;
    const double dy = static_cast<double>(position.y) - m_lastGridPosition.y;
    const double dz = static_cast<double>(position.z) - m_lastGridPosition.z;
    if ((dx * dx + dy * dy) + dz * dz > 0.1f)
    {
        m_lastGridPosition = position;
        informationModifiers()->updatePosition(0, isUnit(), m_handle);               
        aiObjectPositionChanged();
    }
}

 
void AIObjectPrimaryShared::addRef()
{
    ++m_refCount;
}

int AIObjectPrimaryShared::getRef()
{
    return m_refCount;
}

int AIObjectPrimaryShared::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

void* AIObjectPrimaryShared::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AIObjectPrimaryShared*>(this);
    if (iid == IID_IAIObject)
        return const_cast<AIObjectPrimaryShared*>(this);
    return 0;
}

}  
}  
}  
/* RECON: missing 33:68190 dice::hfe::ai::AIObjectShared::getHandle */
