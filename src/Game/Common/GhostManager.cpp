/* RECON: partial 33:651 */ #line 1 "Game/Common/GhostManager.cpp"
 
 
 
 

#include "GhostManager.h"

#include "../../Core/Ids.h"                       
#include "../../Core/Debug.h"                     
#include "../../IO/BitStream.h"                   
#include "GhostObject.h"                          
#include "ClientConnection.h"                     
#include "../Objects/IObject.h"                   
#include "../Objects/Projectiles/TVMissileTrace.h"
#include "../../Scene/Object/PlayerManager.h"     
#include "../../IO/Network/INetworkable.h"        
#include "../../IO/Network/NetworkManager.h"      

#include <algorithm>                              
#include <cstdio>                                 
#include "../../IO/Network/NetworkManager.h"      
#include "../../IO/Network/INetworkable.h"        
#include "../../IO/Network/INetworkableObject.h"  
#include "../../IO/Network/NetworkableInfo.h"     
#include "GhostObject.h"                      
#include "../Objects/IPlayer.h"
#include "../Objects/ISoldier.h"               
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../IGame.h"                          
#include "../IGameClient.h"
#include "../../Core/System.h"                 
#include "../GameLogic/ActionBuffer.h"         

#include "../Objects/IObjectTemplate.h"        
#include "../Objects/ObjectLayoutAccess.h"     
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../../Core/ClassManager.h"           
#include "../../Core/SettingsRepostitory.h"    

#include <cstddef>                             
#include <cstring>                             
#include <string>                              

namespace dice {
namespace hfe {

 
void printStateMask(io::NetworkableStateMask&)
/* RECON: different 33:31738 */ {
    int i = 11;
    do { --i; } while (i >= 0);
}

extern ClassManager* classManager;             

#if defined(_M_IX86)
 


#endif

 
 
 
 
 
GhostManager::GhostManager(GhostManagerMode mode, int capacity)
    : m_refCount(1)                                       
    , m_error(0)                                          
    , m_ghostHash(4096)                                   
    , m_ghostables(3011)                                  
    , m_updateActiveGhostVec(true)                        
    , m_ghostIdPoolSeeded(false)                          
    , m_debugGhostManager(false)                          
    , m_timeSeconds(0.0)                                   
    , m_tickCount(0)                                      
    , m_streamManagerId(-1)                               
    , m_updateControlObject(false)                        
    , m_priorityFloor(-10000.0f)                          
    , m_priorityCeil(10000.0f)                            
    , m_frameCount(-1)                                    
    , m_actionBufferEntries(-1)                           
    , m_lastSentActionBufferEntries(-1)                   
    , m_baseLineSlotThisPacket(-1)                        
    , m_baseLineIndex(-1)                                 
    , m_baseLineData(0)                                   
    , m_currentBaseLineSlot(0)                            
    , m_deltasUntilBaseLine(0)                            
    , m_player(0)                                         
     
     
     
    , m_mode(static_cast<int>(mode))                      
    , m_byte2164(false)                                   
    , m_capacity(capacity)                                
    , m_updateLengthBits(11)                                   
/* RECON: different 33:43274 33:66020 */ {
     
     

     
    std::memset(m_ghostObjects, 0, sizeof(m_ghostObjects));    

     
    std::make_heap(m_ghostPrioHeap.begin(), m_ghostPrioHeap.end(), GhostLessComp());
    std::make_heap(m_ghostPrioVec.begin(),  m_ghostPrioVec.end(),  GhostPrioLessComp());
     
     
     
     
    m_activeGhostVec.resize(0);
    m_ghostPrioHeap.resize(0);

     
    if (mode)
        m_updateLengthBits = 13;

     
     
    const bool debugDefault = false;                      
    m_debugGhostManager = settings->boolGet(std::string("GSDebugGhostManager"), debugDefault);

     
     
    m_baseLineData = new unsigned char[0x2010];
     
     
}

 
 
void GhostManager::reset()
/* RECON: different 33:54075 */ {
    m_updateActiveGhostVec = true;                        

    while (m_resendQueue.size() > 0)
        m_resendQueue.pop_front();

    m_ghostPrioHeap.resize(m_resendQueue.size());

    resetGhostStates(true);                               
    removeOldGhosts(true);                                
}

 
 
 
GhostManager::~GhostManager()
/* RECON: different 33:20524 33:44599 33:64828 */ {
    reset();                                              

    delete[] m_baseLineData;                              
                                                          

    m_ghostPrioHeap.resize(0);                            

     
    while (!m_allSaveBuffers.empty())
    {
        delete m_allSaveBuffers.front();                  
        m_allSaveBuffers.erase(m_allSaveBuffers.begin());
    }
}

 
int GhostManager::getStreamManagerId() const { return m_streamManagerId; }    

void GhostManager::setStreamManagerId(int id)
{
    if (m_streamManagerId == -1)                          
        m_streamManagerId = id;
}

 
 
void GhostManager::updateActiveGhostVec()
{
    if (!m_updateActiveGhostVec)
        return;

    m_activeGhostVec.resize(0);                           

    for (int i = 0; i <= 1023; ++i)                       
    {
        GhostObject* const ghost = m_ghostObjects[i];
        if (!ghost)
            continue;
        m_activeGhostVec.push_back(ghost);
    }

    m_updateActiveGhostVec = false;
}

 
void GhostManager::removeGhostObjectFromHash(unsigned short netId)
{
    m_ghostHash.remove(netId);                            
}

 
 
void GhostManager::resetGhostStates(bool full)
{
    updateActiveGhostVec();                               

    std::vector<GhostObject*>::iterator it = m_activeGhostVec.begin();
    while (it != m_activeGhostVec.end())
    {
        GhostObject* const ghost = *it;

        if (!ghost->m_isStaticGhost)                      
        {
            ghost->m_ghostableState = 3;                  
            ghost->m_priority = 10000.0f;                 
            ++it;
            continue;
        }

        ghost->m_priority = 255.0f;                   

        if (full)
        {
             
            int* const mask = ghost->m_stateMask;
            mask[0] = -1;
            mask[1] = -1;
            mask[2] = -1;
            mask[3] = -1;
            mask[4] = -1;
            mask[5] = -1;
            mask[6] = -1;
            mask[7] = -1;
            mask[8] = -1;
            mask[9] = -1;
            mask[10] = -1;
            mask[11] = -1;
        }
        ++it;
    }
}

 
 
 
void GhostManager::removeOldGhosts(bool force)
{
    for (std::vector<GhostObject*>::size_type i = 0; i < m_activeGhostVec.size(); ++i)
    {
        GhostObject* const ghost = m_activeGhostVec[i];

        if (ghost->m_ghostableState == 3 && (force || ghost->m_accumulatedPriority <= 0.0f))
        {
            GhostObject* const stored = m_ghostObjects[ghost->m_ghostId];
            if (stored)
            {
                int ghostId = stored->m_ghostId;
                m_ghostIdPool.push_back(ghostId);
                removeGhostObjectFromHash(stored->m_networkableId);
                m_ghostObjects[stored->m_ghostId] = 0;
                m_updateActiveGhostVec = true;
                delete stored;
            }
        }
    }

    updateActiveGhostVec();                               
}

 
 
unsigned short GhostManager::assignGhostId()
/* RECON: different 33:24581 */ {
    if (!m_ghostIdPoolSeeded)
    {
        m_ghostIdPoolSeeded = true;
        for (unsigned short id = 0; id <= 0x3FE; ++id)    
            m_ghostIdPool.push_back(id);
    }

    if (m_ghostIdPool.empty())
    {
        updateActiveGhostVec();
        Debug(DEBUGTYPE_7, "Game/Common/GhostManager.cpp", 245)
            << "Out of ghost ids, max:" << 1023;
         
    }

    const unsigned short id = m_ghostIdPool.front();
    m_ghostIdPool.pop_front();
    return id;
}

 
GhostObject* GhostManager::findGhostObjectInHash(unsigned short netId)
/* RECON: different 33:43671 */ {
    GhostObject* found;
    bool ok = false;
    if (netId != 0)
    {
        found = 0;
        ok = m_ghostHash.get(netId, found);
    }
    return ok ? found : 0;
}

 
 
 
void GhostManager::updateStateMasks(
    const std::vector<std::pair<const io::NetworkableDescriptor*, io::NetworkableStateMask> >& updated)
{
    typedef std::vector<std::pair<const io::NetworkableDescriptor*, io::NetworkableStateMask> > Vec;
    for (Vec::const_iterator it = updated.begin(); it != updated.end(); ++it)
    {
        const io::NetworkableDescriptor* const desc = it->first;
         
        const unsigned short netId =
            desc->properties[0].networkables[0]->m_networkableId;

        GhostObject* const ghost = findGhostObjectInHash(netId);
        if (ghost)
        {
             
             
            reinterpret_cast<io::NetworkableStateMask*>(&ghost->m_stateMask[0])
                ->doOperation(it->second, static_cast<io::StateMaskOp>(1));    
        }
    }
}

 
void GhostManager::addGhostObjectToHash(unsigned short netId, GhostObject* ghost)
/* RECON: different 33:26999 */ {
    const unsigned int bucket = netId % m_ghostHash.m_maxSize;    
    if (!m_ghostHash.exists(netId, bucket))
        m_ghostHash.insert(netId, ghost, bucket);
}

 
 
 
 
void GhostManager::ghostObject(io::NetworkableDescriptor* descriptor, float priority, bool keepHigher)
/* RECON: different 33:30605 */ {
     
     
    io::INetworkable* const networkable = descriptor->properties[0].networkables[0];
    const unsigned short netId = networkable->m_networkableId;

    if (priority >= 10000.0f)                             
        priority = 10000.0f;                              

    GhostObject* const existing = findGhostObjectInHash(netId);
    if (existing)
    {
        if (descriptor != existing->m_descriptor)
        {
            Debug(DEBUGTYPE_8, "Game/Common/GhostManager.cpp", 426)
                << "Replacing descriptor for ghost (Removal of a ghost and adding a new with the "
                   "same id during the same update may trigger this): " << netId;
            existing->m_descriptor = descriptor;
            for (int i = 0; i < 12; ++i)
                existing->m_stateMask[i] = -1;
        }

        existing->m_ghostableState = 1;                   

        if (priority < 0.0f)                              
        {
            for (int i = 0; i < 12; ++i)
                existing->m_stateMask[i] = -1;
        }

         
        if (keepHigher && existing->m_priority < 10000.0f)
        {
            if (existing->m_priority <= priority)
                existing->m_priority = priority;
        }
        else
        {
            existing->m_priority = priority;
        }
        return;
    }

    GhostObject* const ghost = new GhostObject;           
                                                          
    ghost->m_byte51         = false;                      
    ghost->m_ghostId        = assignGhostId();            
    ghost->m_ghostableState = 1;
    ghost->m_priority       = 10000.0f;                   
    ghost->m_networkableId  = netId;
    ghost->m_accumulatedPriority = 0.0f;                  
    for (int i = 0; i < 12; ++i)
        ghost->m_stateMask[i] = -1;
    ghost->m_descriptor     = descriptor;
    ghost->m_ghostablePending = true;
    ghost->m_isStaticGhost  = (priority < 0.0f);          

     
    if (networkable->m_networkableObject)                                  
    {
        if (!m_ghostables.exists(netId))                                   
        {
            io::INetworkableInfo* const info = networkable->m_networkableInfo;    
            if (!info || !info->getForceNetworkableId())                   
                ghost->m_ghostablePending = false;
        }
    }

    if (m_ghostObjects[ghost->m_ghostId])                 
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 477)
            << "GhostId already assigned " << ghost->m_ghostId;
    }

