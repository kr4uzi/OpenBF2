/* RECON: partial 33:4608 */ #line 1 "IO/Network/NetworkManager.cpp"
 

#include "NetworkManager.h"

#include <cstring>                                 

#include "INetworkable.h"
#include "INetworkableObject.h"
#include "NetworkableInfo.h"                       
#include "../../Core/Debug.h"
#include "../../Core/EventManager.h"
#include "../../Core/Ids.h"
#include "../../Core/SettingsRepostitory.h"
#include "../../Core/StringUtil.h"                 
#include "../../Game/IGame.h"                      
#include "../../Game/IGameServer.h"
#include "../../Game/Objects/IObject.h"
#include "../../Game/Objects/IObjectTemplate.h"
#include "../../Game/Objects/ObjectLayoutAccess.h"  
#include "../../Game/Objects/RotationalBundleTemplate.h"      
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>

namespace dice {
namespace hfe {
namespace io {

 
int StatePrecisionFull   = 3;                     
int StatePrecisionGhost  = 2;                     
int StatePrecisionLow    = 1;                     
int StatePrecisionLowest = 0;                     

namespace {
 
world::IObject* objectOfNetworkableObject(INetworkableObject* networkableObject)
/* RECON: unverified */ {
    return networkableObject ? networkableObject->m_object : 0;
}

 
bool networkableInfoForcesId(world::IObject* object)
/* RECON: unverified */ {
    INetworkable* networkable = object->getNetworkable();
    return networkable->m_networkableInfo->getForceNetworkableId();
}
}  

 
NetworkManager::NetworkManager()
    : m_descriptorHash(4096)
/* RECON: different 33:43758 33:63541 */ {
    m_idCounter = 642;                            
    m_word12 = 1;                                 
    m_interpolationTime = 100;                    
    m_extrapolationTime = 1200;                   
    m_globalPredictionMode = 1;                   
    m_byte5C = false;                             
    m_dword6C = 0;                                
    m_ghostNetworkableUpdatesMissing = 0;         
    eventManager->registerEventHandler(static_cast<EventCategory>(5), this, 0);    
}

 
NetworkManager::~NetworkManager()
/* RECON: different 33:39515 33:49079 33:63145 */ {
    clear();
    eventManager->unregisterEventHandler(static_cast<EventCategory>(5), this);    
}


void NetworkManager::handleEvent(EventCategory category, unsigned int id, EventNode* node, void*  )
/* RECON: different 33:10609 */ {
    if (category != static_cast<EventCategory>(5) || id != 1)
        return;
    const int which = *reinterpret_cast<int*>(node);
    if (which == 1005)
    {
        unsigned int value = 100;
        m_interpolationTime = static_cast<int>(settings->U32Get("GSInterpolationTime", value));
    }
    else if (which == 1006)
    {
        unsigned int value = 1200;
        m_extrapolationTime = static_cast<int>(settings->U32Get("GSExtrapolationTime", value));
    }
}

 
void NetworkManager::clear()
/* RECON: different 33:64841 */ {
    if (!m_networkableObjects.empty())
        std::abort();
    m_descriptorHash.clear();
    for (std::map<unsigned short, NetworkableDescriptor*>::iterator it = m_descriptors.begin();
         it != m_descriptors.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_descriptors.clear();
    m_activeDescriptors.clear();
    m_scopableDescriptors.clear();
    m_staticDescriptors.clear();
    m_networkedTemplates.clear();
    m_scopableRootDescriptors.clear();
    m_networkableStateMasks.clear();
    m_word12 = 1;
    m_idCounter = 642;
    m_byte5C = false;
    m_globalPredictionMode = 1;
}

 
 
unsigned short NetworkManager::assignId(unsigned short requested)
/* RECON: different 33:56176 */ {
    unsigned short newId = requested;
    if (requested == 0)
    {
        newId = m_idCounter;
        m_idCounter = static_cast<unsigned short>(m_idCounter + 1);
    }
    else if (m_idCounter <= requested)
    {
        m_idCounter = static_cast<unsigned short>(requested + 1);
    }
    if (m_descriptorHash.exists(newId, newId % 4096u))
    {
        Debug(DEBUGTYPE_7, "IO/Network/NetworkManager.cpp", 121, __FUNCTION__)
            << "Duplicate descriptor detected error:" << newId;
        return 0;
    }
    return newId;
}

 
void NetworkManager::releaseId() {}

 
unsigned short NetworkManager::addObject(world::IObject* object)
{
    return addObject(object, 0);
}
unsigned short NetworkManager::addObject(world::IObject* object, unsigned short netId)
{
    return analyseObject(object, netId);
}

 
namespace {
world::IObject* pcoInterfaceToObject(world::IPlayerControlObject* pcoInterface)
/* RECON: unverified */ {
    return static_cast<world::IObject*>(pcoInterface->queryInterface(world::IID_IObject));    
}
world::IPlayerControlObject* pcoInterfaceOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IPlayerControlObject*>(object->queryInterface(world::IID_IPlayerControlObject));
}
}  

 
 
void NetworkManager::getAllPlayerControlObjects(world::IObject* object,
                                                std::vector<world::IPlayerControlObject*>& out)
/* RECON: different 33:39730 */ {
    world::IPlayerControlObject* pco = pcoInterfaceOf(object);
    if (pco)
        out.push_back(pco);
    for (world::IObject* child = const_cast<world::IObject*>(object->getChild()); child;
         child = const_cast<world::IObject*>(child->getSibling()))
        getAllPlayerControlObjects(child, out);
}

 
void NetworkManager::_analyseObject(world::IObject* object, std::vector<OBJECTINFO>& out)
/* RECON: different 33:50583 */ {
    const world::IObjectTemplate* objTemplate = world::object_detail::LayoutAccess::objectTemplate(object);
    if (object->getNetworkable())
    {
        OBJECTINFO info;
        info.classId = objTemplate->getClassID();
        info.object  = object;
        out.push_back(info);
    }
    for (world::IObject* child = const_cast<world::IObject*>(object->getChild()); child;
         child = const_cast<world::IObject*>(child->getSibling()))
    {
        if (!child->queryInterface(world::IID_IPlayerControlObject))
            _analyseObject(child, out);
    }
}

 
 
bool NetworkManager::compareProperties(OBJECTINFO& a, OBJECTINFO& b)
/* RECON: different 33:36631 */ {
    typedef world::object_detail::LayoutAccess L;
    const world::IObjectTemplate* ta = L::objectTemplate(a.object);
    const world::IObjectTemplate* tb = L::objectTemplate(b.object);
    if (ta == tb)
        return true;
    if (a.classId != b.classId)
    {
        const bool rotThenCamera = a.classId == world::CID_RotationalBundleTemplate && b.classId == world::CID_CameraTemplate;
        const bool cameraThenRot = a.classId == world::CID_CameraTemplate && b.classId == world::CID_RotationalBundleTemplate;
        if (!rotThenCamera && !cameraThenRot)
            return false;
    }
    if (!const_cast<world::IObjectTemplate*>(ta)->queryImplementation(world::CID_RotationalBundleTemplate))    
        return false;
    const world::RotationalBundleTemplate* ra = static_cast<const world::RotationalBundleTemplate*>(ta);
    const world::RotationalBundleTemplate* rb = static_cast<const world::RotationalBundleTemplate*>(tb);
    if (rb->m_automaticReset != ra->m_automaticReset)     return false;
    if (ra->getInputToYaw()   != rb->getInputToYaw())     return false;
    if (ra->getInputToPitch() != rb->getInputToPitch())   return false;
    if (ra->getInputToRoll()  != rb->getInputToRoll())    return false;
    const float eps = 1.1920929e-07f;                        
    if (std::fabs(ra->m_maxRotation.x  - rb->m_maxRotation.x)  > eps) return false;
    if (std::fabs(ra->m_maxRotation.y  - rb->m_maxRotation.y)  > eps) return false;
    if (std::fabs(ra->m_maxRotation.z  - rb->m_maxRotation.z)  > eps) return false;
    if (std::fabs(ra->m_minRotation.x  - rb->m_minRotation.x)  > eps) return false;
    if (std::fabs(ra->m_minRotation.y  - rb->m_minRotation.y)  > eps) return false;
    if (std::fabs(ra->m_minRotation.z  - rb->m_minRotation.z)  > eps) return false;
    if (std::fabs(ra->m_maxSpeed.x     - rb->m_maxSpeed.x)     > eps) return false;
    if (std::fabs(ra->m_maxSpeed.y     - rb->m_maxSpeed.y)     > eps) return false;
    if (std::fabs(ra->m_maxSpeed.z     - rb->m_maxSpeed.z)     > eps) return false;
    if (std::fabs(ra->m_acceleration.x - rb->m_acceleration.x) > eps) return false;
    if (std::fabs(ra->m_acceleration.y - rb->m_acceleration.y) > eps) return false;
    if (std::fabs(ra->m_acceleration.z - rb->m_acceleration.z) > eps) return false;
    return true;
}

 
 
unsigned short NetworkManager::analyseObject(world::IObject* object, unsigned short netId)
/* RECON: different 33:21671 */ {
    typedef world::object_detail::LayoutAccess L;
    std::vector<world::IPlayerControlObject*> controlObjs;
    std::vector<OBJECTINFO> objInfos;

    if (!object->getNetworkable())
        return 0;

    const int templateId = static_cast<int>(L::objectTemplate(object)->getId());
    std::map<int, ObjectDescriptor>::iterator planIt = m_networkedTemplates.find(templateId);
    if (planIt == m_networkedTemplates.end())
    {
         
        std::vector<DescDescriptor> plan;
        controlObjs.clear();
        objInfos.clear();
        getAllPlayerControlObjects(object, controlObjs);
        if (controlObjs.empty())
            controlObjs.push_back(0);                                    

        for (unsigned int p = 0; p < controlObjs.size(); ++p)
        {
            world::IObject* pcoObject = controlObjs[p]
                ? pcoInterfaceToObject(controlObjs[p])                   
                : static_cast<world::IObject*>(object->queryInterface(world::IID_IObject));
            objInfos.clear();
            if (pcoObject->getNetworkable())
            {
                _analyseObject(pcoObject, objInfos);
                std::vector<std::vector<int> > groups;
                for (unsigned int i = 0; i < objInfos.size(); ++i)
                {
                    world::IObject* o = objInfos[i].object;
                     
                    if (o && o->queryInterface(world::IID_IProjectileObject) && o->getParent())
                        continue;
                    INetworkable* net = o->getNetworkable();
                    if (net->m_networkableInfo->getForceNetworkableId())           
                    {
                        if (o != object && o->getParent())
                            continue;                                     
                    }
                    bool joined = false;
                    if (!net->m_networkableInfo->getIsUnique())                    
                    {
                        for (unsigned int g = 0; g < groups.size(); ++g)
                        {
                            if (compareProperties(objInfos[i], objInfos[groups[g][0]]))
                            {
                                groups[g].push_back(static_cast<int>(i));
                                joined = true;
                                break;
                            }
                        }
                    }
                    if (!joined)
                    {
                        std::vector<int> single;
                        single.push_back(static_cast<int>(i));
                        groups.push_back(single);
                    }
                }
                DescDescriptor desc;
                desc.dword0 = 0;                                          
                desc.groups = groups;
                plan.push_back(desc);
            }
            else
            {
                Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 706, __FUNCTION__)
                    << "PCO of template " << L::objectTemplate(pcoObject)->getName() << " is not networkable.";
            }
        }
        ObjectDescriptor objectDescriptor;
        objectDescriptor.pcoDescriptors = plan;
        m_networkedTemplates.insert(std::make_pair(templateId, objectDescriptor));
        planIt = m_networkedTemplates.find(templateId);
    }

     
    controlObjs.clear();
    objInfos.clear();
    getAllPlayerControlObjects(object, controlObjs);
    if (controlObjs.empty())
        controlObjs.push_back(0);
    unsigned short requestedId = netId;
    for (unsigned int p = 0; p < controlObjs.size(); ++p)
    {
        world::IObject* pcoObject = controlObjs[p]
            ? pcoInterfaceToObject(controlObjs[p])
            : static_cast<world::IObject*>(object->queryInterface(world::IID_IObject));
        objInfos.clear();
        _analyseObject(pcoObject, objInfos);
        const DescDescriptor& desc = planIt->second.pcoDescriptors[p];    

        NetworkableDescriptor* descriptor = new NetworkableDescriptor;
        descriptor->controlObjId = 0;                                     
        descriptor->descId = 0;                                           
        descriptor->dword8 = 0;                                           
        descriptor->addedToNetwork = false;
        descriptor->byte19 = descriptor->byte1A = descriptor->byte1B = false;
        descriptor->minimumBitSize = 0;
        for (unsigned int g = 0; g < desc.groups.size(); ++g)
        {
            UniqueNetProperty property;
            const std::vector<int>& members = desc.groups[g];
            for (unsigned int m = 0; m < members.size(); ++m)
                property.networkables.push_back(objInfos[members[m]].object->getNetworkable());
            descriptor->properties.push_back(property);
        }
        const unsigned int propertyCount = static_cast<unsigned int>(descriptor->properties.size());
        if (propertyCount != 0)
        {
            if (propertyCount > 12)
            {
                std::ostringstream text;
                text << "Object " << L::objectTemplate(pcoObject)->getName()
                     << " has to many statemasks (" << propertyCount
                     << ") and will crash the network. Please fix!";
                for (unsigned int g = 0; g < desc.groups.size(); ++g)
                {
                    text << std::endl;
                    world::IObject* first = objInfos[desc.groups[g][0]].object;
                    text << g << " unique networkableObject:" << L::objectTemplate(first)->getName();
                }
                text << std::endl;
                Debug(DEBUGTYPE_7, "IO/Network/NetworkManager.cpp", 842, __FUNCTION__) << text.str();
            }
            const unsigned short assigned = assignId(requestedId);
            if (assigned == 0)
            {
                Debug(DEBUGTYPE_7, "IO/Network/NetworkManager.cpp", 847, __FUNCTION__)
                    << "Failed to assign networkID:" << requestedId;
            }
            addDescriptor(descriptor, assigned);
            if (pcoObject == object)
                descriptor->addedToNetwork = true;
            requestedId = static_cast<unsigned short>(assigned + 1);
        }
         
    }
    return object->getNetworkable()->m_networkableId;
}

 
void NetworkManager::removeDescriptors(world::IObject* object)
/* RECON: different 33:62970 */ {
    std::vector<world::IPlayerControlObject*> controlObjs;
    getAllPlayerControlObjects(object, controlObjs);
    if (controlObjs.empty())
    {
        INetworkable* networkable = object->getNetworkable();
        if (networkable)
            deleteDescriptorForId(networkable->m_networkableId);
    }
    for (unsigned int p = 0; p < controlObjs.size(); ++p)
    {
        if (!controlObjs[p])
            continue;
        world::IObject* pcoObject = pcoInterfaceToObject(controlObjs[p]);
        if (!pcoObject)
            continue;
        INetworkable* networkable = pcoObject->getNetworkable();
        if (networkable)
            deleteDescriptorForId(networkable->m_networkableId);
    }
}

 
unsigned short NetworkManager::addNetworkable(INetworkable* networkable)
/* RECON: different 33:44669 */ {
    const unsigned short netId = networkable->m_networkableId;
    if (netId == 0 && !getObject(0))
        return addNetworkable(networkable, 0);
    Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 174, __FUNCTION__)
        << "Networkable already added to network manager, netId=" << netId;
    return netId;
}

 
 

unsigned short NetworkManager::addNetworkable(INetworkable* networkable, unsigned short netId)
/* RECON: different 33:37612 */ {
    if (networkable->m_networkableId != 0 || getObject(netId))
    {

        Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 233, __FUNCTION__)
            << "Networkable already added to network manager, netId=" << networkable->m_networkableId;
        return networkable->m_networkableId;
    }
    INetworkableObject* networkableObject =
        static_cast<INetworkableObject*>(networkable->queryInterface(IID_INetworkableObject));
    if (networkableObject)
        return addObject(objectOfNetworkableObject(networkableObject), netId);

