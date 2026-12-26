/* RECON: partial 33:219 */ #line 1 "Game/Common/CreateObjectEvent.cpp"
#include <iostream>
#include "CreateObjectEvent.h"

#include "GameEvent.h"                        
#include "../IGame.h"                         
#include "../IGameServer.h"                   
#include "../../Core/Debug.h"                 
#include "../../Core/Ids.h"                   
#include "../../IO/BitStream.h"               

#include <cstdio>                             
#include <cstdlib>                            

#include "../IGameClient.h"                         
#include "../Objects/IObject.h"                    
#include "../../IO/Network/NetworkManager.h"       
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"   

namespace dice {
namespace hfe {

namespace {
const int GECreateObject = 6;       
const int GECreateKit    = 31;      
}  

CreateObjectEvent::CreateObjectEvent(unsigned int templateId, unsigned short networkableId, int defaultTeam,
                                     const Vec3& position, const Vec3& rotation)
/* RECON: different 33:46712 33:63496 */ {
    m_networkableId = networkableId;                  
    m_templateId    = templateId;                     
    m_position      = position;                       
    m_rotation      = rotation;                       
    m_mode          = 1;                              
    m_defaultTeam   = defaultTeam;                    
}

 
CreateObjectEvent::CreateObjectEvent(unsigned int templateId, unsigned short networkableId, unsigned int mode,
                                     int defaultTeam)
/* RECON: different 33:26086 33:47397 */ {
    m_networkableId = networkableId;
    m_templateId    = templateId;
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_rotation.x = m_rotation.y = m_rotation.z = 0.0f;
    m_defaultTeam   = defaultTeam;
    m_mode          = mode;
}

 
 
 
CreateObjectEvent::CreateObjectEvent()
    : m_templateId(0)
    , m_networkableId(0)
    , m_defaultTeam(0)
    , m_mode(1)
/* RECON: unverified */ {
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_rotation.x = m_rotation.y = m_rotation.z = 0.0f;
}

CreateKitEvent::CreateKitEvent()
    : m_kitTemplateId(0)
    , m_networkableId(0)
    , m_creationIndex(0)
    , m_chosenUnlockLevel(0)
/* RECON: unverified */ {
    m_position.x = m_position.y = m_position.z = 0.0f;
}

int CreateObjectEvent::getType() const /* RECON: different 33:51807 */ { return GECreateObject; }

CreateKitEvent::CreateKitEvent(unsigned int kitTemplateId, unsigned short networkableId, unsigned int creationIndex,
                               int chosenUnlockLevel, const Vec3& position)
/* RECON: different 33:29925 33:34350 */ {
    m_networkableId     = networkableId;              
    m_kitTemplateId     = kitTemplateId;              
    m_position          = position;                   
    m_creationIndex     = creationIndex;              
    m_chosenUnlockLevel = chosenUnlockLevel;          
}

int CreateKitEvent::getType() const /* RECON: different 33:23350 */ { return GECreateKit; }


namespace {

 
inline bool isApproximatelyZero(const Vec3& v)
/* RECON: unverified */ {
    const float eps = 1.1920929e-7f;
    return (v.x < 0.0f ? -v.x : v.x) <= eps
        && (v.y < 0.0f ? -v.y : v.y) <= eps
        && (v.z < 0.0f ? -v.z : v.z) <= eps;
}

 
 
void applyDefaultTeamToControlObject(unsigned short networkableId, int defaultTeam)
/* RECON: unverified */ {
    for (world::IObject* object = io::networkManager->getObject(networkableId);
         object;
         object = object->getParent())                                              
    {
        if (void* const pco = object->queryInterface(world::IID_IPlayerControlObject))    
        {
            static_cast<world::IPlayerControlObject*>(pco)->setDefaultTeam(defaultTeam);  
            break;
        }
    }
}

}  

void CreateObjectEvent::logInfo(bool, int) {}         
void CreateKitEvent::logInfo(bool, int)    {}         

 
 
void CreateObjectEvent::eventReceivedByRemote(void* connectionId)
/* RECON: different 33:22942 */ {
    game->confirmGhost(*static_cast<int*>(connectionId), m_networkableId);
}

void CreateKitEvent::eventReceivedByRemote(void* connectionId)
/* RECON: different 33:42144 */ {
    game->confirmGhost(*static_cast<int*>(connectionId), m_networkableId);
}

 
 
 
bool CreateObjectEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:55392 */ {
    unsigned int templateId = 0;
    stream->readBits(&templateId, 32);
    m_templateId = templateId;

    int networkableId = 0;
    stream->readBits(&networkableId, 16);
    m_networkableId = static_cast<unsigned short>(networkableId);

    int defaultTeam = 0;
    stream->readBits(&defaultTeam, 2);
    m_defaultTeam = defaultTeam;

    int hasExplicitMode = 0;
    stream->readBits(&hasExplicitMode, 1);
    if (hasExplicitMode == 1)
    {
        int mode = 0;
        stream->readBits(&mode, 8);
        m_mode = mode;                        
    }
    else
    {
        m_mode = 1;

        int hasPosition = 0;
        stream->readBits(&hasPosition, 1);
        if (hasPosition == 1)
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            stream->readBits(&x, 32);
            stream->readBits(&y, 32);
            stream->readBits(&z, 32);
            m_position.x = x; m_position.y = y; m_position.z = z;
        }
        else
        {
            m_position.x = 0.0f; m_position.y = 0.0f; m_position.z = 0.0f;
        }

        int hasRotation = 0;
        stream->readBits(&hasRotation, 1);
        if (hasRotation == 1)
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            stream->readBits(&x, 32);
            stream->readBits(&y, 32);
            stream->readBits(&z, 32);
            m_rotation.x = x; m_rotation.y = y; m_rotation.z = z;
        }
        else
        {
            m_rotation.x = 0.0f; m_rotation.y = 0.0f; m_rotation.z = 0.0f;
        }
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool CreateObjectEvent::serialize(io::BitStream* stream)
/* RECON: different 33:25459 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    unsigned int templateId = m_templateId;
    stream->writeBits(&templateId, 32);

    int networkableId = m_networkableId;
    stream->writeBits(&networkableId, 16);

    int defaultTeam = m_defaultTeam;
    stream->writeBits(&defaultTeam, 2);

    const bool explicitMode = (m_mode != 1);
    if (explicitMode) { int one = 1; stream->writeBits(&one,  1); }
    else              { int zero = 0; stream->writeBits(&zero, 1); }

    if (explicitMode)
    {
        int mode = static_cast<int>(m_mode);
        stream->writeBits(&mode, 8);
    }
    else
    {
        m_mode = 1;                           

        const bool sendPosition = !isApproximatelyZero(m_position);
        if (sendPosition) { int one = 1; stream->writeBits(&one,  1); }
        else              { int zero = 0; stream->writeBits(&zero, 1); }
        if (sendPosition)
        {
            stream->writeBits(&m_position.x, 32);
            stream->writeBits(&m_position.y, 32);
            stream->writeBits(&m_position.z, 32);
        }

        const bool sendRotation = !isApproximatelyZero(m_rotation);
        if (sendRotation) { int one = 1; stream->writeBits(&one,  1); }
        else              { int zero = 0; stream->writeBits(&zero, 1); }
        if (sendRotation)
        {
            stream->writeBits(&m_rotation.x, 32);
            stream->writeBits(&m_rotation.y, 32);
            stream->writeBits(&m_rotation.z, 32);
        }
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
void CreateObjectEvent::executeClient()
/* RECON: different 33:39466 */ {
    void* const gameClient = game->queryInterface(IID_IGameClient);
    if (!gameClient)
        return;                               

    if (m_mode <= 1)
    {
        if (!static_cast<IGameClient*>(gameClient)->createObject(m_templateId, m_networkableId,
                                                                &m_position, &m_rotation))    
        {
            Debug(DEBUGTYPE_6, "Game/GameEvents/CreateObjectEvent.cpp", 159, "")
                << "Failed to create requested object templ id" << static_cast<int>(m_templateId)
                << " obj id " << static_cast<int>(m_networkableId);
        }
    }
    else
    {
        for (unsigned int i = 0; i < m_mode; ++i)
        {
            Vec3 zeroPosition; zeroPosition.x = zeroPosition.y = zeroPosition.z = 0.0f;
            Vec3 zeroRotation; zeroRotation.x = zeroRotation.y = zeroRotation.z = 0.0f;
            if (static_cast<IGameClient*>(gameClient)->createObject(m_templateId,
                                        static_cast<unsigned short>(m_networkableId + i),
                                        &zeroPosition, &zeroRotation) != true)                
            {
                Debug(DEBUGTYPE_6, "Game/GameEvents/CreateObjectEvent.cpp", 151, "")
                    << "Failed to create requested multispawnedobject templ id"
                    << static_cast<int>(m_templateId)
                    << " obj id" << static_cast<int>(m_networkableId)
                    << " index " << static_cast<int>(i);
            }
        }
    }

    applyDefaultTeamToControlObject(m_networkableId, m_defaultTeam);    
}

 
 
bool CreateKitEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:62237 */ {
    unsigned int kitTemplateId = 0;
    stream->readBits(&kitTemplateId, 32);
    m_kitTemplateId = kitTemplateId;

    int networkableId = 0;
    stream->readBits(&networkableId, 16);
    m_networkableId = static_cast<unsigned short>(networkableId);

    float x = 0.0f, y = 0.0f, z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);
    m_position.x = x; m_position.y = y; m_position.z = z;

