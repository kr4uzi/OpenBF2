/* RECON: partial 33:4349 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectPrimaryReal.cpp"
 

#include "AIObjectPrimaryReal.h"

#include <algorithm>

#include "AITemplate.h"
#include "BFGame.h"                                           

#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"   
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"              
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }

IAISettings* settings() /* RECON: unverified */ { return static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings); }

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

 
 
 
 
AIObjectPrimaryReal::AIObjectPrimaryReal(AITemplate* aiTemplate, int side, world::IObject* object)
    : AIObjectReal(aiTemplate, side, object), m_refCount(1), m_secondaryObjects(),
      m_isDestroying(false), m_lastGridPosition(0.0f, -1.0e9f, 0.0f)
{
    m_secondaryObjects.resize(0);
}

 
 
 
 
AIObjectPrimaryReal::~AIObjectPrimaryReal()
/* RECON: different 33:25121 33:52427 33:52872 */ {
    m_isDestroying = true;
    for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
         it != m_secondaryObjects.end(); ++it)
    {
        (*it)->getObject()->setComponent(IID_IAIObject, 0);                          
    }

    const int count = static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings)->getNSides() + 1;
    for (int side = 0; side < count; ++side)
    {
        if (m_handles[side] == 0xFFFFFFFFu)
            continue;

        IAIInformationCourier* courier =
            static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
        Information* info = courier->getInformation(m_handles[side]);
        if (side != m_side || m_ownSideInGrid)
        {
            IAIInformationEnvironmentModifiers* modifiers =
                static_cast<IAIInformationEnvironmentModifiers*>(
                    CommonSingletonServer::m_iaiInformationEnvironmentModifiers);
            const bool unit = m_plugIns[AIOFUnit] != 0;
            modifiers->destroyRemoveInfo(side, unit, m_handles[side]);
        }
        if (info)
            static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier)
                ->freeInformation(m_handles[side]);
    }
}

 
 
void AIObjectPrimaryReal::init()
/* RECON: different 33:20816 */ {
    if (isLocked())
        return;

    if (m_secondaryObjects.empty())
    {
        traverseObject(m_object->getSibling());                                      
        traverseObject(m_object->getChild());                                        
    }

    AIObjectReal::init();
    if (game()->getIsPrecaching())                                                   
        return;

    if (m_side)
    {
        createInformation(m_side, true);                                             
        for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
             it != m_secondaryObjects.end(); ++it)
            (*it)->createInformation(m_side, true);
    }
    else if (!isOfType(ITSoldier))                                                   
    {
        createInformation(1, true);
        createInformation(2, true);
        m_ownSideInGrid = true;
        for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
             it != m_secondaryObjects.end(); ++it)
        {
            (*it)->createInformation(1, true);
            (*it)->createInformation(2, true);
        }
    }

    if (m_object->getTemplate()->getClassID() == world::CID_ParachuteTemplate)
        removeFromGrid();                                                            
}

 
 
void AIObjectPrimaryReal::setSide(int side)
/* RECON: different 33:24399 */ {
    if (m_side != side)
    {
        AIObjectReal::setSide(side);
        for (std::vector<IAIObject*>::iterator it = m_secondaryObjects.begin();
             it != m_secondaryObjects.end(); ++it)
            (*it)->setSide(m_side);                                                  
    }
}

bool AIObjectPrimaryReal::isPrimary() const
{
    return true;
}

bool AIObjectPrimaryReal::hasSecondaryPosition() const
{
    return m_secondaryObjects.size() != 0;
}

 
void AIObjectPrimaryReal::registrateSecondaryPosition(IAIObject* secondary)
{
    m_secondaryObjects.push_back(secondary);
}

 
void AIObjectPrimaryReal::unregisterSecondaryPosition(IAIObject* secondary)
{
    if (!m_isDestroying)
    {
        std::vector<IAIObject*>::iterator it =
            std::find(m_secondaryObjects.begin(), m_secondaryObjects.end(), secondary);
        if (it != m_secondaryObjects.end())
            m_secondaryObjects.erase(it);
    }
}

 
 
 
 
