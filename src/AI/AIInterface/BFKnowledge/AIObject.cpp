/* RECON: partial 33:4342 */ #line 1 "AI/AIInterface/BFKnowledge/AIObject.cpp"
 
#include <iostream>
#include "AIObject.h"

#include "AITemplate.h"
#include "BFGame.h"                                           
#include "IAIObjectPlugIn.h"

#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"       
#include "../../AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"   
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../SingletonServer.h"                               

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IPlayer.h"
#include "../../../Game/Objects/ISoldier.h"
#include "../../../Game/Objects/Game/Soldier.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

 
IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

inline IAIInformationEnvironmentModifiers* informationModifiers()
/* RECON: unverified */ {
    return static_cast<IAIInformationEnvironmentModifiers*>(
        CommonSingletonServer::m_iaiInformationEnvironmentModifiers);
}

IInformationFactory* informationFactory()
/* RECON: unverified */ {
    return static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory);
}

}  

 
bool AIObject::m_plugInLinkVec[6] = { false, false, true, false, true, false };

 
bool AIObject::isLinked(IAIObjectFlags which)
{
    return m_plugInLinkVec[which];
}

 
 
AIObject::AIObject(AITemplate* aiTemplate)
    : m_refCount(1), m_isAllowedByBots(true), m_initLock(0), m_ownSideInGrid(false),
      m_template(aiTemplate)
{
     
    m_plugIns[0] = 0;
    m_plugIns[1] = 0;
    m_plugIns[2] = 0;
    m_plugIns[3] = 0;
    m_plugIns[4] = 0;
    m_plugIns[5] = 0;
}

 
AIObject::~AIObject()
{
    if (m_plugIns[0]) delete m_plugIns[0];
    if (m_plugIns[1]) delete m_plugIns[1];
    if (m_plugIns[2]) delete m_plugIns[2];
    if (m_plugIns[3]) delete m_plugIns[3];
    if (m_plugIns[4]) delete m_plugIns[4];
    if (m_plugIns[5]) delete m_plugIns[5];
}

 
 
void AIObject::IAIObjectInit()
{
    m_template->initFromObject(m_object);
    if (m_plugIns[0]) m_plugIns[0]->init();
    if (m_plugIns[1]) m_plugIns[1]->init();
    if (m_plugIns[2]) m_plugIns[2]->init();
    if (m_plugIns[3]) m_plugIns[3]->init();
    if (m_plugIns[4]) m_plugIns[4]->init();
    if (m_plugIns[5]) m_plugIns[5]->init();
}

void AIObject::aiObjectUpdate()
{
    if (m_plugIns[0]) m_plugIns[0]->update();
    if (m_plugIns[1]) m_plugIns[1]->update();
    if (m_plugIns[2]) m_plugIns[2]->update();
    if (m_plugIns[3]) m_plugIns[3]->update();
    if (m_plugIns[4]) m_plugIns[4]->update();
    if (m_plugIns[5]) m_plugIns[5]->update();
}

 
void AIObject::aiObjectPositionChanged()
{
    if (m_plugIns[AIOFMobile])
        static_cast<IAIObjectMobile*>(m_plugIns[AIOFMobile])->positionChanged();
}

 
void AIObject::setIsAllowedByBots(bool allowed)
{
    m_isAllowedByBots = allowed;
}

bool AIObject::getIsAllowedByBots()
{
    return m_isAllowedByBots;
}

 
 
void AIObject::aiObjectAddPlugIn(IAIObjectPlugIn* plugIn)
{
    switch (plugIn->getId())
    {
    case AIOFArmament:
        if (m_plugIns[0]) delete m_plugIns[0];
        m_plugIns[0] = plugIn;
        break;
    case AIOFControlInfo:
        if (m_plugIns[1]) delete m_plugIns[1];
        m_plugIns[1] = plugIn;
        break;
    case AIOFCover:
        if (m_plugIns[2]) delete m_plugIns[2];
        m_plugIns[2] = plugIn;
        break;
    case AIOFMobile:
        if (m_plugIns[3]) delete m_plugIns[3];
        m_plugIns[3] = plugIn;
        break;
    case AIOFPhysical:
        if (m_plugIns[4]) delete m_plugIns[4];
        m_plugIns[4] = plugIn;
        break;
    case AIOFUnit:
        if (m_plugIns[5]) delete m_plugIns[5];
        m_plugIns[5] = plugIn;
        break;
    default:
        break;
    }
}

 
bool AIObject::checkIfInfoExists(unsigned int handle)
/* RECON: different 33:20988 */ {
    return informationCourier()->getInformation(handle) != 0;
}

 
 