    m_ghostObjects[ghost->m_ghostId] = ghost;             
    m_updateActiveGhostVec = true;
    addGhostObjectToHash(netId, ghost);
}

 
 
void GhostManager::resetGhost(io::NetworkableDescriptor* descriptor)
{
    const unsigned short netId =
        descriptor->properties[0].networkables[0]->m_networkableId;    

    GhostObject* const ghost = findGhostObjectInHash(netId);
    if (ghost)
    {
        int* const mask = ghost->m_stateMask;
        mask[0] = -1;
        mask[1] = -1;
        mask[2] = -1;
        mask[3] = -1;
        mask[4] = -1;
        mask[5] = -1;
        mask[6] = -1;
        mask[7] = -1;
        mask[8] = -1;
        mask[9] = -1;
        mask[10] = -1;
        mask[11] = -1;
    }
}

 
 
void GhostManager::removeGhostObject(io::NetworkableDescriptor* descriptor)
{
    const unsigned short netId =
        descriptor->properties[0].networkables[0]->m_networkableId;    

    GhostObject* const ghost = findGhostObjectInHash(netId);
    if (ghost)
        removeGhostObject(ghost);
}

void GhostManager::removeGhostObject(GhostObject* ghost)
{
    ghost->m_ghostableState = 3;                          
    ghost->m_priority       = 10000.0f;                   
}

 
 
void GhostManager::update(unsigned int tickCount)
/* RECON: different 33:62460 */ {
    std::vector<GhostObject*>& heap = m_ghostPrioHeap;
    heap.resize(0);

    m_timeSeconds = static_cast<double>(tickCount) / 30.0;    
    m_tickCount   = tickCount;                            

    updateActiveGhostVec();

    for (std::vector<GhostObject*>::iterator it = m_activeGhostVec.begin();
         it != m_activeGhostVec.end(); it++)
    {
        GhostObject* const ghost = *it;

        if ((ghost->m_ghostableState != 1 || ghost->hasStateChanges())
            && ghost->m_ghostablePending)
        {
            ghost->m_accumulatedPriority += ghost->m_priority;    
            heap.push_back(ghost);
            std::push_heap(heap.begin(), heap.end(), GhostLessComp());
        }
    }
}

 
 
 
 
static inline world::IPlayerControlObject* findPlayerControlObject(world::IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}
static int stub_20(int*) /* RECON: stub 33:52227 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }
bool GhostManager::updatePlayerControlObject(world::IPlayer* player, int frameCount)
{
    m_updateControlObject = true;                         
    m_frameCount          = frameCount;                   
    m_actionBufferEntries = player->getActionBuffer()->m_currentInputIndex;    

    const unsigned short previousControlNetId = m_controlObjectNetworkableId;

     
    if (m_controlObjectNetworkableId
            != player->getVehicle()->getNetworkable()->m_networkableId)    
        m_baseLineIndex = -1;

     
    m_controlObjectNetworkableId =
        player->getVehicle()->getNetworkable()->m_networkableId;           
    m_parachuteSoldierNetId = 0;                          
    const bool controlObjectChanged =
        previousControlNetId != m_controlObjectNetworkableId;

     
    if (findPlayerControlObject(player->getVehicle()))
    {
         
        world::IObject* const vehicle = player->getVehicle();
        if (world::object_detail::LayoutAccess::objectTemplate(vehicle)->getClassID()
                == world::CID_ParachuteTemplate)
        {
            world::IObject* const soldier = player->getDefaultVehicle();
            m_parachuteSoldierNetId = soldier->getNetworkable()->m_networkableId;
        }
    }

     
    if (m_lastSentActionBufferEntries != -1
        && m_actionBufferEntries == m_lastSentActionBufferEntries)
        m_actionBufferEntries = -1;

    return true;
}

 
 
 
void GhostManager::setCompressionVector(const Vec3& reference)
/* RECON: different 33:52227 */ {
    m_compressionVector = reference;
}

 
 
