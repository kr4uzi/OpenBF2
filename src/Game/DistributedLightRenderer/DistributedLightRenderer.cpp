/* RECON: partial 33:748 */ #line 1 "Game/DistributedLightRenderer/DistributedLightRenderer.cpp"
 
 
 
 
 
 
 
 
 
#include <iostream>
#include "DistributedLightRenderer.h"
#if !DEDICATED
#include "../../Core/ClassManager.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"                     
#include "../../Geom/LightmapGeneration/ILightmapGeneration.h"
#include "../../Geom/Terrain.h"
#include "../../GeomMisc/DebugTextWriter.h"
#include "../../Scene/Object/ObjectManager.h"          
#include "../Common/GameEvent.h"                       
#include "../GameServer/GameServer.h"                  
#include "../IEventListener.h"                         
#include "../IGame.h"                                  
#include "../IGameServer.h"
#include "../Objects/IObject.h"
#include <cmath>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#define DLR_FILE "C:\\dice\\Projects\\BF2Branches\\Patch_1_50\\Code\\BF2\\Game\\DistributedLightRenderer\\DistributedLightRenderer.cpp"

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace {

void sendLightmapResult(unsigned int code)                 
/* RECON: unverified */ {
    GameEvent* const event = new (std::nothrow) PostRemoteEvent(ECNetwork, code, false, 0, 0, 0.0f);  
    game->sendGameEvent(0xFFFFFFFFu, event);                                                        
}

}  

 
 
IBase* DistributedLightRenderer::create(unsigned int iid, IBase* outer)
/* RECON: unverified */ {
    if (outer) return 0;
    void* allocation = ::operator new(sizeof(DistributedLightRenderer));
    DistributedLightRenderer* renderer = allocation ? new (allocation) DistributedLightRenderer : 0;
    IBase* result = static_cast<IBase*>(renderer->queryInterface(iid));
    if (!result) renderer->release();
    return result;
}

 
 
DistributedLightRenderer::DistributedLightRenderer() : m_refCount(1), m_nextJobId(0) /* RECON: unverified */ {}

 
 
DistributedLightRenderer::~DistributedLightRenderer() /* RECON: unverified */ {}

void DistributedLightRenderer::addRef() /* RECON: unverified */ { ++m_refCount; }
int DistributedLightRenderer::getRef() /* RECON: unverified */ { return m_refCount; }
int DistributedLightRenderer::release()
/* RECON: unverified */ {
    const int remaining = --m_refCount;
    if (remaining == 0) delete this;                      
    return remaining;
}

void* DistributedLightRenderer::queryInterface(unsigned int iid) const
/* RECON: unverified */ {
    if (iid == IID_IBase || iid == IID_IDistributedLightRenderer)
        return const_cast<DistributedLightRenderer*>(this);
    return 0;
}

 
 
void DistributedLightRenderer::addObjectToJobQueue(world::IObject* object, int terrainPatch)
/* RECON: unverified */ {
    DLRWorkItem* const item = new (std::nothrow) DLRWorkItem();               
    item->object = object;
    item->id = m_nextJobId++;
    item->terrainPatch = object ? -1 : terrainPatch;
    m_jobs.push_back(item);
}

 
 
