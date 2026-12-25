/* RECON: partial 33:4363 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectReal.cpp"

#include "AIObjectReal.h"

#include "AITemplate.h"
#include "BFTimer.h"                                          
#include "IAIObjectPlugIn.h"

#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"   
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"              
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Game/IGameLogic.h"                         
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"       
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

inline IAISettings* settings() /* RECON: unverified */ { return static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings); }

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

IAIInformationEnvironmentModifiers* informationModifiers()
/* RECON: unverified */ {
    return static_cast<IAIInformationEnvironmentModifiers*>(
        CommonSingletonServer::m_iaiInformationEnvironmentModifiers);
}

inline IBFTimer* timer() /* RECON: unverified */ { return static_cast<IBFTimer*>(CommonSingletonServer::m_iBFTimer); }

 
 
world::IPlayerControlObject* findPlayerControlObject(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* o = object; o; o = o->getParent())
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

}  

 
 
AIObjectReal::AIObjectReal(AITemplate* aiTemplate, int side, world::IObject* object)
    : AIObject(aiTemplate), m_refCount(1)
/* RECON: unverified 33:24596 33:51336 */ {
    m_side = side;
    m_object = object;
    const int count = settings()->getNSides() + 1;                                   
    for (int i = 0; i < count; ++i)
        m_handles[i] = 0xFFFFFFFFu;
}

 
 
AIObjectReal::~AIObjectReal()
{
}

 
void AIObjectReal::init()
{
    IAIObjectInit();
}

void AIObjectReal::update()
{
    aiObjectUpdate();
}

 
const Vec3& AIObjectReal::getPosition() const
{
    return m_object->getAbsolutePosition();                                          
}

const Mat4& AIObjectReal::getTransformation() const
{
    return m_object->getAbsoluteTransformation();                                    
}

float AIObjectReal::getBoundingRadius()
{
    return m_object->getPhysicBoundingRadius();                                      
}

 
int AIObjectReal::getFlags() const
{
    return m_template->m_plugInMask;
}

 
const std::string& AIObjectReal::getName() const
{
    return m_object->getTemplate()->getName();                                       
}

const std::string& AIObjectReal::getObjectTypeName() const
{
    return m_object->getTemplate()->getName();
}

 
const std::string& AIObjectReal::getAIName() const
{
    return m_template->m_name;
}

 
 
unsigned int AIObjectReal::forceGetInformation(int side, bool addToGrid)
/* RECON: different 33:60856 */ {
    if (!informationCourier()->getInformation(m_handles[side]))                      
        createInformation(side, addToGrid);                                          
    return m_handles[side];
}

 
unsigned int AIObjectReal::getInformation(int side)
{
    return m_handles[side];
}

 
 
 
 
void AIObjectReal::deleteInformation(int side)
/* RECON: different 33:31451 */ {
    if (m_handles[side] != 0xFFFFFFFFu)
    {
        if (isPrimary())
        {
            if (side == m_side)
                informationModifiers()->removeInfo(side, isUnit(), m_handles[side]);           
            else
                informationModifiers()->destroyRemoveInfo(side, isUnit(), m_handles[side]);    
        }
        if (informationCourier()->getInformation(m_handles[side]))                   
            informationCourier()->freeInformation(m_handles[side]);                  
        m_handles[side] = 0xFFFFFFFFu;
    }
    if (side == m_side)
        m_ownSideInGrid = false;
}

 
void AIObjectReal::deleteAllInformation()
/* RECON: unverified 33:27579 */ {
    const int count = settings()->getNSides() + 1;
    for (int side = 0; side < count; ++side)
        deleteInformation(side);                                                     
}

