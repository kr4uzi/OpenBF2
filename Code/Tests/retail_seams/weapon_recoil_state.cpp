// [TEMP] [CHOSEN, not recovered] Typed access; all construction and timer updates are production bodies.
#include "component_state.h"
#include "member_access.h"
using namespace dice::hfe;
using namespace dice::hfe::world;
namespace retail_seam { namespace access {
RETAIL_MEMBER(SavedRecoilPosition, WeaponBasedRecoilComp, Vec3, m_savedRelativePosition)
RETAIL_MEMBER(RecoilEnd, WeaponBasedRecoilComp, unsigned int, m_recoilEndTick)
RETAIL_MEMBER(ReturnEnd, WeaponBasedRecoilComp, unsigned int, m_returnEndTick)
RETAIL_MEMBER(RecoilPeriod, WeaponBasedRecoilCompTemplate, float, m_recoilSpeedPeriod)
RETAIL_MEMBER(ReturnPeriod, WeaponBasedRecoilCompTemplate, float, m_recoilSpeedGBPeriod)
} }
namespace retail_seam {
using namespace access;
void setWeaponRecoilState(WeaponBasedRecoilComp& object, const WeaponRecoilState& state)
{
    object.*member(SavedRecoilPosition{})=state.savedPosition;
    object.*member(RecoilEnd{})=state.recoilEnd;
    object.*member(ReturnEnd{})=state.returnEnd;
}
WeaponRecoilState weaponRecoilState(const WeaponBasedRecoilComp& object)
{
    return {object.*member(SavedRecoilPosition{}),object.*member(RecoilEnd{}),object.*member(ReturnEnd{})};
}
void setWeaponRecoilPeriods(WeaponBasedRecoilCompTemplate& object, float recoil, float returning)
{
    object.*member(RecoilPeriod{})=recoil;
    object.*member(ReturnPeriod{})=returning;
}
}