int GhostManager::m_numDeltasPerBaseLine = 5;

 
 
 
world::IObject* getSoldier(world::IObject* object)
{
    if (!object)
        return 0;

    if (world::object_detail::LayoutAccess::objectTemplate(object)->getClassID()
            == world::CID_SoldierTemplate)
        return object;                                    

    world::IPlayerControlObject* pco = findPlayerControlObject(object);
    if (pco && pco->getOwnCameras()->empty() && pco->isChildSoldierActive())
        return pco->getOccupingObject();
    return 0;
}

 
 
 
 
 
bool GhostManager::writeControlObjectState(io::BitStream* stream)
/* RECON: different 33:16454 */ {
    if (m_actionBufferEntries == -1)
        return false;                                     

     
    {
        const unsigned int bucket = m_controlObjectNetworkableId % m_ghostables.m_maxSize;
        if (!m_ghostables.exists(m_controlObjectNetworkableId, bucket))
        {
            return false;
        }
    }

     
    stream->m_byte38 = true;
    if (stream->m_readWriteSwitch == 1)
        stream->m_positionCache = stream->m_readBitPos;
    else
        stream->m_positionCache = stream->m_bitPos;
    stream->m_rwSwitchCache = stream->m_readWriteSwitch;
    stream->m_lengthCache   = stream->m_highWaterBits;

     
    io::BSPosition outerMark;
    if (stream->m_readWriteSwitch == 1)
    {
        outerMark.m_readWriteSwitch = 1;
        outerMark.m_position        = stream->m_readBitPos;
    }
    else
    {
        outerMark.m_readWriteSwitch = stream->m_readWriteSwitch;
        outerMark.m_position        = stream->m_bitPos;
    }
    stream->skipBits(12);
    const unsigned int payloadStart =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;

     
    if (m_actionBufferEntries < 0)
    {
        const unsigned int one = 1;
        stream->writeBits(&one, 1);
        const unsigned int magnitude = static_cast<unsigned int>(-m_actionBufferEntries);
        stream->writeBits(&magnitude, 31);
    }
    else
    {
        const unsigned int zero = 0;
        stream->writeBits(&zero, 1);
        const unsigned int magnitude = static_cast<unsigned int>(m_actionBufferEntries);
        stream->writeBits(&magnitude, 31);
    }

    io::NetworkableDescriptor* const controlDescriptor =
        io::networkManager->getDescriptor(m_controlObjectNetworkableId);
    if (!controlDescriptor)
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 979)
            << "Control object not found";
         
    }

     
    stream->resetCompressionVector();
    if (controlDescriptor->properties[0].networkables[0]->m_networkableObject)
    {
        stream->writeBits(&m_compressionVector.x, 32);    
        stream->writeBits(&m_compressionVector.y, 32);
        stream->writeBits(&m_compressionVector.z, 32);
        stream->setCompressionVector(m_compressionVector);
    }

    const unsigned short controlNetId = m_controlObjectNetworkableId;
    stream->writeBits(&controlNetId, 16);

     
    const bool hasParachuteSoldier = m_parachuteSoldierNetId != 0;
    {
        const unsigned int flag = hasParachuteSoldier ? 1u : 0u;
        stream->writeBits(&flag, 1);
    }
    if (hasParachuteSoldier)
    {
        const unsigned short soldierNetId = m_parachuteSoldierNetId;
        stream->writeBits(&soldierNetId, 16);
    }

     
    world::IObject* object = io::networkManager->getObject(m_controlObjectNetworkableId);
    world::IObject* const soldier = getSoldier(object);
    {
        const unsigned int flag = soldier ? 1u : 0u;
        stream->writeBits(&flag, 1);
    }
    if (soldier)
    {
        object = soldier;                                 

         
         
        world::ISoldier* const soldierInterface = static_cast<world::ISoldier*>(
            soldier->queryInterface(world::IID_ISoldier));
        world::IObject* const kit =
            reinterpret_cast<world::IObject*>(soldierInterface->getKit());
        if (kit)
        {
            const unsigned int flag = 1;
            stream->writeBits(&flag, 1);
            const unsigned short kitNetId = kit->getNetworkable()->m_networkableId;
            stream->writeBits(&kitNetId, 16);
        }
        else
        {
            const unsigned int flag = 0;
            stream->writeBits(&flag, 1);
        }
    }

     
    if (m_baseLineIndex != -1 && m_deltasUntilBaseLine > 0)
    {
        const unsigned int flag = 1;
        stream->writeBits(&flag, 1);
        const unsigned int ackedSlot = static_cast<unsigned int>(m_baseLineIndex);
        stream->writeBits(&ackedSlot, 3);

        io::BaseLineData& baseLine = *reinterpret_cast<io::BaseLineData*>(
            m_baseLineData + 1026 * m_baseLineIndex);

        bool failed = !io::networkManager->getNetUpdateDelta(
            *stream, io::networkManager->getDescriptor(m_controlObjectNetworkableId),
            baseLine, 0, io::StatePrecisionFull, false, true);    
        if (!failed && hasParachuteSoldier)
        {
            failed = !io::networkManager->getNetUpdateDelta(
                *stream, io::networkManager->getDescriptor(m_parachuteSoldierNetId),
                baseLine, 0, io::StatePrecisionFull, false, false);    
        }
        if (failed)
        {
             
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
            stream->m_byte38        = false;
            stream->m_errorCode     = 0;
            stream->m_error         = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            stream->resetCompressionVector();
            return false;
        }

        --m_deltasUntilBaseLine;
    }
    else
    {
        const unsigned int flag = 0;
        stream->writeBits(&flag, 1);

        const int slot = (m_currentBaseLineSlot + 1) % 8;    
        io::BaseLineData& baseLine = *reinterpret_cast<io::BaseLineData*>(
            m_baseLineData + 1026 * slot);

         
        if (!io::networkManager->getBaseLine(
                baseLine, io::networkManager->getDescriptor(m_controlObjectNetworkableId), true))
        {
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
            stream->m_byte38        = false;
            stream->m_errorCode     = 0;
            stream->m_error         = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1045)
                << "Failed to get baseLine";
             
            stream->resetCompressionVector();
            return false;
        }
        if (hasParachuteSoldier
            && !io::networkManager->getBaseLine(
                   baseLine, io::networkManager->getDescriptor(m_parachuteSoldierNetId), false))
        {
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
            stream->m_byte38        = false;
            stream->m_errorCode     = 0;
            stream->m_error         = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1055)
                << "Failed to get baseLine";
            stream->resetCompressionVector();
            return false;
        }

        const unsigned int newSlot = static_cast<unsigned int>(slot);
        stream->writeBits(&newSlot, 3);

        bool failed = !io::networkManager->getNetUpdate(
            *stream, io::networkManager->getDescriptor(m_controlObjectNetworkableId),
            0, io::StatePrecisionFull, false);            
        if (!failed && hasParachuteSoldier)
        {
            failed = !io::networkManager->getNetUpdate(
                *stream, io::networkManager->getDescriptor(m_parachuteSoldierNetId),
                0, io::StatePrecisionFull, false);
        }
        if (failed)
        {
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
            stream->m_byte38        = false;
            stream->m_errorCode     = 0;
            stream->m_error         = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            stream->resetCompressionVector();
            return false;
        }

         
        m_currentBaseLineSlot    = slot;
        m_baseLineSlotThisPacket = slot;
        m_deltasUntilBaseLine    = m_numDeltasPerBaseLine;
    }

     
    io::BSPosition syncMark;
    if (stream->m_readWriteSwitch == 1)
    {
        syncMark.m_readWriteSwitch = 1;
        syncMark.m_position        = stream->m_readBitPos;
    }
    else
    {
        syncMark.m_readWriteSwitch = stream->m_readWriteSwitch;
        syncMark.m_position        = stream->m_bitPos;
    }
    stream->skipBits(10);

    const unsigned int syncStart =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
    m_player->getStateSync(stream, object);               
    const unsigned int syncEnd =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;

    const unsigned int syncBits = syncEnd - syncStart;
    {
        stream->setWritePosition(syncMark);
        stream->writeBits(&syncBits, 10);
    }
    if (stream->m_canResetWritePosition)
    {
        stream->m_canResetWritePosition = false;
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword24));
    }
    else
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
            << "Call to resetWritePosition without prior call to setPosition";
    }

     
    const unsigned int payloadEnd =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
    const unsigned int totalBits = payloadEnd - payloadStart;
    stream->setWritePosition(outerMark);
    if (totalBits > 0xFFF)
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1152)
            << "control object size is to big!!! " << totalBits;    
    }
    stream->writeBits(&totalBits, 12);
    if (stream->m_canResetWritePosition)
    {
        stream->m_canResetWritePosition = false;
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword24));
    }
    else
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
            << "Call to resetWritePosition without prior call to setPosition";
    }

     
    if (stream->m_error)
    {
        stream->m_errorCode = 0;
        stream->m_error     = false;
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
        stream->m_byte38        = false;
        stream->m_errorCode     = 0;
        stream->m_error         = false;
        stream->m_highWaterBits = stream->m_lengthCache;
        stream->resetCompressionVector();
        return false;
    }

    stream->m_byte38 = false;
    return true;
}

 
 
 
 
 
bool GhostManager::readControlObjectState(io::BitStream* stream)
/* RECON: different 33:58066 */ {
    unsigned int size = 0;
    stream->readBits(&size, 12);                          

    unsigned int startPos;
    int startMode;
    if (stream->m_readWriteSwitch == 1)
    {
        startPos  = stream->m_readBitPos;
        startMode = 1;
    }
    else
    {
        startPos  = stream->m_bitPos;
        startMode = stream->m_readWriteSwitch;
    }

     
    int actionBufferEntries;
    {
        unsigned int negative = 0;
        stream->readBits(&negative, 1);
        unsigned int magnitude = 0;
        stream->readBits(&magnitude, 31);
        actionBufferEntries = (negative == 1) ? -static_cast<int>(magnitude)
                                              : static_cast<int>(magnitude);
    }

     
    stream->resetCompressionVector();
    Vec3 compression;
    std::memset(&compression, 0, sizeof(compression));
    stream->readBits(&compression.x, 32);
    stream->readBits(&compression.y, 32);
    stream->readBits(&compression.z, 32);
    stream->setCompressionVector(compression);

    unsigned short controlNetId = 0;
    stream->readBits(&controlNetId, 16);

    unsigned int hasParachuteSoldier = 0;
    stream->readBits(&hasParachuteSoldier, 1);
    unsigned short parachuteNetId = 0;
    if (hasParachuteSoldier == 1)
        stream->readBits(&parachuteNetId, 16);

    world::IObject* const object = io::networkManager->getObject(controlNetId);

    unsigned int isSoldier = 0;
    stream->readBits(&isSoldier, 1);

    unsigned short kitNetId = 0;
    world::IObject* const soldier = getSoldier(object);
    world::IObject* target = object;                      
    if (isSoldier == 1)
    {
        target = soldier;                                 
        unsigned int hasKit = 0;
        stream->readBits(&hasKit, 1);
        if (hasKit == 1)
            stream->readBits(&kitNetId, 16);
    }

    if (stream->m_error)
    {
        stream->m_errorCode = 0;
        stream->m_error     = false;
        return false;
    }

    world::IObject* parachuteObject = 0;
    if (hasParachuteSoldier == 1)
        parachuteObject = io::networkManager->getObject(parachuteNetId);

     
    bool stateSyncReadable = true;
    if (isSoldier == 1)
    {
        world::IObject* kit = 0;
        if (soldier)
        {
            world::ISoldier* const soldierInterface = static_cast<world::ISoldier*>(
                soldier->queryInterface(world::IID_ISoldier));    
            kit = reinterpret_cast<world::IObject*>(soldierInterface->getKit());
        }
        if (!soldier || !kit || !kitNetId
            || kit->getNetworkable()->m_networkableId != kitNetId)
        {
            stateSyncReadable = false;
        }
    }

    if (object)
    {
         
        unsigned int isDelta = 0;
        stream->readBits(&isDelta, 1);
        if (isDelta != 1)
        {
             
            unsigned int slot = 0;
            stream->readBits(&slot, 3);
            if (stream->m_error)
            {
                stream->m_errorCode = 0;
                stream->m_error     = false;
                return false;
            }
            if (slot > 7)                                 
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1324)
                    << "Invalid server baseLineIndex";
            }

            io::networkManager->setNetUpdate(
                *stream, io::networkManager->getDescriptor(controlNetId),
                static_cast<float>(1000.0 * m_timeSeconds), true, io::StatePrecisionFull);
            if (parachuteObject)
            {
                io::networkManager->setNetUpdate(
                    *stream, io::networkManager->getDescriptor(parachuteNetId),
                    static_cast<float>(1000.0 * m_timeSeconds), true, io::StatePrecisionFull);
            }

            io::BaseLineData& baseLine = *reinterpret_cast<io::BaseLineData*>(
                m_baseLineData + 1026 * slot);
            if (!io::networkManager->getBaseLine(
                    baseLine, io::networkManager->getDescriptor(controlNetId), true))
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1335)
                    << "Failed to get baseLine";
                return false;                             
            }
            if (parachuteObject
                && !io::networkManager->getBaseLine(
                       baseLine, io::networkManager->getDescriptor(parachuteNetId), false))
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1343)
                    << "Failed to get baseLine";
                return false;
            }
        }
        else
        {
             
            unsigned int slot = 0;
            stream->readBits(&slot, 3);
            if (stream->m_error)
            {
                stream->m_errorCode = 0;
                stream->m_error     = false;
                return false;
            }

            io::BaseLineData& baseLine = *reinterpret_cast<io::BaseLineData*>(
                m_baseLineData + 1026 * slot);
            io::networkManager->setNetUpdateDelta(
                *stream, io::networkManager->getDescriptor(controlNetId), baseLine,
                static_cast<float>(1000.0 * m_timeSeconds), true, io::StatePrecisionFull, true);
            if (parachuteObject)
            {
                io::networkManager->setNetUpdateDelta(
                    *stream, io::networkManager->getDescriptor(parachuteNetId), baseLine,
                    static_cast<float>(1000.0 * m_timeSeconds), true, io::StatePrecisionFull,
                    false);
            }
        }

         
        unsigned int syncBits = 0;
        stream->readBits(&syncBits, 10);
        const unsigned int syncStart =
            (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;

        if (!stateSyncReadable)
        {
            stream->skipBits(syncBits);                   
        }
        else
        {
            if (!m_player->setStateSync(stream, target, 1000.0 * m_timeSeconds))
                return false;                             

            const unsigned int syncEnd =
                (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
            if (syncEnd - syncStart != syncBits)
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1363)
                    << "state bits differs read:" << (syncEnd - syncStart)
                    << " expected:" << syncBits;
            }
        }

        if (stream->m_error)
        {
            stream->m_errorCode = 0;
            stream->m_error     = false;
            return false;
        }
    }

     
    IGameClient* const gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (object && gameClient)
    {
         
         
        (void)WorldPref::getTickCount();
        if (!gameClient->handleControlObjectState(stream, controlNetId,
                                                  actionBufferEntries, m_tickCount, 0.033333335f))
            return false;
        (void)WorldPref::getTickCount();
    }

    const unsigned int endPos =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
    const unsigned int bitsRead = endPos - startPos;

    if (object && bitsRead != size)
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1406)
            << "Size differs bits read " << bitsRead << " indicated size " << size;
        return false;                                     
    }

     
    io::BSPosition endMark;
    endMark.m_readWriteSwitch = startMode;
    endMark.m_position        = startPos + size;
    stream->setPosition(endMark);
    return true;
}

 
 