void AIObjectReal::addPlugIn(IAIObjectPlugIn* plugIn)
{
    aiObjectAddPlugIn(plugIn);
}

 
unsigned int AIObjectReal::createInformation(int side, bool addToGrid)
/* RECON: unverified 33:25448 */ {
    return createInformation(timer()->getGameTime(), side, addToGrid);              
}

 
 
 
unsigned int AIObjectReal::createInformation(double time, int side, bool addToGrid)
/* RECON: different 33:67783 */ {
    const unsigned int handle = m_handles[side];
    if (!checkIfInfoExists(handle))
    {
        const bool real = (m_side == side || m_side == 0);
        m_handles[side] = createInformationInternal(real, time, side, addToGrid);
        if (getMobile())
            informationCourier()->updateCurrentPolygon(this);                        
        return m_handles[side];
    }
    return handle;
}

 
void AIObjectReal::setSide(int side)
/* RECON: different 33:47976 */ {
    const int oldSide = m_side;
    if (oldSide == side)
        return;

    informationCourier()->isRealInformation(m_handles[oldSide]);                     
    informationCourier()->saveCurrentPolygon(this);                                  

    if (oldSide == 0)
    {
        const int other = (side == 1) + 1;
        deleteInformation(other);                                                    
        m_side = side;
        if (isOfType(ITSoldier))                                                     
        {
            createInformation(side, true);                                           
            m_ownSideInGrid = true;
        }
        else
        {
            createInformation(other, true);
        }
    }
    else
    {
        int other;
        if (side != 0)
        {
            other = (side == 1) + 1;
            deleteInformation(other);
            deleteInformation(side);
            m_side = side;
            createInformation(side, true);
        }
        else
        {
            other = (m_side == 1) + 1;
            deleteInformation(other);
            m_side = 0;
        }
        createInformation(other, true);
        m_ownSideInGrid = true;
    }

    informationCourier()->saveCurrentPolygon(0);
    IAIObjectUnit* const unit = getUnit();                                           
    if (unit)
        unit->setLastPlayerPossesionTime(-1000.0);                                   
}

 
bool AIObjectReal::setPosition(const Vec3& position, int side)
{
    if (side != m_side)
        return false;
    m_object->setAbsolutePosition(position);                                         
    return true;
}

bool AIObjectReal::setTransformation(const Mat4& transformation, int side)
{
    if (side != m_side)
        return false;
    m_object->setAbsoluteTransformation(transformation);                             
    return true;
}

 
 
void AIObjectReal::striveForRotationalSpeed(int axis, float target, float step)
/* RECON: different 33:25563 */ {
    world::IPhysicsNode* const physics = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(m_object));                 
    if (!physics)
        return;

    Vec3 speed = physics->getRotationalSpeed();                                      
    float& current = (&speed.x)[axis];
    double result;
    if (!(static_cast<double>(target) > current))
    {
        result = static_cast<double>(current) - step;
        if (!(result > target))
            result = target;
    }
    else
    {
        result = static_cast<double>(current) + step;
        if (result > target)
            result = target;
    }
    current = static_cast<float>(result);
    physics->setRotationalSpeed(speed);                                              
}

void AIObjectReal::setObject(world::IObject* object)
{
    m_object = object;
}

 
bool AIObjectReal::isOfType(InformationType type) const
{
    return ((m_template->m_types >> type) & 1) != 0;
}

 
 
void AIObjectReal::releaseObjectFromSpawner()
/* RECON: different 33:16080 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    pco->getObjectSpawnerId();                                                       
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AIObjectReal.cpp", 399, "") << "Does not work!";
}

bool AIObjectReal::getObjectSpawnerHolding() const
/* RECON: different 33:62342 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (pco)
        return pco->getObjectSpawnerHolding();                                       
    return false;
}

 
 
IAIObject* AIObjectReal::getObjectSpawner() const
/* RECON: different 33:21360 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (!pco)
        return 0;

    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AIObjectReal.cpp", 433, "") << "Does not work!";
    world::IObject* const spawner =
        gameLogic->getObjectSpawner(static_cast<unsigned int>(pco->getObjectSpawnerId()));    
    if (!spawner)
        return 0;
    world::IPlayerControlObject* const spawnerPco = findPlayerControlObject(spawner);
    if (!spawnerPco)
        return 0;
    world::IObject* const spawnerObject =
        static_cast<world::IObject*>(spawnerPco->queryInterface(world::IID_IObject));
    return static_cast<IAIObject*>(spawnerObject->getAIComponent());
}

 
unsigned int AIObjectReal::getHandle(int side) const
{
    return m_handles[side];
}

 
 
int AIObjectReal::getPlayerControlObjectId()
{
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        m_object->queryInterface(world::IID_IPlayerControlObject));
    if (pco)
        return pco->getPcoId();                                                      
    return 0;
}

 
void AIObjectReal::addRef()
{
    ++m_refCount;
}

int AIObjectReal::getRef()
{
    return m_refCount;
}

int AIObjectReal::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

 
void* AIObjectReal::queryInterface(unsigned int iid) const
/* RECON: different 33:54645 */ {
    if (iid == IID_IBase || iid == IID_IAIObject)
        return const_cast<AIObjectReal*>(this);
    if (iid == world::IID_IObjectComponent)
        return const_cast<AIObjectReal*>(this);
    return 0;
}

}  
}  
}  
