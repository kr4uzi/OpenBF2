/* RECON: partial 33:2045 */ #line 1 "Game/Objects/GameLogicComp/RadioGLComp.cpp"
 

#include "RadioGLComp.h"

#include <cstring>
#include <string>

#include "../RadioGLCompTemplate.h"
#include "../IObject.h"
#include "../IPlayer.h"
#include "../Weapons/GenericFireArm.h"
#include "../../IGame.h"                        
#include "../../IGameLogic.h"                   
#include "../../../Scene/Object/PlayerManager.h"    
#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
IPlayer* radioCompOwnerPlayer(IObject* object)
/* RECON: unverified */ {
    return static_cast<GenericFireArm*>(object)->getPlayer();
}

 
 
 
 
RadioGLComp::RadioGLComp(RadioGLCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_failMessageEnabled(true)
    , m_useMessageEnabled(true)
    , m_playRepairedLatch(false)
    , m_playDestroyedLatch(true)
{
}

 
RadioGLComp::~RadioGLComp()
/* RECON: different 33:19289 33:23382 33:61022 */ {
}

 
 
 
void RadioGLComp::addRef()  { ++m_refCount; }
int  RadioGLComp::getRef()  { return m_refCount; }

int RadioGLComp::release()
/* RECON: different 33:26046 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
void* RadioGLComp::queryInterface(unsigned int iid) const
/* RECON: different 33:43665 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent || iid == IID_IRadioGLComp)
        return const_cast<RadioGLComp*>(this);
    return 0;
}

unsigned int RadioGLComp::getInterfaceID() const  { return IID_IRadioGLComp; }

 
void RadioGLComp::init(IObject* object)       { m_object = object; }
void RadioGLComp::setObject(IObject* object)  { m_object = object; }
IObject* RadioGLComp::getObject() const       { return m_object; }

void RadioGLComp::handleUpdate(float)         {}                                      

 
 
 
void* RadioGLComp::getGLInfo()
{
    return &m_template->m_failMessage;
}

 
 
bool RadioGLComp::hasUpdate()
{
    return false;
}

 
 
 
 
bool RadioGLComp::is1P()
/* RECON: different 33:26465 */ {
    IObject* object = m_object;
    if (!object)
        return false;

    IPlayer* player = radioCompOwnerPlayer(object);       
    if (!player)
        return false;

    return player->hasFirstPersonView()                                   
        || (gameLogic->isServer() && player->getIsAIPlayer());            
}

 
 
 
 
 
void RadioGLComp::playFailMessage(bool warn)
/* RECON: different 33:10917 */ {
    if (is1P() && warn && getFailMessageEnabled())                        
    {
        std::string message = m_template->getFailMessage();               
        if (message.length())
        {
            IObject* object = m_object;
            if (object)
            {
                IPlayer* player = radioCompOwnerPlayer(object);           
                if (player)
                {
                    if ((gameLogic->isServer() && player->getIsAIPlayer())
                        || playerManager->getLocalHumanPlayer() == player)
                    {
                        game->radioMessage(TCLocalTeam, message, player, player->getId(), true, false);
                    }
                }
            }
            setFailMessageEnabled(false);                                 
        }
    }
}

 
 
 
 
void RadioGLComp::playUseMessage(bool warn)
/* RECON: different 33:26089 */ {
    if (is1P() && warn && getUseMessageEnabled())                         
    {
        std::string message = m_template->getUseMessage();                
        if (message.length())
        {
            IObject* object = m_object;
            if (object)
            {
                IPlayer* player = radioCompOwnerPlayer(object);           
                if (player)
                {
                    if ((gameLogic->isServer() && player->getIsAIPlayer())
                        || playerManager->getLocalHumanPlayer() == player)
                    {
                        const bool bypassSpamCheck =
                            message.find("AUTO_", 0, std::strlen("AUTO_")) != std::string::npos;
                        game->radioMessage(TCLocalTeam, message, player, player->getId(), true,
                                           bypassSpamCheck);
                    }
                }
            }
            setUseMessageEnabled(false);                                  
        }
    }
}

 
 
 
 
 
void RadioGLComp::playRepairedMessage()
/* RECON: unverified 33:60030 */ {
    if (m_playRepairedLatch)
    {
        game->localRadioMessage(TCCommander, m_template->getRepairedMessage());     
        m_playRepairedLatch = false;
        m_playDestroyedLatch = true;
    }
}

void RadioGLComp::playDestroyedMessage()
/* RECON: unverified 33:54752 */ {
    if (m_playDestroyedLatch)
    {
        game->localRadioMessage(TCCommander, m_template->getDestroyedMessage());    
        m_playDestroyedLatch = false;
        m_playRepairedLatch = true;
    }
}

 
 
 
 
void RadioGLComp::setFailMessageEnabled(bool enabled)
{
    if (is1P())
        m_failMessageEnabled = enabled;
}

void RadioGLComp::setUseMessageEnabled(bool enabled)
{
    if (is1P())
        m_useMessageEnabled = enabled;
}

bool RadioGLComp::getFailMessageEnabled()  { return m_failMessageEnabled; }
bool RadioGLComp::getUseMessageEnabled()   { return m_useMessageEnabled; }

}  
}  
}  