std::vector<PrioInfo>* GhostManager::getGhostPrioVec()
/* RECON: different 33:48631 */ {
    PrioInfo empty;
    m_ghostPrioVec.resize(0, empty);

    updateActiveGhostVec();

    for (std::vector<GhostObject*>::iterator it = m_activeGhostVec.begin();
         it != m_activeGhostVec.end(); it++)
    {
        GhostObject* const ghost = *it;
        if (!ghost->m_isStaticGhost && ghost->m_ghostableState == 1)
        {

         
        int templateId = 0;
        io::INetworkableObject* const objEntry =
            ghost->m_descriptor->properties[0].networkables[0]->m_networkableObject;
        world::IObject* const object = objEntry ? objEntry->m_object : 0;
        if (object)
        {
            const world::IObjectTemplate* const templ =
                world::object_detail::LayoutAccess::objectTemplate(object);
            if (templ)
                templateId = static_cast<int>(templ->getId());    
        }

        PrioInfo info;
        info.m_templateId = templateId;
        info.m_priority   = ghost->m_priority;            
        m_ghostPrioVec.push_back(info);
        std::vector<PrioInfo>& prioHeap = m_ghostPrioVec;
        std::push_heap(prioHeap.begin(), prioHeap.end(), GhostPrioLessComp());
        }
    }

    return &m_ghostPrioVec;
}

 
 
void GhostManager::renderPriorities()
{
}

 
 
void GhostManager::debugShowActiveGhosts()
/* RECON: different 33:64052 */ {
    std::vector<PrioInfo>* const prio = getGhostPrioVec();

    for (std::vector<PrioInfo>::iterator it = prio->begin(); it != prio->end(); ++it)
    {
        world::IObjectTemplate* const templ =
            world::objectTemplateManager->getTemplate(
                static_cast<unsigned int>(it->m_templateId));     

        std::string name("(invalid template id)");
        std::string className("(unknown)");
        char position[16];
        char color[16];
        char shadowColor[16];
        char buf[256];
        (void)position;
        (void)color;
        (void)shadowColor;
        (void)buf;
        if (templ)
        {
            name = templ->getName();
            classManager->getClassName(templ->getClassID(), className);    

            const std::string::size_type dot = className.rfind('.');
            if (dot != std::string::npos)
                className.erase(0, dot + 1);              
        }
         
    }
}

 
 
 
void GhostManager::addGhostable(unsigned short netId)
/* RECON: different 33:18693 */ {
    const unsigned int bucket = netId % m_ghostables.m_maxSize;    
    if (!m_ghostables.exists(netId, bucket))                       
        m_ghostables.insert(netId, true, bucket);                  

    GhostObject* const ghost = findGhostObjectInHash(netId);
    if (ghost)
        ghost->m_ghostablePending = true;

    m_updateActiveGhostVec = true;

}

