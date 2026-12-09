// [TEMP] [CHOSEN, not recovered] Device-free wheel placement/contact observers.
// Production source: Physics/ResponsePhysics.cpp
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <limits>
#include <list>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#define private public
#define protected public
#include "../BF2/Physics/PhysicsSpring.h"
#include "../BF2/Physics/ResponsePhysics.h"
#include "../BF2/Game/Objects/Game/Spring.h"
#include "../BF2/Game/Objects/Game/EngineBase.h"
#include "../BF2/Game/Objects/Game/CarEngine.h"
#include "../BF2/Game/Objects/TemplateLeaves.h"
#include "../BF2/Game/Objects/EngineTemplate.h"
#undef protected
#undef private
#include "../BF2/Physics/BasicPhysicsSystem.h"
#include "../BF2/Physics/PhysicsNodeManager.h"
#include "../BF2/Game/Main/Game.h"
#include "../BF2/Core/ClassManager.h"
#include "../BF2/Core/ConsoleObjectMacro.h"
#include "../BF2/Core/EventManager.h"
#include "../BF2/Core/Ids.h"
#include "../BF2/Scene/Object/BinTreeCuller.h"
#include "../BF2/Scene/Object/QuadTreeCuller.h"
#include "../BF2/Scene/Object/ObjectManager.h"
#include "../BF2/Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {
extern PhysicsNodeManager* physicsNodeManager;
float computeWheelSpeed(float, float, float, float, float);
}
} }
using namespace dice::hfe;
using namespace dice::hfe::world;
namespace {
int checks, failures;
#define CHECK(value) do { ++checks; if (!(value)) { ++failures; \
    std::fprintf(stderr, "FAIL %d: %s\n", __LINE__, #value); } } while (0)
bool close(float a, float b) { return std::fabs(a - b) < 0.000001f; }
std::uint32_t bits(float value)
{ std::uint32_t result; std::memcpy(&result, &value, sizeof(result)); return result; }
float fromBits(std::uint32_t value)
{ float result; std::memcpy(&result, &value, sizeof(result)); return result; }
// Same scene factory setup as client_spring_physics_runtime.cpp; no game or devices.
struct Classes : ClassManager
{
    IBase* createInstance(unsigned int cid, unsigned int iid, IBase* outer) override
    {
        if (cid == CID_BinTreeCuller) return BinTreeCuller::create(iid, outer);
        if (cid == CID_QuadTreeCuller) return QuadTreeCuller::create(iid, outer);
        std::abort();
    }
};
struct Root : Object { Root() : Object(nullptr) {} };
struct RootNode : PhysicsNode
{
    Vec3 reaction = {}, friction = {}, frictionPoint = {};
    unsigned frictionCalls = 0, wakeCalls = 0;
    void setIsAwake() override { ++wakeCalls; }
    int getSleepiness() const override { return 10; }
    float getMass() const override { return 500.0f; }
    void addAccelerationAtRelativePosition(const Vec3&, const Vec3& value) override
    { reaction = value; }
    void addFrictionAtAbsolutePosition(const Vec3& point, const Vec3& value) override
    { frictionPoint = point; friction = value; ++frictionCalls; }
};
struct SpringData : SpringTemplate
{
    void setPhysicsNodeComponent(IObject*) const override {} // fixture attaches its own observer
};
struct Wheel : Spring
{
    explicit Wheel(const SpringTemplate* data) : Spring(data) {}
    IObject* engine = nullptr;
    IObject* getEngine() const override { return engine; }
    float getPhysicBoundingRadius() const override { return 0.5f; }
};
struct WheelEngine : EngineBase
{
    explicit WheelEngine(const EngineTemplate* data) : EngineBase(data) {}
    int getEngineType() override { return 0xc2; }
    float getCurrentTorque() const override { return 0.0f; }
    float getGearRatio(int) const override { return 1.0f; }
};
}
extern "C" int bf2ClientCheckMain(int, char**)
{
#if !DEDICATED
    setDedicated(true);
#endif
    classManager = new Classes;
    objectManager = new ObjectManager;
    physicsNodeManager = new PhysicsNodeManager;
    auto* physics = new BasicPhysicsSystem;
    basicPhysicsSystem = physics;
    physics->setGravity(-9.82f);
    auto* root = new Root;
    auto* rootNode = new RootNode;
    root->m_physicsNode = rootNode;
    rootNode->m_object = root;
    root->setAbsolutePosition({10, 2, 20});
    auto* data = new SpringData;
    data->m_physicsFlags = 0;
    data->m_rotateUV = true;
    data->setStrength(17.0f);
    data->setDamping(7.0f);
    auto* wheel = new Wheel(data);
    wheel->setParent(root);
    // Object::addChild clears the absolute-only bit after setParent; the fixture
    // installs this small hierarchy directly, without the response-list manager.
    wheel->updateFlags(0, 0x8000u);
    wheel->setRelativePosition({0.5f, -0.43f, -0.6f});
    auto* node = new PhysicsSpring(data, wheel);
    node->m_object = wheel;
    wheel->m_physicsNode = node;
    node->setRelationToParentPosition(wheel->getRelativePosition());
    auto* response = new ResponsePhysics;
    response->setObject(wheel);
    wheel->m_responsePhysics = response;

    // BF2.exe 683F8F..68402F / dedicated PE 62DE8E..62DF17 / ELF
    // 82AAA64..82AAB31: identity at the authored anchor, with no rest-length subtraction.
    node->updatePhysics(1.0f);
    CHECK(close(wheel->getAbsolutePosition().y, 1.57f));
    CHECK(close(wheel->getRelativePosition().x, 0.5f));
    CHECK(close(wheel->getRelativePosition().z, -0.6f));
    CHECK(close(node->m_deflection.y, 0.0f));

    auto contact = [&](float penetration, float rootCorrection) {
        response->m_contactCount = 1;
        response->m_averageNormal = {0, 1, 0};
        response->m_positionalAdjusts = {0, penetration, 0};
        response->m_rootPositionalAdjusts = {0, rootCorrection, 0};
        response->solveImpulse(node);
    };
    // BF2.exe 6E6D48..6E6E4E / dedicated PE 69AFA8..69B0AE / ELF
    // 836671B..8366814: project (wheel correction - root correction), clamp [0,1].
    contact(0.75f, 0.25f);
    CHECK(close(wheel->getAbsolutePosition().y, 2.07f));
    CHECK(close(wheel->getRelativePosition().y, 0.07f));
    CHECK(response->m_positionalAdjusts.y == 0.0f && response->m_rootPositionalAdjusts.y == 0.0f);
    node->updatePhysics(1.0f);
    CHECK(close(node->m_deflection.y, -0.5f));
    CHECK(close(wheel->getAbsolutePosition().y, 1.57f));
    CHECK(close(rootNode->reaction.y, 12.0f)); // -(17 * -.5 + 7 * -.5)

    contact(2.0f, 0.0f);
    CHECK(close(wheel->getAbsolutePosition().y, 2.57f)); // upper travel bound is one
    node->updatePhysics(1.0f);
    CHECK(close(node->m_deflection.y, -1.0f));
    contact(0.25f, 0.75f);
    CHECK(close(wheel->getAbsolutePosition().y, 1.57f)); // negative projection contributes zero
    node->updatePhysics(1.0f);
    CHECK(close(node->m_deflection.y, 0.0f)); // no deflection filter between ticks

    // BF2.exe 683C00 / dedicated PE 62DB20 / ELF 82AB340:
    // sleep preserves the last deflection as relation - inverse * deflection.
    node->m_deflection = {0, -0.5f, 0};
    wheel->updateFlags(0x800u, 0);
    node->setSleepiness(0);
    CHECK(close(wheel->getRelativePosition().y, 0.07f));
    CHECK(close(wheel->getVisualAbsoluteTransformation().m[13], 2.07f));
    CHECK(node->m_deflection.y == -0.5f);

    // BF2.exe 6E3E10 / dedicated PE 698A40 / ELF 836B3C0, read in full.
    // PE: retained 1/inertia for drive, stored reciprocal for resistance, stored next speed.
    // ELF: divide both torques by inertia, retaining next speed and resistance in registers.
    CHECK(bits(computeWheelSpeed(fromBits(0xbff69284u), fromBits(0x4451c6b2u),
        100.0f, fromBits(0x4253c130u), fromBits(0x3d088889u))) == 0xbfaae244u);
    CHECK(computeWheelSpeed(1, 0, 4, 2, 1) == 0.0f);
    CHECK(bits(computeWheelSpeed(-1, 0, 4, 2, 1)) == 0x80000000u);
    CHECK(computeWheelSpeed(0, 12, 2, 2, 1) == 5.0f);
    CHECK(computeWheelSpeed(0, -12, 2, 2, 1) == -5.0f);
    CHECK(computeWheelSpeed(1, 0, -2, 2, 1) == 2.0f);
    const float nanSpeed = computeWheelSpeed(std::numeric_limits<float>::quiet_NaN(), 0, 1, 1, 1);
    const float zeroInertia = computeWheelSpeed(0, 1, 0, 0, 1);
#if DEDICATED && !defined(_WIN32)
    // ELF FUCOMI/FCMOVBE selects zero for unordered magnitude. PE retains NaN instead.
    CHECK(nanSpeed == 0.0f);
    CHECK(zeroInertia == 0.0f);
#else
    CHECK(std::isnan(nanSpeed));
    CHECK(std::isnan(zeroInertia));
#endif
    // EngineTemplate: BF2.exe 651FE0..652356 / dedicated PE 60A410 /
    // ELF 82A3CE0. These are the literal stores, independent of authored ATV overrides.
    auto* defaults = new EngineTemplate;
    CHECK(defaults->m_distributionA.m_field00 == 0x3f800000
        && defaults->m_distributionB.m_field00 == 0x3f800000);
    CHECK(defaults->m_noPropellerEffectAtSpeed == 100.0f);
#if !DEDICATED || defined(_WIN32)
    CHECK(bits(defaults->m_newCar2WheelInertia) == 0x41440520u);
#else
    CHECK(bits(defaults->m_newCar2WheelInertia) == 0x4144051fu);
#endif
    CHECK(defaults->m_newCar2MinRpm == 1000 && defaults->m_newCar2MaxRpm == 4000);
    CHECK(!defaults->m_newCar2UseClutchedTorque);
    CHECK(defaults->m_newCar2EngineFeedbackMod == 0.2f);
    CHECK(defaults->m_newCar2BrakeTorque == 2000 && defaults->m_newCar2EngineBrakeTorque == 0);
    CHECK(defaults->m_newCar2FrictionTorque == 100 && defaults->m_newCar2FrictionMod == 1);
    CHECK(defaults->m_newCar2SlopeTorqueMod == 1);
    CHECK(defaults->m_newCar2WheelLongFrictionMod == 1 && defaults->m_newCar2WheelLongDriveFrictionMod == 1.5f);
    CHECK(defaults->m_newCar2WheelLongPeakAt == 0.1f && defaults->m_newCar2WheelLongMinDynamicFriction == 0.7f
        && defaults->m_newCar2WheelLongScale == 0.1f);
    CHECK(defaults->m_newCar2WheelLatFrictionMod == 2 && defaults->m_newCar2WheelLatDriveFrictionMod == 0.5f);
    CHECK(defaults->m_newCar2WheelLatPeakAt == 0.1f && defaults->m_newCar2WheelLatMinDynamicFriction == 0.7f
        && defaults->m_newCar2WheelLatScale == 0.1f);

    // BF2.exe 6E54D0 -> 6E4D90 / dedicated PE 699FC0 -> 699880 /
    // ELF 836C3D0 -> 836B4A0: the signed-low-byte engine gate delegates to NewCar2.
    // With zero torque/resistance and matching wheel/tangent speed, slip and friction
    // are zero. The wheel keeps angular speed 1 and contributes one 3.5 * 60/(2*pi) RPM.
    defaults->m_physicsFlags = 0;
    defaults->m_differential = 1;
    defaults->m_newCar2FrictionTorque = 0;
    defaults->m_newCar2WheelInertia = 25;
    auto* engine = new WheelEngine(defaults);
    engine->m_rotationInput = {0, 0, 1};
    engine->m_gear = 1;
    engine->m_byte1DC = false;
    wheel->engine = engine;
    response->setPermanentGrip(8);
    node->m_wheelSpin = 1;
    response->m_grip = 8;
    response->m_contactCount = 1;
    response->m_averageNormal = {0, 1, 0};
    response->m_averageSpeed = {0, 0, 0.5f};
    response->m_averagePosition = {0, -0.5f, 0};
    response->addFriction(node);
    CHECK(node->m_wheelSpin == 1.0f);
    CHECK(engine->m_dword1F0 == 1 && close(engine->m_dword1EC, 33.42253875732421875f));
    CHECK(rootNode->frictionCalls == 1 && rootNode->friction.x == 0 && rootNode->friction.y == 0
        && rootNode->friction.z == 0);
    CHECK(rootNode->wakeCalls == 1);
    CHECK(close(rootNode->frictionPoint.y, wheel->getAbsolutePosition().y - 0.5f));
    CHECK(response->m_contactCount == 0 && response->m_averageNormal.y == 0
        && response->m_averageSpeed.z == 0 && response->m_averagePosition.y == 0);

    // Same event/template-manager setup as auto_use_ability_runtime.cpp.
    eventManager = new EventManager;
    objectTemplateManager = new ObjectTemplateManager;
    objectTemplateManager->setActiveObjectTemplate(defaults);
    mainConsoleObjects->registerConsoleObjects(consoleBindingList("world.objTemplVehicle"));
    // ELF generated executors 87958E0..879BF20: 19 dword fields and one bool byte;
    // slots 122/128 have no property. Values exercise every NewCar2 registration.
    struct Property { const char* name; float* field; const char* token; float value; };
    Property properties[] = {
        {"minRpm", &defaults->m_newCar2MinRpm, "1100", 1100},
        {"maxRpm", &defaults->m_newCar2MaxRpm, "5000", 5000},
        {"wheelInertia", &defaults->m_newCar2WheelInertia, "25", 25},
        {"engineFeedbackMod", &defaults->m_newCar2EngineFeedbackMod, "0.38", 0.38f},
        {"brakeTorque", &defaults->m_newCar2BrakeTorque, "2100", 2100},
        {"engineBrakeTorque", &defaults->m_newCar2EngineBrakeTorque, "750", 750},
        {"frictionTorque", &defaults->m_newCar2FrictionTorque, "101", 101},
        {"frictionMod", &defaults->m_newCar2FrictionMod, "1.5", 1.5f},
        {"slopeTorqueMod", &defaults->m_newCar2SlopeTorqueMod, "0.1", 0.1f},
        {"wheelLongFrictionMod", &defaults->m_newCar2WheelLongFrictionMod, "1.1", 1.1f},
        {"wheelLongDriveFrictionMod", &defaults->m_newCar2WheelLongDriveFrictionMod, "1.2", 1.2f},
        {"wheelLongPeakAt", &defaults->m_newCar2WheelLongPeakAt, "0.11", 0.11f},
        {"wheelLongMinDynamicFriction", &defaults->m_newCar2WheelLongMinDynamicFriction, "0.71", 0.71f},
        {"wheelLongScale", &defaults->m_newCar2WheelLongScale, "0.05", 0.05f},
        {"wheelLatFrictionMod", &defaults->m_newCar2WheelLatFrictionMod, "1.3", 1.3f},
        {"wheelLatDriveFrictionMod", &defaults->m_newCar2WheelLatDriveFrictionMod, "1.5", 1.5f},
        {"wheelLatPeakAt", &defaults->m_newCar2WheelLatPeakAt, "0.12", 0.12f},
        {"wheelLatMinDynamicFriction", &defaults->m_newCar2WheelLatMinDynamicFriction, "0.72", 0.72f},
        {"wheelLatScale", &defaults->m_newCar2WheelLatScale, "0.06", 0.06f},
    };
    for (const Property& property : properties)
    {
        const std::string name = std::string("newCar2.") + property.name;
        ConsoleObject* binding = mainConsoleObjects->getConsoleObject("ObjectTemplate", name.c_str());
        CHECK(binding && std::strcmp(binding->getArgType(0), "float") == 0);
        if (!binding) continue;
        std::string token = property.token;
        binding->execute(&token, 1);
        CHECK(*property.field == property.value);
    }
    ConsoleObject* clutch = mainConsoleObjects->getConsoleObject("ObjectTemplate", "newCar2.useClutchedTorque");
    CHECK(clutch && std::strcmp(clutch->getArgType(0), "bool") == 0);
    if (clutch) {
        std::string token = "1";
        clutch->execute(&token, 1);
        CHECK(defaults->m_newCar2UseClutchedTorque);
    }
    // BF2.exe 6826A0 / dedicated PE 62C780 / ELF 82A05D0, complete torque reader.
    // A unit distribution isolates the listed product order from curve interpolation:
    // PE (180 * .9) * .8 -> 4301999A; ELF 180 * float(.8 * .9) -> 43019999.
    defaults->m_engineType = 0xc2;
    defaults->m_torque = 180;
    for (float& sample : defaults->m_distributionA.m_samples) sample = 1;
    auto* car = new CarEngine(defaults);
    car->m_input = 0.5f;
    car->m_gear = 1;
    car->m_rotationInput = {0, 0, 0.8f};
    car->m_soundInput = 0.9f;
#if !DEDICATED || defined(_WIN32)
    CHECK(bits(car->getCurrentTorque()) == 0x4301999au);
#else
    CHECK(bits(car->getCurrentTorque()) == 0x43019999u);
#endif
    defaults->m_newCar2UseClutchedTorque = false;
    CHECK(car->getCurrentTorque() == 144);
    car->m_gear = 0;
    CHECK(car->getCurrentTorque() == 0);
    car->m_rotationInput.z = -0.8f;
    CHECK(car->getCurrentTorque() == -144);
    car->m_gear = 1;
    CHECK(car->getCurrentTorque() == 0);
    // BF2.exe 681D56..681E69 / dedicated PE 62BE85..62BF92 /
    // ELF 82A0068..82A0189 consume/reset RPM feedback, then map it through min/max.
    // Disable rotational limits and sound; this is the engine tick, not a game tick.
    defaults->m_newCar2MinRpm = 1000;
    defaults->m_newCar2MaxRpm = 5000;
    defaults->m_maxSpeed = {0, 0, 0};
    car->setParent(root);
    car->m_engineRunning = true;
    car->m_input = 0.2f;
    car->m_rotationInput.z = 0.8f;
    car->m_soundInput = 1;
    car->m_dword1EC = 6000;
    car->m_dword1F0 = 2;
    const float spinBeforeTick = node->m_wheelSpin;
    car->handleUpdate(1.0f / 30.0f, 4);
    CHECK(car->m_input == 0.5f);
    CHECK(car->m_dword1EC == 0 && car->m_dword1F0 == 0);
    CHECK(car->m_rotationInput.z == 0.8f);
    CHECK(car->m_gear == 1 && car->m_soundInput == 1 && !car->m_byte1DC);
    CHECK(node->m_wheelSpin == spinBeforeTick);
    std::printf("wheel contact: %d checks, %d failures\n", checks, failures);
    std::fflush(nullptr);
    std::_Exit(failures ? 1 : 0);
}
