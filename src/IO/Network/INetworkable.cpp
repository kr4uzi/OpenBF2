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

 
std::ostream& operator<<(std::ostream& stream, PResult result)
/* RECON: different 33:49336 */ {
    const char* text;
    switch (static_cast<int>(result))
    {
    case 0: text = "PROk"; break;
    case 1: text = "PRNewConnection"; break;
    case 2: text = "PRServerIsFull"; break;
    case 4: text = "PRConnectFailed"; break;
    case 5: text = "PRInvalidParam"; break;
    case 6: text = "PRSocketFailed"; break;
    case 7: text = "PRAllocFailed"; break;
    case 8: text = "PRNoPacket"; break;
    case 9: text = "PRFailed"; break;
    case 10: text = "PRTimeOut"; break;
    case 11: text = "PRIgnored"; break;
    case 12: text = "PRSystem"; break;
    case 13: text = "PRDisconnect"; break;
    case 14: text = "PRRecvBufferOverflow"; break;
    case 15: text = "PRSendBufferOverflow"; break;
    case 16: text = "PRPacketTooBig"; break;
    case 17: text = "PRInvalidPassword"; break;
    case 18: text = "PRConnecting"; break;
    case 30: text = "PRInvalidReservedPassword"; break;
    default: text = "Unknown"; break;
    }
    stream << text;
    return stream;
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

 
void INetworkable::setNetworkableInfo(INetworkableInfo* info)
/* RECON: unverified */ {
    m_networkableInfo = info;
    if (info)
        m_basePriority = info->getBasePriority();
}

 
 
INetworkable::~INetworkable()
/* RECON: different 33:55378 33:61514 33:66610 */ {
}

 
void INetworkable::addedToManager()
{
}

 

 
 
 
void INetworkable::removedFromManager()
{
    m_networkableId = 0;
}

 
 
void INetworkable::reset()
{
}

 
void INetworkable::setGhostActive(bool active)
{
    m_ghostActive = active;
}

 
UpdateInterval INetworkable::getAverageUpdateDeltaTime() const
{
    return 0.0f;
}

 
unsigned int INetworkable::getMinimumBitSize() const
{
    return 0;
}

 
std::istream& operator>>(std::istream& in, PredictionMode& mode)
/* RECON: different 33:61716 */ {
    std::string token;
    in >> token;
    mode = PMNone;
    if (token.compare("PMNone") == 0)             mode = PMNone;
    else if (token.compare("PMLinear") == 0)      mode = PMLinear;
    else if (token.compare("PMCubic") == 0)       mode = PMCubic;
    else if (token.compare("PMUsePhysics") == 0)  mode = PMUsePhysics;
    return in;
}

std::ostream& operator<<(std::ostream& out, PredictionMode mode)
/* RECON: different 33:24510 */ {
    if (mode == PMLinear)           out << "PMLinear";
    else if (mode == PMCubic)       out << "PMCubic";
    else if (mode == PMUsePhysics)  out << "PMUsePhysics";
    else                            out << "PMNone";
    return out;
}

}  
}  
}  
