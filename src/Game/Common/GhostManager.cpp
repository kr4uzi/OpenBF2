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


void GhostManager::updateStateMasks(  // [CHOSEN, not recovered] position in file chosen by register state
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


GhostManager::~GhostManager()
{
    reset();

    delete[] m_baseLineData;


    m_ghostPrioHeap.resize(0);

    while (!m_allSaveBuffers.empty())
    {
        BF_ASSERT(m_allSaveBuffers.front()); // [CHOSEN, not recovered] removed diagnostic, text guessed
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

 
 
unsigned short GhostManager::assignGhostId()
/* RECON: different 33:24581 */ {
    unsigned short id;

    if (!m_ghostIdPoolSeeded)
    {
        m_ghostIdPoolSeeded = true;
        for (id = 0; id <= 0x3FE; ++id)
            m_ghostIdPool.push_back(id);
    }

    if (m_ghostIdPool.empty())
    {
        updateActiveGhostVec();
        GhostObject** it = &*m_activeGhostVec.begin();
        GhostObject** const end = &*m_activeGhostVec.end();
        for (; it != end; ++it)
        {
            BF_ASSERT(*it != 0);
        }
        Debug(DEBUGTYPE_7, "Game/Common/GhostManager.cpp", 245).getStream()
            << "Out of ghost ids, max:" << 1023;
         
    }

    id = m_ghostIdPool.front();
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


void GhostManager::addGhostObjectToHash(unsigned short netId, GhostObject* ghost)
/* RECON: different 33:26999 */ {
    const unsigned int bucket = netId % m_ghostHash.m_maxSize;
    if (!m_ghostHash.exists(netId, bucket))
        m_ghostHash.insert(netId, ghost, bucket);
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

 
 
 
 
void GhostManager::ghostObject(io::NetworkableDescriptor* descriptor, float priority, bool keepHigher)
{
     
     
    const unsigned short netId = descriptor->properties[0].networkables[0]->m_networkableId;

    if (priority >= 10000.0f)                             
        priority = 10000.0f;                              

    GhostObject* const existing = findGhostObjectInHash(netId);
    if (existing)
    {
        if (descriptor != existing->m_descriptor)
        {
            Debug(DEBUGTYPE_8, "Game/Common/GhostManager.cpp", 426).getStream()
                << "Replacing descriptor for ghost (Removal of a ghost and adding a new with the "
                   "same id during the same update may trigger this): " << netId;
            existing->m_descriptor = descriptor;
            existing->setAllStateChanges();
        }

        existing->m_ghostableState = 1;                   

        if (priority < 0.0f)                              
        {
            existing->setAllStateChanges();
        }

         
        if (keepHigher && existing->m_priority < 10000.0f)
        {
            existing->m_priority = existing->m_priority > priority ? existing->m_priority : priority;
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
    ghost->m_networkableId  = netId;
    ghost->m_ghostableState = 1;
    ghost->m_priority       = 10000.0f;
    ghost->m_accumulatedPriority = 0.0f;
    ghost->m_descriptor     = descriptor;
    ghost->setAllStateChanges();
    ghost->m_isStaticGhost  = (priority < 0.0f);
    ghost->m_ghostablePending = true;

     
    if (descriptor->properties[0].networkables[0]->m_networkableObject)
    {
        if (!m_ghostables.exists(netId))                                   
        {
            io::INetworkableInfo* const info =
                descriptor->properties[0].networkables[0]->m_networkableInfo;
            if (!info || !info->getForceNetworkableId())                   
                ghost->m_ghostablePending = false;
        }
    }

    if (m_ghostObjects[ghost->m_ghostId])                 
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 477)
            << "GhostId already assigned " << static_cast<int>(ghost->m_ghostId);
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

 
 
 
 
 
std::string formatString(const char* format, ...);

static inline void resetWritePosition(io::BitStream* stream)  // [CHOSEN, not recovered] file-local helper, form guessed
/* RECON: unverified */ {
    if (!stream->m_canResetWritePosition)
    {
        Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341).getStream()
            << formatString("Call to resetWritePosition without prior call to setPosition");
    }
    else
    {
        stream->m_canResetWritePosition = false;
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword24));
    }
}

static inline bool getBaseLineOf(io::NetworkManager* manager, io::BaseLineData& baseLine,  // [CHOSEN, not recovered] file-local helper, name chosen
                                 unsigned short netId, bool first)
/* RECON: unverified */ {
    return manager->getBaseLine(baseLine, manager->getDescriptor(netId), first);
}

static inline bool getNetUpdateOf(io::NetworkManager* manager, io::BitStream& stream,  // [CHOSEN, not recovered] file-local helper, name chosen
                                  unsigned short netId, int precision)
/* RECON: unverified */ {
    return manager->getNetUpdate(stream, manager->getDescriptor(netId), 0, precision, false);
}

static inline bool getNetUpdateDeltaOf(io::NetworkManager* manager, io::BitStream& stream,  // [CHOSEN, not recovered] file-local helper, name chosen
                                       unsigned short netId, io::BaseLineData& baseLine,
                                       int precision, bool first)
/* RECON: unverified */ {
    return manager->getNetUpdateDelta(stream, manager->getDescriptor(netId), baseLine, 0,
                                      precision, false, first);
}

bool GhostManager::writeControlObjectState(io::BitStream* stream)
/* RECON: different 33:16454 */ {
    if (m_actionBufferEntries == -1)
        return false;                                     

     
    if (m_ghostables.exists(m_controlObjectNetworkableId) != true)
        return false;

     
    stream->m_byte38 = true;
    io::BSPosition& savedPosition =
        *reinterpret_cast<io::BSPosition*>(&stream->m_dword3C);
    if (stream->m_readWriteSwitch == 1)
    {
        savedPosition.m_position = stream->m_readBitPos;
        savedPosition.m_readWriteSwitch = stream->m_readWriteSwitch;
    }
    else
    {
        savedPosition.m_position = stream->m_bitPos;
        savedPosition.m_readWriteSwitch = stream->m_readWriteSwitch;
    }
    stream->m_lengthCache = stream->m_highWaterBits;

     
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

     
    stream->writeSigned(m_actionBufferEntries);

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

    stream->writeUnsigned(m_controlObjectNetworkableId, 16);

     
    const bool hasParachuteSoldier = m_parachuteSoldierNetId != 0;
    stream->writeBool(hasParachuteSoldier);
    if (hasParachuteSoldier)
        stream->writeUnsigned(m_parachuteSoldierNetId, 16);

     
    world::IObject* object = io::networkManager->getObject(m_controlObjectNetworkableId);
    world::IObject* const soldier = getSoldier(object);
    stream->writeBool(soldier != 0);
    if (soldier)
    {
        object = soldier;                                 

         
         
        world::ISoldier* const soldierInterface = static_cast<world::ISoldier*>(
            soldier->queryInterface(world::IID_ISoldier));
        world::IObject* const kit =
            reinterpret_cast<world::IObject*>(soldierInterface->getKit());
        if (kit)
        {
            stream->writeUnsigned(1, 1);
            stream->writeUnsigned(kit->getNetworkable()->m_networkableId, 16);
        }
        else
        {
            stream->writeUnsigned(0, 1);
        }
    }

     
    if (m_baseLineIndex == -1 || m_deltasUntilBaseLine <= 0)
    {
        stream->writeUnsigned(0, 1);

        const int slot = (m_currentBaseLineSlot + 1) % 8;

        if (!getBaseLineOf(io::networkManager,
                           reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot],
                           m_controlObjectNetworkableId, true))
        {
            stream->setPosition(savedPosition);
            stream->m_byte38 = false;
            stream->m_errorCode = 0;
            stream->m_error = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1045)
                << "Failed to get baseLine";
            stream->resetCompressionVector();
            return false;
        }
        if (hasParachuteSoldier
            && !getBaseLineOf(io::networkManager,
                              reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot],
                              m_parachuteSoldierNetId, false))
        {
            stream->setPosition(savedPosition);
            stream->m_byte38 = false;
            stream->m_errorCode = 0;
            stream->m_error = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1055)
                << "Failed to get baseLine";
            stream->resetCompressionVector();
            return false;
        }

        stream->writeUnsigned(slot, 3);

        io::BSPosition updateMark;  // [CHOSEN, not recovered] unused position snapshot
        if (stream->m_readWriteSwitch == 1)
        {
            updateMark.m_readWriteSwitch = 1;
            updateMark.m_position = stream->m_readBitPos;
        }
        else
        {
            updateMark.m_readWriteSwitch = stream->m_readWriteSwitch;
            updateMark.m_position = stream->m_bitPos;
        }

        const int precision = io::StatePrecisionFull;  // [CHOSEN, not recovered] local precision copy guessed
        if (!getNetUpdateOf(io::networkManager, *stream, m_controlObjectNetworkableId, precision)
            || (hasParachuteSoldier
                && !getNetUpdateOf(io::networkManager, *stream, m_parachuteSoldierNetId,
                                   precision)))
        {
            stream->setPosition(savedPosition);
            stream->m_byte38 = false;
            stream->m_errorCode = 0;
            stream->m_error = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            stream->resetCompressionVector();
            return false;
        }

        m_currentBaseLineSlot = slot;
        m_baseLineSlotThisPacket = slot;
        m_deltasUntilBaseLine = m_numDeltasPerBaseLine;
    }
    else
    {
        stream->writeUnsigned(1, 1);
        stream->writeUnsigned(m_baseLineIndex, 3);

        io::BSPosition deltaMark;  // [CHOSEN, not recovered] unused position snapshot
        if (stream->m_readWriteSwitch == 1)
        {
            deltaMark.m_readWriteSwitch = 1;
            deltaMark.m_position = stream->m_readBitPos;
        }
        else
        {
            deltaMark.m_readWriteSwitch = stream->m_readWriteSwitch;
            deltaMark.m_position = stream->m_bitPos;
        }

        const int precision = io::StatePrecisionFull;  // [CHOSEN, not recovered] local precision copy guessed
        if (!getNetUpdateDeltaOf(io::networkManager, *stream, m_controlObjectNetworkableId,
                                 reinterpret_cast<io::BaseLineData*>(m_baseLineData)[m_baseLineIndex],
                                 precision, true)
            || (hasParachuteSoldier
                && !getNetUpdateDeltaOf(io::networkManager, *stream, m_parachuteSoldierNetId,
                                        reinterpret_cast<io::BaseLineData*>(m_baseLineData)[m_baseLineIndex],
                                        precision, false)))
        {
            stream->setPosition(savedPosition);
            stream->m_byte38 = false;
            stream->m_errorCode = 0;
            stream->m_error = false;
            stream->m_highWaterBits = stream->m_lengthCache;
            stream->resetCompressionVector();
            return false;
        }

        --m_deltasUntilBaseLine;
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
    stream->setWritePosition(syncMark);
    stream->writeUnsigned(syncBits, 10);
    resetWritePosition(stream);

     
    const unsigned int payloadEnd =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
    const unsigned int totalBits = payloadEnd - payloadStart;
    stream->setWritePosition(outerMark);
    if (totalBits > 0xFFF)
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1152)
            << "control object size is to big!!! " << totalBits;    
    }
    stream->writeUnsigned(totalBits, 12);
    resetWritePosition(stream);

     
    if (stream->m_error)
    {
        stream->m_errorCode = 0;
        stream->m_error     = false;
        stream->setPosition(savedPosition);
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
{
    const unsigned int startLength    = stream->m_highWaterBits;    
    const unsigned int savedBitLimit  = stream->m_bitLimit;

    if (budget)                                           
    {
        unsigned int limit = startLength + budget;
        if (stream->m_bitLimit <= limit)
            limit = stream->m_bitLimit;
        stream->m_bitLimit = limit;
    }

     
     
    io::BSPosition mark;
    if (stream->m_readWriteSwitch == 1)
    {
        mark.m_position        = stream->m_readBitPos;
        mark.m_readWriteSwitch = 1;
    }
    else
    {
        mark.m_position        = stream->m_bitPos;
        mark.m_readWriteSwitch = stream->m_readWriteSwitch;
    }

    stream->m_byte38 = true;
    io::BSPosition& savedPosition =
        *reinterpret_cast<io::BSPosition*>(&stream->m_dword3C);
    if (stream->m_readWriteSwitch == 1)
    {
        savedPosition.m_position        = stream->m_readBitPos;
        savedPosition.m_readWriteSwitch = stream->m_readWriteSwitch;
    }
    else
    {
        savedPosition.m_position        = stream->m_bitPos;
        savedPosition.m_readWriteSwitch = stream->m_readWriteSwitch;
    }
    stream->m_lengthCache = stream->m_highWaterBits;

    if (!stream->skipBits(42))
    {

        stream->setPosition(savedPosition);
        const unsigned int previousLength = stream->m_lengthCache;
        stream->m_byte38            = false;
        stream->m_errorCode         = 0;
        stream->m_highWaterBits     = previousLength;
        stream->m_error             = false;
        if (budget)
            stream->m_bitLimit = savedBitLimit;
        stream->writeBool(false);
        return 1;                                         
    }
    stream->m_byte38 = false;

    m_ghostsThisPacket = 0;
    int remaining = m_capacity;  // [CHOSEN, not recovered] keeps offset 0x2174 after layout change

    SaveListEntry entry;
    entry.m_controlObjNetId = 0xFFFF;
    entry.m_buffer = allocGhostSaveBuffer(remaining);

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

     
     
    if (m_resendQueue.size())
    {
        while (m_resendQueue.size())
        {
            ResendQueueEntry lost;
            lost = m_resendQueue.front();
            m_resendQueue.pop_front();

            GhostObject replayed;
            replayed.m_ghostableState = lost.m_ghostableState;
            replayed.m_networkableId  = lost.m_networkableId;

            if (!sendData(*stream, static_cast<GhostAction>(3), &replayed, false, entry))
                break;
        }
    }


    std::vector<GhostObject*>::iterator first = m_ghostPrioHeap.begin();  // [CHOSEN, not recovered] unused, only its begin load is proven
    unsigned short ghostId;  // [CHOSEN, not recovered] unused local, explains the larger frame
    (void)&ghostId;  // [CHOSEN, not recovered] address taken, keeps the stack slot
    while (m_ghostPrioHeap.size() && remaining > 0)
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
         
        unsigned int* const packetStats = reinterpret_cast<unsigned int*>(&status) + 3;
        packetStats[4] |= 1u << getStreamManagerId();

        m_saveList.push_back(entry);                      

         
        stream->setWritePosition(mark);
        stream->writeBool(true);
        stream->writeBits(&m_tickCount, 32);
        stream->writeUnsigned(m_ghostsThisPacket, 8);
        stream->writeBool(hasControlState);
        resetWritePosition(stream);  // [CHOSEN, not recovered] call of the file-local helper chosen
    }
    else
    {
         
        stream->setPosition(mark);
        stream->setBitSize(startLength);
        stream->writeBool(false);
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

 
 
 
bool GhostManager::processReceivedPacket(io::BitStream* stream)  // [CHOSEN, not recovered] position in file chosen by register state
{
    BF_ASSERT(stream != 0); // [CHOSEN, not recovered] assert kept, emits no code

    const unsigned int startPos = stream->getBitPosition();  // [CHOSEN, not recovered] accessor form inferred from single store

    if (stream->readUnsigned(1) == 1)  // [CHOSEN, not recovered] nested direct test inferred from register weights
    {
        const unsigned int tick = stream->readUnsigned(32);
        unsigned int count = stream->readUnsigned(8);
        const bool hasControlState = stream->readBool();

        if (stream->hasError())  // [CHOSEN, not recovered] accessor form chosen
        {
            stream->clearError();
            m_error = 2;
            return false;
        }

        m_tickCount   = tick;
        m_timeSeconds = tick / 30.0;
        stream->resetCompressionVector();
        if (hasControlState)
        {
            readControlObjectState(stream);
            if (stream->hasError())  // [CHOSEN, not recovered] accessor form chosen
            {
                stream->clearError();
                m_error = 2;
                return false;
            }
        }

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
        m_readBits = stream->getBitPosition() - startPos;  // [CHOSEN, not recovered] accessor form chosen
    }
    return true;
}

bool GhostManager::readData(io::BitStream& stream)  // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:64196 */ {
    int action = 0;
    stream.readValue(action, 2);  // [CHOSEN, not recovered] readValue instead of readBits chosen
    const unsigned short netId = static_cast<unsigned short>(stream.readUnsigned(16));  // [CHOSEN, not recovered] accessor form chosen, function not exact
    io::NetworkableDescriptor* desc;  // [CHOSEN, not recovered] shared by both cases, inferred from registers

    switch (action)  // [CHOSEN, not recovered] switch form inferred from the test order
    {
    case 0:  // [CHOSEN, not recovered] empty case inferred from test order
        break;

    case 1:
    {
        bool ghostActive = stream.readBool();  // [CHOSEN, not recovered] accessor form chosen, function not exact
        const unsigned int bits = stream.readUnsigned(m_updateLengthBits);  // [CHOSEN, not recovered] accessor form chosen, function not exact
        if (stream.hasError())  // [CHOSEN, not recovered] accessor form chosen, function not exact
        {
            stream.clearError();  // [CHOSEN, not recovered] accessor form chosen, function not exact
            return false;
        }

        desc = io::networkManager->getDescriptor(netId);

        io::INetworkable* const networkable = desc ? desc->properties[0].networkables[0] : 0;
        if (networkable && networkable->m_networkableObject)
        {
            const world::IObject* const object = networkable->m_networkableObject->m_object;
            if (object && (object->getFlags() & world::IObject::OFIsInObjectCache))  // [CHOSEN, not recovered] accessor form chosen, function not exact
                desc = 0;
        }

        if (!desc)
        {
            if (!stream.skipBits(bits))
            {
                m_error = 2;
                return false;
            }
            break;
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

        const unsigned int before = stream.getBitPosition();  // [CHOSEN, not recovered] accessor form chosen, function not exact
        if (!io::networkManager->setNetUpdate(stream, desc,
                                              static_cast<float>(1000.0 * m_timeSeconds),  // [CHOSEN, not recovered] form chosen, function not exact
                                              ghostActive, io::StatePrecisionGhost))
            return false;

        const unsigned int after = stream.getBitPosition();  // [CHOSEN, not recovered] accessor form chosen, function not exact
        if (after - before != bits)
        {
            while (false) Debug(DebugTypeError, __FILE__, __LINE__) << (after - before) << " ghost bits read, expected: " << bits;  // [CHOSEN, not recovered] removed diagnostic, text guessed
            m_error = 2;
            return false;
        }
        break;
    }

    case 2:
        m_error = 2;
        return false;

    case 3:
    {
        desc = io::networkManager->getDescriptor(netId);
        if (!desc)
            break;

        world::IObject* const object = io::networkManager->getObject(desc->descId);
        if (object && desc->properties[0].networkables[0]->m_basePriority >= 0.0f)
        {
            io::INetworkableObject* const objEntry =
                desc->properties[0].networkables[0]->m_networkableObject;
            if (objEntry && objEntry->m_ownerId >= 0)  // [CHOSEN, not recovered] form chosen, function not exact
            {
                world::IPlayer* const player =
                    world::playerManager->getPlayerFromId(objEntry->m_ownerId);
                if (player && player->getIsRemote() && !object->getParent())
                    disableObject(object);
            }
            else if (!object->getParent())
            {
                world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();
                world::IObject* const vehicle = local ? local->getVehicle() : 0;
                if (vehicle && object != world::getRootParent(vehicle))
                    disableObject(object);
            }
        }

        desc->properties[0].networkables[0]->setGhostActive(false);
        io::networkManager->removeActiveDescriptor(desc);
        break;
    }
    }

    return true;
}

void GhostManager::handlePacketStatus(PacketStatus& status, bool& delivered)  // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:66032 */ {
    (void)status;

    if (m_saveList.empty())
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Packet status without saved ghosts, connection: " << m_connectionId;  // [CHOSEN, not recovered] removed diagnostic, text guessed
        return;
    }

    SaveListEntry& front = m_saveList.front();  // [CHOSEN, not recovered] local reference and its name guessed

    if (!delivered)  // [CHOSEN, not recovered] branch order inferred from block layout
    {
        std::memset(m_networkableStateMasks, 0, sizeof(m_networkableStateMasks));

        std::vector<GhostSaveBufferEntry>& frontBuffer = *front.m_buffer;  // [CHOSEN, not recovered] local reference and its name guessed
        std::vector<GhostSaveBufferEntry>::iterator it = frontBuffer.begin();  // [CHOSEN, not recovered] iterator shared by both loops inferred
        std::vector<GhostSaveBufferEntry>::iterator frontEnd = frontBuffer.end();  // [CHOSEN, not recovered] local and its name guessed
        for (; it != frontEnd; ++it)
        {
            GhostSaveBufferEntry& saved = *it;  // [CHOSEN, not recovered] local reference and its name guessed
            if (saved.m_action == 1)
            {
                m_networkableStateMasks[saved.m_ghostId] =
                    reinterpret_cast<io::NetworkableStateMask*>(saved.m_state);
            }
            else if (saved.m_action == 3)
            {
                const unsigned short networkableId = saved.m_networkableId;  // [CHOSEN, not recovered] local guessed, early load is proven
                ResendQueueEntry lost;
                lost.m_ghostableState = 3;
                lost.m_networkableId  = networkableId;
                m_resendQueue.push_back(lost);
            }
        }

        std::deque<SaveListEntry>::iterator later = m_saveList.begin();  // [CHOSEN, not recovered] local and its name guessed
        std::deque<SaveListEntry>::iterator last = m_saveList.end();  // [CHOSEN, not recovered] local and its name guessed
        if (later != last)  // [CHOSEN, not recovered] form of the first step guessed
            ++later;
        for (; later != last; ++later)  // [CHOSEN, not recovered] loop form after first step guessed
        {
            std::vector<GhostSaveBufferEntry>& buffer = *later->m_buffer;
            it = buffer.begin();  // [CHOSEN, not recovered] iterator shared by both loops inferred
            std::vector<GhostSaveBufferEntry>::iterator end = buffer.end();
            for (; it != end; ++it)
            {
                GhostSaveBufferEntry& saved = *it;  // [CHOSEN, not recovered] local reference and its name guessed
                if (saved.m_action == 1)
                {
                    io::NetworkableStateMask* const scratch = m_networkableStateMasks[saved.m_ghostId];  // [CHOSEN, not recovered] local and its name guessed
                    if (scratch)
                    {
                        scratch->doOperation(*reinterpret_cast<io::NetworkableStateMask*>(saved.m_state),
                                             static_cast<io::StateMaskOp>(2));
                    }
                }
            }
        }

        for (int ghostId = 0; ghostId <= 1023; ++ghostId)
        {
            if (m_networkableStateMasks[ghostId])
            {
                GhostObject* const ghost = m_ghostObjects[ghostId];
                if (ghost)
                {
                    reinterpret_cast<io::NetworkableStateMask*>(ghost->m_stateMask)
                        ->doOperation(*m_networkableStateMasks[ghostId], static_cast<io::StateMaskOp>(1));
                    ghost->m_priority = 10000.0f;
                }
            }
        }
    }
    else
    {
        if (front.m_baseLineIndex != -1 &&
            front.m_controlObjNetId == m_controlObjectNetworkableId)
        {
            m_baseLineIndex = front.m_baseLineIndex;
        }
    }

    freeGhostSaveBuffer(m_saveList.front().m_buffer);  // [CHOSEN, not recovered] second front() call inferred from reload
    m_saveList.pop_front();
}

 
 
 
 
 
 
 

 
 
 
 
