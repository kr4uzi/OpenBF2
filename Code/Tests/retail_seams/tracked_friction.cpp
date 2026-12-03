// [TEMP] [CHOSEN, not recovered] Compile the production TU with its dedicated flags.
#include "../../BF2/Game/Objects/Game/Engine.cpp"
#include "tracked_friction.h"
namespace retail_seam {
bool trackedFriction(const TrackedFrictionInput& input, dice::hfe::Vec3& output)
{
    using namespace dice::hfe::world;
    // ELF 0x082A0C4D..0x082A0C61: the ratio is stored before this arm.
    const float ratio = bf2x87::quietGreater(bf2x87::wide(input.maxRotationX),bf2x87::wide(0))
        ? bf2x87::store(bf2x87::div(bf2x87::wide(input.rotationX),bf2x87::wide(input.maxRotationX)))
        : 0.0f;
    const float limit = trackTurnLimit(input.sum,input.count,input.speedLimit);
    if (!bf2x87::quietGreater(bf2x87::wide(limit),
                            bf2x87::abs(bf2x87::wide(input.rotationalSpeedY)))) return false;
    const float turn = trackTurn(ratio,input.turnAcceleration,
                                input.reloadedSum,input.reloadedCount,input.nextInput);
    output = addTrackTurn(input.acceleration,turn);
    return true;
}
}