void GhostManager::removeGhostable(unsigned short netId)
{
    m_ghostables.remove(netId);           
     
    m_updateActiveGhostVec = true;        
}

 
 
std::vector<GhostManager::GhostSaveBufferEntry>*
GhostManager::allocGhostSaveBuffer(int entries)
{
    if (m_saveBufferPool.empty())                         
    {
        std::vector<GhostSaveBufferEntry>* const buffer = new std::vector<GhostSaveBufferEntry>(entries);
        buffer->resize(0);                                
        m_allSaveBuffers.push_back(buffer);               
        return buffer;
    }

    std::vector<GhostSaveBufferEntry>* const buffer = m_saveBufferPool.back();
    m_saveBufferPool.pop_back();
    return buffer;
}

void GhostManager::freeGhostSaveBuffer(std::vector<GhostManager::GhostSaveBufferEntry>* buffer)
{
    buffer->resize(0);                                    
    m_saveBufferPool.push_back(buffer);                   
}

 
 
 
 
 
unsigned int GhostManager::transmit(io::BitStream* stream, PacketStatus& status, unsigned int budget)
/* RECON: different 33:42575 */ {
    const unsigned int startLength    = stream->m_highWaterBits;    
    const unsigned int savedBitLimit  = stream->m_bitLimit;

    if (budget)                                           
    {
        unsigned int limit = budget + startLength;
        if (stream->m_bitLimit <= limit)
            limit = stream->m_bitLimit;
        stream->m_bitLimit = limit;
    }

     
     
    io::BSPosition mark;
    if (stream->m_readWriteSwitch == 1)
    {
        mark.m_readWriteSwitch = 1;
        mark.m_position        = stream->m_readBitPos;
        stream->m_positionCache = stream->m_readBitPos;
    }
    else
    {
        mark.m_readWriteSwitch = stream->m_readWriteSwitch;
        mark.m_position        = stream->m_bitPos;
        stream->m_positionCache = stream->m_bitPos;
    }
    stream->m_byte38       = true;
    stream->m_rwSwitchCache = stream->m_readWriteSwitch;
    stream->m_lengthCache   = stream->m_highWaterBits;

    if (!stream->skipBits(42))                            
    {
         
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
        stream->m_byte38            = false;
        stream->m_errorCode         = 0;
        stream->m_highWaterBits     = stream->m_lengthCache;
        stream->m_error             = false;
        if (budget)
            stream->m_bitLimit = savedBitLimit;
        const unsigned int zero = 0;
        stream->writeBits(&zero, 1);
        return 1;                                         
    }
    stream->m_byte38 = false;

    int remaining = m_capacity;                           
    m_ghostsThisPacket = 0;                               

     
     
     
     
    SaveListEntry entry;
    entry.m_buffer              = allocGhostSaveBuffer(m_capacity);
    entry.m_controlObjNetId     = 0xFFFF;
    entry.m_actionBufferEntries = 0;
    entry.m_baseLineIndex       = 0;

    bool hasControlState = false;
    m_baseLineSlotThisPacket = -1;

    if (m_updateControlObject && m_actionBufferEntries != -1)
    {
        stream->resetCompressionVector();
        hasControlState = writeControlObjectState(stream);
        if (hasControlState)
        {
            entry.m_controlObjNetId     = m_controlObjectNetworkableId;
            entry.m_actionBufferEntries = m_actionBufferEntries;
            entry.m_baseLineIndex       = m_baseLineSlotThisPacket;    
        }
        m_lastSentActionBufferEntries = m_actionBufferEntries;
        m_actionBufferEntries         = -1;
    }

     
     
    while (!m_resendQueue.empty())
    {
        const ResendQueueEntry lost = m_resendQueue.front();    
        m_resendQueue.pop_front();

        GhostObject replayed;                             
        replayed.m_ghostableState = lost.m_ghostableState;
        replayed.m_networkableId  = lost.m_networkableId;

        if (!sendData(*stream, static_cast<GhostAction>(3), &replayed, false, entry))
            break;                                        
    }

     
    while (!m_ghostPrioHeap.empty() && remaining > 0)
    {
        GhostObject* const ghost = m_ghostPrioHeap.front();         
        std::pop_heap(m_ghostPrioHeap.begin(), m_ghostPrioHeap.end(), GhostLessComp());
        m_ghostPrioHeap.pop_back();

        if (sendData(*stream, static_cast<GhostAction>(ghost->m_ghostableState), ghost,
                     false, entry))
        {
            ++ghost->m_byte51;
            ghost->m_accumulatedPriority = 0.0f;                    
        }
        else if ((stream->m_bitLimit - stream->m_highWaterBits) <= 0x17)
        {
            break;                                                  
        }
        --remaining;
    }

    if (hasControlState || m_ghostsThisPacket)
    {
         
        reinterpret_cast<unsigned int*>(&status)[7] |= 1u << getStreamManagerId();    

        m_saveList.push_back(entry);                      

         
        stream->setWritePosition(mark);
        const unsigned int one = 1;
        stream->writeBits(&one, 1);                                 
        stream->writeBits(&m_tickCount, 32);                        
        const unsigned int ghosts = static_cast<unsigned int>(m_ghostsThisPacket);
        stream->writeBits(&ghosts, 8);                              
        const unsigned int control = hasControlState ? 1u : 0u;
        stream->writeBits(&control, 1);

        if (stream->m_canResetWritePosition)
        {
            stream->m_canResetWritePosition = false;
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword24));
        }
        else
        {
             
            Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
                << "Call to resetWritePosition without prior call to setPosition";
        }
    }
    else
    {
         
        stream->setPosition(mark);
        stream->setBitSize(startLength);
        const unsigned int zero = 0;
        stream->writeBits(&zero, 1);
        freeGhostSaveBuffer(entry.m_buffer);
    }

    reinterpret_cast<unsigned int*>(&status)[6] = m_ghostsThisPacket;    

    removeOldGhosts(false);                               
    stream->resetCompressionVector();
    if (budget)
        stream->m_bitLimit = savedBitLimit;

    const unsigned int written = stream->m_highWaterBits - startLength;
    m_writeBits = written;                         
    return written;                                       
}

 
 
 
bool GhostManager::sendData(io::BitStream& stream, GhostAction action, GhostObject* ghost,
                            bool flag, SaveListEntry& entry)