// Soldier::getKit stands at this index of the primary vtable of Soldier.
static inline world::IObject* getSoldierKit(world::IObject* soldier)
/* RECON: unverified */ {
    typedef world::IObject* (*GetKitFunc)(world::IObject*);
    const int getKitIndex = 168;
    return (*reinterpret_cast<GetKitFunc**>(soldier))[getKitIndex](soldier);  // [CHOSEN, not recovered] call through raw vtable index 168
}

static inline bool isValid(const IGameClient* client)
/* RECON: unverified */ {
    return client != 0;
}

static inline unsigned short getNetworkableId(const world::IObject* object)
/* RECON: unverified */ {
    return object->getNetworkable()->m_networkableId;
}

static inline bool setNetUpdateOf(io::NetworkManager* manager, io::BitStream& stream,
                                  unsigned short netId, float timeMs, bool ghostActive,
                                  int precision)
/* RECON: unverified */ {
    return manager->setNetUpdate(stream, manager->getDescriptor(netId), timeMs, ghostActive,
                                 precision);
}

static inline bool setNetUpdateDeltaOf(io::NetworkManager* manager, io::BitStream& stream,
                                       unsigned short netId, io::BaseLineData& baseLine,
                                       float timeMs, bool ghostActive, int precision, bool first)
/* RECON: unverified */ {
    return manager->setNetUpdateDelta(stream, manager->getDescriptor(netId), baseLine, timeMs,
                                      ghostActive, precision, first);
}

