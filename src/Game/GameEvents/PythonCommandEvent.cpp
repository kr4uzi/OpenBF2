/* RECON: partial 33:409 */ #line 1 "Game/GameEvents/PythonCommandEvent.cpp"
#include <iostream>
#line 1
#include "PythonCommandEvent.h"

#include <vector>

#include "../Objects/IPlayer.h"                   
#include "../Python/PyRef.h"
#include "../Python/PythonHost.h"                 
#include "../Main/Game.h"
#include "../../Core/EventManager.h"              
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GEPythonCommand = 49;

 
 
const int SCRIPT_EVENT_PYTHON_COMMAND = 34;       

 
const int HUD_COMMAND_ID   = 100;
const unsigned int NOTIFY_HUD_62 = 62u;           
const unsigned int NOTIFY_HUD_61 = 61u;           
}  

 
 
PythonCommandEvent::PythonCommandEvent()
    : GameEvent()
/* RECON: unverified */ {
    for (int i = 0; i < MaxArgs; ++i)
        m_args[i] = 0;
}

 
 
PythonCommandEvent::PythonCommandEvent(int commandId, int playerId, bool executeLocally,
                                       bool asClient, int arg0, int arg1, int arg2, int arg3)
    : GameEvent()
    , m_playerId(playerId)                                    
    , m_commandId(commandId)                                  
/* RECON: different 33:14078 33:57185 */ {
    m_args[0] = arg0;                                         
    m_args[1] = arg1;
    m_args[2] = arg2;
    m_args[3] = arg3;

    int last = MaxArgs - 1;
    while (last >= 0 && m_args[last] == 0)
        --last;
    m_argCount = last + 1;                                    

    if (executeLocally)
    {
        if (asClient)
            executeClient();
        else
            executeServer(0);                                 
    }
}

int PythonCommandEvent::getType() const
/* RECON: different 33:36295 */ {
    return GEPythonCommand;
}

 
 
void PythonCommandEvent::executeClient()
/* RECON: different 33:31625 */ {
    std::vector<int> unusedArgs;                  
    for (int i = 0; i < MaxArgs; ++i)
        unusedArgs.push_back(m_args[i]);

    if (m_commandId != HUD_COMMAND_ID)
        return;

    world::IPlayer* a = world::playerManager->getPlayerFromId(m_args[1]);          
    world::IPlayer* b = world::playerManager->getPlayerFromId(m_args[2]);

    if (m_args[0] == 0 || m_args[0] == 1)
    {
        if (b && a && b != a && b == world::playerManager->getLocalHumanPlayer())   
            eventManager->postEvent(ECHud, NOTIFY_HUD_62, &m_args[0], 0.0f);
    }
    else if (m_args[0] == 2)
    {
        if (a && a == world::playerManager->getLocalHumanPlayer() &&
            b && !b->getIsAIPlayer())                                              
            eventManager->postEvent(ECHud, NOTIFY_HUD_61, &m_args[0], 0.0f);
    }
}

 
 
bool PythonCommandEvent::executeServer(int  )
/* RECON: different 33:29744 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return true;

    std::vector<int> args;
    for (int i = 0; i < MaxArgs; ++i)
        args.push_back(m_args[i]);

    {
        python::PyRef pyArgs = python::buildArgs(m_commandId, player, args);
        python::pythonHost()->handleEvent(
            static_cast<ScriptEvent>(SCRIPT_EVENT_PYTHON_COMMAND), pyArgs.get());
    }

#if !DEDICATED
     
    world::IPlayer* a = world::playerManager->getPlayerFromId(m_args[1]);
    world::IPlayer* b = world::playerManager->getPlayerFromId(m_args[2]);
    if (!isDedicated() && m_commandId == HUD_COMMAND_ID)
    {
        if (m_args[0] == 0 || m_args[0] == 1)
        {
            bool punished = m_args[0] == 1;
            if (b && a && b != a && b == world::playerManager->getLocalHumanPlayer())
                eventManager->postEvent(ECHud, NOTIFY_HUD_62, &punished, 0.0f);
        }
        else if (m_args[0] == 2)
        {
            if (a == world::playerManager->getLocalHumanPlayer() && b && !b->getIsAIPlayer())
                eventManager->postEvent(ECHud, NOTIFY_HUD_61, &m_args[0], 0.0f);
        }
    }
#else
     
    world::playerManager->getPlayerFromId(m_args[1]);
    world::playerManager->getPlayerFromId(m_args[2]);
#endif

    return true;
}

 
 
 
bool PythonCommandEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:55000 */ {
    int commandId = 0;
    stream->readBits(&commandId, 32);
    m_commandId = commandId;

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    int argCount = 0;
    stream->readBits(&argCount, 4);               

    for (int i = 0; i < argCount; ++i)
    {
        if (i < MaxArgs)
        {
            int value = 0;
            stream->readBits(&value, 32);
            m_args[i] = value;
        }
        else
        {
            stream->skipBits(32);                 
        }
    }

    m_argCount = (argCount > MaxArgs) ? MaxArgs : argCount;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
bool PythonCommandEvent::serialize(io::BitStream* stream)
/* RECON: different 33:56262 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int commandId = m_commandId;
    stream->writeBits(&commandId, 32);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int argCount = m_argCount;
    stream->writeBits(&argCount, 4);

    for (int i = 0; i < m_argCount && i < MaxArgs; ++i)
    {
        int value = m_args[i];
        stream->writeBits(&value, 32);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
/* RECON: missing 33:14906 dice::hfe::python::to_py */
/* RECON: missing 33:33889 dice::hfe::python::buildArgs */
