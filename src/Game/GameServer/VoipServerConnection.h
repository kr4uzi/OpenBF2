#line 1 "Game/GameServer/VoipServerConnection.h"
 
 
 

#ifndef GAME_GAMESERVER_VOIPSERVERCONNECTION_H      
#define GAME_GAMESERVER_VOIPSERVERCONNECTION_H

#include <iosfwd>
#include <string>

namespace dice {
namespace hfe {

namespace io { class UDPSocket; }
namespace world { class IPlayer; }
class VoipServerInternal;                           

class VoipServerConnection
{
public:
    static VoipServerConnection* GetInstance();     
    static void ReleaseInstance();                  

    VoipServerConnection();                         
    virtual ~VoipServerConnection();                
                                                     

     
     
    bool Init();                                    
    int  ResetPlayerRouting();                      

     
     
     
    bool UpdatePlayerRouting(world::IPlayer* player);

     
     
    int  CreateClientSessionId(int playerId);

     
     
     
     
    io::UDPSocket* m_channel;                       
    unsigned char m_packet[0x430C - 0x08];          
    float         m_fullRoutingTimer;               
    unsigned char _pad4310[4];                      
    unsigned char m_infoByte4314;                   
    unsigned char m_infoByte4315;                   
    unsigned char _pad4316[2];
    int           m_infoDword4318;                  
    unsigned char _pad431C[0x4400 - 0x431C];
    int           m_infoWord4400;                   
    int           m_infoDword4404;                  
    int           m_infoWord4408;                   
    VoipServerInternal* m_localVoipServer440C;      
    int           m_infoDword4410;                  
    std::ofstream* m_routingLog4414;                
                                                    
    std::string   m_sharedSecret;                   
                                                    
    unsigned int  m_textCount;                      
    char          m_textBuffer[100];                
    unsigned int  m_versionCount;                   
    char          m_versionBuffer[100];             

     
     
    bool GetVoipServerSettings(class ServerSettings* settings);
#if !DEDICATED
     
     
     
    bool GetVoipServerSettings(class IGameServerSettings* settings);
#endif

     
    bool InitEnabledVoip();

     
     
     
    void ReleaseEnabledVoipResources();

     
     
    void PacketAppendVersionAndSessionId(int& cursor);

     
     
     
     
    void Update(float dt);

     
     
    void FullRoutingUpdate(float dt);

     
     
    int ExtractPacketId(unsigned char* buffer, int& length, unsigned char& packetId);

     
     
     
    void Receive();

     
     
     
    void HandlePacketChallengeString(char* data, int length);

    bool IsServerID(int id) const;
     
    void UpdateDebugLogging(float dt);
};

}  
}  

#endif
