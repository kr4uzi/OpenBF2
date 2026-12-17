#ifndef IO_NETWORK_PROTOCOLLAYER_NETSERVER_H
#define IO_NETWORK_PROTOCOLLAYER_NETSERVER_H

#include <string>
#include <deque>
#include <list>
#include <map>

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
typedef char check_sizeof_ConnectionStatus_____0x1C[(sizeof(ConnectionStatus) == 0x1C) ? 1 : -1];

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
    virtual void  send()                                                          = 0;
    virtual void  send(int)                                                       = 0;
    virtual void  receive(int*, unsigned char*, unsigned int*)                    = 0;
    virtual void  update(int*)                                                    = 0;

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

protected:

    ~INetServer() {}
};

bool readBasicHeader(BitStream* stream, unsigned char& connectionId, unsigned int& type);
bool writeBasicHeader(BitStream* stream, unsigned char connectionId, unsigned int type);

bool writeExtendedHeader(BitStream* stream, unsigned int localCounter,
                         unsigned int remoteCounter, unsigned int delayScaleFactor);
bool readExtendedHeader(BitStream* stream, unsigned int& localCounter,
                        unsigned int& remoteCounter, unsigned int& delayScaleFactor);

class NetServer;

}
}
}

#endif