    NetworkableDescriptor* descriptor = new NetworkableDescriptor;
    descriptor->controlObjId = 0;                 
    descriptor->descId = 0;
    descriptor->dword8 = 0;
    descriptor->addedToNetwork = false;
    descriptor->byte19 = descriptor->byte1A = descriptor->byte1B = false;
    descriptor->minimumBitSize = 0;
    UniqueNetProperty property;
    property.networkables.push_back(networkable);
    descriptor->properties.push_back(property);

    const unsigned short assigned = assignId(netId);
    if (assigned == 0)
    {
        Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 262, __FUNCTION__)
            << formatString("Failed to assign networkID");
    }
    addDescriptor(descriptor, assigned);
    descriptor->addedToNetwork = true;
    return networkable->m_networkableId;
}

 
 
void NetworkManager::addDescriptor(NetworkableDescriptor* descriptor, unsigned short netId)
/* RECON: different 33:37804 */ {
    INetworkable* first = descriptor->properties[0].networkables[0];
    first->m_networkableId = netId;
    descriptor->descId = netId;
    descriptor->addedToNetwork = false;
    descriptor->minimumBitSize = 0;

    INetworkableObject* networkableObject = first->m_networkableObject;
    if (networkableObject)
    {
        world::IObject* object = objectOfNetworkableObject(networkableObject);
        m_networkableObjects.insert(std::make_pair(netId, object));
        void* pco = object->queryInterface(world::IID_IPlayerControlObject);
        if (pco)
        {
            descriptor->controlObjId = static_cast<int>(object->getObjectCacheID());
        }
        else if (networkableInfoForcesId(object) || world::getRootParent(object) == object)
        {
            descriptor->controlObjId = -1;
        }
        else
        {
            const std::string& objectName =
                world::object_detail::LayoutAccess::objectTemplate(object)->getName();
            world::IObject* root = world::getRootParent(object);
            const std::string& rootName =
                world::object_detail::LayoutAccess::objectTemplate(root)->getName();
            Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 300, __FUNCTION__)
                << "Descriptors can only be assigned to PCO:s or RootObjects. RootObject = "
                << rootName << " Object = " << objectName;
        }
    }

    const unsigned int bucket = netId % 4096u;
    if (m_descriptorHash.exists(netId, bucket))
    {
        Debug(DEBUGTYPE_7, "IO/Network/NetworkManager.cpp", 319, __FUNCTION__)
            << "Duplicate descriptor detected:" << netId;
    }
    else
    {
        m_descriptorHash.insert(netId, descriptor, bucket);
    }
    m_descriptors.insert(std::make_pair(netId, descriptor));

    if (!networkableObject || first->m_basePriority < 0.0f)
    {
        m_staticDescriptors.insert(std::make_pair(netId, descriptor));
        if (game)
        {
            IGameServer* gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
            if (gameServer)
                gameServer->addStaticGhost(descriptor);
        }
    }
    else
    {
        m_scopableDescriptors.insert(std::make_pair(netId, descriptor));
        if (first->m_basePriority > 0.0f && game)
        {
            IGameServer* gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
            if (gameServer)
                gameServer->addScopableGhost(descriptor);
        }
    }

    descriptor->minimumBitSize = 0;
    for (std::vector<UniqueNetProperty>::iterator p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
         
        descriptor->minimumBitSize += static_cast<int>(p->networkables[0]->getMinimumBitSize());
    }
    callAddedToNetworkManager(descriptor);
}

 
 
