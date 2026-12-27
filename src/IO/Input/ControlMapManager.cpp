/* RECON: partial 33:4704 */ #line 1 "IO/Input/ControlMapManager.cpp"
 

#include "ControlMapManager.h"
#include "../../Core/ClassManager.h"        
#include "../../Core/Ids.h"                 

#include "../../Core/System.h"              
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include "../../Platform/Host/ClientHost.h"  
#endif

#include <utility>                          

namespace dice {
namespace hfe {

extern ClassManager* classManager;          

namespace io {

 
extern IBase* controlMapManager;         
extern IBase* inputDeviceManager;        

 

 
ControlMapManager::ControlMapManager()
    : m_refCount(1)
    , m_byId()                   
    , m_nextId(0)
    , m_byName(3011)             
    , m_active(0)
/* RECON: different 33:22697 33:46248 */ {
}

 
 
ControlMapManager::~ControlMapManager()
{
     
}

 

 
void ControlMapManager::update(float deltaTime)
/* RECON: different 33:31961 */ {
    std::map<int, IControlMap*>::iterator it;
    for (it = m_byId.begin(); it != m_byId.end(); ++it)
    {
        it->second->update(deltaTime);
    }
}


IControlMap* ControlMapManager::getControlMap(const std::string& name) const
/* RECON: different 33:64883 */ {
    const IControlMap* map = 0;                  
    if (name.empty())
        return 0;
    m_byName.get(name, map);                     
    return const_cast<IControlMap*>(map);
}

 
 
IControlMap* ControlMapManager::getControlMap(int id) const
{
    std::map<int, IControlMap*>::const_iterator it = m_byId.find(id);
    if (it == m_byId.end())
        return 0;
    return it->second;
}

 
void ControlMapManager::deleteControlMap(const std::string& name)
{
    IControlMap* map = this->getControlMap(name);
    this->deleteControlMap(map);
}

 

 
void ControlMapManager::deleteControlMap(int id)
{
    IControlMap* map = this->getControlMap(id);          
    this->deleteControlMap(map);                         
}

 
 
void ControlMapManager::deleteControlMap(const IControlMap* map)
/* RECON: different 33:42608 */ {
    if (!map)
        return;
    m_byName.remove(map->getName());
    m_byId.erase(map->getID());
}

 
IControlMap* ControlMapManager::getActive() const
{
    return m_active;
}

 
void ControlMapManager::setActive(const std::string& name)
{
    IControlMap* map = this->getControlMap(name);        
    this->setActive(map);                                
}

 
void ControlMapManager::setActive(const IControlMap* map)
{
    m_active = const_cast<IControlMap*>(map);            
    this->applyActive();                                 
}

 
IControlMap* ControlMapManager::create(const std::string& name)
/* RECON: different 33:23307 */ {
    if (m_byName.exists(name, m_byName.bucketOf(name)))          
    {
        const IControlMap* existing = 0;
        m_byName.get(name, existing);                            
        setActive(existing);                                     
        return const_cast<IControlMap*>(existing);
    }

    IControlMap* map = static_cast<IControlMap*>(
        classManager->createInstance(CID_ControlMap, IID_IControlMap, 0));    
    if (!map)
    {
        setActive(static_cast<const IControlMap*>(0));            
        return 0;
    }

    map->setName(name);                                           

    const unsigned int bucket = m_byName.bucketOf(name);          
    if (!m_byName.exists(name, bucket))                           
        m_byName.insert(name, map, bucket);

    map->setID(m_nextId++);                                       
    m_byId.insert(std::make_pair(map->getID(), map));             
    setActive(map);                                               
    return map;
}

 
void ControlMapManager::addRef()
{
    ++m_refCount;
}

 
 
 
 
int ControlMapManager::getRef()
{
    return m_refCount;
}

 
int ControlMapManager::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;

    if (count == 0)
        delete this;                     