void DistributedLightRenderer::traceAllObjects()
/* RECON: unverified */ {
    const std::map<unsigned int, world::IObject*> objects(world::objectManager->getAllRegisteredObjects());  
    for (std::map<unsigned int, world::IObject*>::const_iterator it = objects.begin(); it != objects.end(); ++it) {
        world::IObject* const object = it->second;
        const unsigned int flags = object->m_flags;
        if ((flags & world::IObject::OFHasMobilePhysics) || !(flags & world::IObject::OFIsAlive) || !object->m_geometry)
            continue;
        const Vec3& position = object->getAbsolutePosition();                 
        const float distance = std::sqrt(position.x * position.x + position.y * position.y + position.z * position.z);
        if (!(distance <= 10000.0f))                                          
            continue;
        IBase* const geometry = static_cast<IBase*>(object->m_geometry);
        if (geometry && geometry->queryInterface(geom::IID_ILightSampleable))
            addObjectToJobQueue(object, 0);
    }
}

 
 
 
void DistributedLightRenderer::traceTerrain()
/* RECON: unverified */ {
    IBase* const terrain = classManager->getSingleton(std::string("Terrain"));         
    if (!terrain) {
        Debug(DEBUGTYPE_6, DLR_FILE, 0x5A, "") << "no terrain found";
        return;
    }
    if (!terrain->queryInterface(geom::IID_ITerrainEditable)) {
        Debug(DEBUGTYPE_6, DLR_FILE, 0x60, "") << "IID_ITerrainEditable not found for terrain";
        return;
    }
    geom::Terrain* const view = static_cast<geom::Terrain*>(terrain);
    for (unsigned int patch = 0; ; ++patch) {
        const int count = view->getPatchCount();
        if (patch >= static_cast<unsigned int>(count * count))
            break;
        addObjectToJobQueue(0, static_cast<int>(patch));
    }
}

 
void DistributedLightRenderer::addRenderResource(int resource)
/* RECON: unverified */ {
    if (m_resources.find(resource) != m_resources.end())
        Debug(DEBUGTYPE_6, DLR_FILE, 0x91, "") << "Client already registred as an resource";
    m_resources.insert(std::make_pair(resource, static_cast<DLRWorkItem*>(0)));
    m_idleResources.insert(resource);
}

 
void DistributedLightRenderer::removeRenderResource(int resource)
/* RECON: unverified */ {
    std::map<int, DLRWorkItem*>::iterator found = m_resources.find(resource);
    if (found != m_resources.end()) {
        if (found->second)
            m_jobs.push_back(found->second);
        m_resources.erase(found);
    }
    std::set<int>::iterator idle = m_idleResources.find(resource);
    if (idle != m_idleResources.end())
        m_idleResources.erase(idle);
}

 
 
 
void DistributedLightRenderer::workItemFinished(int resource)
/* RECON: unverified */ {
    std::map<int, DLRWorkItem*>::iterator found = m_resources.find(resource);
    if (found == m_resources.end()) return;
    DLRWorkItem* const item = found->second;
    found->second = 0;
    m_idleResources.insert(found->first);
    ::operator delete(item);
}

 
void DistributedLightRenderer::assignWorkItem(int resource, DLRWorkItem* item)
/* RECON: unverified */ {
    std::map<int, DLRWorkItem*>::iterator found = m_resources.find(resource);
    if (found == m_resources.end()) {
        Debug(DEBUGTYPE_6, DLR_FILE, 0x134, "") << "Resource " << resource << " not found";
         
        return;
    }
    if (found->second)
        Debug(DEBUGTYPE_6, DLR_FILE, 0x139, "") << "Job already assigned to resource " << resource;
    found->second = item;
    IGameServer* const server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));  
    if (!server) return;
    DLRWorkItemBlock block;
    std::memset(&block, 0, sizeof(block));
    if (item->object) {
        block.id = item->object->m_objectId;                                  
        block.isTerrain = false;
    } else {
        block.id = static_cast<unsigned int>(item->terrainPatch);
        block.isTerrain = true;
    }
    static_cast<GameServer*>(server)->sendDataBlock(resource, 4, &block, sizeof(block), true);
}

 
 
