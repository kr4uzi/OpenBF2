/* RECON: partial 33:4579 */ #line 1 "IO/Network/INetworkable.cpp"
 

#include "INetworkable.h"
#include "NetworkableInfo.h"      
#include "ProtocolLayer/PResult.h"

#include <istream>
#include <ostream>
#include <string>

namespace dice {
namespace hfe {
namespace io {

 
void INetworkable::addedToManager()
{
}

 

 
 
 
void INetworkable::setGhostActive(bool active)
{
    m_ghostActive = active;
}

 
void INetworkable::setNetworkableInfo(INetworkableInfo* info)
/* RECON: unverified */ {
    m_networkableInfo = info;
    if (info)
        m_basePriority = info->getBasePriority();
}

 
 
UpdateInterval INetworkable::getAverageUpdateDeltaTime() const
{
    return 0.0f;
}

 
unsigned int INetworkable::getMinimumBitSize() const
{
    return 0;
}

 

 
 
 
INetworkable::INetworkable()
{
    m_networkableId   = 0;         
    m_networkableInfo = 0;         
    m_ghostActive     = true;      
    m_basePriority    = 1.0f;      
    m_isInNetwork     = true;      
    m_networkableObject = 0;       
}

 
 
INetworkable::~INetworkable()
{
}

 
void INetworkable::removedFromManager()
{
    m_networkableId = 0;
}

 
void INetworkable::reset()
{
}

 
std::ostream& operator<<(std::ostream& out, PredictionMode mode)
{
    switch (mode)
    {
    case PMLinear:
        out << "PMLinear";
        break;
    case PMCubic:
        out << "PMCubic";
        break;
    case PMUsePhysics:
        out << "PMUsePhysics";
        break;
    case PMNone:
    default:
        out << "PMNone";
        break;
    }
    return out;
}

 
std::istream& operator>>(std::istream& in, PredictionMode& mode)
{
    std::string token;
    in >> token;
    mode = PMNone;
    if (token.compare("PMNone") == 0)             mode = PMNone;
    else if (token.compare("PMLinear") == 0)      mode = PMLinear;
    else if (token.compare("PMCubic") == 0)       mode = PMCubic;
    else if (token.compare("PMUsePhysics") == 0)  mode = PMUsePhysics;
    return in;
}

std::ostream& operator<<(std::ostream& stream, PResult result)
/* RECON: different 33:49336 */ {
    switch (static_cast<int>(result))
    {
    case 0: stream << "PROk"; break;
    case 1: stream << "PRNewConnection"; break;
    case 2: stream << "PRServerIsFull"; break;
    case 4: stream << "PRConnectFailed"; break;
    case 5: stream << "PRInvalidParam"; break;
    case 6: stream << "PRSocketFailed"; break;
    case 7: stream << "PRAllocFailed"; break;
    case 8: stream << "PRNoPacket"; break;
    case 9: stream << "PRFailed"; break;
    case 10: stream << "PRTimeOut"; break;
    case 11: stream << "PRIgnored"; break;
    case 12: stream << "PRSystem"; break;
    case 13: stream << "PRDisconnect"; break;
    case 14: stream << "PRRecvBufferOverflow"; break;
    case 15: stream << "PRSendBufferOverflow"; break;
    case 16: stream << "PRPacketTooBig"; break;
    case 17: stream << "PRInvalidPassword"; break;
    case 18: stream << "PRConnecting"; break;
    case 30: stream << "PRInvalidReservedPassword"; break;
    default: stream << "Unknown"; break;
    }
    return stream;
}

}  
}  
}  
