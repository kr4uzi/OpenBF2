// [TEMP] [CHOSEN, not recovered] Real handleUpdate with a typed velocity observer, no sound objects.
// Production source: Game/Objects/Game/PlayerControlObject.cpp
#include "client_ui_fixture.h"
#include "../BF2/Core/EventManager.h"
#include "../BF2/Game/GameLogic/GameLogic.h"
#include "../BF2/IO/Input/PlayerInput.h"
#include "../BF2/Game/Main/Game.h"
#include "../BF2/Game/Objects/PlayerControlObjectTemplate.h"
#include "../BF2/Game/Objects/Game/PlayerControlObject.h"
#include "../BF2/Game/Objects/ObjectLayoutAccess.h"
#include "../BF2/Physics/PointPhysicsNode.h"
#include "../BF2/Physics/PhysicsNodeManager.h"
#include <cstring>
#include <limits>
namespace dice { namespace hfe { namespace world { extern PhysicsNodeManager* physicsNodeManager; } } }
struct Logic : GameLogic {
    // These pure slots are outside this fixture's client-only update path.
#define UNUSED_SLOT(result, name, args) result name args override { std::abort(); }
    UNUSED_SLOT(void, addRef, ())
    UNUSED_SLOT(int, getRef, ())
    UNUSED_SLOT(int, release, ())
    UNUSED_SLOT(void*, queryInterface, (unsigned) const)
    UNUSED_SLOT(void, runNextLevel, ())
    UNUSED_SLOT(void, setNextLevel, (int))
    UNUSED_SLOT(bool, selectKitAndUnlockLevel, (world::IPlayer*, int, int))
    UNUSED_SLOT(void, setTicketState, (unsigned, int))
    UNUSED_SLOT(int, getTicketState, (unsigned))
    UNUSED_SLOT(void, setDefaultNumberOfTickets, (unsigned, unsigned))
    UNUSED_SLOT(unsigned, getDefaultNumberOfTickets, (unsigned))
    UNUSED_SLOT(void, setDefaultNumberOfTicketsEx, (unsigned, unsigned, unsigned))
    UNUSED_SLOT(unsigned, getDefaultNumberOfTicketsEx, (unsigned, unsigned))
    UNUSED_SLOT(void, setDefaultTimeToNextAIWave, (float))
    UNUSED_SLOT(float, getDefaultTimeToNextAIWave, ())
    UNUSED_SLOT(void, setTicketLossAtEndPerMin, (float))
    UNUSED_SLOT(float, getTicketLossAtEndPerMin, ())
    UNUSED_SLOT(void, setTicketLossPerMin, (unsigned, float))
    UNUSED_SLOT(float, getTicketLossPerMin, (unsigned))
    UNUSED_SLOT(void, playEffect, (Vec3, const world::IObjectTemplate*, Vec3))
    UNUSED_SLOT(bool, handleCollisionForProjectile, (world::IObject*, world::IObject*, const Vec3&, const Vec3&, const Vec3&, int, int, world::CollisionFaceInfo*, world::CollisionFaceInfo*))
    UNUSED_SLOT(bool, handleCollisionForReplenisher, (bool, world::IObject*, world::IObject*, const Vec3&, const Vec3&, const Vec3&, int, int))
    UNUSED_SLOT(bool, handleCollisionForResurrecter, (world::IObject*, world::IObject*, float, float, const Vec3&, const Vec3&, const Vec3&, int, int))
    UNUSED_SLOT(void, handleCollision, (world::IObject*, world::IObject*, const Vec3&, const Vec3&, const Vec3&, int, int, world::CollisionFaceInfo*, world::CollisionFaceInfo*))
    UNUSED_SLOT(const std::vector<dice::hfe::world::IObject*>&, spawnMultipleObjects, (const world::IObjectTemplate*, int))
    UNUSED_SLOT(world::IObject*, spawnObject, (const std::string&, Vec3, Vec3, int))
    UNUSED_SLOT(world::IObject*, spawnObject, (const world::IObjectTemplate*, Vec3, Vec3, int))
    UNUSED_SLOT(void, checkPlayerTriggers, (world::IPlayer*, world::IObject*, io::PlayerInput, bool))
    UNUSED_SLOT(void, toggleLocalFreeCamera, ())
    UNUSED_SLOT(TicketHistory&, getTicketHistory, ())
    UNUSED_SLOT(void, setTicketHistory, (const TicketHistory&))
#undef UNUSED_SLOT
};
struct Velocity : world::PointPhysicsNode {
    Vec3 value = {0, 0, 0};
    const Vec3& getAbsolutePositionalSpeed() override { return value; }
};
struct Vehicle : world::PlayerControlObject {
    using PlayerControlObject::PlayerControlObject;
    void arm(Velocity& velocity) {
        m_ambientSoundFromTemplate = &velocity; // presence flag only; occupancy remains empty.
        world::object_detail::LayoutAccess::physicsNode(this) = &velocity;
        world::object_detail::LayoutAccess::flags(this) = 0x01000000u;
    }
    float result() const { return m_listener3DObstruction; }
};
static std::uint32_t bits(float value)
{
    std::uint32_t word; std::memcpy(&word, &value, sizeof(word)); return word;
}
extern "C" int bf2ClientCheckMain(int, char**)
{
    // This runtime flag skips GameLogic's renderer setup; the compiled client calculation is unchanged.
    setDedicated(true);
    eventManager = new EventManager;
    gameLogic = new Logic;
    world::physicsNodeManager = new world::PhysicsNodeManager;
    world::PlayerControlObjectTemplate templ;
    Velocity velocity;
    Vehicle vehicle(&templ);
    vehicle.arm(velocity);
    // PE 5FAB96..5FAC01 goldens at the device thread's 24-bit precision.
    velocity.value = {1, 0, 0};
    vehicle.handleUpdate(0, 0);
    CHECK(bits(vehicle.result()) == 0x3CF5C290u);
    velocity.value = {.001f, .001f, .1f};
    vehicle.handleUpdate(0, 0);
    CHECK(vehicle.result() == 3.335376845825522e-7f);
    velocity.value = {std::numeric_limits<float>::quiet_NaN(), 0, 0};
    vehicle.handleUpdate(0, 0);
    CHECK(vehicle.result() == 0);
    for (float speed : {0.0f, .1f, 40.0f, std::numeric_limits<float>::infinity()}) {
        velocity.value = {speed, 0, 0};
        vehicle.handleUpdate(0, 0);
        CHECK(vehicle.result() == (speed <= .1f ? 0 : 1));
    }
    velocity.value = {1, 0, 0};
    vehicle.handleUpdate(0, 4);
    CHECK(vehicle.result() == 1); // update flag 4 still skips the whole sound block.
    return finish();
}
