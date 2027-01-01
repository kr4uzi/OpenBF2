/* RECON: partial */ #line 1 "IO/Network/ProtocolLayer/NetServer.h"
 
 

#ifndef IO_NETWORK_PROTOCOLLAYER_NETSERVER_H          
#define IO_NETWORK_PROTOCOLLAYER_NETSERVER_H

#include <string>
#include <deque>
#include <list>
#include <map>
#include <sstream>
#include <stack>
#if !defined(_WIN32)
#include <atomic>
#endif

#include "../../../Core/Mutex.h"                      
#include "../PacketFilter.h"                          
#include "Packet.h"                                  
#include "PResult.h"                                 

namespace dice {
namespace hfe {

class Thread;

namespace io {

class BitStream;
class UDPSocket;                                      
class SWConnection;                                   
 
struct ConnectionStatus
{
    float bytesSentPerSecond;               
    float bytesReceivedPerSecond;           
    float packetsSentPerSecond;             
    float packetsReceivedPerSecond;         
    float packetsLostSendPerSecond;         
    float packetsLostReceivePerSecond;      
    unsigned int ping;                      
};


 
class INetServer
{
public:
     
    virtual int   addRef()                                                        = 0;   
    virtual int   getRef()                                                        = 0;   
    virtual int   release()                                                       = 0;   
    virtual void* queryInterface(unsigned int) const                              = 0;   

     
    virtual int   init(const std::string& address, unsigned int port, bool)        = 0;   
    virtual void  shutDown()                                                      = 0;   

     
    virtual void  bufferPacket(int, unsigned char*, unsigned int, unsigned int)   = 0;   
     
     
     
     
    virtual int   bufferPacket(int, BitStream*, unsigned int)                     = 0;   
    virtual int   send()                                                          = 0;   
    virtual int   send(int)                                                       = 0;   
    virtual int   receive(int*, unsigned char*, unsigned int*)                    = 0;   
    virtual int   update(int*)                                                    = 0;   

     
    virtual void         setConnectionTimeOut(unsigned int)                       = 0;   
    virtual unsigned int getConnectionTimeOut() const                             = 0;   
    virtual void         setVersion(unsigned int)                                 = 0;   
    virtual unsigned int getVersion() const                                       = 0;   

     
    virtual bool setPassword(const std::string&)                                  = 0;   
     
     
    virtual bool setReconnectPassword(const std::string&, int)                    = 0;   
    virtual bool setReservedPassword(const std::string&, int)                     = 0;   
    virtual const std::string& getPassword() const                                = 0;   

     
    virtual void         setMaxNumberOfConnections(unsigned int)                  = 0;   
    virtual unsigned int getMaxNumberOfConnections() const                        = 0;   
    virtual bool         getPacketDeliveryStatus(int, bool&)                      = 0;   
    virtual unsigned int closeConnection(int, unsigned int, const std::string&)   = 0;   
    virtual unsigned int getNumberOfConnections() const                           = 0;   

    virtual int          getTime() const                                          = 0;   
    virtual unsigned int getMaxPacketSize() const                                 = 0;   
    virtual float        getPacketDropRatio() const                               = 0;   
    virtual void         setPacketDropRatio(float)                                = 0;   

    virtual void setStatsGatheringEnabled(int, bool)                              = 0;   
    virtual bool getStatsGatheringEnabled(int)                                    = 0;   
    virtual bool getConnectionStatus(int, ConnectionStatus&)                      = 0;   
    virtual bool getPing(int, int*) const                                         = 0;   

    virtual bool        getConnectionIp(int, std::string&)                        = 0;   
    virtual unsigned int getChallengeIp(int) const                                = 0;   
    virtual std::string getServerAddress() const                                  = 0;   
};

 
bool readBasicHeader(BitStream* stream, unsigned char& connectionId, unsigned int& type);
bool writeBasicHeader(BitStream* stream, unsigned char connectionId, unsigned int type);

 
bool writeExtendedHeader(BitStream* stream, unsigned int localCounter,
                         unsigned int remoteCounter, unsigned int delayScaleFactor);
bool readExtendedHeader(BitStream* stream, unsigned int& localCounter,
                        unsigned int& remoteCounter, unsigned int& delayScaleFactor);

class NetServer : public INetServer
{
public:
    NetServer();
    virtual ~NetServer();                                                                

     
    virtual int   addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual int   init(const std::string&, unsigned int, bool);
    virtual void  shutDown();
    virtual void  bufferPacket(int, unsigned char*, unsigned int, unsigned int);
    virtual int   bufferPacket(int, BitStream*, unsigned int);
    virtual int   send();
    virtual int   send(int);
    virtual int   receive(int*, unsigned char*, unsigned int*);
    virtual int   update(int*);
    virtual void         setConnectionTimeOut(unsigned int);
    virtual unsigned int getConnectionTimeOut() const;
    virtual void         setVersion(unsigned int);
    virtual unsigned int getVersion() const;
    virtual bool setPassword(const std::string&);
    virtual bool setReconnectPassword(const std::string&, int);
    virtual bool setReservedPassword(const std::string&, int);
    virtual const std::string& getPassword() const;
    virtual void         setMaxNumberOfConnections(unsigned int);
    virtual unsigned int getMaxNumberOfConnections() const;
    virtual bool         getPacketDeliveryStatus(int, bool&);
    virtual unsigned int closeConnection(int, unsigned int, const std::string&);
    virtual unsigned int getNumberOfConnections() const;
    virtual int          getTime() const;
    virtual unsigned int getMaxPacketSize() const;
    virtual float        getPacketDropRatio() const;
    virtual void         setPacketDropRatio(float);
    virtual void setStatsGatheringEnabled(int, bool);
    virtual bool getStatsGatheringEnabled(int);
    virtual bool getConnectionStatus(int, ConnectionStatus&);
    virtual bool getPing(int, int*) const;
    virtual bool        getConnectionIp(int, std::string&);
    virtual unsigned int getChallengeIp(int) const;
    virtual std::string getServerAddress() const;

     
    int  receive(int*, BitStream*);
                                                                                        