void DistributedLightRenderer::performTraceObject(void* data, unsigned int size)
/* RECON: unverified */ {
    (void)size;
    geom::ILightmapGeneration* const generation = static_cast<geom::ILightmapGeneration*>(
        classManager->getSimpleSingleton(std::string("LightmapGeneration")));           
    if (!generation)
        Debug(DEBUGTYPE_6, DLR_FILE, 0xD8, "") << "LightmapGeneration not found";
    const DLRWorkItemBlock* const block = static_cast<const DLRWorkItemBlock*>(data);
    bool traced;
    if (!block->isTerrain) {
        world::IObject* const object = world::objectManager->getRegisteredObject(static_cast<int>(block->id));  
        if (!object)
            sendLightmapResult(0xF);
        world::IObject* const previous = world::objectManager->getActiveObject();    
        world::objectManager->setActiveObject(object);                               
        traced = generation->traceActiveObject();                                    
        world::objectManager->setActiveObject(previous);
    } else {
        traced = generation->traceTerrain(static_cast<int>(block->id));              
    }
    sendLightmapResult(traced ? 0xE : 0xF);
}

 
void DistributedLightRenderer::update()
/* RECON: unverified */ {
    while (!m_jobs.empty()) {
        if (m_idleResources.empty())
            break;
        const int resource = *m_idleResources.begin();
        m_idleResources.erase(m_idleResources.begin());
        DLRWorkItem* const item = m_jobs.front();
        m_jobs.pop_front();
        assignWorkItem(resource, item);
    }
    geom::IDebugTextWriter* const writer =
        static_cast<geom::IDebugTextWriter*>(classManager->getSingleton(std::string("DebugTextWriter")));  
    if (!writer)
        return;
     
     
    const bool server = game->queryInterface(IID_IGameServer) != 0;
    const unsigned int colour = writer->getColour();
    if (server) {
        writer->setColour(0xFFFFFFFFu);
        writer->queueText(20, 500, formatString("Distributed lightmapGeneration in progress..."), 0);
        writer->queueText(20, 510, formatString("Using %d nodes", static_cast<int>(m_resources.size())), 0);
        writer->queueText(20, 520, formatString("%d items enqued.", static_cast<int>(m_jobs.size())), 0);
        writer->queueText(20, 530, formatString("%d items in progress.",
            static_cast<int>(m_resources.size() - m_idleResources.size())), 0);
    } else {
        writer->setColour(0xAAFFAAFFu);
        writer->queueText(20, 500, formatString("Distributed lightmapGeneration in progress...connected to server"), 0);
    }
    writer->setColour(colour);
}

#if defined(_M_IX86)


#endif

}  
}  
#endif
/* RECON: missing 33:11050 std::deque::_M_pop_front_aux */
/* RECON: missing 33:12037 dice::hfe::DistributedLightRenderer::getRef */
/* RECON: missing 33:12375 dice::hfe::DistributedLightRenderer::release */
/* RECON: missing 33:14860 std::_Deque_base::_M_initialize_map */
/* RECON: missing 33:18294 dice::hfe::DistributedLightRenderer::queryInterface */
/* RECON: missing 33:20747 std::_Rb_tree::_M_copy */
/* RECON: missing 33:23153 std::_Deque_base::_M_destroy_nodes */
/* RECON: missing 33:26864 std::deque::_M_reallocate_map */
/* RECON: missing 33:27664 std::_Deque_base::_M_create_nodes */
/* RECON: missing 33:34927 std::_Rb_tree::_M_erase */
/* RECON: missing 33:38586 std::_Rb_tree::insert_unique */
/* RECON: missing 33:39102 std::_Rb_tree::find */
/* RECON: missing 33:41453 std::_Rb_tree::_M_erase */
/* RECON: missing 33:46225 std::_Rb_tree::find */
/* RECON: missing 33:53482 std::_Deque_base::~_Deque_base */
/* RECON: missing 33:57334 std::_Rb_tree::_M_erase */
/* RECON: missing 33:57823 std::_Rb_tree::_M_insert */
/* RECON: missing 33:58793 std::_Rb_tree::insert_unique */
/* RECON: missing 33:62158 std::_Rb_tree::_M_insert */
/* RECON: missing 33:63863 std::deque::_M_push_back_aux */
/* RECON: missing 33:64991 dice::hfe::DistributedLightRenderer::addRef */
/* RECON: missing 33:65007 std::__copy */