/* RECON: different 33:37179 */ {
     
    world::IObject* const object = io::networkManager->getObject(ghost->m_networkableId);
    if (object && (object->getFlags() & 0x20))
        return true;

     
    stream.m_byte38 = true;
    if (stream.m_readWriteSwitch == 1)
    {
        stream.m_positionCache  = stream.m_readBitPos;
        stream.m_rwSwitchCache  = 1;                      
    }
    else
    {
        stream.m_positionCache  = stream.m_bitPos;
        stream.m_rwSwitchCache  = stream.m_readWriteSwitch;
    }
    stream.m_lengthCache = stream.m_highWaterBits;

    if (!writeData(stream, action, ghost, flag))
    {
        if (world::tv_missile_trace::armed() && action == 1)
            world::tv_missile_trace::log(object, "ghost_rejected",
                "connection=%d stream=%p packet_tick=%u priority=%.9g accumulated=%.9g "
                "bit_start=%u bit_limit=%u",
                m_connectionId, static_cast<void*>(&stream), m_tickCount,
                ghost->m_priority, ghost->m_accumulatedPriority,
                stream.m_positionCache, stream.m_bitLimit);
         
        stream.setPosition(*reinterpret_cast<io::BSPosition*>(&stream.m_dword3C));
        stream.m_byte38        = false;
        stream.m_errorCode     = 0;
        stream.m_error         = false;
        stream.m_highWaterBits = stream.m_lengthCache;
        return false;
    }
    stream.m_byte38 = false;

     
    GhostSaveBufferEntry saved;
    saved.m_action        = static_cast<int>(action);
    saved.m_ghostId       = ghost->m_ghostId;
    saved.m_networkableId = ghost->m_networkableId;
    for (int i = 0; i < 12; ++i)
        saved.m_state[i] = ghost->m_stateMask[i];
    entry.m_buffer->push_back(saved);

     
    for (int i = 0; i < 12; ++i)
        ghost->m_stateMask[i] = 0;

    ++m_ghostsThisPacket;                                 
    if (world::tv_missile_trace::armed() && action == 1)
        world::tv_missile_trace::log(object, "ghost_selected",
            "connection=%d stream=%p packet_tick=%u priority=%.9g accumulated=%.9g "
            "bit_start=%u bit_end=%u bit_limit=%u",
            m_connectionId, static_cast<void*>(&stream), m_tickCount,
            ghost->m_priority, ghost->m_accumulatedPriority,
            stream.m_positionCache, stream.getBitPosition(), stream.m_bitLimit);
    return true;
}

 
 
 
bool GhostManager::writeData(io::BitStream& stream, GhostAction action, GhostObject* ghost, bool flag)
/* RECON: different 33:57927 */ {
    if (!ghost)
        return false;                                     

    const unsigned int actionBits = static_cast<unsigned int>(action);
    stream.writeBits(&actionBits, 2);                     
    const unsigned short netId = ghost->m_networkableId;
    stream.writeBits(&netId, 16);                         

    if (action == 1)                                      
    {
        const unsigned int flagBit = flag ? 1u : 0u;
        stream.writeBits(&flagBit, 1);

         
        io::BSPosition mark;
        if (stream.m_readWriteSwitch == 1)
        {
            mark.m_readWriteSwitch = 1;
            mark.m_position        = stream.m_readBitPos;
        }
        else
        {
            mark.m_readWriteSwitch = stream.m_readWriteSwitch;
            mark.m_position        = stream.m_bitPos;
        }
        stream.skipBits(m_updateLengthBits);

        const unsigned int payloadStart =
            (stream.m_readWriteSwitch == 1) ? stream.m_readBitPos : stream.m_bitPos;

         
         
        if (!io::networkManager->getNetUpdate(stream, ghost->m_descriptor,
                                             reinterpret_cast<io::NetworkableStateMask*>(ghost->m_stateMask),
                                             io::StatePrecisionGhost, true))
            return false;                                 

        const unsigned int payloadEnd =
            (stream.m_readWriteSwitch == 1) ? stream.m_readBitPos : stream.m_bitPos;
        const unsigned int payloadBits = payloadEnd - payloadStart;

         
        stream.setWritePosition(mark);
        stream.writeBits(&payloadBits, m_updateLengthBits);

        if (stream.m_canResetWritePosition)
        {
            stream.m_canResetWritePosition = false;
            stream.setPosition(*reinterpret_cast<io::BSPosition*>(&stream.m_dword24));
        }
        else
        {
             
            Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
                << "Call to resetWritePosition without prior call to setPosition";
        }
    }

    if (stream.m_error)                                   
    {
        stream.m_errorCode = 0;
        stream.m_error     = false;
        return false;
    }
    return true;
}

 
 
 
 
void GhostManager::handlePacketStatus(PacketStatus& status, bool& delivered)
/* RECON: different 33:66032 */ {
    (void)status;                                         

    if (m_saveList.empty())
        return;

    SaveListEntry& front = m_saveList.front();

    if (delivered)
    {
         
        if (front.m_baseLineIndex != -1 &&
            front.m_controlObjNetId == m_controlObjectNetworkableId)
        {
            m_baseLineIndex = front.m_baseLineIndex;
        }
    }
    else
    {
         

         
        std::memset(m_networkableStateMasks, 0, sizeof(m_networkableStateMasks));

         
        {
            std::vector<GhostSaveBufferEntry>& buffer = *front.m_buffer;
            for (std::vector<GhostSaveBufferEntry>::iterator it = buffer.begin();
                 it != buffer.end(); ++it)
            {
                if (it->m_action == 1)
                {
                     
                    m_networkableStateMasks[it->m_ghostId] =
                        reinterpret_cast<io::NetworkableStateMask*>(it->m_state);
                }
                else if (it->m_action == 3)
                {
                     
                    ResendQueueEntry lost;
                    lost.m_ghostableState = 3;
                    lost.m_networkableId  = it->m_networkableId;
                    m_resendQueue.push_back(lost);
                }
            }
        }

         
        for (std::deque<SaveListEntry>::iterator later = m_saveList.begin() + 1;
             later != m_saveList.end(); ++later)
        {
            std::vector<GhostSaveBufferEntry>& buffer = *later->m_buffer;
            for (std::vector<GhostSaveBufferEntry>::iterator it = buffer.begin();
                 it != buffer.end(); ++it)
            {
                if (it->m_action != 1)
                    continue;
                io::NetworkableStateMask* const scratch = m_networkableStateMasks[it->m_ghostId];
                if (scratch)
                {
                    scratch->doOperation(*reinterpret_cast<io::NetworkableStateMask*>(it->m_state),
                                         static_cast<io::StateMaskOp>(2));      
                }
            }
        }

         
        for (int ghostId = 0; ghostId <= 1023; ++ghostId)
        {
            io::NetworkableStateMask* const scratch = m_networkableStateMasks[ghostId];
            if (!scratch)
                continue;
            GhostObject* const ghost = m_ghostObjects[ghostId];
            if (!ghost)
                continue;
            reinterpret_cast<io::NetworkableStateMask*>(ghost->m_stateMask)
                ->doOperation(*scratch, static_cast<io::StateMaskOp>(1));       
            ghost->m_priority = 10000.0f;                 
        }
    }

     
    freeGhostSaveBuffer(front.m_buffer);
    m_saveList.pop_front();
}

 
 
 
 
bool GhostManager::processReceivedPacket(io::BitStream* stream)
/* RECON: different 33:16474 */ {
#if !DEDICATED
    const unsigned int startPos = (stream->m_readWriteSwitch == 1)
                                ? stream->m_readBitPos : stream->m_bitPos;
#endif

    unsigned int present = 0;
    stream->readBits(&present, 1);
    if (present != 1)
        return true;                                      

#if DEDICATED
     
     
     
    return false;
#else
    unsigned int tick = 0;
    stream->readBits(&tick, 32);
    unsigned int count = 0;
    stream->readBits(&count, 8);                          
    unsigned int control = 0;
    stream->readBits(&control, 1);
    const bool hasControlState = (control == 1);

    bool failed = stream->m_error;                        
    if (!failed)
    {
        m_tickCount   = tick;                             
        m_timeSeconds = tick / 30.0;
        stream->resetCompressionVector();
        if (hasControlState)
        {
            readControlObjectState(stream);               
            failed = stream->m_error;
        }
    }

    if (!failed)
    {
        while (count)
        {
            --count;
            if (!readData(*stream))
            {
                 
                Debug(DEBUGTYPE_7, "Game/Common/GhostManager.cpp", 1658)
                    << "Failed to receive ghostmanager";
                m_error = 2;
                return false;
            }
        }

        stream->resetCompressionVector();
        const unsigned int endPos = (stream->m_readWriteSwitch == 1)
                                  ? stream->m_readBitPos : stream->m_bitPos;
        m_readBits = endPos - startPos;           
        return true;
    }

     
     
    stream->m_errorCode = 0;
    stream->m_error     = false;
    m_error = 2;
    return false;
#endif
}

 
 
 
 
 
 