void NetworkManager::removeNetworkable(unsigned short netId)
/* RECON: different 33:66555 */ {
    NetworkableDescriptor* descriptor = getDescriptor(netId);
    if (!descriptor)
        return;
    INetworkable* first = descriptor->properties[0].networkables[0];
    INetworkableObject* networkableObject =
        static_cast<INetworkableObject*>(first->queryInterface(IID_INetworkableObject));
    if (networkableObject)
        removeDescriptors(objectOfNetworkableObject(networkableObject));
    else
        deleteDescriptorForId(netId);
}

 
unsigned short NetworkManager::regressNetworkableIds()
/* RECON: different 33:38072 */ {
    int highest = -1;
    for (std::map<unsigned short, NetworkableDescriptor*>::iterator it = m_descriptors.begin();
         it != m_descriptors.end(); ++it)
    {
        if (static_cast<int>(it->first) >= highest)
            highest = it->first;
    }
    unsigned short next = 642;
    if (highest + 1 > 0x281)
        next = static_cast<unsigned short>(highest + 1);
    m_idCounter = next;
    return next;
}

 
 
 
int NetworkManager::getHighestUsedNetID()
/* RECON: different 33:50221 */ {
    int highest = -1;
    for (std::map<unsigned short, NetworkableDescriptor*>::iterator it = m_descriptors.begin();
         it != m_descriptors.end(); ++it)
    {
        INetworkable* const first = it->second->properties[0].networkables[0];
        INetworkableObject* const networkableObject = first->m_networkableObject;    
        bool excluded = false;
        if (networkableObject)
        {
            world::IObject* const object = networkableObject->m_object;              
            if (object)
                excluded = (object->getFlags() & 0x20u) != 0;                        
        }
        if (!excluded && static_cast<int>(it->first) >= highest)
            highest = it->first;
    }

    return highest;
}

 
void NetworkManager::deleteDescriptorForId(unsigned short netId)
/* RECON: different 33:62278 */ {
    NetworkableDescriptor* descriptor = getDescriptor(netId);
    m_networkableObjects.erase(netId);
    m_descriptors.erase(netId);
    m_descriptorHash.remove(netId);
    m_staticDescriptors.erase(netId);
    m_scopableDescriptors.erase(netId);
    if (game)
    {
        IGameServer* gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
        if (gameServer)
            gameServer->removeGhost(descriptor);
    }
    m_activeDescriptors.erase(netId);
    if (descriptor)
    {
        callRemovedFromNetworkManager(descriptor);
        delete descriptor;                        
    }
}

 
void NetworkManager::addActiveDescriptor(NetworkableDescriptor* descriptor)
/* RECON: different 33:10660 */ {
    if (!descriptor)
    {
        Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 490)
            << "Trying to activate nonexisting desc";
        return;
    }
    if (m_activeDescriptors.find(descriptor->descId) == m_activeDescriptors.end())
        m_activeDescriptors.insert(std::make_pair(descriptor->descId, descriptor));
}

 
void NetworkManager::removeActiveDescriptor(unsigned short netId)
{
    m_activeDescriptors.erase(netId);
}
void NetworkManager::removeActiveDescriptor(NetworkableDescriptor* descriptor)
/* RECON: different 33:38471 */ {
    if (!descriptor)
    {
        Debug(DEBUGTYPE_6, "IO/Network/NetworkManager.cpp", 512)
            << "Trying to deactivate nonexisting desc";
        return;
    }
    removeActiveDescriptor(descriptor->descId);
}

 
world::IObject* NetworkManager::getObject(unsigned short netId)
/* RECON: different 33:37718 */ {
    if (netId == 0)
        return 0;
    NetworkableDescriptor* descriptor = getDescriptor(netId);
    if (!descriptor)
        return 0;
    INetworkableObject* networkableObject =
        descriptor->properties[0].networkables[0]->m_networkableObject;
    return networkableObject ? objectOfNetworkableObject(networkableObject) : 0;
}