    int creationIndex = 0;
    stream->readBits(&creationIndex, 4);
    m_creationIndex = creationIndex;

    int unlockLevel = 0;
    stream->readBits(&unlockLevel, 4);
    m_chosenUnlockLevel = unlockLevel - 1;           

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool CreateKitEvent::serialize(io::BitStream* stream)
/* RECON: different 33:23427 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    unsigned int kitTemplateId = m_kitTemplateId;
    stream->writeBits(&kitTemplateId, 32);

    int networkableId = m_networkableId;
    stream->writeBits(&networkableId, 16);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);
    stream->writeBits(&m_position.z, 32);

    int creationIndex = static_cast<int>(m_creationIndex);
    stream->writeBits(&creationIndex, 4);

    int unlockLevel = m_chosenUnlockLevel + 1;       
    stream->writeBits(&unlockLevel, 4);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
void CreateKitEvent::executeClient()
/* RECON: different 33:29071 */ {
    void* const gameClient = game->queryInterface(IID_IGameClient);
    if (!gameClient)
        return;                               

    const bool ok = static_cast<IGameClient*>(gameClient)->createKit(                   
        m_kitTemplateId, m_networkableId, m_creationIndex, m_chosenUnlockLevel,
        &m_position, Vec3::getZero());
    if (!ok)
    {
        Debug(DEBUGTYPE_7, "Game/GameEvents/CreateKitEvent.cpp", 122, "")
            << "Failed to create requested kit templ id" << static_cast<int>(m_kitTemplateId)
            << " obj id " << static_cast<int>(m_networkableId)
            << " kid id " << static_cast<int>(m_creationIndex);
    }
}

}  
}  
