/* RECON: partial 33:1777 */ #line 1 "Game/Objects/Game/DynamicBundle.cpp"
#include "../../../IO/Input/Input.h"
#include <iostream>
#include "DynamicBundle.h"
#include "../TemplateLeaves.h"

namespace dice { namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
DynamicBundle::DynamicBundle(const DynamicBundleTemplate* objectTemplate)
    : Bundle(objectTemplate)
{
    updateFlags(8, 0);
}
DynamicBundle::~DynamicBundle() {} 
} } }
