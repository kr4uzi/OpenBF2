/* RECON: partial 33:2063 */ #line 1 "Game/Objects/AbilityHudCompTemplate.cpp"
 
 
 
 

#include "AbilityHudCompTemplate.h"

#include "IAbilityHudComp.h"
#include "../../Core/Ids.h"
#include "../../Sound/BfSound.h"      
#include "../../IO/Stream/IStream.h"

#include <sstream>
#include <string>

namespace dice {
namespace hfe {
namespace world {

 

 
 
class AbilityHudComp : public IAbilityHudComp
{
public:
    explicit AbilityHudComp(AbilityHudCompTemplate* componentTemplate);

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getInterfaceID() const;
    virtual void init(IObject*);
    virtual void setObject(IObject*);
    virtual IObject* getObject() const;
    virtual bool hasUpdate() const;
    virtual void handleUpdate(float);
    virtual AbilityHudInfo* getHudInfo();
    virtual void setHealingActive(bool);
    virtual void setRepairingActive(bool);
    virtual void setAmmoActive(bool);
    virtual void setGetHealActive(bool);
    virtual void setGetRepairActive(bool);
    virtual void setGetAmmoActive(bool);
    virtual bool isPlayingHealSound() const;
    virtual bool isPlayingRepairSound() const;
    virtual bool isPlayingAmmoSound() const;
    virtual void forceStopAllSound();
    virtual ~AbilityHudComp();

private:
    volatile int m_refCount;                               
    AbilityHudCompTemplate* m_template;           
    IObject* m_object;                            
    bool m_isPlayingHealSound;                    
    bool m_isPlayingRepairSound;                  
    bool m_isPlayingAmmoSound;                    
    bool m_getHealActive;                         
    bool m_getRepairActive;                       
    bool m_getAmmoActive;                         
};

 
AbilityHudComp::AbilityHudComp(AbilityHudCompTemplate* componentTemplate)
    : m_refCount(1)
    , m_template(componentTemplate)
    , m_isPlayingHealSound(false)
    , m_isPlayingRepairSound(false)
    , m_isPlayingAmmoSound(false)
    , m_getHealActive(false)
    , m_getRepairActive(false)
    , m_getAmmoActive(false)
{
}

AbilityHudComp::~AbilityHudComp()
/* RECON: different 33:38081 33:43945 33:50827 */ {
}

void AbilityHudComp::addRef()
{
    ++m_refCount;
}

int AbilityHudComp::getRef()
{
    return m_refCount;
}

int AbilityHudComp::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining)
        delete this;
    return remaining;
}

void* AbilityHudComp::queryInterface(unsigned int iid) const
/* RECON: different 33:36995 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent || iid == IID_IAbilityHudComp)
        return const_cast<AbilityHudComp*>(this);
    return 0;
}

 
unsigned int AbilityHudComp::getInterfaceID() const
{
    return IID_IAbilityHudComp;
}

void AbilityHudComp::init(IObject* object)
{
    m_object = object;
}

void AbilityHudComp::setObject(IObject* object)
{
    m_object = object;
}

IObject* AbilityHudComp::getObject() const
{
    return m_object;
}

 
bool AbilityHudComp::hasUpdate() const
{
    return false;
}

void AbilityHudComp::handleUpdate(float)
{
}

 
AbilityHudInfo* AbilityHudComp::getHudInfo()
{
     
    return reinterpret_cast<AbilityHudInfo*>(&m_template->m_healingSound);
}

 
void AbilityHudComp::setHealingActive(bool active)
/* RECON: unverified 33:36975 */ {
    if (active)
    {
        if (!m_isPlayingHealSound)
        {
            g_bfSound->playSound(m_template->m_healingSound);
            m_isPlayingHealSound = true;
        }
    }
    else if (m_isPlayingHealSound)
    {
        g_bfSound->stopSound(m_template->m_healingSound);
        m_isPlayingHealSound = false;
    }
}

 
void AbilityHudComp::setRepairingActive(bool active)
/* RECON: unverified 33:42669 */ {
    if (active)
    {
        if (!m_isPlayingRepairSound)
        {
            g_bfSound->playSound(m_template->m_repairingSound);
            m_isPlayingRepairSound = true;
        }
    }
    else if (m_isPlayingRepairSound)
    {
        g_bfSound->stopSound(m_template->m_repairingSound);
        m_isPlayingRepairSound = false;
    }
}

 
void AbilityHudComp::setAmmoActive(bool active)
/* RECON: unverified 33:21468 */ {
    if (active)
    {
        if (!m_isPlayingAmmoSound)
        {
            g_bfSound->playSound(m_template->m_ammoSound);
            m_isPlayingAmmoSound = true;
        }
    }
    else if (m_isPlayingAmmoSound)
    {
        g_bfSound->stopSound(m_template->m_ammoSound);
        m_isPlayingAmmoSound = false;
    }
}

 
void AbilityHudComp::setGetHealActive(bool active)
/* RECON: unverified 33:63574 */ {
    if (active)
    {
        if (!m_getHealActive)
        {
            g_bfSound->playSound(m_template->m_healingSound);
            m_getHealActive = true;
        }
    }
    else if (m_getHealActive)
    {
        g_bfSound->stopSound(m_template->m_healingSound);
        m_getHealActive = false;
    }
}

 
void AbilityHudComp::setGetRepairActive(bool active)
/* RECON: unverified 33:32251 */ {
    if (active)
    {
        if (!m_getRepairActive)
        {
            g_bfSound->playSound(m_template->m_repairingSound);
            m_getRepairActive = true;
        }
    }
    else if (m_getRepairActive)
    {
        g_bfSound->stopSound(m_template->m_repairingSound);
        m_getRepairActive = false;
    }
}

 
void AbilityHudComp::setGetAmmoActive(bool active)
/* RECON: unverified 33:66131 */ {
    if (active)
    {
        if (!m_getAmmoActive)
        {
            g_bfSound->playSound(m_template->m_ammoSound);
            m_getAmmoActive = true;
        }
    }
    else if (m_getAmmoActive)
    {
        g_bfSound->stopSound(m_template->m_ammoSound);
        m_getAmmoActive = false;
    }
}

bool AbilityHudComp::isPlayingHealSound() const
{
    return m_isPlayingHealSound;
}

bool AbilityHudComp::isPlayingRepairSound() const
{
    return m_isPlayingRepairSound;
}

bool AbilityHudComp::isPlayingAmmoSound() const
{
    return m_isPlayingAmmoSound;
}

 
 
 
void AbilityHudComp::forceStopAllSound()
/* RECON: unverified 33:24503 */ {
    g_bfSound->stopSound(m_template->m_repairingSound);
    m_isPlayingRepairSound = false;

    g_bfSound->stopSound(m_template->m_healingSound);
    m_getHealActive = false;

    g_bfSound->stopSound(m_template->m_ammoSound);
    m_getAmmoActive = false;
}

 
AbilityHudCompTemplate::AbilityHudCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)
{
     
     
    m_healingSound.assign("");
    m_repairingSound.assign("");
    m_ammoSound.assign("");
}

