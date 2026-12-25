/* RECON: partial 33:4381 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectShared.cpp"
 

#include "AIObjectShared.h"

#include "AITemplate.h"
#include "BFGame.h"                                           
#include "BFTimer.h"                                          
#include "IAIObjectPlugIn.h"

#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"   
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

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

inline IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }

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

AIObjectShared::AIObjectShared(AITemplate* aiTemplate, int side, world::IObject* object)
    : AIObject(aiTemplate), m_refCount(1), m_handle(0xFFFFFFFFu)
{
    m_side = side;
    m_object = object;
}

AIObjectShared::~AIObjectShared()
{
}

 
 
void AIObjectShared::init()
/* RECON: unverified 33:21043 */ {
    IAIObjectInit();
    if (!game()->getIsPrecaching())                                                  
    {
        createInformation(0, true);                                                  
        if (m_object->getTemplate()->getClassID() == world::CID_ParachuteTemplate)
            removeFromGrid();                                                        
    }
}

void AIObjectShared::update()
{
    aiObjectUpdate();
}

 
const Mat4& AIObjectShared::getTransformation() const
{
    return m_object->getAbsoluteTransformation();                                    
}

const Vec3& AIObjectShared::getPosition() const
{
    return m_object->getAbsolutePosition();                                          
}

float AIObjectShared::getBoundingRadius()
{
    return m_object->getPhysicBoundingRadius();                                      
}

int AIObjectShared::getFlags() const
{
    return m_template->m_plugInMask;
}

 
const std::string& AIObjectShared::getName() const
{
    return m_object->getTemplate()->getName();                                       
}

const std::string& AIObjectShared::getObjectTypeName() const
{
    return m_object->getTemplate()->getName();
}

const std::string& AIObjectShared::getAIName() const
{
    return m_template->m_name;
}

 
unsigned int AIObjectShared::forceGetInformation(int side, bool addToGrid)
/* RECON: different 33:35790 */ {
    if (!informationCourier()->getInformation(m_handle))                             
        createInformation(side, addToGrid);                                          
    return m_handle;
}

unsigned int AIObjectShared::getInformation(int  )
{
    return m_handle;
}

 
 
void AIObjectShared::deleteInformation(int  )
/* RECON: different 33:47747 */ {
    if (m_handle != 0xFFFFFFFFu)
    {
        if (m_ownSideInGrid && isPrimary())                                          
            informationModifiers()->removeInfo(0, isUnit(), m_handle);               
        if (informationCourier()->getInformation(m_handle))                          
            informationCourier()->freeInformation(m_handle);                         
        m_handle = 0xFFFFFFFFu;
    }
}

void AIObjectShared::deleteAllInformation()
/* RECON: different 33:64956 */ {
    if (m_handle != 0xFFFFFFFFu)
    {
        if (m_ownSideInGrid && isPrimary())
            informationModifiers()->removeInfo(0, isUnit(), m_handle);
        if (informationCourier()->getInformation(m_handle))
            informationCourier()->freeInformation(m_handle);
        m_handle = 0xFFFFFFFFu;
    }
}

 
 
void AIObjectShared::addPlugIn(IAIObjectPlugIn* plugIn)
{
    aiObjectAddPlugIn(plugIn);
    deleteAllInformation();                                                          
}

unsigned int AIObjectShared::createInformation(int side, bool addToGrid)
/* RECON: unverified 33:65963 */ {
    return createInformation(timer()->getGameTime(), side, addToGrid);              
}

 
 
unsigned int AIObjectShared::createInformation(double time, int side, bool addToGrid)
/* RECON: different 33:59111 */ {
    const unsigned int handle = m_handle;
    if (!checkIfInfoExists(handle))
    {
        if (getMobile())                                                             
            informationCourier()->updateCurrentPolygon(this);                        
        m_handle = createInformationInternal(true, time, side, addToGrid);
        return m_handle;
    }
    return handle;
}

 
void AIObjectShared::setSide(int side)
{
    if (m_side != side)
    {
        m_side = side;
        IAIObjectUnit* const unit = static_cast<IAIObjectUnit*>(getPlugIn(AIOFUnit));    
        if (unit)
            unit->setLastPlayerPossesionTime(-1000.0);                               
    }
}

bool AIObjectShared::setPosition(const Vec3& position, int side)
{
    if (side != m_side)
        return false;
    m_object->setAbsolutePosition(position);                                         
    return true;
}

bool AIObjectShared::setTransformation(const Mat4& transformation, int side)
{
    if (side != m_side)
        return false;
    m_object->setAbsoluteTransformation(transformation);                             
    return true;
}

 
void AIObjectShared::striveForRotationalSpeed(int axis, float target, float step)
/* RECON: different 33:25384 */ {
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

void AIObjectShared::setObject(world::IObject* object)
{
    m_object = object;
}

bool AIObjectShared::isOfType(InformationType type) const
{
    return ((m_template->m_types >> type) & 1) != 0;
}

 
void AIObjectShared::releaseObjectFromSpawner()
/* RECON: different 33:66922 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    pco->getObjectSpawnerId();                                                       
}

bool AIObjectShared::getObjectSpawnerHolding() const
/* RECON: different 33:32632 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (pco)
        return pco->getObjectSpawnerHolding();                                       
    return false;
}

 
IAIObject* AIObjectShared::getObjectSpawner() const
/* RECON: different 33:21820 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (!pco)
        return 0;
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

 
int AIObjectShared::getPlayerControlObjectId()
/* RECON: different 33:27590 */ {
    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (pco)
        return pco->getPcoId();                                                      
    return 0;
}

 
unsigned int AIObjectShared::getHandle(int  ) const
{
    return m_handle;
}

 
void AIObjectShared::addRef()
{
    ++m_refCount;
}

int AIObjectShared::getRef()
{
    return m_refCount;
}

int AIObjectShared::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

 
 
void* AIObjectShared::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<AIObjectShared*>(this);
    if (iid == IID_IAIObject)
        return const_cast<AIObjectShared*>(this);
    return 0;
}

}  
}  
}  