bool GhostManager::readData(io::BitStream& stream)
/* RECON: different 33:64196 */ {
    unsigned int action = 0;
    stream.readBits(&action, 2);                          
    unsigned short netId = 0;
    stream.readBits(&netId, 16);

    if (action != 1)
    {
        if (action <= 1)
            return true;                                  

        if (action != 2)
        {
            if (action != 3)
                return true;                              

             
            io::NetworkableDescriptor* const desc = io::networkManager->getDescriptor(netId);
            if (!desc)
                return true;                              

            io::INetworkable* networkable = desc->properties[0].networkables[0];
            world::IObject* const object = io::networkManager->getObject(desc->descId);

             
            if (object && !(networkable->m_basePriority < 0.0f))    
            {
                io::INetworkableObject* const objEntry = networkable->m_networkableObject;
                bool disable = true;

                 
                if (objEntry && static_cast<short>(objEntry->m_ownerId) >= 0)
                {
                     
                     
                    const short playerId = static_cast<short>(objEntry->m_ownerId);
                    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
                    if (!player || !player->getIsRemote() || object->getParent())
                        disable = false;
                }
                else if (object->getParent())
                {
                    disable = false;
                }
                else
                {
                     
                    world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();
                    world::IObject* const vehicle = local ? local->getVehicle() : 0;
                    if (!vehicle || object == world::getRootParent(vehicle))
                        disable = false;
                }

                if (disable)
                    disableObject(object);
            }

            networkable = desc->properties[0].networkables[0];     
            networkable->setGhostActive(false);
            io::networkManager->removeActiveDescriptor(desc);
            return true;
        }

         
        m_error = 2;
        return false;
    }

     
    unsigned int flag = 0;
    stream.readBits(&flag, 1);
    bool ghostActive = (flag == 1);

    unsigned int bits = 0;
    stream.readBits(&bits, m_updateLengthBits);           
    if (stream.m_error)
    {
        stream.m_errorCode = 0;
        stream.m_error     = false;
        return false;                                     
    }

    io::NetworkableDescriptor* desc = io::networkManager->getDescriptor(netId);

     
    {
        io::INetworkable* const n = desc ? desc->properties[0].networkables[0] : 0;
        if (n && n->m_networkableObject)
        {
             
             
            const world::IObject* const info = n->m_networkableObject->m_object;
            if (info && (static_cast<unsigned char>(info->getFlags()) & 0x20))
                desc = 0;                                 
        }
    }

    if (!desc)
    {
         
        if (stream.skipBits(bits))
            return true;
        m_error = 2;                                      
        return false;
    }

    if (!desc->properties[0].networkables[0]->m_ghostActive)
    {
         
        world::IObject* const object = io::networkManager->getObject(netId);
        if (object)
            enableObject(object);
        desc->properties[0].networkables[0]->setGhostActive(true);
        io::networkManager->addActiveDescriptor(desc);
        ghostActive = true;                               
    }

    const unsigned int before =
        (stream.m_readWriteSwitch == 1) ? stream.m_readBitPos : stream.m_bitPos;

     
    const float timeMs = 1000.0f * static_cast<float>(m_timeSeconds);
    if (!io::networkManager->setNetUpdate(stream, desc, timeMs, ghostActive,
                                          io::StatePrecisionGhost))
        return false;                                     

    const unsigned int after =
        (stream.m_readWriteSwitch == 1) ? stream.m_readBitPos : stream.m_bitPos;

    if (after - before == bits)                           
        return true;

    m_error = 2;                                          
    return false;
}

 
 
void io::NetworkableStateMask::doOperation(const io::NetworkableStateMask& other, io::StateMaskOp op)
{
    switch (static_cast<int>(op))
    {
    case 3:
        m_opaque[0] &= other.m_opaque[0];
        m_opaque[1] &= other.m_opaque[1];
        m_opaque[2] &= other.m_opaque[2];
        m_opaque[3] &= other.m_opaque[3];
        m_opaque[4] &= other.m_opaque[4];
        m_opaque[5] &= other.m_opaque[5];
        m_opaque[6] &= other.m_opaque[6];
        m_opaque[7] &= other.m_opaque[7];
        m_opaque[8] &= other.m_opaque[8];
        m_opaque[9] &= other.m_opaque[9];
        m_opaque[10] &= other.m_opaque[10];
        m_opaque[11] &= other.m_opaque[11];
        break;
    case 2:
        m_opaque[0] &= ~other.m_opaque[0];
        m_opaque[1] &= ~other.m_opaque[1];
        m_opaque[2] &= ~other.m_opaque[2];
        m_opaque[3] &= ~other.m_opaque[3];
        m_opaque[4] &= ~other.m_opaque[4];
        m_opaque[5] &= ~other.m_opaque[5];
        m_opaque[6] &= ~other.m_opaque[6];
        m_opaque[7] &= ~other.m_opaque[7];
        m_opaque[8] &= ~other.m_opaque[8];
        m_opaque[9] &= ~other.m_opaque[9];
        m_opaque[10] &= ~other.m_opaque[10];
        m_opaque[11] &= ~other.m_opaque[11];
        break;
    case 0:
        m_opaque[0] = other.m_opaque[0];
        m_opaque[1] = other.m_opaque[1];
        m_opaque[2] = other.m_opaque[2];
        m_opaque[3] = other.m_opaque[3];
        m_opaque[4] = other.m_opaque[4];
        m_opaque[5] = other.m_opaque[5];
        m_opaque[6] = other.m_opaque[6];
        m_opaque[7] = other.m_opaque[7];
        m_opaque[8] = other.m_opaque[8];
        m_opaque[9] = other.m_opaque[9];
        m_opaque[10] = other.m_opaque[10];
        m_opaque[11] = other.m_opaque[11];
        break;
    case 1:
        m_opaque[0] |= other.m_opaque[0];
        m_opaque[1] |= other.m_opaque[1];
        m_opaque[2] |= other.m_opaque[2];
        m_opaque[3] |= other.m_opaque[3];
        m_opaque[4] |= other.m_opaque[4];
        m_opaque[5] |= other.m_opaque[5];
        m_opaque[6] |= other.m_opaque[6];
        m_opaque[7] |= other.m_opaque[7];
        m_opaque[8] |= other.m_opaque[8];
        m_opaque[9] |= other.m_opaque[9];
        m_opaque[10] |= other.m_opaque[10];
        m_opaque[11] |= other.m_opaque[11];
        break;
    }
}

 
 
 
 

bool io::NetworkManager::getNetUpdate(io::BitStream& stream, io::NetworkableDescriptor* descriptor,
                                      io::NetworkableStateMask* mask, int precision, bool ghostTier)
/* RECON: different 33:58561 */ {
    if (!descriptor)
        return false;

     
    unsigned int limit;
    unsigned int cursor;
    if (stream.m_readWriteSwitch == 1)
    {
        limit  = stream.m_highWaterBits;                  
        cursor = stream.m_readBitPos;
    }
    else
    {
        limit = stream.m_bitLimit;                        
        if (!limit)
            limit = 8 * stream.getSizeBytes();
        cursor = stream.m_bitPos;
    }
    if (static_cast<unsigned int>(descriptor->minimumBitSize) > limit - cursor)
    {
        ++m_dword6C;                                      
        return false;
    }

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    const PropIter end = descriptor->properties.end();

    if (mask)
    {
        if (ghostTier)
        {
             
            PropIter it = descriptor->properties.begin();
            int slot = 0;
            if (it != end)
            {
                for (;;)
                {
                    UniqueNetProperty& property = *it;
                    if (property.networkables.empty())    
                        return false;
                    INetworkable* const networkable = property.networkables[0];
                    if (networkable)                      
                    {
                        const unsigned int ghostMask = networkable->getGhostStateMask();
                        const bool walkOk = networkable->getNetUpdate(stream, 0,
                                mask->m_opaque[slot] & ghostMask, precision);
                        if (!walkOk)
                        {
                            ++m_ghostNetworkableUpdatesMissing;
                            return false;
                        }
                    }
                    ++it;
                    ++slot;
                    if (it == end || slot > 11)           
                        return true;
                }
            }
        }
        else
        {
             
            PropIter it = descriptor->properties.begin();
            int slot = 0;
            if (it != end)
            {
                for (;;)
                {
                    UniqueNetProperty& property = *it;
                    if (property.networkables.empty())
                        return false;
                    INetworkable* const networkable = property.networkables[0];
                    if (networkable)
                    {
                        const bool walkOk = networkable->getNetUpdate(stream, 0,
                               mask->m_opaque[slot], io::StatePrecisionFull);
                        if (!walkOk)
                        {
                            ++m_ghostNetworkableUpdatesMissing;
                            return false;
                        }
                    }
                    ++it;
                    ++slot;
                    if (it == end || slot > 11)
                        return true;
                }
            }
        }
    }
    else if (ghostTier)
    {
         
        PropIter it = descriptor->properties.begin();
        if (it != end)
        {
            for (;;)
            {
                UniqueNetProperty& property = *it;
                if (property.networkables.empty())
                    return false;
                INetworkable* const networkable = property.networkables[0];
                if (networkable)
                {
                    const unsigned int ghostMask = networkable->getGhostStateMask();
                    const bool walkOk = networkable->getNetUpdate(stream, 0, ghostMask, precision);
                    if (!walkOk)
                    {
                        ++m_ghostNetworkableUpdatesMissing;
                        return false;
                    }
                }
                ++it;
                if (it == end)                            
                    return true;
            }
        }
    }
    else
    {
         
        PropIter it = descriptor->properties.begin();
        if (it != end)
        {
            for (;;)
            {
                UniqueNetProperty& property = *it;
                if (property.networkables.empty())
                    return false;
                INetworkable* const networkable = property.networkables[0];
                if (networkable)
                {
                    const bool walkOk = networkable->getNetUpdate(stream, 0,
                           0xFFFFFFFFu, io::StatePrecisionFull);
                    if (!walkOk)
                    {
                        ++m_ghostNetworkableUpdatesMissing;
                        return false;
                    }
                }
                ++it;
                if (it == end)
                    return true;
            }
        }
    }

    return true;                                          
}

 
 
 
bool io::NetworkManager::setNetUpdate(io::BitStream& stream, io::NetworkableDescriptor* descriptor,
                                      float timeMs, bool ghostActive, int precision)
