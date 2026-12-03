// [TEMP] [CHOSEN, not recovered] The real weapon is supplied by FireDelayFixture.
#include "component_state.h"
#include "member_access.h"
using dice::hfe::world::GenericFireArm;
namespace retail_seam { namespace access {
RETAIL_MEMBER(Heat, GenericFireArm, float, m_heat)
RETAIL_MEMBER(Baseline, GenericFireArm, float, m_float1A4)
RETAIL_MEMBER(HeatTick, GenericFireArm, int, m_heatSetTick)
} }
namespace retail_seam {
using namespace access;
void setWeaponHeat(GenericFireArm& o, const WeaponHeatState& s) {
    o.*member(Heat{})=s.heat; o.*member(Baseline{})=s.baseline; o.*member(HeatTick{})=s.tick;
}
WeaponHeatState weaponHeat(const GenericFireArm& o) {
    return {o.*member(Heat{}),o.*member(Baseline{}),o.*member(HeatTick{})};
}
}