bool GhostManager::readControlObjectState(io::BitStream* stream)  // [CHOSEN, not recovered] position in file chosen by register state
{
    const unsigned int size = stream->readUnsigned(12);

    io::BSPosition startMark;
    if (stream->m_readWriteSwitch == 1)
    {
        startMark.m_position        = stream->m_readBitPos;
        startMark.m_readWriteSwitch = 1;
    }
    else
    {
        startMark.m_position        = stream->m_bitPos;
        startMark.m_readWriteSwitch = stream->m_readWriteSwitch;
    }

    const int actionBufferEntries = stream->readUnsigned(1) == 1
        ? -static_cast<int>(stream->readUnsigned(31))
        : static_cast<int>(stream->readUnsigned(31));

    stream->resetCompressionVector();
    Vec3 compression;
    stream->readValue(compression.x, 32);
    stream->readValue(compression.y, 32);
    stream->readValue(compression.z, 32);
    stream->setCompressionVector(compression);

    const unsigned short controlNetId =
        static_cast<unsigned short>(stream->readUnsigned(16));

    unsigned short parachuteNetId = 0;
    const bool hasParachuteSoldier = stream->readBool();
    if (hasParachuteSoldier)
        parachuteNetId = static_cast<unsigned short>(stream->readUnsigned(16));

    world::IObject* const object = io::networkManager->getObject(controlNetId);
    world::IObject* parachuteObject = 0;

    const bool isSoldier = stream->readBool();

    unsigned short kitNetId = 0;
    world::IObject* const soldier = getSoldier(object);
    world::IObject* target = object;
    if (isSoldier)
    {
        target = soldier;
        if (stream->readBool())
            kitNetId = static_cast<unsigned short>(stream->readUnsigned(16));
    }

    if (stream->m_error)
    {
        stream->m_errorCode = 0;
        stream->m_error     = false;
        return false;
    }

    if (hasParachuteSoldier)
        parachuteObject = io::networkManager->getObject(parachuteNetId);

    // The state sync block can only be read when this side knows the same kit.
    bool stateSyncReadable = true;
    if (isSoldier)
    {
        world::IObject* kit = 0;
        if (soldier)
            kit = getSoldierKit(soldier);
        if (!kit || !kitNetId || getNetworkableId(kit) != kitNetId)
            stateSyncReadable = false;
    }

    if (object)
    {
        if (stream->readUnsigned(1) == 1)
        {
            const unsigned int slot = stream->readUnsigned(3);
            if (stream->m_error)
            {
                stream->m_errorCode = 0;
                stream->m_error     = false;
                return false;
            }
            if (assertionsEnabled && slot > 7)  // [CHOSEN, not recovered] compiled-out check guessed
            {
                Debug(DebugTypeAssert, __FILE__, __LINE__).getStream()
                    << formatString("Invalid server baseLineIndex");
            }

            io::NetworkManager* const manager = io::networkManager;
            io::BaseLineData& baseLine = reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot];
            const float timeMs = static_cast<float>(1000.0 * m_timeSeconds);
            const int precision = io::StatePrecisionFull;
            setNetUpdateDeltaOf(manager, *stream, controlNetId, baseLine, timeMs, true, precision,
                                true);
            if (parachuteObject)
            {
                setNetUpdateDeltaOf(io::networkManager, *stream, parachuteNetId,
                                    reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot],
                                    static_cast<float>(1000.0 * m_timeSeconds), true, precision,
                                    false);
            }
        }
        else
        {
            const unsigned int slot = stream->readUnsigned(3);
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

            io::NetworkManager* const manager = io::networkManager;
            const float timeMs = static_cast<float>(1000.0 * m_timeSeconds);
            const int precision = io::StatePrecisionFull;
            setNetUpdateOf(manager, *stream, controlNetId, timeMs, true, precision);
            if (parachuteObject)
            {
                setNetUpdateOf(io::networkManager, *stream, parachuteNetId,
                               static_cast<float>(1000.0 * m_timeSeconds), true, precision);
            }

            if (!getBaseLineOf(io::networkManager,
                               reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot],
                               controlNetId, true))
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1335).getStream()
                    << "Failed to get baseLine";
                return false;
            }
            if (parachuteObject)
            {
                if (!getBaseLineOf(io::networkManager,
                                   reinterpret_cast<io::BaseLineData*>(m_baseLineData)[slot],
                                   parachuteNetId, false))
                {
                    Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1343).getStream()
                        << "Failed to get baseLine";
                    return false;
                }
            }
        }

        const unsigned int syncBits = stream->readUnsigned(10);
        const unsigned int syncStart =
            (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;

        if (stateSyncReadable)
        {
            if (!m_player->setStateSync(stream, target, 1000.0 * m_timeSeconds))
                return false;

            const unsigned int syncEnd =
                (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
            if (syncEnd - syncStart != syncBits)
            {
                Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1363).getStream()
                    << "state bits differs read:" << (syncEnd - syncStart)
                    << " expected:" << syncBits;
            }
        }
        else
        {
            stream->skipBits(syncBits);
        }

        if (stream->m_error)
        {
            stream->m_errorCode = 0;
            stream->m_error     = false;
            return false;
        }
    }

    IGameClient* const gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (object && isValid(gameClient))
    {
        (void)WorldPref::getTickCount();
        if (!gameClient->handleControlObjectState(stream, controlNetId, actionBufferEntries,
                                                  m_tickCount, 0.033333335f))
            return false;
        (void)WorldPref::getTickCount();
    }

    const unsigned int endPos =
        (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos : stream->m_bitPos;
    const unsigned int bitsRead = endPos - startMark.m_position;

    if (object && bitsRead != size)
    {
        Debug(DEBUGTYPE_6, "Game/Common/GhostManager.cpp", 1406)
            << "Size differs bits read " << bitsRead << " indicated size " << size;
        return false;
    }

    io::BSPosition endMark = startMark;
    endMark.m_position = startMark.m_position + size;
    stream->setPosition(endMark);
    return true;
}