void AIObject::createInfoPlugins(unsigned int handle, bool real, int  )
/* RECON: different 33:23919 */ {
    if (m_plugIns[0]) m_plugIns[0]->createInformationPlugIn(handle, real);
    if (m_plugIns[1]) m_plugIns[1]->createInformationPlugIn(handle, real);
    if (m_plugIns[2]) m_plugIns[2]->createInformationPlugIn(handle, real);
    if (m_plugIns[4]) m_plugIns[4]->createInformationPlugIn(handle, real);
    if (m_plugIns[5]) m_plugIns[5]->createInformationPlugIn(handle, real);
    if (m_plugIns[3]) m_plugIns[3]->createInformationPlugIn(handle, real);
}

 
 
unsigned int AIObject::createInformationInternal(bool real, double time, int side, bool addToGrid)
/* RECON: different 33:45067 */ {
    unsigned int handle;
    if (real)
        handle = informationFactory()->requestInformationReal(
            0xFFFFFFFFu, this, m_template->m_types, m_template->m_basicTemp, time,
            m_template->m_allowedTimeDiff);                                           
    else
        handle = informationFactory()->requestInformationKnown(
            0xFFFFFFFFu, this, m_template->m_types, time, m_template->m_degeneration,
            m_template->m_basicTemp, m_template->m_allowedTimeDiff, side);            

    createInfoPlugins(handle, real, side);
    if (addToGrid)
    {
        addInfoToGrid(handle, side);
        if (m_side == side)
            m_ownSideInGrid = true;
    }
    return handle;
}

 
void AIObject::addInfoToGrid(unsigned int handle, int side)
{
    if (isPrimary())
        informationModifiers()->addInfo(side, isUnit(), handle);                  
}

 
 
 
 
 
SoldierPose AIObject::getSoldierPose() const
{
    world::IObject* const object = m_object;
    if (!const_cast<world::IObjectTemplate*>(object->getTemplate())
             ->queryImplementation(world::CID_SoldierTemplate))                      
        return SPNotAvailable;

    switch (static_cast<int>(static_cast<world::Soldier*>(object)->getPose()))       
    {
    case 0:  return SPStanding;
    case 1:  return SPCrouching;
    case 2:  return SPLying;
    case 3:  return SPSwimming;
    default: return SPNotAvailable;
    }
}

 
 
const Vec3& AIObject::getSoldierPoseCameraPosition(SoldierPose pose) const
/* RECON: different 33:54267 */ {
    world::IObject* const object = getObject();
    const_cast<world::IObjectTemplate*>(object->getTemplate())
        ->queryImplementation(world::CID_SoldierTemplate);                            

    int index;
    if (pose == SPCrouching)
        index = 1;
    else if (pose > SPCrouching)
    {
        index = 0;
        if (pose != SPLying)
            index = 1;
        index = 2 + index * 2;
    }
    else
    {
        index = 0;
        if (pose != SPStanding)
            index = 1;
        index *= 4;
    }
    return static_cast<world::Soldier*>(object)->getPoseCameraPosition(index);       
}

 
bool AIObject::hasSecondaryPosition() const
{
    return false;
}

void AIObject::registrateSecondaryPosition(IAIObject*  )
{
}

void AIObject::unregisterSecondaryPosition(IAIObject*  )
{
}

IAIObject* AIObject::getPrimaryObject()
{
    return this;
}

void AIObject::setPrimaryObject(IAIObject*  )
/* RECON: different 33:59737 */ {
}

 
IAIObject* AIObject::getSecondaryObject(int& iterator)
{
    iterator = -1;
    return 0;
}

 
IAIObject* AIObject::getFirstSecondaryObject(int& iterator)
{
    iterator = -1;
    return 0;
}

 
const IAIObject* AIObject::getSecondaryObject(int& iterator) const
{
    iterator = -1;
    return 0;
}

 
const IAIObject* AIObject::getFirstSecondaryObject(int& iterator) const
{
    iterator = -1;
    return 0;
}

int AIObject::getFirstSecondaryObjectIterator() const
{
    return -1;
}

 
 
bool AIObject::hasSameParentObject(const IAIObject* other) const
/* RECON: different 33:25883 */ {
    world::IObject* const mine = getObject();
    world::IObject* const theirs = other->getObject();
    if (mine == theirs)
        return true;
    world::IObject* const root = world::getRootParent(mine);
    if (!root)
        return false;
    return root == world::getRootParent(theirs);
}

 
void AIObject::borrowArmament(IAIObject* from)
{
    if (from)
        m_plugIns[AIOFArmament] = from->getArmament();
}

void AIObject::resetArmament()
{
    m_plugIns[AIOFArmament] = 0;
}

 
IAIObjectArmament* AIObject::getArmament() const
{
    return static_cast<IAIObjectArmament*>(m_plugIns[AIOFArmament]);
}

