/* RECON: partial 33:2629 */ #line 1 "Game/Objects/Weapons/ZoomComponents/ZoomComp.cpp"
 
 
 

#include "ZoomComp.h"

#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../Game/Soldier.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
namespace world {

IWeaponZoomComp::~IWeaponZoomComp()
/* RECON: different 33:29051 33:53604 */ {
}

 
ZoomComp::ZoomComp(ZoomCompTemplate* objectTemplate)
    : m_template(objectTemplate)
/* RECON: different 33:14732 33:56169 */ {
     
     
    m_refCount = 1;
}

 
ZoomComp::~ZoomComp()
/* RECON: different 33:18761 33:24865 33:52543 */ {
}

unsigned int ZoomComp::getInterfaceID() const { return IID_IWeaponZoomComp; }
void ZoomComp::initComponent(WeaponInitEvent&) {}
bool ZoomComp::preUpdate() { return false; }
void ZoomComp::updateComponent(float, unsigned int) {}
bool ZoomComp::isSelectable() const { return true; }
void ZoomComp::fireStop(bool) {}
bool ZoomComp::requestFire(bool, bool) { return true; }
void ZoomComp::postFire(WeaponFireEvent&) {}
void ZoomComp::fireComplete(unsigned int) {}
void ZoomComp::postSwitchFireRate(FireRate) {}
bool ZoomComp::requestReload(bool) { return true; }
void ZoomComp::reload(ReloadState) {}
void ZoomComp::postReload() {}
void ZoomComp::outOfAmmo(bool) {}
void ZoomComp::stoppedTracking() {}
void ZoomComp::postChangeTarget(IObject*) {}
void ZoomComp::projectileWasReset(IObject*) {}
void ZoomComp::enable() {}
void ZoomComp::disable() { reset(); }
void ZoomComp::stop() {}
bool ZoomComp::busy() { return false; }
void ZoomComp::exit() {}
void ZoomComp::destroy() {}
void ZoomComp::pickup() {}
void ZoomComp::reset() {}
int ZoomComp::getPrevCameraId() const { return -1; }
int ZoomComp::getChangeCameraId() const { return -1; }
bool ZoomComp::getSignalToggle() { return false; }
void ZoomComp::toggle(TemplateMessage) {}
void ZoomComp::changeTarget(int) {}
void ZoomComp::setCameraNr(int) {}
int ZoomComp::getCameraNr() const { return 0; }
bool ZoomComp::allowTargetSeek() const { return true; }
void ZoomComp::changeViewMode() {}
float ZoomComp::getZoomFactor(int) const { return -1.0f; }
bool ZoomComp::allowEffects() const { return true; }
io::PlayerInputMap ZoomComp::getInput() const { return m_template->getCameraInput(); }

bool ZoomComp::canZoom()
/* RECON: different 33:29361 */ {
    if (!m_template->getOnlyZoomWhenProne())
        return true;

    IPlayer* const player = firearm()->getPlayer();
    if (!player)
        return false;

    IObject* const vehicle = player->getVehicle();
    if (!vehicle || vehicle->getTemplate()->getClassID() != CID_SoldierTemplate)
        return false;

    return static_cast<Soldier*>(vehicle)->getPose() == SoldierPose_Prone;
}

bool ZoomComp::is1P() const
/* RECON: different 33:64353 */ {
    IPlayer* const player = firearm()->getPlayer();
    if (!player)
        return false;
    if (player != playerManager->getLocalHumanPlayer())
        return false;
    return player->hasFirstPersonView();
}

ZoomCompTemplate::ZoomCompTemplate()
    : m_cameraInput(io::PIAltFire)
    , m_onlyZoomWhenProne(false)
{
     
}

unsigned int ZoomCompTemplate::getClassID() const { return CID_ZoomCompTemplate; }
unsigned int ZoomCompTemplate::getInterfaceID() { return IID_IWeaponZoomCompTemplate; }
void ZoomCompTemplate::objectCreated(IObject*) {}
void ZoomCompTemplate::objectDestroyed(IObject*) {}
void ZoomCompTemplate::setTemplate(IObjectTemplate*) {}

void* ZoomCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == CID_ZoomCompTemplate ? this : 0;
}

bool ZoomCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_cameraInput != io::PIAltFire)
        script << "ObjectTemplate.zoom.cameraInput " << m_cameraInput << std::endl;
    if (m_onlyZoomWhenProne)
        script << "ObjectTemplate.zoom.onlyZoomWhenProne 1" << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