bool GhostManager::writeData(io::BitStream& stream, GhostAction action, GhostObject* ghost, bool flag)  // [CHOSEN, not recovered] position in file chosen by register state
{
    if (!ghost)
        return false;

    stream.writeBits(&action, 2);
    stream.writeUnsigned(ghost->m_networkableId, 16);  // [CHOSEN, not recovered] inline accessor chosen for the call

    if (action == 1)
    {
        stream.writeBool(flag);  // [CHOSEN, not recovered] inline accessor chosen for the call

        io::BSPosition mark;
        if (stream.m_readWriteSwitch == 1)
            mark.set(stream.m_readBitPos, 1);  // [CHOSEN, not recovered] setter form as in setNetUpdate
        else
            mark.set(stream.m_bitPos, stream.m_readWriteSwitch);  // [CHOSEN, not recovered] setter form as in setNetUpdate
        stream.skipBits(m_updateLengthBits);

        const unsigned int payloadStart = stream.getBitPosition();  // [CHOSEN, not recovered] inline accessor and name chosen

        if (!io::networkManager->getNetUpdate(stream, ghost->m_descriptor,
                                             reinterpret_cast<io::NetworkableStateMask*>(ghost->m_stateMask),
                                             io::StatePrecisionGhost, true))
            return false;

        const unsigned int payloadBits = stream.getBitPosition() - payloadStart;  // [CHOSEN, not recovered] inline accessor and name chosen

        stream.setWritePosition(mark);
        stream.writeUnsigned(payloadBits, m_updateLengthBits);  // [CHOSEN, not recovered] inline accessor chosen for the call

        if (!stream.m_canResetWritePosition)
        {
            const std::string text = formatString("Call to resetWritePosition without prior call to setPosition");  // [CHOSEN, not recovered] local's name and constness guessed
            Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341).getStream() << text;  // [CHOSEN, not recovered] getStream form chosen
        }
        else
        {
            stream.m_canResetWritePosition = false;
            stream.setPosition(*reinterpret_cast<io::BSPosition*>(&stream.m_dword24));  // [CHOSEN, not recovered] cast of the saved position kept
        }

        if (stream.hasError())  // [CHOSEN, not recovered] second test proven by listing, form chosen
        {
            stream.clearError();  // [CHOSEN, not recovered] inline accessor chosen for the stores
            return false;  // [CHOSEN, not recovered] return inferred from the shared clearing block
        }
    }

    if (stream.hasError())  // [CHOSEN, not recovered] inline accessor chosen for the test
    {
        stream.clearError();  // [CHOSEN, not recovered] inline accessor chosen for the stores
        return false;
    }
    return true;
}

