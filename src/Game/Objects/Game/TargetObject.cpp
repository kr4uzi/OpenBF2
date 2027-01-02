/* RECON: partial 33:1652 */ #line 1 "Game/Objects/Game/TargetObject.cpp"
 
#include <iostream>
#include "TargetObject.h"
#include "../ObjectTickArithmetic.h" // [CHOSEN, not recovered] include kept, its helpers now unused

#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"             
#include "../../../Core/System.h"                 
#include "../../../IO/Network/INetworkable.h"      
#include "../../IGameLogic.h"                     
#include "../../GameLogic/GameLogic.h"            
#include "../../../Scene/Object/ObjectManager.h"  
#include "../../../Scene/Object/ObjectUtil.h"     
#include "../../../Game/IGame.h"                   
#include "../../../Scene/Object/PlayerManager.h"    
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../IPlayer.h"                              
#include "../IObjectComponent.h"                     
#include "../GameLogicComp/IArmorGLComp.h"           
#include "../ObjectLayoutAccess.h"                  
#include "../TargetObjectTemplate.h"
#include "../PlayerControlObjectTemplate.h"
#include <map>

namespace dice {
namespace hfe {
namespace world {

 
TargetObject::TargetObject(const TargetObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
{
    m_template = objectTemplate;                  
    m_targetObjectId = -1;                        
    m_registeredWithGameLogic = false;            
    m_targetActive = false;                       
    m_notifyOnDeactivate = false;                 
    m_activatedTick = 0;                          
    m_targetPlayerId = -1;                        
     
    m_emptySinceTick = 0;                         
    m_occupantTeam = -1;                          
}

 
 
TargetObject::~TargetObject() {}

 
 
void TargetObject::destroy(bool force)
{
    if (m_registeredWithGameLogic)
    {
        m_registeredWithGameLogic = false;
        gameLogic->removeTargetObject(this);      
    }
    SimpleObject::destroy(force);
}

 
void TargetObject::init()
{
    Bundle::init();
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 0.0f);
}

 
 
 
 
 
 
void TargetObject::initNetworkableComp()
{
    if (getTemplate() && getTemplate()->getNetworkableInfo().compare("") != 0)
    {
        if (!setNetworkableComp(this, CID_TargetObjectNetworkable))
        {
            std::string message = formatString("Failed to create TargetObjectNetworkable");
            Debug(DEBUGTYPE_6, "Game/Objects/Game/TargetObject.cpp", 80) << message;
        }
    }
}

 
bool TargetObject::initTargetId()
{
    if (m_targetObjectId == -1)
    {
        if (getNetworkable())
        {
            m_targetObjectId = getNetworkable()->m_networkableId;
        }
        else
        {
            io::INetworkable* rootNetworkable = getRootParent(this)->getNetworkable();
            if (rootNetworkable)
                m_targetObjectId = rootNetworkable->m_networkableId;
        }

        if (m_targetObjectId == -1)
        {
            m_targetObjectId = static_cast<GameLogic*>(gameLogic)->m_targetObjectIdCounter++ - 10000;
            if (m_targetObjectId == -1)
            {
                if (assertionsEnabled)
                {
                    std::string message = formatString("Failed to create target id");
                    Debug(DEBUGTYPE_6, "Game/Objects/Game/TargetObject.cpp", 110) << message;
                }
                return false;
            }
        }
    }
    return true;
}

 
 
 
 
 
void TargetObject::handleMessage(TemplateMessage message, IPlayer* player, bool)
{
    if (message == static_cast<TemplateMessage>(29))
        initTargetId();
    updateActiveStatus(message, player);
}

 
 
void TargetObject::handleUpdate(float, unsigned int)
{
    if (m_template->timeToLive != -1.0f && m_targetActive && m_template->timeToLive > 0.0f)
    {
        if (m_activatedTick + m_template->timeToLiveTicks <
            static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            setTargetActive(false, true);
        }
    }
}

 
 
bool TargetObject::getTargetActive()
/* RECON: different 33:25556 */ {
    bool result = false;
    if (m_targetActive)
    {
        IObject* root = getRootParent(this);
        unsigned char flags = static_cast<unsigned char>(root->getFlags());
        if (((flags ^ 1u) & 1u) != 0)
            result = true;
    }
    return result;
}

int TargetObject::getTargetType() const { return m_template->targetType; }
int TargetObject::getTargetObjectId()   { return m_targetObjectId; }
int TargetObject::getTargetPlayerId() const /* RECON: unverified */ { return m_targetPlayerId; }
void TargetObject::setTargetPlayerId(int playerId) /* RECON: unverified */ { m_targetPlayerId = playerId; }

 
void findPlayerControlObjects(IObject* root, std::map<int, IPlayerControlObject*>& out);

static inline IArmorGLComp* findTargetArmor(IObject* object) // [CHOSEN, not recovered] inlined helper, name and form guessed
/* RECON: unverified */ {
    while (object) // [CHOSEN, not recovered] inlined helper body as found
    {
        IObjectComponent* component = object->getArmorComponent(); // [CHOSEN, not recovered] inlined helper body as found
        if (component) // [CHOSEN, not recovered] inlined helper body as found
            return static_cast<IArmorGLComp*>(component); // [CHOSEN, not recovered] inlined helper body as found
        object = object->getParent(); // [CHOSEN, not recovered] inlined helper body as found
    }
    return 0; // [CHOSEN, not recovered] inlined helper body as found
}

void TargetObject::updateActiveStatus(TemplateMessage message, IPlayer* player)
{
    if (!gameLogic->isServer())
    {
        if (!getTemplate()->getNetworkableInfo().empty())
            return;
    }
    const int m = static_cast<int>(message);
    if (m == 30)
        setTargetActive(false, true);
    bool active = true;
    IObject* root = getRootParent(this);
    if (m_template->disableWhenWreck)
    {
        IArmorGLComp* armor = findTargetArmor(this); // [CHOSEN, not recovered] call of the guessed helper
        if (armor && armor->getStatus() == 1)
            active = false;
    }
    if (active && m_template->disableWhenEmptyVehicle)
    {
        std::map<int, IPlayerControlObject*> pcos;
        findPlayerControlObjects(root, pcos);
        bool occupied = false;
        std::map<int, IPlayerControlObject*>::iterator it = pcos.begin();
        if (it != pcos.end()) // [CHOSEN, not recovered] no increment in listing, plain if chosen
        {
            if (it->second->getOccupingPlayer()
                && (m != 3 || it->second->getOccupingPlayer() != player))
            {
                occupied = true;
                if (player)
                    m_occupantTeam = player->getTeam();
            }
        }
        if (!pcos.empty() && !occupied)
        {
            if (!m_targetActive)
            {
                active = false;
            }
            else
            {
                if (!m_emptySinceTick)
                    m_emptySinceTick = WorldPref::getTickCount();
                float delay = m_template->disableWhenEmptyVehicleDelay;
                if (IPlayer* local = playerManager->getLocalHumanPlayer())
                    if (local->getTeam() == m_occupantTeam)
                        delay = -1.0f;
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] platform split kept as found
                if (!(static_cast<unsigned int>(m_emptySinceTick) + delay * 30.0f // [CHOSEN, not recovered] negated form kept for the split
                        < static_cast<unsigned int>(WorldPref::getTickCount()))) // [CHOSEN, not recovered] negated form kept for the split
#else
                const float deadline = delay * 30.0f + static_cast<float>(m_emptySinceTick); // [CHOSEN, not recovered] other platform, kept as found
                if (static_cast<float>(WorldPref::getTickCount()) <= deadline) // [CHOSEN, not recovered] other platform, kept as found
#endif
                {
                    active = m_targetActive;
                    objectManager->postMessage(this, static_cast<TemplateMessage>(31), 2.0f);
                }
                else
                    active = false;
            }
        }
        else
        {
            m_emptySinceTick = 0;
        }
    }
    if (active != m_targetActive && (m_targetActive || !m_notifyOnDeactivate))
        setTargetActive(active, false);
}

void TargetObject::setTargetActive(bool active, bool notify)
{
    if (m_targetObjectId == -1)
        initTargetId();
    m_notifyOnDeactivate = notify;                                                    
    if (active)
    {
        if (!m_registeredWithGameLogic)
        {
            m_registeredWithGameLogic = true;
            gameLogic->addTargetObject(this);                                         
        }
        if (game->queryInterface(IID_IGameServer))
        {
            m_activatedTick = WorldPref::getTickCount();                             
            if (m_template->timeToLive != -1.0f)                                     
                updateFlags(0x800u, 0u);
        }
    }
    else
    {
        if (m_registeredWithGameLogic)
        {
            m_registeredWithGameLogic = false;
            gameLogic->removeTargetObject(this);                                      
        }
        if (m_template->disableWhenEmptyVehicle || m_template->disableWhenWreck)
            updateFlags(0u, 0x800u);
    }
    m_targetActive = active;
    m_emptySinceTick = 0;
}

#if DEDICATED
 
 
void TargetObject::addToNametagManager()
{
    IPlayer* player = playerManager->getLocalHumanPlayer();
    if (player)
    {
        IObject* vehicle = player->getVehicle();
        if (vehicle)
        {
            const IObjectTemplate* objectTemplate = object_detail::LayoutAccess::objectTemplate(vehicle);
            if (objectTemplate->getClassID() == CID_PlayerControlObjectTemplate)
            {
                if (static_cast<const PlayerControlObjectTemplate*>(objectTemplate)
                        ->watchesTargetObjectType(m_template->targetType))
                {
                    Debug(DebugTypeError, "Game/Objects/Game/TargetObject.cpp", 320, "")
                        << "SingletonServer::getINametagManager()->addTouchItem(this);";
                }
            }
        }
    }
}

static int stub_16(int*) /* RECON: stub 33:58899 */ { int a[40]; a[0] = 0; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; }  
void TargetObject::removeFromNametagManager()
{
    Debug(DebugTypeError, "Game/Objects/Game/TargetObject.cpp", 331)
        << "SingletonServer::getINametagManager()->removeItem(geom::TTTarget, this);";
}
#endif

}  
}  
}  
/* RECON: missing 33:14025 dice::hfe::world::TargetObjectTemplate::~TargetObjectTemplate */
/* RECON: missing 33:18909 dice::hfe::world::TargetObjectTemplate::queryImplementation */
/* RECON: missing 33:42585 _ZThn8_N4dice3hfe5world20TargetObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:48592 dice::hfe::world::TargetObjectTemplate::createObject */
/* RECON: missing 33:64075 dice::hfe::world::TargetObjectTemplate::getClassID */
/* RECON: missing 33:66985 dice::hfe::world::TargetObjectTemplate::~TargetObjectTemplate */