    return count;
}


void* ControlMapManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ControlMapManager*>(this);
    if (iid == IID_IControlMapManager)
        return const_cast<ControlMapManager*>(this);
    return 0;
}

const int playerInputAllowDuplicate[] = {
    PICameraX, PICameraY, PIMouseLookX, PIMouseLookY, PINextItem, PIPrevItem, PINone
};
const int gameInputAllowDuplicate[] = {
    GIRightShift, GILeftShift, GIRightCtrl, GILeftCtrl, GIRightAlt, GIOk, GIAltOk, GIMouseLookX,
    GIMouseLookY, GIMouseWheelUp, GIMouseWheelDown, GISelectAll, GIDeselectAll, GIUp, GIDown,
    GILeft, GIRight, GIBack, GIPageUp, GIPageDown, GIMenuSelect0, GIMenuSelect1, GIMenuSelect2,
    GIMenuSelect3, GIMenuSelect4, GIMenuSelect5, GIMenuSelect6, GIMenuSelect7, GIMenuSelect8,
    GIMenuSelect9, GIToggleFreeCamera, GIDelete, GINone
};

 
bool ControlMapManager::allowDuplicate(int id, bool playerMap)
{
    if (playerMap)
    {
        for (int i = 0; playerInputAllowDuplicate[i] != PINone; ++i)
            if (id == playerInputAllowDuplicate[i])
                return true;
    }
    else
    {
        for (int i = 0; gameInputAllowDuplicate[i] != GINone; ++i)
            if (id == gameInputAllowDuplicate[i])
                return true;
    }
    return false;
}

 
 
 
 
 
 
 
 
 
int ControlMapManager::mapNextInput(IControlMap* map, int id, bool alternate, bool isAxis,
                                    bool negative, bool playerMap, std::string& out)
/* RECON: different 33:54561 */ {
    if (map == 0)
        return 2;

    IInputDeviceManager* devices = static_cast<IInputDeviceManager*>(static_cast<void*>(inputDeviceManager));
    const float start = static_cast<float>(g_system->getWallClockTime());            
    for (;;)
    {
        const float now = static_cast<float>(g_system->getWallClockTime());
        if (start + 10.0f <= now)
            return 2;
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
         
         
         
        (void) host::ClientHost::instance().pumpEvents();
#endif
        devices->update(0.1f);                                                        
        devices->update(-1.0f);
        std::map<InputDeviceFlags, IInputDevice*>& all =
            *static_cast<std::map<InputDeviceFlags, IInputDevice*>*>(devices->getAllDevices());  
        for (std::map<InputDeviceFlags, IInputDevice*>::iterator it = all.begin(); it != all.end(); ++it)
        {
            InputDeviceAxes axis;
            InputDeviceButtons button;
            InputDeviceKeys key;
            bool inverted;
            if (!it->second->getNextInput(axis, button, key, inverted))              
                continue;

            DuplicateKeyVector dups;
            if (!isAxis && axis != 15)           
                continue;

            if (key == 1)                        
            {
                map->reset(id, !negative, negative, alternate);                      
                if (playerMap && id == PIThrottle && !negative && !alternate)
                    map->reset(PIAltSprint, true, true, false);
                return 0;
            }

            IControlMap* playerDefault = this->getControlMap(std::string("_defaultPlayerInputControlMap"));
            IControlMap* gameDefault = this->getControlMap(std::string("_defaultGameControlMap"));
            InputDeviceFlags device = it->first;

            if (map->findDuplicate(device, axis, button, key, dups))                  
            {
                for (unsigned int i = 0; i < dups.ids.size(); ++i)
                {
                    if (dups.ids[i] == id && dups.negative[i] == negative && dups.alternate[i] == alternate)
                        continue;                
                    if (!allowDuplicate(dups.ids[i], playerMap))
                    {
                        out = map->getName();                                         
                        return 1;
                    }
                }
                dups.ids.resize(0);
                dups.negative.resize(0);
                dups.alternate.resize(0);
            }

            if (map == gameDefault || map == playerDefault)
            {
                 
                for (std::map<int, IControlMap*>::iterator m = m_byId.begin(); m != m_byId.end(); ++m)
                {
                    IControlMap* other = m->second;
                    if (other == map || other->getName()[0] != '_')
                        continue;
                    if (!other->findDuplicate(device, axis, button, key, dups))
                        continue;
                    for (unsigned int i = 0; i < dups.ids.size(); ++i)
                    {
                        if (!allowDuplicate(dups.ids[i], other != gameDefault))
                        {
                            out = other->getName();
                            return 1;
                        }
                    }
                    dups.ids.resize(0);
                    dups.negative.resize(0);
                    dups.alternate.resize(0);
                }
            }
            else
            {
                if (gameDefault && gameDefault->findDuplicate(device, axis, button, key, dups))
                {
                    for (unsigned int i = 0; i < dups.ids.size(); ++i)
                    {
                        if (!allowDuplicate(dups.ids[i], !playerMap))
                        {
                            out = gameDefault->getName();
                            return 1;
                        }
                    }
                    dups.ids.resize(0);
                    dups.negative.resize(0);
                    dups.alternate.resize(0);
                }
                if (playerDefault && playerDefault->findDuplicate(device, axis, button, key, dups))
                {
                    for (unsigned int i = 0; i < dups.ids.size(); ++i)
                    {
                        if (!allowDuplicate(dups.ids[i], playerMap))
                        {
                             
                             
                            out = gameDefault->getName();
                            return 1;
                        }
                    }
                    dups.ids.resize(0);
                    dups.negative.resize(0);
                    dups.alternate.resize(0);
                }
            }

            if (key == 0)
            {
                if (button == 0)
                {
                    if (isAxis && axis != 15)
                        map->addAxisMapping(id, device, axis, inverted != negative, alternate);        
                }
                else if (isAxis)
                {
                    map->addAxisMapping(id, device,
                                        negative ? static_cast<InputDeviceButtons>(0) : button,
                                        negative ? button : static_cast<InputDeviceButtons>(0),
                                        alternate);                                                    
                }
                else
                {
                    map->addTriggerMapping(id, device, button, this->getRepeatRate(id, playerMap),
                                           alternate);                                                 
                }
            }
            else if (isAxis)
            {
                map->addAxisMapping(id, device,
                                    negative ? static_cast<InputDeviceKeys>(0) : key,
                                    negative ? key : static_cast<InputDeviceKeys>(0),
                                    alternate);                                                        
            }
            else
            {
                map->addTriggerMapping(id, device, key, this->getRepeatRate(id, playerMap), alternate);  
            }
             
            if (playerMap && id == PIThrottle && !negative && !alternate && key != 0)
                map->addTriggerMapping(PIAltSprint, device, key, 1000.0f, false);                     
            return 0;
        }
    }
}

 
class ControlMapSettings : public IControlMap
{
public:
    char  m_unknown[0x30];
    bool  m_invertMouse;
    float m_mouseSensitivity;
    float m_keyboardSensitivity;
    float m_axisScale[4];
    float m_yawFactor;
    float m_pitchFactor;
};

const int playerInputPushAndHold[] = {
    PIFire, PIUse, PIMouseLook, PIAltSprint, PISprint, PIAltFire, PILie, PICrouch,
    PIFlareFire, PIShowScoreBoard, PINone
};
const int gameInputPushAndHold[] = {
    GIVoipPushToTalk, GIVoipUseLeaderChannel, GIOk, GIAltOk, GIShowScoreboard,
    GIRightShift, GILeftShift, GILeftCtrl, GIRightAlt, GITacticalComm, GIRadioComm, GINone
};

 
static int stub_18(int*) /* RECON: stub 33:37729 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }  
void ControlMapManager::applyActive()
{
    ControlMapSettings* active = static_cast<ControlMapSettings*>(m_active);

    ControlMapSettings* target = static_cast<ControlMapSettings*>(
        static_cast<IControlMapManager*>(static_cast<void*>(controlMapManager))
            ->getControlMap("defaultPlayerInputControlMap"));

    if (active != 0 && target != 0)
    {
        target->m_invertMouse = active->m_invertMouse;
        target->m_mouseSensitivity = active->m_mouseSensitivity;
        target->m_keyboardSensitivity = active->m_keyboardSensitivity;
        target->m_yawFactor = active->m_yawFactor;
        target->m_pitchFactor = active->m_pitchFactor;

        for (unsigned int i = 0; i < 4; ++i)
            target->m_axisScale[i] = active->m_axisScale[i];
    }
}

 
 
float ControlMapManager::getRepeatRate(int id, bool playerMap)
{
    float rate = 10000.0f;                                   

    if (playerMap)
    {
        for (int i = 0; playerInputPushAndHold[i] != PINone; ++i)
            if (id == playerInputPushAndHold[i])
                rate = 0.0f;
    }
    else
    {
        for (int i = 0; gameInputPushAndHold[i] != GINone; ++i)
            if (id == gameInputPushAndHold[i])
                rate = 0.0f;
    }
    return rate;
}

static int stub_20(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }  
IBase* ControlMapManager::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    ControlMapManager* self = new ControlMapManager();
    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();
    return static_cast<IBase*>(itf);
}

 

}  
}  
}  
static int stub_end(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