std::map<unsigned short, world::IObject*>& NetworkManager::getObjectMap()               { return m_networkableObjects; }
std::map<unsigned short, NetworkableDescriptor*>& NetworkManager::getDescriptorMap()    { return m_descriptors; }
std::list<std::list<std::pair<INetworkableObject*, NetworkableDescriptor*> > >&
                                                  NetworkManager::getScopableRootDescriptors() { return m_scopableRootDescriptors; }
std::map<unsigned short, NetworkableDescriptor*>& NetworkManager::getStaticDescriptors() { return m_staticDescriptors; }

 
NetworkableDescriptor* NetworkManager::getDescriptor(unsigned short netId)
/* RECON: different 33:18223 */ {
    NetworkableDescriptor* descriptor = 0;
    if (m_descriptorHash.get(netId, descriptor))
        return descriptor;
    return 0;
}

void NetworkManager::setGlobalPredictionMode(int mode) /* RECON: unverified */ { m_globalPredictionMode = mode; }
int  NetworkManager::getGlobalPredictionMode() const   { return m_globalPredictionMode; }

 
void NetworkManager::callAddedToNetworkManager(NetworkableDescriptor* descriptor)
{
    if (!descriptor)
        return;
    std::vector<UniqueNetProperty>::iterator p; for (p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
        std::vector<INetworkable*>::iterator n; for (n = p->networkables.begin(); n != p->networkables.end(); ++n)
            (*n)->addedToManager();
    }
} 
void NetworkManager::callRemovedFromNetworkManager(NetworkableDescriptor* descriptor)
{
    if (!descriptor)
        return;
    std::vector<UniqueNetProperty>::iterator p; for (p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
        std::vector<INetworkable*>::iterator n; for (n = p->networkables.begin(); n != p->networkables.end(); ++n)
            (*n)->removedFromManager();
    }
} 


 
 
 
 
 
namespace {

 
inline bool stateMaskIsNonZero(const NetworkableStateMask& mask)
/* RECON: unverified */ {
    return (mask.m_opaque[0]  | mask.m_opaque[1]  | mask.m_opaque[2]  | mask.m_opaque[3]
          | mask.m_opaque[4]  | mask.m_opaque[5]  | mask.m_opaque[6]  | mask.m_opaque[7]
          | mask.m_opaque[8]  | mask.m_opaque[9]  | mask.m_opaque[10] | mask.m_opaque[11]) != 0;
}

 
 
void buildStateMask(NetworkableDescriptor* descriptor, NetworkableStateMask& mask)
/* RECON: unverified */ {
    std::memset(&mask, 0, sizeof(mask));

    int* slot = mask.m_opaque;
    for (std::vector<UniqueNetProperty>::iterator p = descriptor->properties.begin();
         p != descriptor->properties.end(); ++p)
    {
        INetworkable* const networkable = *p->networkables.begin();
        networkable->updateStateMask(reinterpret_cast<unsigned int*>(slot));
        ++slot;
    }
}

}  

