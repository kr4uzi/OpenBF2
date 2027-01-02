/* RECON: partial */ #line 1 "Game/Common/GhostManager.h"
 
 
 

#ifndef GAME_COMMON_GHOSTMANAGER_H             
#define GAME_COMMON_GHOSTMANAGER_H

#include "IStreamManager.h"
#include "../IEventListener.h"       
#include "../../Math/Vec3.h"         
#include "../../Core/Hash.h"         

#include <deque>
#include <list>
#include <vector>

namespace dice {
namespace hfe {

 
namespace io { struct NetworkableDescriptor; }
namespace io { struct NetworkableStateMask; }    
void printStateMask(io::NetworkableStateMask& mask);
namespace world { class IPlayer; }
 
 
 
class GhostObject;                             

 
struct PrioInfo
{
    int   m_templateId;                        
    float m_priority;                          
};
struct GhostLessComp;                          
 
 
 
class GhostPriorityHeap : public std::vector<GhostObject*>
{
public:
    explicit GhostPriorityHeap(
        const std::vector<GhostObject*>& objects = std::vector<GhostObject*>());

    using std::vector<GhostObject*>::operator=;
};

class GhostIdPool : public std::deque<unsigned short>
{
public:
    explicit GhostIdPool(
        const std::deque<unsigned short>& ids = std::deque<unsigned short>())
        : std::deque<unsigned short>(ids)
    /* RECON: unverified */ {
    }

    using std::deque<unsigned short>::operator=;
};

struct GhostPrioLessComp
{
    bool operator()(const PrioInfo& a, const PrioInfo& b) const
    /* RECON: unverified */ {
        return a.m_priority < b.m_priority;
    }
};

 
 

#ifndef ENUMFWD_GhostManagerMode
#define ENUMFWD_GhostManagerMode
enum GhostManagerMode {};
#endif
         

#ifndef ENUMFWD_GhostAction
#define ENUMFWD_GhostAction
enum GhostAction {};
#endif


class GhostManager : public IStreamManager, public IEventListener
{
public:
     
    GhostManager(GhostManagerMode mode, int capacity);
    virtual ~GhostManager();

     
    virtual void  addRef();                                       
    virtual int   getRef();                                       
    virtual int   release();                                      
    virtual void* queryInterface(unsigned int iid) const;         
    virtual int   getStreamManagerId() const;                     
    virtual void  setStreamManagerId(int id);                     
    virtual bool  processReceivedPacket(io::BitStream* stream);   
    virtual void  handlePacketStatus(PacketStatus& s, bool& d);   
     
     
    virtual unsigned int transmit(io::BitStream* stream, PacketStatus& status,
                                  unsigned int budget);
                                                                  
    virtual void  setConnectionId(int connectionId);              
    virtual int   getConnectionId();                              
    virtual int   getError();                                     

     
    virtual void  handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data);
                                                                  
                                                                  
    struct GhostSaveBufferEntry
    {
        GhostSaveBufferEntry() /* RECON: unverified */ {}

        int            m_action;         
        unsigned short m_ghostId;        
        unsigned short m_networkableId;  
        int            m_state[12];      
    };
     
     
     
     
    struct SaveListEntry
    {
        std::vector<GhostSaveBufferEntry>* m_buffer;          
        unsigned short m_controlObjNetId;                     
        int            m_actionBufferEntries;                 
         
         
         
         
        int            m_baseLineIndex;                       
    };

     
     
     
    struct ResendQueueEntry
    {
        int            m_ghostableState;                      
        unsigned short m_networkableId;                       
    };

     
    void setPlayer(world::IPlayer* player);

