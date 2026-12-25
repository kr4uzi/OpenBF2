#line 1 "Game/Common/ClientConnection.h"
 
 
 

#ifndef GAME_COMMON_CLIENTCONNECTION_H         
#define GAME_COMMON_CLIENTCONNECTION_H

#include <deque>
#include <vector>

#include "IClientConnection.h"

namespace dice {
namespace hfe {

namespace io { class BitStream; }
namespace world { class IPlayer; }

class PlayerActionManager;
class GameEventManager;
class GhostManager;
 
 

#include "enumfwd/ConnectionType.h"
           


#ifndef ENUMDEF_ConnectionDemoMode
#define ENUMDEF_ConnectionDemoMode
enum ConnectionDemoMode
{
    CONNECTIONDEMOMODE_0 = 0,       
    CONNECTIONDEMOMODE_1 = 1,       
    CONNECTIONDEMOMODE_2 = 2        
};
#endif


 
 
 
struct PacketStatus
{
     
     
    unsigned char m_opaque00[16];         
    unsigned int  m_eventCount;           
    unsigned int  m_blockIndex;           
    unsigned char m_opaque18[4];          
    unsigned int  m_streamManagerMask;    
    unsigned char m_opaque20[16];         
};

 
 
extern const int g_connectionTypes[6][6];

class ClientConnection : public IClientConnection
{
public:
    explicit ClientConnection(ConnectionDemoMode demoMode);
    virtual ~ClientConnection();

     
    virtual void  addStreamManager(IStreamManager* manager);      
    virtual IStreamManager* getStreamManager(int managerId);      
    virtual DataBlockManager* getDataBlockManager();              
    virtual StringManager*    getStringManager();                 
    virtual world::IPlayer*   getPlayer();                        
    virtual void  setPlayer(world::IPlayer* player);              
    virtual bool  getIsRecordingConnection() const;               
    virtual int   debugGetNumActiveGhosts();                      
    virtual void  debugShowActiveGhosts();                        
    virtual void  setContentValid(bool valid);                    
    virtual bool  getContentValid() const;                        

     
    void setConnectionId(int connectionId);
    bool processReceivedPacket(io::BitStream* stream);
    bool handlePacketStatusNotification(bool& delivered);
    void newPacket(int sizeBytes);
    void resetStreamManagerStats();
    void setConnectionType(ConnectionType type);
    ConnectionType getConnectionType() const;
    void setServerUpdateRate(int rate);
    int  getServerUpdateRate() const;
    void setServerPacketSize(int size);
    int  getServerPacketSize() const;
    int  getDemoMode() const;

     
    bool transmitMsgs();
     
     
    const char* initChallengeString(const char* fixed);
    void outputStreamManagerStats();
                                                                  

     
     
     
    struct StreamManagerStats
    {
        unsigned int m_opaque[4];
    };

     
     
    static bool m_useAutoPingAdjust;

public:
     
     
      int                  m_dword10;
      world::IPlayer*      m_player;
      int                  m_connectionState;
      bool                 m_bReset;
      int                  m_dword14;
      int                  m_packetSizeOverride;
      float                m_timer1C;
      float                m_timer20;
      PlayerActionManager* m_playerActionManager;
      GameEventManager*    m_gameEventManager;
      GhostManager*        m_ghostManager;
      StringManager*       m_stringManager;
      DataBlockManager*    m_dataBlockManager;
      std::deque<PacketStatus>            m_packetStatuses;
      std::vector<IStreamManager*>        m_streamManagers;
      std::vector<StreamManagerStats>     m_streamManagerStats;
      int                  m_dword78;
      int                  m_dword7C;
     
      bool                 m_sentData;
      io::BitStream*       m_bitStream;
      int                  m_connectionId;
      bool                 m_byte8C;
      float                m_pingSamples[32];       
      int                  m_curPingIndex;
      int                  m_dword114;
      double               m_pingValue;
      int                  m_connectionType;
      int                  m_profile[6];            
     
      char                 m_challengeString[10];
      bool                 m_byte146;
      bool                 m_byte147;
      int                  m_lastPingMs;
      double               m_lastUpdateTime;        
      int                  m_nbProcessedPackets;
      int                  m_dword158;
      int                  m_dword15C;
      int                  m_nbConnections;
      bool                 m_byte164;
      float                m_float168;
      int                  m_dword16C;
      bool                 m_executeServer;         
      int                  m_demoMode;
      bool                 m_contentValid;
};

}  
}  

#endif  