IAIObjectCover* AIObject::getCover() const
{
    return static_cast<IAIObjectCover*>(m_plugIns[AIOFCover]);
}

IAIObjectControlInfo* AIObject::getControlInfo() const
{
    return static_cast<IAIObjectControlInfo*>(m_plugIns[AIOFControlInfo]);
}

IAIObjectMobile* AIObject::getMobile() const
{
    return static_cast<IAIObjectMobile*>(m_plugIns[AIOFMobile]);
}

IAIObjectPhysical* AIObject::getPhysical() const
{
    return static_cast<IAIObjectPhysical*>(m_plugIns[AIOFPhysical]);
}

IAIObjectUnit* AIObject::getUnit() const
{
    return static_cast<IAIObjectUnit*>(m_plugIns[AIOFUnit]);
}

 
IAIObjectPlugIn* AIObject::getPlugIn(IAIObjectFlags which) const
{
    switch (which)
    {
    case AIOFArmament:    return m_plugIns[0];
    case AIOFControlInfo: return m_plugIns[1];
    case AIOFCover:       return m_plugIns[2];
    case AIOFMobile:      return m_plugIns[3];
    case AIOFPhysical:    return m_plugIns[4];
    case AIOFUnit:        return m_plugIns[5];
    default:              return 0;
    }
}

void AIObject::lockInit()
{
    ++m_initLock;
}

void AIObject::unlockInit()
/* RECON: different 33:63099 */ {
    --m_initLock;
}

 
 
bool AIObject::isLocked()
/* RECON: different 33:65315 */ {
    if (m_initLock || game()->getIsPrecaching())                                     
        return true;
    return false;
}

 
int AIObject::getKitType() const
{
    world::ISoldier* const soldier =
        static_cast<world::ISoldier*>(m_object->queryInterface(world::IID_ISoldier));
    if (soldier)
        return soldier->getKitType();                                                
    return 13;
}

 
 
int AIObject::getPlayerId() const
/* RECON: different 33:57882 */ {
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (!pco)
        return -1;
    world::IPlayer* const player = pco->getOccupingPlayer();
    if (!player)
        return -1;
    return player->getId();
}

 
 
 
static int stub_44(int*) /* RECON: stub 33:57882 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_44(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_44(a); } return x+y+z; }  
bool AIObject::isRootObject() const
{
    if (!m_object->getParent())
        return true;
    if (m_object->getParent()->getTemplate()->getClassID() == world::CID_LadderContainerTemplate)
        return true;
    if (m_object->getParent()->getTemplate()->getClassID() == world::CID_ParachuteTemplate)
        return true;
    if (m_object->getParent()->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate)
        return true;
    return m_object->getParent()->getTemplate()->getClassID() ==
           world::CID_GrapplingHookRopeContainerTemplate;
}

 
 
 
IAIObject* AIObject::getWreckObject(world::IObject* wreck) const
{
    AITemplate* const wreckTemplate = m_template->m_wreckTemplate;
    if (!wreckTemplate)
        return 0;
    IAIObject* const object = wreckTemplate->createObject(0, wreck);
    object->init();
    return object;
}

 
unsigned int AIObject::getObjectId() const
{
    return m_object->getObjectId();
}

static int stub_47(int*) /* RECON: stub 33:66475 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_47(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_47(a); } return x+y+z; }  
void AIObject::addRef()
{
    ++m_refCount;
}

int AIObject::getRef()
{
    return m_refCount;
}

int AIObject::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

 
 
void* AIObject::queryInterface(unsigned int iid) const
{
    void* const object = const_cast<AIObject*>(this);
    if (iid == IID_IBase)
        return object;
    if (iid == IID_IAIObject)
        return object;
    return iid == world::IID_IObjectComponent ? object : 0;
}

int AIObject::getSide() const
{
    return m_side;
}

bool AIObject::isArmament() const
{
    return m_plugIns[AIOFArmament] != 0;
}

bool AIObject::isCover() const
{
    return m_plugIns[AIOFCover] != 0;
}

bool AIObject::isPhysical() const
{
    return m_plugIns[AIOFPhysical] != 0;
}

bool AIObject::isMobile() const
{
    return m_plugIns[AIOFMobile] != 0;
}

bool AIObject::isUnit() const
{
    return m_plugIns[AIOFUnit] != 0;
}

 
bool AIObject::isSame(int flags) const
{
    return flags == (flags & getFlags());
}

 
void AIObject::positionChanged()
{
}

world::IObject* AIObject::getObject() const
{
    return m_object;
}

}  
}  
}  