bool GhostManager::sendData(io::BitStream& stream, GhostAction action, GhostObject* ghost,  // [CHOSEN, not recovered] position in file chosen by register state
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
         it != descriptor->properties.end(); it++)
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
{
    BF_ASSERT(descriptor != 0);

    if (!descriptor)
        return false;

    if (resetBaseLineCursor)
        baseLine.m_cursor = 0;

    typedef std::vector<UniqueNetProperty>::iterator PropIter;
    PropIter it;
    for (it = descriptor->properties.begin(); it != descriptor->properties.end(); ++it)
    {
        if (it->networkables.empty())
            return false;
        INetworkable* const networkable = it->networkables[0];
        if (networkable)
        {
            if (!networkable->getBaseLine(baseLine))
                return false;
        }
    }
    return true;
}

 
 
 
bool io::NetworkManager::getNetUpdateDelta(io::BitStream& stream,  // [CHOSEN, not recovered] stream parameter name retained
                                           io::NetworkableDescriptor* descriptor,  // [CHOSEN, not recovered] descriptor parameter name retained
                                           io::BaseLineData& baseLine,  // [CHOSEN, not recovered] baseline parameter name retained
                                           io::NetworkableStateMask* mask, int precision,  // [CHOSEN, not recovered] mask and precision names retained
                                           bool ghostTier, bool resetBaseLineCursor)  // [CHOSEN, not recovered] flag parameter names retained