AbilityHudCompTemplate::~AbilityHudCompTemplate()
/* RECON: different 33:13708 33:18765 33:33822 */ {
}

void AbilityHudCompTemplate::addRef()
{
    ++m_refCount;
}

int AbilityHudCompTemplate::getRef()
{
    return m_refCount;
}

int AbilityHudCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining)
        delete this;
    return remaining;
}

void* AbilityHudCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:64933 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent ||
        iid == IID_IAbilityHudCompTemplate)
    {
        return const_cast<AbilityHudCompTemplate*>(this);
    }
    if (iid == io::IID_IConsoleSaveable)
    {
        return static_cast<io::IConsoleSaveable*>(
            const_cast<AbilityHudCompTemplate*>(this));
    }
    return 0;
}

 
unsigned int AbilityHudCompTemplate::getClassID() const
{
    return CID_AbilityHudCompTemplate;
}

 
unsigned int AbilityHudCompTemplate::getInterfaceID()
{
    return IID_IAbilityHudCompTemplate;
}

 
IObjectComponent* AbilityHudCompTemplate::createComponent()
{
    if (m_needsBuild)
        m_needsBuild = false;
    return new AbilityHudComp(this);
}

void AbilityHudCompTemplate::objectCreated(IObject*)
{
}

void AbilityHudCompTemplate::objectDestroyed(IObject*)
{
}

void AbilityHudCompTemplate::setTemplate(IObjectTemplate*)
{
}

void* AbilityHudCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

void AbilityHudCompTemplate::setHealingSound(std::string value)
{
    m_healingSound = value;
}

std::string AbilityHudCompTemplate::getHealingSound()
{
    return m_healingSound;
}

void AbilityHudCompTemplate::setRepairingSound(std::string value)
{
    m_repairingSound = value;
}

std::string AbilityHudCompTemplate::getRepairingSound()
{
    return m_repairingSound;
}

void AbilityHudCompTemplate::setAmmoSound(std::string value)
{
    m_ammoSound = value;
}

std::string AbilityHudCompTemplate::getAmmoSound()
{
    return m_ammoSound;
}

 
bool AbilityHudCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!m_repairingSound.empty())
        script << "ObjectTemplate.AbilityHud.repairingSound " << m_repairingSound << std::endl;
    if (!m_ammoSound.empty())
        script << "ObjectTemplate.AbilityHud.ammoSound " << m_ammoSound << std::endl;
    if (!m_healingSound.empty())
        script << "ObjectTemplate.AbilityHud.healingSound " << m_healingSound << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

#if defined(_MSC_VER) && defined(_M_IX86)

#elif defined(__i386__)

#endif

}  
}  
}  