void AIObjectPrimaryReal::traverseObject(world::IObject* object)
/* RECON: different 33:27243 */ {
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

 
 
 
IAIObject* AIObjectPrimaryReal::getSecondaryObject(int& iterator)
{
    const int index = iterator;
    if (index < 0 || static_cast<int>(m_secondaryObjects.size()) <= index)
    {
        iterator = -1;
        return 0;
    }
    iterator = index + 1;
    return m_secondaryObjects[index];
}

const IAIObject* AIObjectPrimaryReal::getSecondaryObject(int& iterator) const
{
    const int index = iterator;
    if (index < 0 || static_cast<int>(m_secondaryObjects.size()) <= index)
    {
        iterator = -1;
        return 0;
    }
    iterator = index + 1;
    return m_secondaryObjects[index];
}

 
IAIObject* AIObjectPrimaryReal::getFirstSecondaryObject(int& iterator)
/* RECON: different 33:62622 */ {
    if (!m_secondaryObjects.empty())
    {
        iterator = 1;
        return m_secondaryObjects[0];
    }
    iterator = -1;
    return 0;
}

const IAIObject* AIObjectPrimaryReal::getFirstSecondaryObject(int& iterator) const
/* RECON: different 33:54244 */ {
    if (!m_secondaryObjects.empty())
    {
        iterator = 1;
        return m_secondaryObjects[0];
    }
    iterator = -1;
    return 0;
}

int AIObjectPrimaryReal::getFirstSecondaryObjectIterator() const
{
    return 0;
}

void AIObjectPrimaryReal::addInformationToGrid(int side)
{
    if (m_handles[side] != 0xFFFFFFFFu)
    {
        addInfoToGrid(m_handles[side], side);
        if (side == m_side)
            m_ownSideInGrid = true;
    }
}

 
 
 
void AIObjectPrimaryReal::removeFromGrid()
/* RECON: different 33:25642 */ {
    const int count = settings()->getNSides() + 1;
    for (int side = 0; side < count; ++side)
    {
        if (m_handles[side] != 0xFFFFFFFFu)
        {
            informationCourier()->getInformation(m_handles[side]);                   
            if (side == m_side)
            {
                if (m_ownSideInGrid)
                {
                    informationModifiers()->removeInfo(m_side, isUnit(), m_handles[side]);    
                    m_ownSideInGrid = false;
                }
            }
            else
            {
                informationModifiers()->safeRemoveInfo(side, isUnit(), m_handles[side]);     
            }
        }
    }
}

 
void AIObjectPrimaryReal::reInsertInGrid()
/* RECON: unverified 33:58538 */ {
    const int count = static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings)->getNSides() + 1;
    for (int side = 0; side < count; ++side)
    {
        if (m_handles[side] == 0xFFFFFFFFu)
            continue;
        addInformationToGrid(side);
    }
}

 
 
 
void AIObjectPrimaryReal::positionChanged()
/* RECON: different 33:23459 */ {
    if (!m_ownSideInGrid)
        return;

    const Vec3& position = getPosition();                                            
    const double dx = static_cast<double>(position.x) - m_lastGridPosition.x;
    const double dy = static_cast<double>(position.y) - m_lastGridPosition.y;
    const double dz = static_cast<double>(position.z) - m_lastGridPosition.z;
    if (!((dx * dx + dy * dy) + dz * dz > 0.1f))
        return;

    m_lastGridPosition = position;
    aiObjectPositionChanged();
    for (int side = 1; side <= 2; ++side)
    {
        if ((m_side == 0 || m_side == side) && m_handles[side] != 0xFFFFFFFFu)
            informationModifiers()->updatePosition(m_side, isUnit(), m_handles[m_side]);    
    }
}

 
void AIObjectPrimaryReal::addRef()
{
    ++m_refCount;
}

int AIObjectPrimaryReal::getRef()
{
    return m_refCount;
}

int AIObjectPrimaryReal::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

void* AIObjectPrimaryReal::queryInterface(unsigned int iid) const
/* RECON: different 33:45327 */ {
    if (iid == IID_IBase || iid == IID_IAIObject)
        return const_cast<AIObjectPrimaryReal*>(this);
    if (iid == world::IID_IObjectComponent)
        return const_cast<AIObjectPrimaryReal*>(this);
    return 0;
}

}  
}  
}  