/* RECON: different 33:67100 */ {
    if (!descriptor)  // [CHOSEN, not recovered] early null guard as in getBaseLine
        return false;

    const unsigned int minimum = descriptor->minimumBitSize;  // [CHOSEN, not recovered] local chosen for early unsigned load
    unsigned int remaining;  // [CHOSEN, not recovered] local name and form retained
    if (stream.m_readWriteSwitch == 1)  // [CHOSEN, not recovered] direct mode test retained
        remaining = stream.m_highWaterBits - stream.m_readBitPos;  // [CHOSEN, not recovered] direct read capacity expression retained
    else if (stream.m_bitLimit)  // [CHOSEN, not recovered] explicit limit branch retained
        remaining = stream.m_bitLimit - stream.m_bitPos;  // [CHOSEN, not recovered] direct write capacity expression retained
    else
        remaining = 8 * stream.getSizeBytes() - stream.m_bitPos;  // [CHOSEN, not recovered] byte count accessor and multiplication form
    if (minimum > remaining)  // [CHOSEN, not recovered] unsigned comparison through named locals
        return false;

    if (resetBaseLineCursor)  // [CHOSEN, not recovered] flag name and guard form retained
        baseLine.m_cursor = 0;  // [CHOSEN, not recovered] direct cursor assignment retained

    typedef std::vector<UniqueNetProperty>::iterator PropIter;  // [CHOSEN, not recovered] iterator type and alias from getBaseLine
    PropIter it;  // [CHOSEN, not recovered] shared iterator and name inferred

    if (mask)  // [CHOSEN, not recovered] nested mask test form retained
    {
        int slot = 0;  // [CHOSEN, not recovered] shared index name and signedness chosen
        if (ghostTier)  // [CHOSEN, not recovered] nested ghost test form retained
        {
            for (it = descriptor->properties.begin(); it != descriptor->properties.end(); ++it, ++slot)  // [CHOSEN, not recovered] loop form adapted from getBaseLine
            {
                if (it->networkables.empty())  // [CHOSEN, not recovered] empty test as in getBaseLine
                    return false;
                INetworkable* const networkable = it->networkables[0];  // [CHOSEN, not recovered] first element access and name retained
                if (networkable)  // [CHOSEN, not recovered] nested null check retained
                {
                    const unsigned int ghostMask = networkable->getGhostStateMask();  // [CHOSEN, not recovered] ghost mask local and name retained
                    const unsigned int stateMask = mask->m_opaque[slot] & ghostMask;  // [CHOSEN, not recovered] combined mask local and name chosen
                    if (!networkable->getNetUpdate(stream, &baseLine, stateMask, precision))  // [CHOSEN, not recovered] direct call test as in getBaseLine
                        return false;
                }
            }
        }
        else
        {
            for (it = descriptor->properties.begin(); it != descriptor->properties.end(); ++it, ++slot)  // [CHOSEN, not recovered] loop form adapted from getBaseLine
            {
                if (it->networkables.empty())  // [CHOSEN, not recovered] empty test as in getBaseLine
                    return false;
                INetworkable* const networkable = it->networkables[0];  // [CHOSEN, not recovered] first element access and name retained
                if (networkable)  // [CHOSEN, not recovered] nested null check retained
                {
                    if (!networkable->getNetUpdate(stream, &baseLine, mask->m_opaque[slot], io::StatePrecisionFull))  // [CHOSEN, not recovered] indexed mask and direct call form
                        return false;
                }
            }
        }
    }
    else if (ghostTier)  // [CHOSEN, not recovered] else if branch form retained
    {
        for (it = descriptor->properties.begin(); it != descriptor->properties.end(); ++it)  // [CHOSEN, not recovered] loop form taken from getBaseLine
        {
            if (it->networkables.empty())  // [CHOSEN, not recovered] empty test as in getBaseLine
                return false;
            INetworkable* const networkable = it->networkables[0];  // [CHOSEN, not recovered] first element access and name retained
            if (networkable)  // [CHOSEN, not recovered] nested null check retained
            {
                const unsigned int ghostMask = networkable->getGhostStateMask();  // [CHOSEN, not recovered] ghost mask local and name retained
                if (!networkable->getNetUpdate(stream, &baseLine, ghostMask, precision))  // [CHOSEN, not recovered] direct call test as in getBaseLine
                    return false;
            }
        }
    }
    else
    {
        const int fullPrecision = io::StatePrecisionFull;  // [CHOSEN, not recovered] local name and precision snapshot inferred
        for (it = descriptor->properties.begin(); it != descriptor->properties.end(); ++it)  // [CHOSEN, not recovered] loop form taken from getBaseLine
        {
            if (it->networkables.empty())  // [CHOSEN, not recovered] empty test as in getBaseLine
                return false;
            INetworkable* const networkable = it->networkables[0];  // [CHOSEN, not recovered] first element access and name retained
            if (networkable)  // [CHOSEN, not recovered] nested null check retained
            {
                if (!networkable->getNetUpdate(stream, &baseLine, 0xFFFFFFFFu, fullPrecision))  // [CHOSEN, not recovered] all bits literal and direct call form
                    return false;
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
/* RECON: missing 33:29144 dice::hfe::Hash::exists */
/* RECON: missing 33:44644 std::__copy */
/* RECON: missing 33:55413 std::__uninitialized_copy_aux */
/* RECON: missing 33:67793 std::__uninitialized_copy_aux */
