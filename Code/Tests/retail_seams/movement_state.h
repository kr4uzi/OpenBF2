// [TEMP] [CHOSEN, not recovered] Raw state for image-driven movement replay.
#pragma once
#include "../../BF2/Physics/PhysicsNode.h"
#include "../../BF2/Physics/RotationalPointPhysicsNode.h"
#include "../../BF2/Physics/SoldierPhysicsNode.h"
#include "../../BF2/Physics/HeightmapEditable.h"
#include "../../BF2/Physics/HeightmapCluster.h"
#include "../../BF2/Game/Objects/Game/GrapplingHookRope.h"
#include "../../BF2/Game/Objects/Game/Soldier.h"
#if DEDICATED && !defined(_MSC_VER)
#include "../../BF2/Platform/X87Compat.h"
#endif
namespace retail_seam {
struct AngularMotion {
    dice::hfe::Vec3 speed, acceleration, friction, integration, inertia;
    int counter;
};
// PhysicsNode: +94/+A0/+D0/+B8/+110/+F4. RotationalPoint: +94/+AC/+C4/+A0; no inertia field; +D0.
AngularMotion physicsAngularMotion(const dice::hfe::world::PhysicsNode&);
void setPhysicsAngularMotion(dice::hfe::world::PhysicsNode&, const AngularMotion&);
AngularMotion pointAngularMotion(const dice::hfe::world::RotationalPointPhysicsNode&);
void setPointAngularMotion(dice::hfe::world::RotationalPointPhysicsNode&, const AngularMotion&);
struct PointMotion {
    dice::hfe::Vec3 speed, acceleration, local, integration, previousPosition, absoluteSpeed;
    // ELF +20/+2C/+38/+44/+6C/+78; enabled +0C; tuning +50/+54/+58/+5C.
    bool enabled;
    float drag, mass, gravityModifier, underWater;
};
PointMotion pointMotion(const dice::hfe::world::PointPhysicsNode&);
void setPointMotion(dice::hfe::world::PointPhysicsNode&, const PointMotion&);
// Soldier-specific ELF +0xA0 and +0xAC; inherited point state uses PointMotion.
dice::hfe::Vec3& soldierPositionalFriction(dice::hfe::world::SoldierPhysicsNode&);
int& soldierFrictionCount(dice::hfe::world::SoldierPhysicsNode&);
struct SoldierTuning { float damping, waterDamping; int print; };
SoldierTuning exchangeSoldierTuning(const SoldierTuning&);
// Restore these production tuning handles after replay: ELF 08ABA490/08ABA4A0/08ABA4C0.
struct AngularTuning { float damping, waterDamping, inertiaScale; };
AngularTuning exchangeAngularTuning(const AngularTuning&);
#if DEDICATED && !defined(_MSC_VER)
// Includes live force sums that cannot be represented by the public Vec3 carrier.
dice::hfe::Vec3 physicsAngularProjection(bf2x87::Real x, bf2x87::Real y, bf2x87::Real z,
                                        const dice::hfe::Mat4& basis, int axis, bool force);
#endif

// Public tile methods set position, dimensions and bit depth. These bypass scale setters and
// expose owned output buffers; never transfer borrowed arrays into these owning fields.
dice::hfe::Vec3& terrainInverseScale(dice::hfe::world::Heightmap&); // +38
void* terrainHeightData(dice::hfe::world::Heightmap&); // +0C
unsigned char* terrainEditBuffer(dice::hfe::world::HeightmapEditable&); // +D4
float& terrainTileSize(dice::hfe::world::HeightmapCluster&); // +1C
std::vector<dice::hfe::world::RopeParticle>& ropeParticles(dice::hfe::world::GrapplingHookRope&); // +14C
struct SoldierRevival {
    dice::anim::RagDoll* ragDoll; // +220; owned and deleted by the real revive method
    dice::anim::Skeleton* skeleton; // +25C, borrowed
    dice::anim::IAnimationSystem* animation1P; // +258
    dice::anim::IAnimationSystem* animation3P; // +260
    dice::hfe::world::Kit* kit; // +1C0
    int droppedWeapon, droppedHelmet; // +2D0/+2D4
};
void setSoldierRevival(dice::hfe::world::Soldier&, const SoldierRevival&);
}
