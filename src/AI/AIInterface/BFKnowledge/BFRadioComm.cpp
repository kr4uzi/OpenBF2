/* RECON: partial 33:4201 */ #line 1 "AI/AIInterface/BFKnowledge/BFRadioComm.cpp"
 

#include "BFRadioComm.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h"
#include "../../../Core/EventManager.h"
#include "../../../Game/IEventListener.h"                     
#include "../../../Game/GameEvents/RadioMessageEvent.h"       

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
IBFRadioComm::IBFRadioComm()
/* RECON: different 33:26878 33:56427 */ {
    if (!CommonSingletonServer::m_iBFRadioComm)
        classManager->registerSimpleSingleton(std::string("IBFRadioComm"), this);
}

 
IBFRadioComm::~IBFRadioComm()
/* RECON: unverified 33:12767 33:17875 33:41365 */ {
    if (CommonSingletonServer::m_iBFRadioComm == this)
        classManager->unregisterSimpleSingleton(std::string("IBFRadioComm"));
}

BFRadioComm::BFRadioComm()
{
}

BFRadioComm::~BFRadioComm()
{
}

 
 
 
 
 
 
 
int BFRadioComm::sendAIRadioMessage(int playerId, ChannelMessageType channel, AIRadioChannelType type, unsigned char a, int b, unsigned char c, unsigned char d)
/* RECON: different 33:57314 */ {
    int engineChannel;
    switch (static_cast<int>(type))
    {
    case 0: engineChannel = 6; break;
    case 1: engineChannel = 7; break;
    case 2: engineChannel = 8; break;
    case 3: engineChannel = 3; break;
    case 4: engineChannel = 2; break;
    case 5: engineChannel = 4; break;
    case 6: engineChannel = 10; break;
    case 7: engineChannel = 11; break;
    case 8: engineChannel = 14; break;
    default:
        engineChannel = 19;
        Debug(DebugTypeError, __FILE__, 77, "") << "Unknown AI radio channel number "
                                                  << static_cast<int>(type);    
        break;
    }
    EventNode* const event = checkPointer(new RadioMessageReceivedEvent(
        playerId, a, static_cast<unsigned char>(b), c, d, engineChannel, static_cast<int>(channel)));
    return static_cast<int>(eventManager->postEvent(ECNetwork, event, 0.0f));
}

}  
}  
}  
