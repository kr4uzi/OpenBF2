// [TEMP] [CHOSEN, not recovered] Typed replay access to real component state.
#pragma once
#include "../../BF2/Game/Objects/Weapons/AmmoComponents/AmmoComp.h"
#include "../../BF2/Game/Objects/Weapons/GenericFireArm.h"
#include "../../BF2/Game/Objects/Weapons/AmmoComponents/ReplenishingAmmoComp.h"
#include "../../BF2/Game/Objects/Weapons/TargetComponents/TargetComp.h"
#include "../../BF2/Game/Objects/Weapons/DeviationComponents/SoldierDeviationComp.h"
#include "../../BF2/Game/Objects/Weapons/FireComponents/MultiFireComp.h"
#include "../../BF2/Game/Objects/Weapons/FireComponents/ThrownFireComp.h"
#include "../../BF2/Game/Objects/Weapons/RecoilComponents/WeaponBasedRecoilComp.h"
#include "../../BF2/Game/Objects/Projectiles/FollowComponents/DefaultFollowComp.h"
namespace retail_seam {
struct AmmoState {
    std::vector<int> magazines; // ELF +0x14
    bool pendingSwap;          // +0x20
    unsigned int acceptFire, changeMag, reloadDone, lastFire, autoReloadStart, lastRefill; // +0x24..+0x38
    float refillCarry;         // +0x3C
    int stepsLeft, stepsTotal; // +0x40, +0x44
    dice::hfe::world::ReloadState reloadState; // +0x48
    bool swapped, outOfAmmo, reloadCompleteSignal, reloadSignal, autoReloadPending; // +0x4C..+0x50
    dice::hfe::world::IWeaponObject* linkedWeapon; // +0x54; borrowed
};
void setAmmoState(dice::hfe::world::AmmoComp&, const AmmoState&);
AmmoState ammoState(const dice::hfe::world::AmmoComp&);
// Set cached ticks independently of the authored seconds (including wrap cases).
void setAmmoTicks(dice::hfe::world::AmmoCompTemplate&, int reload, int first, int last, int minimum);
struct WeaponHeatState { float heat, baseline; int tick; }; // ELF +0x1A0, +0x1A4, +0x1A8
void setWeaponHeat(dice::hfe::world::GenericFireArm&, const WeaponHeatState&);
WeaponHeatState weaponHeat(const dice::hfe::world::GenericFireArm&);
struct ReplenishingState {
    bool stopped, releaseRequired; // ELF +0x6C, +0x6D
    float refreshTimer; // +0x74
    std::vector<dice::hfe::WeakPtr<dice::hfe::world::IObject>> objects; // +0x78
};
void setReplenishingState(dice::hfe::world::ReplenishingAmmoComp&, const ReplenishingState&);
ReplenishingState replenishingState(const dice::hfe::world::ReplenishingAmmoComp&);
// Point, weak target and lock byte: ELF +0x18, +0x2C, +0x30.
void setTargetState(dice::hfe::world::TargetComp&, const dice::hfe::Vec3&,
                    dice::hfe::world::IObject*, bool locked);
void setReplenishingFrequencies(float idle, float active);
void replenishingFrequencies(float& idle, float& active);
struct SoldierDeviationState {
    float turn, speed, misc, pose, zoom; // ELF +0x30..+0x40
    bool zoomed; // +0x44
    float ai; // +0x4C
};
void setSoldierDeviationState(dice::hfe::world::SoldierDeviationComp&, const SoldierDeviationState&);
SoldierDeviationState soldierDeviationState(const dice::hfe::world::SoldierDeviationComp&);
// Owner and barrel objects are borrowed; destroy the component before its owner/template.
dice::hfe::world::MultiFireComp* makeMultiFire(dice::hfe::world::MultiFireCompTemplate*,
                                            dice::hfe::world::IObject* owner);
void destroyMultiFire(dice::hfe::world::MultiFireComp*);
void setMultiBarrels(dice::hfe::world::MultiFireComp&, const std::vector<dice::hfe::world::IObject*>&);
void multiBarrelOrigin(const dice::hfe::world::MultiFireComp&, int index, dice::hfe::Mat4& output);
struct WeaponRecoilState {
    dice::hfe::Vec3 savedPosition; // ELF +0x60
    unsigned int recoilEnd, returnEnd; // +0x6C, +0x70
};
void setWeaponRecoilState(dice::hfe::world::WeaponBasedRecoilComp&, const WeaponRecoilState&);
WeaponRecoilState weaponRecoilState(const dice::hfe::world::WeaponBasedRecoilComp&);
// Set the stored periods directly, independently of the console speed setters.
void setWeaponRecoilPeriods(dice::hfe::world::WeaponBasedRecoilCompTemplate&, float recoil, float returning);
struct FollowState {
    float yaw, pitch, initialSpeed; // ELF +0x1C, +0x20, +0x2C
    dice::hfe::Vec3 previousSpeed; // +0x34
    unsigned int delay; // +0x28
    bool first, terminal, killDistance; // +0x30, +0x40, +0x41
};
void setFollowState(dice::hfe::world::DefaultFollowComp&, const FollowState&);
FollowState followState(const dice::hfe::world::DefaultFollowComp&);
bool followTarget(dice::hfe::world::DefaultFollowComp&, dice::hfe::world::IObject*);
// Mutate only the right/up xyz rows; the full body is still driven by followTarget above.
void followHorizontalBasis(dice::hfe::Mat4&);
// launchThrown executes FireComp::launchProjectile(-1) first. For tail-only replay,
// use batchSize=0, preseed getFiredProjectiles(), and override getProjectileOrigin.
// Owner/projectile/template are borrowed and must outlive the component.
void setThrownStrength(dice::hfe::world::ThrownFireComp&, float); // ELF +0x12C
void setThrownProjectileSeed(dice::hfe::world::IObject&, unsigned int); // ELF +0x10; restored by caller
bool launchThrown(dice::hfe::world::ThrownFireComp&);
}