    SWConnection* allocConnection();
    void freeConnection(SWConnection*);
     
     
     
     
    int  _update(int*);
     
    unsigned int elapsedMsSinceInit() const;

    int  _updateConnections(int*);
    void setName(std::string);
    std::string getName() const;                          
    unsigned int _closeConnection(int, unsigned int, const std::string&);                

    unsigned int sendPingRequest(int);
    unsigned int sendPingResponse(int, unsigned int);                                    
    unsigned int handlePingRequest(int);
    void handlePingResponse(int);
    void pingConfirmation(SWConnection*, unsigned int);

     
     
    unsigned int sendConnectAccept(int);
    unsigned int sendConnectDenied(unsigned int);
     
    unsigned int handleConnectRequest();
     
    unsigned int handleConnectAcceptAck(int);
    unsigned int handleDisconnect(int);
    unsigned int sendDisconnect(unsigned int, const std::string&);
     
    void storeConnectionEvent(int connectionId, PResult reason);

    void sendServerInfo();                                                               
    void handleServerInfoRequest();
    unsigned int handleDataPacket(int, unsigned int);

    SWConnection* findConnection(int connectionId) const
    /* RECON: unverified */ {
        std::map<int, SWConnection*>::const_iterator it = m_connections.find(connectionId);
        if (it != m_connections.end())
            return it->second;
        return 0;
    }
    void sendRawPacket(const char*, unsigned short, const char*, int);

    bool checkPassword(std::string);
    bool checkReservedPassword(std::string);
    bool checkReconnectPassword(char*);
     
    unsigned int checkVersion(unsigned int, unsigned int);

     
    bool startReceiveThread();
    void endReceiveThread();

public:
     
      int          m_refCount;                  
     
      std::map<int, SWConnection*> m_connections;    
       
                  
                  
                  
                  
       
     
     
      std::map<int, SWConnection*>::iterator m_receiveCursor;
     
      std::stack<int> m_freeConnectionIds;
     
      int          m_pendingRemovals[256];       
                                                            
      unsigned int m_pendingRemovalCount;         
                                                            
      unsigned int m_maxNumberOfConnections;    
      Packet       m_dataPacket;                
      unsigned int m_port;                      
      UDPSocket*   m_listenSocket2;             
      UDPSocket*   m_listenSocket;              
     
      bool         m_byte46C;                   
      unsigned char* m_packetOutBuffer;         
      BitStream*   m_bitStreamOut;              
      BitStream*   m_bitStreamIn;               
      bool         m_bInit;                     
#if defined(_WIN32)
      bool         m_shuttingDown;              
                                                           
                                                           
#else
     
    std::atomic<bool> m_shuttingDown;
#endif
      std::string  m_name;                      
      unsigned int m_version;                   
      unsigned int m_connectionTimeOut;         
      std::string  m_password;                  
      std::string  m_reconnectPassword;         
      std::string  m_reservedPassword;          
     
      struct TimeStamp { long tv_sec; long tv_usec; };
      struct ServerClock  // [CHOSEN, not recovered] class and member names guessed
      {
          ServerClock();
          void reset();

          TimeStamp    m_start;
          TimeStamp    m_last;  // [CHOSEN, not recovered] not written here, use and type guessed
          unsigned int m_time;
      };
      ServerClock  m_clock;
      unsigned int m_processedPacketCount;  // [CHOSEN, not recovered] first of two zeroed counters, guessed
      unsigned int m_dword4B0;
      unsigned int m_reconnectPasswordSize;     
      unsigned int m_reservedPasswordSize;      
     
     
     
      unsigned int m_dword4BC;                  
      std::string  m_string4C0;                 
      Thread*      m_netServerThread;           
      Mutex        m_mutex;                     
                                                           
      Mutex        m_stopMutex;                 
      unsigned int m_totalTimeSeconds;          
      unsigned int m_lastUpdateMs;              
                                                           
                                                           
                                                           
      std::string  m_listenAddrPort;            
      unsigned int m_reconnectTimeout;          
      bool         m_bDebugNetwork;             
      Mutex        m_mutex4E4;                  
     
      SWConnection** m_swConnections;            
      bool         m_stopRequested;             
                                                           
      PacketFilter m_packetFilter;              
};

}  
}  
}  

#endif  