/* RECON: different 33:16787 */ {
    if (!descriptor)
        return false;

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    for (PropIter it = descriptor->properties.begin();
         it != descriptor->properties.end(); ++it)
    {
        io::BSPosition mark;
        if (stream.m_readWriteSwitch == 1)
            mark.set(stream.m_readBitPos, 1);
        else
            mark.set(stream.m_bitPos, stream.m_readWriteSwitch);

        for (std::vector<INetworkable*>::iterator n = it->networkables.begin();
             n != it->networkables.end(); ++n)
        {
            stream.setPosition(mark);                     
            (*n)->setNetUpdate(stream, timeMs, ghostActive, 0, precision);    
        }
    }
    return true;
}

 
 
bool io::NetworkManager::getBaseLine(io::BaseLineData& baseLine,
                                     io::NetworkableDescriptor* descriptor,
                                     bool resetBaseLineCursor)
/* RECON: different 33:63854 */ {
    if (!descriptor)
        return false;

    if (resetBaseLineCursor)
        baseLine.m_cursor = 0;

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    for (PropIter it = descriptor->properties.begin();
         it != descriptor->properties.end(); ++it)
    {
        UniqueNetProperty& property = *it;
        if (property.networkables.empty())
            return false;
        INetworkable* const networkable = property.networkables[0];
        if (networkable && !networkable->getBaseLine(baseLine))    
            return false;
    }
    return true;
}

 
 
 
bool io::NetworkManager::getNetUpdateDelta(io::BitStream& stream,
                                           io::NetworkableDescriptor* descriptor,
                                           io::BaseLineData& baseLine,
                                           io::NetworkableStateMask* mask, int precision,
                                           bool ghostTier, bool resetBaseLineCursor)
/* RECON: different 33:67100 */ {
    if (!descriptor)
        return false;

     
    unsigned int remaining;
    if (stream.m_readWriteSwitch == 1)
    {
        remaining = stream.m_highWaterBits - stream.m_readBitPos;
    }
    else if (stream.m_bitLimit)
    {
        remaining = stream.m_bitLimit - stream.m_bitPos;  
    }
    else
    {
        remaining = 8 * stream.getSizeBytes() - stream.m_bitPos;
    }
    if (static_cast<unsigned int>(descriptor->minimumBitSize) > remaining)
        return false;                                     

    if (resetBaseLineCursor)
        baseLine.m_cursor = 0;                            

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    const PropIter end = descriptor->properties.end();

    if (mask)
    {
        if (ghostTier)
        {
            PropIter it = descriptor->properties.begin();
            int slot = 0;
            if (it != end)
            {
                for (;;)
                {
                    UniqueNetProperty& property = *it;
                    if (property.networkables.empty())
                        return false;
                    INetworkable* const networkable = property.networkables[0];
                    if (networkable)
                    {
                        const unsigned int ghostMask = networkable->getGhostStateMask();
                        const bool walkOk = networkable->getNetUpdate(stream, &baseLine,
                                mask->m_opaque[slot] & ghostMask, precision);
                        if (!walkOk)
                        {
                            ++m_ghostNetworkableUpdatesMissing;
                            return false;
                        }
                    }
                    ++it;
                    ++slot;                               
                    if (it == end)
                        return true;
                }
            }
        }
        else
        {
            PropIter it = descriptor->properties.begin();
            int slot = 0;
            if (it != end)
            {
                for (;;)
                {
                    UniqueNetProperty& property = *it;
                    if (property.networkables.empty())
                        return false;
                    INetworkable* const networkable = property.networkables[0];
                    if (networkable)
                    {
                        const bool walkOk = networkable->getNetUpdate(stream, &baseLine,
                               mask->m_opaque[slot], io::StatePrecisionFull);
                        if (!walkOk)
                        {
                            ++m_ghostNetworkableUpdatesMissing;
                            return false;
                        }
                    }
                    ++it;
                    ++slot;
                    if (it == end)
                        return true;
                }
            }
        }
    }
    else if (ghostTier)
    {
        PropIter it = descriptor->properties.begin();
        if (it != end)
        {
            for (;;)
            {
                UniqueNetProperty& property = *it;
                if (property.networkables.empty())
                    return false;
                INetworkable* const networkable = property.networkables[0];
                if (networkable)
                {
                    const unsigned int ghostMask = networkable->getGhostStateMask();
                    const bool walkOk = networkable->getNetUpdate(stream, &baseLine,
                                                                  ghostMask, precision);
                    if (!walkOk)
                    {
                        ++m_ghostNetworkableUpdatesMissing;
                        return false;
                    }
                }
                ++it;
                if (it == end)
                    return true;
            }
        }
    }
    else
    {
        PropIter it = descriptor->properties.begin();
        if (it != end)
        {
            for (;;)
            {
                UniqueNetProperty& property = *it;
                if (property.networkables.empty())
                    return false;
                INetworkable* const networkable = property.networkables[0];
                if (networkable)
                {
                    const bool walkOk = networkable->getNetUpdate(stream, &baseLine,
                           0xFFFFFFFFu, io::StatePrecisionFull);
                    if (!walkOk)
                    {
                        ++m_ghostNetworkableUpdatesMissing;
                        return false;
                    }
                }
                ++it;
                if (it == end)
                    return true;
            }
        }
    }

    return true;
}

 
 
 
 
bool io::NetworkManager::setNetUpdateDelta(io::BitStream& stream,
                                           io::NetworkableDescriptor* descriptor,
                                           io::BaseLineData& baseLine, float timeMs,
                                           bool ghostActive, int precision,
                                           bool resetBaseLineCursor)
/* RECON: different 33:41879 */ {
    if (!descriptor)
        return false;

    if (resetBaseLineCursor)
        baseLine.m_cursor = 0;

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    for (PropIter it = descriptor->properties.begin();
         it != descriptor->properties.end(); ++it)
    {
        io::BSPosition mark;
        if (stream.m_readWriteSwitch == 1)
            mark.set(stream.m_readBitPos, 1);
        else
            mark.set(stream.m_bitPos, stream.m_readWriteSwitch);

        for (std::vector<INetworkable*>::iterator n = it->networkables.begin();
             n != it->networkables.end(); ++n)
        {
            stream.setPosition(mark);                     
            (*n)->setNetUpdate(stream, timeMs, ghostActive, &baseLine, precision);    
        }
    }
    return true;
}

 
 
 
 
void GhostManager::addRef() { ++m_refCount; }                     
int  GhostManager::getRef() { return m_refCount; }

int GhostManager::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;
    if (count == 0)
    {
        delete this;
    }
    return count;
}

void* GhostManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<GhostManager*>(this);
    if (iid == IID_IStreamManager)
        return const_cast<GhostManager*>(this);
    return 0;
}

 
 
 
void GhostManager::setConnectionId(int id) { m_connectionId = id; }       
int  GhostManager::getConnectionId()       { return m_connectionId; }     
int  GhostManager::getError()              { return m_error; }            

 
 
void GhostManager::setPlayer(world::IPlayer* player)
{
    m_player = player;                                    
}

 
 
 
void GhostManager::handleEvent(EventCategory, unsigned int, EventNode*, void*)
{
}

}  
}  
/* RECON: missing 33:28713 std::__copy */
/* RECON: missing 33:29144 dice::hfe::Hash::exists */
/* RECON: missing 33:44644 std::__copy */
/* RECON: missing 33:55413 std::__uninitialized_copy_aux */
/* RECON: missing 33:67793 std::__uninitialized_copy_aux */
