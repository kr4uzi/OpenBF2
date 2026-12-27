/* RECON: partial 33:2365 */ #line 1 "Game/Objects/Weapons/FireComponents/LPFireComp.cpp"
 
 
 
 
#include <iostream>
#include "LPFireComp.h"
#include "../../TickConversion.h"
#include "../../../../Platform/X87Compat.h"

#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../IObjectComponent.h"
#include "../../IPlayer.h"
#include "../../../IGame.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
namespace world {

 
 
LPFireComp::LPFireComp(LPFireCompTemplate* objectTemplate)
    : FireComp(objectTemplate)
    , m_refCount(1)
    , m_radioMessageStartedAtTick(0)
    , m_radioMessagePending(false)
    , m_unusedPosition(0.0f, 0.0f, 0.0f)
    , m_startPosition(0.0f, 0.0f, 0.0f)
    , m_endPosition(0.0f, 0.0f, 0.0f)
    , m_lpTemplate(objectTemplate)
/* RECON: different 33:26211 33:67435 */ {
}

 
LPFireComp::~LPFireComp() /* RECON: different 33:13591 33:18750 33:32992 */ {}

void LPFireComp::updateComponent(float, unsigned int flags)
/* RECON: different 33:26475 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    if (m_radioMessagePending && !(flags & 4))
    {
        const unsigned int readyAt = m_radioMessageStartedAtTick
            + static_cast<unsigned int>(m_lpTemplate->getRadioMessageDelayInTicks());
        if (readyAt < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            if (player == playerManager->getLocalHumanPlayer())
            {
                game->radioMessage(
                    TCLocalAirVehicle,
                    "laserpaint",
                    playerManager->getLocalHumanPlayer(),
                    1,
                    true,
                    false);
            }
            m_radioMessagePending = false;
        }
    }
}
static int stub_3(int*) /* RECON: stub 33:26475 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; } bool LPFireComp::requestFire(bool released, bool)
{
    m_fireLaunchDelayPending = !released;
    return true;
}

int LPFireComp::fire(bool, int)
{
    if (m_fireLaunchDelayPending)
    {
        m_radioMessagePending = true;
        m_radioMessageStartedAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
    }

    m_firedProjectiles.clear();
    launchProjectile(-1);
    m_firedProjectiles.push_back(0);
    setFireState(static_cast<FireState>(4));
    return 1;
}

void LPFireComp::fireStop(bool)
{
    setFireState(static_cast<FireState>(0));
    m_radioMessagePending = false;
    m_signalComplete = true;
}

void LPFireComp::addRef() { ++m_refCount; }

 
 
int LPFireComp::getRef() { return m_refCount; }

int LPFireComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* LPFireComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<LPFireComp*>(this);
    if (iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<LPFireComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponFireComp*>(const_cast<LPFireComp*>(this));
    return iid == IID_IWeaponFireComp
        ? static_cast<IWeaponFireComp*>(const_cast<LPFireComp*>(this)) : 0;
}

unsigned int LPFireComp::getInterfaceID() const
{
    return IID_IWeaponFireComp;
}

 
 
void LPFireComp::launchProjectile(int)
/* RECON: different 33:16566 */ {
    firearm()->getPlayerByForce();
    const Mat4& origin = getProjectileOrigin();

    m_startPosition.x = origin.m[12];
    m_startPosition.y = origin.m[13];
    m_startPosition.z = origin.m[14];

#if DEDICATED && !defined(_MSC_VER)
     
    for (int i = 0; i < 3; ++i)
        (&m_endPosition.x)[i] = ((float)((((((origin.m[8+i]))*((100))))+(((&m_startPosition.x)[i])))));
#else
    m_endPosition.x = origin.m[12] + origin.m[8] * 100.0f;
    m_endPosition.y = origin.m[13] + origin.m[9] * 100.0f;
    m_endPosition.z = origin.m[14] + origin.m[10] * 100.0f;
#endif
    m_fireAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
}

bool LPFireComp::busy() { return false; }
LPFireCompTemplate::LPFireCompTemplate()
    : FireCompTemplate()
    , m_refCount(1)
{
     
    setRadioMessageDelay(0.0f);
}
IObjectComponent* LPFireCompTemplate::createComponent()
{
    return new LPFireComp(this);
}
void LPFireCompTemplate::setRadioMessageDelay(float seconds)
{
     
    m_radioMessageDelay = seconds;
    m_radioMessageDelayTimes30 = tick_conversion::unspilled(seconds);
}
bool LPFireCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    script << "ObjectTemplate.fire.radioMessageDelay " << m_radioMessageDelay << std::endl;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}
std::vector<IObject*>* LPFireComp::getFiredProjectiles() { return &m_firedProjectiles; }

 

Vec3 LPFireComp::getStartPos() const
{
    Vec3 result(m_startPosition.x, m_startPosition.y, m_startPosition.z);
    return result;
}

 
Vec3 LPFireComp::getEndPos() const
{
    Vec3 result(m_endPosition.x, m_endPosition.y, m_endPosition.z);
    return result;
}

bool LPFireComp::launchesProjectiles(int) const { return true; }
void LPFireComp::postReload() {}

void LPFireCompTemplate::addRef() { ++m_refCount; }

int LPFireCompTemplate::getRef() { return m_refCount; }

LPFireCompTemplate::~LPFireCompTemplate() /* RECON: different 33:33679 33:64554 */ {}

int LPFireCompTemplate::release()
/* RECON: different 33:10446 */ {
    const int remaining = --m_refCount;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* LPFireCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<LPFireCompTemplate*>(this);
    if (iid == IID_IObjectTemplateComponent)
        return static_cast<IWeaponCompTemplate*>(const_cast<LPFireCompTemplate*>(this));
    if (iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<LPFireCompTemplate*>(this));
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<LPFireCompTemplate*>(this)) : 0;
}

void* LPFireCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_LPFireCompTemplate)
        return this;
    return classId == CID_FireCompTemplate ? this : 0;
}

 
 
unsigned int LPFireCompTemplate::getClassID() const { return CID_LPFireCompTemplate; }

}  
}  
}  