    void reset();
    void resetGhostStates(bool full);
    void resetGhost(io::NetworkableDescriptor* descriptor);
    void removeOldGhosts(bool force);
     
     
    void ghostObject(io::NetworkableDescriptor* descriptor, float priority, bool keepHigher);
    void removeGhostObject(io::NetworkableDescriptor* descriptor);
    void removeGhostObject(GhostObject* ghost);
     
     
    void addGhostable(unsigned short netId);
    void removeGhostable(unsigned short netId);
    void addGhostObjectToHash(unsigned short netId, GhostObject* ghost);
    GhostObject* findGhostObjectInHash(unsigned short netId);
    void removeGhostObjectFromHash(unsigned short netId);
     
    void updateStateMasks(const std::vector<std::pair<const io::NetworkableDescriptor*,
                                                      io::NetworkableStateMask> >& updated);
    void update(unsigned int tickCount);
    void updateActiveGhostVec();
     
    bool updatePlayerControlObject(world::IPlayer* player, int frameCount);
    void setCompressionVector(const Vec3& reference);
    void debugShowActiveGhosts();
     
    unsigned short assignGhostId();
     
    std::vector<PrioInfo>* getGhostPrioVec();
    void renderPriorities();                                      
     
    bool sendData(io::BitStream& s, GhostAction a, GhostObject* g, bool b, SaveListEntry& e);
    std::vector<GhostSaveBufferEntry>* allocGhostSaveBuffer(int entries);
    void freeGhostSaveBuffer(std::vector<GhostSaveBufferEntry>* buffer);

     
    bool writeData(io::BitStream& s, GhostAction a, GhostObject* g, bool b);
     
    bool readData(io::BitStream& s);
     
    bool writeControlObjectState(io::BitStream* s);
     
    bool readControlObjectState(io::BitStream* s);

public:
     
     
      volatile int m_refCount;
      int m_connectionId;
      int m_error;
      Hash<unsigned int, GhostObject*, UIntHashFunc> m_ghostHash;    
      Hash<unsigned int, bool, UIntHashFunc>         m_ghostables;   
     
     
     
      int    m_ghostsThisPacket;
      GhostObject* m_ghostObjects[1024];     
      bool   m_updateActiveGhostVec;         
      std::vector<GhostObject*> m_activeGhostVec;
      GhostPriorityHeap m_ghostPrioHeap;
      int    m_dword1054;
      GhostIdPool m_ghostIdPool;
      bool   m_ghostIdPoolSeeded;            
      bool   m_debugGhostManager;            
     
     
     
      double m_timeSeconds;                  
      unsigned int m_tickCount;              
      int    m_streamManagerId;              
      bool   m_updateControlObject;          
      std::deque<SaveListEntry> m_saveList;
      std::deque<std::vector<GhostSaveBufferEntry>*> m_saveBufferPool;  
      std::list<std::vector<GhostSaveBufferEntry>*> m_allSaveBuffers;   
      std::deque<ResendQueueEntry> m_resendQueue;
     
      io::NetworkableStateMask* m_networkableStateMasks[1024];
      float  m_priorityFloor;                
      float  m_priorityCeil;                 
     
      unsigned short m_controlObjectNetworkableId;
     
     
     
     
      unsigned short m_parachuteSoldierNetId;
      int    m_frameCount;                   
      int    m_actionBufferEntries;          
      int    m_lastSentActionBufferEntries;  
     
     
     
      int    m_baseLineSlotThisPacket;       
      int    m_baseLineIndex;                
      unsigned char* m_baseLineData;         
      int    m_currentBaseLineSlot;          
      int    m_deltasUntilBaseLine;          
      world::IPlayer* m_player;              
     
      std::vector<unsigned short> m_ushortVec2144;
      std::vector<PrioInfo> m_ghostPrioVec;  
     
    static int m_numDeltasPerBaseLine;                   

      int    m_mode;
      int    m_dword2160;  // [CHOSEN, not recovered] added, position inside gap guessed
      bool   m_byte2164;                     
      Vec3   m_compressionVector;
      int    m_capacity;                     
      int    m_updateLengthBits;             
};

 
#if defined(_WIN64) || defined(__LP64__)
 
 



#else



#endif

}  
}  

#endif  