std::vector<std::pair<const NetworkableDescriptor*, NetworkableStateMask> >*
NetworkManager::updateStateMasks()
/* RECON: different 33:21346 */ {
    typedef std::map<unsigned short, NetworkableDescriptor*>::iterator DescIt;
    typedef std::list<std::pair<INetworkableObject*, NetworkableDescriptor*> > RootList;

     
    m_networkableStateMasks.clear();
    m_scopableRootDescriptors.clear();

     
    for (DescIt it = m_staticDescriptors.begin(); it != m_staticDescriptors.end(); ++it)
    {
        NetworkableDescriptor* const descriptor = it->second;

        NetworkableStateMask mask;
        buildStateMask(descriptor, mask);

        if (stateMaskIsNonZero(mask))
            m_networkableStateMasks.push_back(
                std::make_pair(static_cast<const NetworkableDescriptor*>(descriptor), mask));
    }

     
     
    std::map<unsigned int, RootList*> rootLists;

    DescIt it = m_scopableDescriptors.begin();
    while (it != m_scopableDescriptors.end())
    {
        NetworkableDescriptor* const descriptor = it->second;

        INetworkable* const networkable = *descriptor->properties.begin()->networkables.begin();
        INetworkableObject* const netObject = networkable->m_networkableObject;    
        world::IObject* const object = netObject->m_object;                        

        if (object->getFlags() & 1)               
        {
            ++it;
            continue;
        }

        if (object->getTemplate()->getClassID() == world::CID_KitTemplate)
        {
            m_scopableDescriptors.erase(it++);    
            continue;
        }

        NetworkableStateMask mask;
        buildStateMask(descriptor, mask);

        if (stateMaskIsNonZero(mask))
            m_networkableStateMasks.push_back(
                std::make_pair(static_cast<const NetworkableDescriptor*>(descriptor), mask));

         
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(object->queryInterface(world::IID_IPlayerControlObject));
        const bool include = (object->getParent() == 0)
                          || (pco == 0)
                          || (object->getArmorComponent() != 0)
                          || pco->isOccupied();

        if (include && networkable->m_ghostActive && networkable->m_basePriority > 0.0f)
        {
            const unsigned int rootId = world::getRootParent(object)->getObjectId();

            RootList* list = 0;
            const std::map<unsigned int, RootList*>::iterator found = rootLists.find(rootId);
            if (found == rootLists.end())
            {
                m_scopableRootDescriptors.push_front(RootList());    
                list = &m_scopableRootDescriptors.front();
                rootLists.insert(std::make_pair(rootId, list));
            }
            else
            {
                list = found->second;
            }

            list->push_back(std::make_pair(netObject, descriptor));
        }

        ++it;
    }

    return &m_networkableStateMasks;
}

}  
}  
}  
/* RECON: missing 33:14137 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPPN4dice3hfe2io12INetworkableESt6vectorIS6_SaIS6_EEEES6_EvT_SC_RKT0_ */
/* RECON: missing 33:14703 _ZNSt6vectorIPN4dice3hfe2io12INetworkableESaIS4_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS4_S6_EESA_ */
/* RECON: missing 33:16897 _ZSt24__uninitialized_copy_auxIPN4dice3hfe2io14NetworkManager10OBJECTINFOES5_ET0_T_S7_S6_12__false_type */
/* RECON: missing 33:18042 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe2io14NetworkManager10OBJECTINFOESt6vectorIS6_SaIS6_EEEES7_ET0_T_SD_SC_12__false_type */
/* RECON: missing 33:21128 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPPN4dice3hfe5world20IPlayerControlObjectESt6vectorIS6_SaIS6_EEEES6_EvT_SC_RKT0_ */
/* RECON: missing 33:22401 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS5_20NetworkableStateMaskEESt6vectorISA_SaISA_EEEEjSA_ET_SG_T0_RKT1_12__false_type */
/* RECON: missing 33:23060 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPSt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS5_20NetworkableStateMaskEESt6vectorISA_SaISA_EEEESA_EvT_SG_RKT0_ */
/* RECON: missing 33:32032 _ZSt26__uninitialized_fill_n_auxIPSt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS3_20NetworkableStateMaskEEjS8_ET_SA_T0_RKT1_12__false_type */
/* RECON: missing 33:36915 _ZSt6fill_nIPPN4dice3hfe5world20IPlayerControlObjectEjS4_ET_S6_T0_RKT1_ */
/* RECON: missing 33:39833 _ZSt6fill_nIPPN4dice3hfe2io12INetworkableEjS4_ET_S6_T0_RKT1_ */
/* RECON: missing 33:42524 _ZSt6fill_nIN9__gnu_cxx17__normal_iteratorIPPN4dice3hfe2io12INetworkableESt6vectorIS6_SaIS6_EEEEjS6_ET_SC_T0_RKT1_ */
/* RECON: missing 33:42971 _ZSt26__uninitialized_fill_n_auxIPN4dice3hfe2io14NetworkManager10OBJECTINFOEjS4_ET_S6_T0_RKT1_12__false_type */
/* RECON: missing 33:48966 _ZNSt6vectorIPN4dice3hfe2io12INetworkableESaIS4_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS4_S6_EEjRKS4_ */
/* RECON: missing 33:50001 _ZNSt6vectorIN4dice3hfe2io14NetworkManager10OBJECTINFOESaIS4_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS4_S6_EEjRKS4_ */
/* RECON: missing 33:51045 _ZNSt4listIS_ISt4pairIPN4dice3hfe2io18INetworkableObjectEPNS3_21NetworkableDescriptorEESaIS8_EESaISA_EE5eraseESt14_List_iteratorISA_RSA_PSA_E */
/* RECON: missing 33:52794 _ZSt24__uninitialized_copy_auxIPSt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS3_20NetworkableStateMaskEES9_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:55611 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS5_20NetworkableStateMaskEESt6vectorISA_SaISA_EEEESB_ET0_T_SH_SG_12__false_type */
/* RECON: missing 33:57330 _ZNSt6vectorIPN4dice3hfe5world20IPlayerControlObjectESaIS4_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS4_S6_EEjRKS4_ */
/* RECON: missing 33:58338 _ZNSt4listIS_ISt4pairIPN4dice3hfe2io18INetworkableObjectEPNS3_21NetworkableDescriptorEESaIS8_EESaISA_EE6resizeEjRKSA_ */
/* RECON: missing 33:59725 dice::hfe::Hash */
/* RECON: missing 33:60932 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe2io14NetworkManager10OBJECTINFOESt6vectorIS6_SaIS6_EEEES6_EvT_SC_RKT0_ */
/* RECON: missing 33:61176 _ZSt6fill_nIN9__gnu_cxx17__normal_iteratorIPPN4dice3hfe5world20IPlayerControlObjectESt6vectorIS6_SaIS6_EEEEjS6_ET_SC_T0_RKT1_ */
/* RECON: missing 33:62981 _ZNSt6vectorISt4pairIPKN4dice3hfe2io21NetworkableDescriptorENS3_20NetworkableStateMaskEESaIS8_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS8_SA_EEjRKS8_ */
/* RECON: missing 33:63896 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe2io14NetworkManager10OBJECTINFOESt6vectorIS6_SaIS6_EEEEjS6_ET_SC_T0_RKT1_12__false_type */
