// [TEMP] [CHOSEN, not recovered] Real console/receiver checks without engine startup.
// Models input availability and authored descriptor state; it does not construct the GPU-owning
// particle manager or exercise particle collection. Unused observer methods abort. Services live until exit.
// This fixture is selected by the macOS console checks and uses POSIX process/file APIs.
#if !defined(_WIN32)
#include "../BF2/Core/ConsoleObjectMacro.h"
#include "../BF2/Core/ClassManager.h"
#include "../BF2/Core/EventManager.h"
#include "../BF2/Core/Ids.h"
#include "../BF2/Core/SettingsRepostitory.h"
#include "../BF2/Core/Modules.h"
#include "../BF2/IO/Console/Console.h"
#include "../BF2/IO/File/FileManager.h"
#include "../BF2/IO/File/UnixFileSystem.h"
#include "../BF2/IO/Input/NullInputDeviceManager.h"
#include "../BF2/IO/Input/ControlMap.h"
#include "../BF2/IO/Input/ControlMapManager.h"
#include "../BF2/Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../BF2/Scene/Object/ObjectManager.h"
#include "../BF2/Scene/Object/PlayerManager.h"
#include "../BF2/Game/Objects/IPlayer.h"
#include "../BF2/Game/Objects/Base/SimpleObjectTemplate.h"
#include "../BF2/Game/Objects/PlayerControlObjectTemplate.h"
#include "../BF2/Game/Objects/ToggleCameraCompTemplate.h"
#include "../BF2/Game/Objects/TemplateLeaves.h"
#include "../BF2/Game/Objects/GrapplingHookRopeTemplate.h"
#include "../BF2/Game/Objects/DestroyableObjectTemplate.h"
#include "../BF2/Game/Objects/Game/PlayerControlObject.h"
#include "../BF2/Game/Objects/Game/GroundContactSound.h"
#include "../BF2/Game/Objects/Game/ObjectSpawner.h"
#include "../BF2/Game/Objects/ObjectSpawnerTemplate.h"
#include "../BF2/Game/Objects/ObjectLayoutAccess.h"
#include "../BF2/Game/GameLogic/SquadManager/SquadManager.h"
#include "../BF2/Game/GameLogic/SpawnSystem/SpawnManager.h"
#include "../BF2/Game/Main/Game.h"
#include "../BF2/Game/Utility/Vars.h"
#include "../BF2/Physics/PhysicsUtil.h"
#include "../BF2/Physics/BasicPhysicsSystem.h"
#include "../BF2/Physics/CollisionManager.h"
#include "../BF2/Physics/HeightmapCluster.h"
#include "../BF2/Physics/Heightmap.h"
#include "../BF2/Sound/NullSound.h"
#include "../BF2/Game/Objects/Fx/ParticleSystemTemplates.h"
#include "../BF2/Game/Objects/Base/BundleTemplate.h"
#include "../BF2/Game/Objects/EngineTemplate.h"
#include "../BF2/Game/Objects/Object.h"
#include "../BF2/Game/Objects/Game/PlayerControlObjectUtils.h"
#include "../BF2/Game/Objects/RotationalBundleTemplate.h"
#include "../BF2/Game/Objects/Game/SoldierTemplate.h"
#include "../BF2/Game/Objects/Projectiles/ProjectileCompTemplates.h"
#include "../BF2/Game/Objects/Weapons/RecoilComponents/SoldierBasedRecoilComp.h"
#include "../BF2/Game/Objects/Weapons/AnimationComponents/DefaultAnimationComp.h"
#include "../BF2/Game/Objects/ForceObjectTemplate.h"
#include "../BF2/Game/Objects/CameraTemplate.h"
#include "../BF2/Game/Objects/Fx/EffectBundle.h"
#include "../BF2/Game/Objects/Fx/EffectBundleTemplate.h"
#include "../BF2/Game/Objects/Fx/AirDraftEffectBundleTemplate.h"
#include "../BF2/Game/Objects/Fx/WheelEffectBundleTemplate.h"
#include "../BF2/Game/Objects/TemplateLeaves.h"
#include "../BF2/Game/Objects/Game/AreaObject.h"
#include "../BF2/Game/Objects/Visual/LightSource.h"
#include "../BF2/Game/Objects/Visual/LightSourceTemplate.h"
#include "../BF2/Geom/ParticleSystem/ParticleSystemManager.h"
#include <template_save_descriptors.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <cfloat>
#include <cmath>
#include <limits>
#include <initializer_list>
#include <sys/stat.h>
#include <console_game_probe.h>
#include <console_effect_probe.h>
#include <console_player_probe.h>
#include "console_tool_bindings_runtime.h"
#include "console_bf_bindings_runtime.h"

namespace dice { namespace hfe { extern ClassManager* classManager;
extern IBase* squadManager;
extern IBase* spawnManager;
namespace io { extern IBase* inputDeviceManager; }
namespace io { extern IBase* controlMapManager; }
namespace world {
extern IBase* heightmapCluster;
ConsoleObjectList& objTemplFxConsoleObjects();
}
} }
using namespace dice::hfe;
using namespace dice::hfe::world;
#include "retail_record_checks.h"

static int checks, failures;
static void check(bool value, const char* text)
{ ++checks; if (!value) { ++failures; std::fprintf(stderr, "FAIL %s\n", text); } }
static ConsoleObject* row(const char* object, const char* method)
{
    auto* result = mainConsoleObjects->getConsoleObject(object, method);
    check(result != 0, method);
    if (!result) std::abort();
    return result;
}
static ConsoleObject* declared(const char* tag, const char* name)
{
    for (auto* binding : consoleBindingList(tag))
        if (std::string(binding->getFunctionName()) == name) return binding;
    check(false, name); std::abort();
}
static std::string call(const char* object, const char* method, std::initializer_list<std::string> values = {})
{
    std::string args[10]; unsigned int i = 0;
    for (const auto& value : values) args[i++] = value;
    return row(object, method)->execute(args, static_cast<int>(i));
}
struct Simple : SimpleObjectTemplate { unsigned int grip() const { return m_grip; } };
struct Sprite : SpriteParticleSystemTemplate
{ void attach(geom::IParticleSystemTemplate* value) { m_impl = value; } };
struct SkyLight : LightSource
{
    explicit SkyLight(const LightSourceTemplate* value) : LightSource(value) {}
    int selections = 0;
    void setAsSkyLight() override { ++selections; }
};
static std::vector<int> arrowCalls;
struct Arrow : Bundle
{
    Arrow(const BundleTemplate* value, AreaObject* owner) : Bundle(value), area(owner) {}
    AreaObject* area;
    Vec3 position;
    void init() override { arrowCalls.push_back(1); area->setAbsolutePosition(Vec3{10, 11, 12}); }
    void setAbsolutePosition(const Vec3& value) override { arrowCalls.push_back(2); position = value; }
};
struct ArrowTemplate : BundleTemplate
{
    AreaObject* area = 0;
    mutable Arrow* arrow = 0;
    IObject* createObject() const override
    { arrowCalls.push_back(0); arrow = new Arrow(this, area); return arrow; }
};
struct Templates : ObjectTemplateManager
{
    using ObjectTemplateManager::getTemplate;
    IObjectTemplate* directionArrow = 0;
    IObjectTemplate* getTemplate(const std::string& name) const override
    { return name == "DirectionArrow" ? directionArrow : ObjectTemplateManager::getTemplate(name); }
};
struct Grappling : GrapplingHookRopeTemplate
{
    float length() const { return _float174; }
    int links() const { return _dword178; }
};
struct Pco : PlayerControlObjectTemplate
{
    using PlayerControlObjectTemplate::m_groundContactVolume;
    using PlayerControlObjectTemplate::m_damagedAmbientSoundLimit;
};
struct Vehicle : PlayerControlObject
{
    explicit Vehicle(PlayerControlObjectTemplate* value) : PlayerControlObject(value) {}
    void initGroundContact()
    {
        // The copied member reads use this same template with fixture-visible fields.
        const Pco* const m_template = static_cast<const Pco*>(PlayerControlObject::m_template);
#include <console_ground_contact_init.h>
    }
    GroundContactSound* groundContact() const { return m_groundContactSound; }
    void attachTo(IObject* parent) { m_parent = parent; }
};
struct RetainedSound : NullSound
{
    int retains = 0;
    int addRef() override { return ++retains; }
    int release() override { return --retains; }
};
struct Spawner : ObjectSpawner
{
    explicit Spawner(ObjectSpawnerTemplate* value) : ObjectSpawner(value) {}
    int writes = 0, liveTeam = 0;
    void setTeam(int value) override { ++writes; liveTeam = value; }
};
template<class Template> struct Particle : Template
{ void attach(geom::IParticleSystemTemplate* value) { this->m_impl = value; } };
template<class Descriptor> struct LightDescriptor : Descriptor
{
    unsigned writes = 0, refreshes = 0;
    std::function<void()> onWrite;
    void setLightAffectionFactor(float value) override
    {
        Descriptor::setLightAffectionFactor(value);
        ++writes;
        if (onWrite) onWrite();
    }
    void refreshDerivedState() override
    {
        check(writes == refreshes + 1, "light affection setter precedes refresh");
        ++refreshes;
    }
};
static void propertyMetadata(const char* name, int category, const char* type)
{
    auto* binding = row("ObjectTemplate", name);
    check(binding->getAccess() == 2 && binding->getCategory() == category && binding->isDynamic()
          && binding->isSetGet() && !binding->hasRange() && binding->getMinNoArgs() == 0
          && binding->getMaxNoArgs() == 1 && std::string(binding->getReturnType()) == type,
          "template property metadata");
}
template<class Template, class Descriptor> static void particleLight()
{
    auto* particle = new Particle<Template>;
    // Dedicated templates can lack descriptors: the shipped setter must accept that state.
    particle->setLightAffectionFactor(0.75f);
    auto* descriptor = new LightDescriptor<Descriptor>;
    particle->attach(descriptor); objectTemplateManager->setActiveObjectTemplate(particle);
    propertyMetadata("LightAffectionFactor", 19, "float");
    for (const char* value : {"0.25", "-1", "2"})
    {
        call("ObjectTemplate", "LightAffectionFactor", {value});
        check(std::stof(call("ObjectTemplate", "LightAffectionFactor")) == std::stof(value)
              && descriptor->valueLightAffectionFactor == std::stof(value), "light affection typed round trip");
    }
    check(descriptor->writes == 3 && descriptor->refreshes == 3, "one refresh per light affection write");
    descriptor->onWrite = [particle] { particle->attach(0); };
    call("ObjectTemplate", "LightAffectionFactor", {"0.5"});
    check(descriptor->writes == 4 && descriptor->refreshes == 3, "light affection rechecks descriptor after setter");
    particle->attach(descriptor);
    propertyMetadata("isStaticSystem", 21, "bool");
    call("ObjectTemplate", "isStaticSystem", {"1"});
    check(call("ObjectTemplate", "isStaticSystem") == "1", "all four particle classes accept static flag");
}

template<class Template> static void particleReadRefusal()
{
    auto* particle = new Template;
    objectTemplateManager->setActiveObjectTemplate(particle);
    // ELF 0x0820DF10/0x0820E000 initialize +0x3C to null. The leaf initializers
    // only replace it when ParticleSystemManager exists; no renderer is constructed here.
    check(!particle->hasParticleSystemDescriptor(), "particle template starts without a descriptor");
    for (const char* name : {"timeToLive", "randomTimeToLive", "emitSpeed", "QualityLevel",
                             "LodDistance", "preWarmTime", "gravity", "gasCloudType"})
    {
        check(call("ObjectTemplate", name) == "Method is not active!",
              "descriptor-less particle read uses the inactive console answer");
        std::string output;
        io::mainConsole->executeLine(std::string("ObjectTemplate.") + name, output,
                                    false, false, false, false, true);
        check(output == "Method is not active!", "particle read refusal reaches console dispatch");
    }
    check(call("ObjectTemplate", "timeToLive", {"3"}).empty(), "descriptor-less setter still accepts input");
    check(call("ObjectTemplate", "emitterType") == "Standard", "local emitter type remains readable");
}
struct Device : io::IAdvancedInputDevice
{
    io::InputDeviceAxes axis = io::IDAxis_None; bool inverted = false; unsigned int writes = 0;
    float scale = 0;
    void setInvertAxis(io::InputDeviceAxes a, bool b) override { axis = a; inverted = b; ++writes; }
    void addRef() override { std::abort(); }
    int getRef() override { std::abort(); }
    int release() override { std::abort(); }
    void* queryInterface(unsigned int) const override { std::abort(); }
    io::InputDeviceTypes getType() const override { std::abort(); }
    bool setCooperativeMode(io::InputDeviceMode) override { std::abort(); }
    io::InputDeviceMode getCooperativeMode() const override { std::abort(); }
    bool activate() override { std::abort(); }
    bool deActivate() override { std::abort(); }
    void update(float) override { std::abort(); }
    bool isActive() const override { std::abort(); }
    bool getNextInput(io::InputDeviceAxes&, io::InputDeviceButtons&, io::InputDeviceKeys&, bool&) override { std::abort(); }
    int getNumAxes() const override { std::abort(); }
    float readAxis(io::InputDeviceAxes, bool) const override { std::abort(); }
    bool getInvertAxis(io::InputDeviceAxes) const override { std::abort(); }
    void setAxisScale(io::InputDeviceAxes a, float value) override { axis = a; scale = value; }
    float getAxisScale(io::InputDeviceAxes) const override { std::abort(); }
    void setAxisAdd(io::InputDeviceAxes, float) override { std::abort(); }
    float getAxisAdd(io::InputDeviceAxes) const override { std::abort(); }
    int getNumButtons() const override { std::abort(); }
    bool buttonDown(io::InputDeviceButtons) const override { std::abort(); }
    bool buttonPressed(io::InputDeviceButtons) const override { std::abort(); }
    bool buttonReleased(io::InputDeviceButtons) const override { std::abort(); }
    float buttonPressedSampleLatency(io::InputDeviceButtons) const override { std::abort(); }
};
struct Devices : io::NullInputDeviceManager
{
    Device* device = 0;
    io::IInputDevice* getInputDevice(io::InputDeviceFlags flags) const override
    { check(flags == io::IDFGameController_0, "device flags forwarded"); return device; }
};

// [TEMP] Records console dispatch without grid membership, camera queries or mesh content.
struct ConsoleWorldObject : Bundle
{
    explicit ConsoleWorldObject(BundleTemplate* value) : Bundle(value) {}
    IObject* child = 0;
    std::vector<std::pair<unsigned, unsigned>> writes;
    std::function<void()> onWrite;
    const std::string& getName() const override { static const std::string name = "receiver"; return name; }
    IObject* getChild() const override { return child; }
    void updateFlags(unsigned set, unsigned clear) override
    { writes.emplace_back(set, clear); m_flags = (m_flags | set) & ~clear; if (onWrite) onWrite(); }
};
struct ConsoleWorldManager : ObjectManager
{
    IObject* named = 0;
    int terrainRefreshes = 0;
    void refreshTerrainSampling() override { ++terrainRefreshes; }
    mutable int activeQueries = 0;
    mutable std::function<void()> onActive;
    int gridCalls = 0, cells = 0;
    int gridRefreshes = 0;
    Vec2 minimum{}, maximum{}; Vec3 offset{};
    void initGrid(const Vec2& a, const Vec2& b, int c, const Vec3& d) override
    { ++gridCalls; minimum = a; maximum = b; cells = c; offset = d; }
    void updateObjectsInGrid() override { ++gridRefreshes; }
    IObject* getObjectFromNameHash(const std::string& name) override
    { return name == "receiver" ? named : 0; }
    IObject* getActiveObject() const override
    {
        ++activeQueries;
        if (onActive) { auto callback = onActive; onActive = {}; callback(); }
        return ObjectManager::getActiveObject();
    }
};
struct ConsolePlayers : PlayerManager
{
    std::list<IPlayer*> players;
    std::string saved;
    bool accepted = true;
    mutable int activeQueries = 0;
    const std::list<IPlayer*>& getPlayers() override { return players; }
    bool saveAllPlayers(const std::string& path) override { saved = path; return accepted; }
    IPlayer* getActivePlayer() const override { ++activeQueries; return PlayerManager::getActivePlayer(); }
};
struct ConsoleCollision : CollisionManager
{
    int last = 0, integer = 0; unsigned first = 0, second = 0;
    float scalar = 0; Vec3 vector{}; std::string name;
    void create(const std::string& value) override { last = 1; name = value; }
    void setActiveLod(int value) override { last = 2; integer = value; CollisionManager::setActiveLod(value); }
    void setGeometry(bool value) override { last = 3; integer = value; CollisionManager::setGeometry(value); }
    void setDrawDistance(float value) override { last = 4; scalar = value; CollisionManager::setDrawDistance(value); }
    void drawOnlyRoot(bool value) override { last = 5; integer = value; CollisionManager::drawOnlyRoot(value); }
    void drawMeshes(bool value) override { last = 6; integer = value; CollisionManager::drawMeshes(value); }
    void drawBoundingBoxes(bool value) override { last = 7; integer = value; CollisionManager::drawBoundingBoxes(value); }
    void drawPivots(bool value) override { last = 8; integer = value; CollisionManager::drawPivots(value); }
    void drawNormals(bool value) override { last = 9; integer = value; CollisionManager::drawNormals(value); }
    void drawTestedFaces(bool value) override { last = 10; integer = value; CollisionManager::drawTestedFaces(value); }
    void drawIntersectFaces(bool value) override { last = 11; integer = value; CollisionManager::drawIntersectFaces(value); }
    void drawSoldierMesh(bool value) override { last = 12; integer = value; CollisionManager::drawSoldierMesh(value); }
    void drawPrimitives(bool value) override { last = 13; integer = value; CollisionManager::drawPrimitives(value); }
    void drawForces(bool value) override { last = 14; integer = value; CollisionManager::drawForces(value); }
    void updateFlagsOfObjectInFocus(unsigned a, unsigned b) override { last = 15; first = a; second = b; }
    void setSleepinessOfObjectInFocus(int value) override { last = 16; integer = value; }
    void rotateObjectInFocusAroundAxis(unsigned axis, float degrees) override { last = 17; first = axis; scalar = degrees; }
    void rotateObjectInFocusAroundVector(const Vec3& axis, float degrees) override { last = 18; vector = axis; scalar = degrees; }
};
struct ConsoleWaterTile : Heightmap
{
    ConsoleWorldManager* objects = 0;
    ConsoleWorldObject* water = 0;
    int calls = 0, expectedRefreshes = 0;
    std::vector<IObject*>* collected = 0;
    void compileWaterMeshesIntoHeightmap(std::vector<IObject*>& result) override
    {
        check(objects->gridRefreshes == expectedRefreshes, "water bake refreshes grid before tile dispatch");
        check(water->writes.empty(), "water collision remains enabled until all tiles finish");
        ++calls; collected = &result; result.push_back(water);
    }
};
struct ConsoleWaterCluster : HeightmapCluster
{
    int side = 3;
    ConsoleWaterTile* tile = 0;
    mutable std::vector<std::pair<int, int>> sectors;
    int getClusterSize() const override { return side; }
    IHeightmap* getHeightmapInSector(int x, int z) const override
    { sectors.emplace_back(x, z); return tile; }
};
static void consoleWorldPhysicsBindings()
{
    auto* oldObjects = objectManager;
    auto* oldPlayers = playerManager;
    auto* oldCollision = collisionManager;
    auto* oldPhysics = basicPhysicsSystem;
    auto* oldCluster = heightmapCluster;
    auto* objects = new ConsoleWorldManager; objectManager = objects;
    auto* players = new ConsolePlayers; playerManager = players;
    auto* collision = new ConsoleCollision; collisionManager = collision;
    auto* physics = new BasicPhysicsSystem; basicPhysicsSystem = physics;
    auto metadata = [](const char* object, const char* name, int kind, bool dynamic,
                       int min, int max, const char* result, bool range = false) {
        auto* binding = row(object, name);
        check(binding->getAccess() == 2 && binding->getCategory() == 0 && binding->getType() == kind
              && binding->isDynamic() == dynamic && binding->getMinNoArgs() == min
              && binding->getMaxNoArgs() == max && binding->hasRange() == range
              && std::string(binding->getReturnType()) == result, "world/physics binding metadata");
    };
    metadata("ObjectManager", "drawStats", 1, true, 0, 1, "int");
    call("ObjectManager", "drawStats", {"-3"});
    check(call("ObjectManager", "drawStats") == "-3" && objects->getDrawStats() == -3, "draw stats integer round trip");
    metadata("Object", "initGrid", 0, false, 4, 4, "void");
    check(std::string(row("Object", "initGrid")->getArgType(0)) == "Vec2"
          && std::string(row("Object", "initGrid")->getArgType(1)) == "Vec2"
          && std::string(row("Object", "initGrid")->getArgType(2)) == "int"
          && std::string(row("Object", "initGrid")->getArgType(3)) == "Vec3", "grid argument types");
    check(call("Object", "initGrid", {"-2/3", "4/5", "7", "1/2/3"}).empty()
          && objects->gridCalls == 1 && objects->minimum.x == -2 && objects->minimum.y == 3
          && objects->maximum.x == 4 && objects->maximum.y == 5 && objects->cells == 7
          && objects->offset.z == 3, "grid arguments dispatch to manager");

    auto* light = new LightSource(new LightSourceTemplate);
    objectManager->setActiveObject(light);
    for (const char* name : {"direction", "scale", "color"})
    {
        metadata("Object", name, 1, true, 0, 1, "Vec3");
        check(std::string(row("Object", name)->getArgType(0)) == "Vec3", "light vector argument type");
        const char* value = std::string(name) == "direction" ? "0/0/1" : "2/3/4";
        check(call("Object", name, {value}).empty() && call("Object", name) == value, "light vector round trip");
        auto* binding = static_cast<ConsoleObjectBaseImpl*>(row("Object", name));
        objects->onActive = [binding] { binding->setArgFromString(1, "1/0/0"); };
        std::string args[] = {value}; binding->execute(args, 1);
        check(call("Object", name) == value, "light vector is copied before receiver selection");
    }
    for (const char* name : {"attenuationRange1", "attenuationRange2", "HDRIntensity", "coneAngle1", "coneAngle2", "fov"})
    {
        metadata("Object", name, 1, true, 0, 1, "float");
        check(std::string(row("Object", name)->getArgType(0)) == "float", "light scalar argument type");
        check(call("Object", name, {"12.5"}).empty() && call("Object", name) == "12.5", "light scalar round trip");
        auto* binding = static_cast<ConsoleObjectBaseImpl*>(row("Object", name));
        objects->onActive = [binding] { binding->setArgFromString(1, "99"); };
        std::string args[] = {"12.5"}; binding->execute(args, 1);
        check(call("Object", name) == "12.5", "light scalar is copied before receiver selection");
    }
    auto* object = new ConsoleWorldObject(new BundleTemplate);
    auto* child = new ConsoleWorldObject(new BundleTemplate); object->child = child;
    objects->named = object; objects->setActiveObject(object);
    for (const char* name : {"direction", "scale", "color", "attenuationRange1", "attenuationRange2",
                             "HDRIntensity", "coneAngle1", "coneAngle2", "fov"})
        check(!mainConsoleObjects->getConsoleObject("Object", name), "light properties reject other object classes");
    metadata("Object", "absolutePositionSecondary", 1, true, 0, 1, "Vec3", true);
    auto* position = row("Object", "absolutePositionSecondary");
    check(position->getRangeAsString() == std::make_pair(std::string("-4096/-4096/-4096"), std::string("4096/4096/4096"))
          && position->getDeltaAsString() == "0.001/0.001/0.001", "secondary position informational range");
    auto bounds = position->getRange();
    check(static_cast<const Vec3*>(bounds.first)->y == -4096 && static_cast<const Vec3*>(bounds.second)->z == 4096,
          "secondary position range pointers hold vectors");
    call("Object", "absolutePositionSecondary", {"5000/-6000/7"});
    objects->onActive = [position] { static_cast<ConsoleObjectBaseImpl*>(position)->setArgFromString(1, "9/9/9"); };
    std::string secondary[] = {"5000/-6000/7"}; position->execute(secondary, 1);
    static_cast<ConsoleObjectBaseImpl*>(position)->checkObjectRange(true);
    check(call("Object", "absolutePositionSecondary") == "5000/-6000/7"
          && object->getAbsolutePositionSecondary().y == -6000, "secondary position does not clamp");
    metadata("Object", "rotationSecondary", 1, true, 0, 1, "Vec3");
    call("Object", "rotationSecondary", {"12/-23/34"});
    check(call("Object", "rotationSecondary") == "12/-23/34" && object->getRotationSecondary().z == 34,
          "secondary rotation round trip");
    const char* flagNames[] = {"isVisible", "hasUpdate", "hasCollision", "isInGrid", "isSaveable"};
    const unsigned masks[] = {2, 0x800, 0x100, 0x400, 0x20000};
    for (int i = 0; i < 5; ++i)
    {
        metadata("Object", flagNames[i], 1, true, 0, 1, "bool");
        auto* binding = row("Object", flagNames[i]);
        std::string args[] = {"1"}; objects->activeQueries = 0;
        binding->execute(args, 1);
        check(objects->activeQueries == 2, "object flag setter repeats active query");
        objects->activeQueries = 0; binding->execute(args, 0);
        check(objects->activeQueries == 2, "object flag getter repeats active query");
        for (const char* value : {"1", "0"})
        {
            call("Object", flagNames[i], {value});
            check(call("Object", flagNames[i]) == value, "object flag round trip");
            check(object->writes.back() == (value[0] == '1' ? std::make_pair(masks[i], 0u) : std::make_pair(0u, masks[i])),
                  "object property uses exact set/clear masks");
        }
    }
    const char* recursive[] = {"setIsInTweakModeRecursive", "setIsVisibleRecursive", "setIsSaveableRecursive"};
    const unsigned recursiveMasks[] = {0x10000, 2, 0x20000};
    for (int i = 0; i < 3; ++i)
    {
        metadata("Object", recursive[i], 0, false, 1, 1, "void");
        for (const char* value : {"1", "0"})
        {
            check(call("Object", recursive[i], {value}).empty(), "recursive flags publish no result");
            const auto expected = value[0] == '1' ? std::make_pair(recursiveMasks[i], 0u) : std::make_pair(0u, recursiveMasks[i]);
            check(object->writes.back() == expected && child->writes.back() == expected, "recursive flags reach root and child");
        }
    }

    auto* cluster = new ConsoleWaterCluster;
    auto* tile = new ConsoleWaterTile;
    cluster->tile = tile; tile->objects = objects; tile->water = object;
    heightmapCluster = cluster;
    metadata("HeightmapCluster", "compileWaterMeshesIntoHeightmap", 0, false, 0, 0, "void");
    for (int side : {3, 0, -3})
    {
        cluster->side = side; cluster->sectors.clear(); tile->calls = 0;
        tile->expectedRefreshes = objects->gridRefreshes + 1;
        object->writes.clear(); child->writes.clear();
        object_detail::LayoutAccess::flags(object) = 0x102;
        object->onWrite = [tile, child] { tile->collected->push_back(child); };
        check(call("HeightmapCluster", "compileWaterMeshesIntoHeightmap").empty(), "water bake has no console result");
        const int expected = side == 3 ? 9 : side == 0 ? 1 : 0;
        std::vector<std::pair<int, int>> sectors;
        if (side >= 0)
            for (int z = -(side / 2); z <= side / 2; ++z)
                for (int x = -(side / 2); x <= side / 2; ++x) sectors.emplace_back(x, z);
        check(tile->calls == expected && cluster->sectors == sectors, "water bake visits every sector in row order");
        check(object->writes == std::vector<std::pair<unsigned, unsigned>>(expected, {0, 0x100})
              && child->writes.empty(), "water bake clears collision using the collected count before callbacks");
        check(object->getFlags() == (expected ? 2u : 0x102u), "water bake preserves unrelated flags");
    }
    object->onWrite = {}; heightmapCluster = 0;
    check(!mainConsoleObjects->getConsoleObject("HeightmapCluster", "compileWaterMeshesIntoHeightmap"), "water bake requires cluster");

    auto* first = new ConsolePlayerProbe; first->name = "first";
    auto* second = new ConsolePlayerProbe; second->name = "second";
    metadata("Player", "list", 0, false, 0, 0, "std::string");
    check(call("Player", "list").empty(), "empty player list");
    players->players = {second, first};
    check(call("Player", "list") == "second\nfirst\n", "player list preserves registry order");
    metadata("Player", "saveAll", 0, false, 0, 1, "bool");
    check(call("Player", "saveAll") == "1" && players->saved == "level/players.con", "default player save path");
    players->accepted = false;
    check(call("Player", "saveAll", {"custom.con"}) == "0" && players->saved == "custom.con", "explicit player save path and failure result");
    players->setActivePlayer(first);
    for (const char* name : {"isAi", "isNetwork"})
    {
        metadata("Player", name, 1, true, 0, 1, "bool");
        auto* binding = row("Player", name);
        std::string args[] = {"1"}; players->activeQueries = 0;
        binding->execute(args, 1);
        check(players->activeQueries == 2, "player flag setter repeats active query");
        players->activeQueries = 0; binding->execute(args, 0);
        check(players->activeQueries == 2, "player flag getter repeats active query");
        for (const char* value : {"1", "0"})
        {
            call("Player", name, {value});
            const unsigned mask = std::string(name) == "isAi" ? 1 : 2;
            check(call("Player", name) == value && first->writes.back()
                  == (value[0] == '1' ? std::make_pair(mask, 0u) : std::make_pair(0u, mask)), "player flag exact mask round trip");
        }
    }
    metadata("Player", "name", 2, true, 0, 0, "std::string");
    check(call("Player", "name") == "first", "read-only active player name");
    metadata("Player", "vehicle", 1, true, 0, 1, "IObject_ptrproxy");
    call("Player", "vehicle", {"receiver"});
    check(first->vehicle == object && first->inputId == -1 && call("Player", "vehicle") == "receiver", "vehicle proxy and default input id");
    metadata("Player", "setVehicleWithInputId", 0, true, 2, 2, "bool");
    first->accepted = false;
    check(call("Player", "setVehicleWithInputId", {"receiver", "3"}) == "0" && first->inputId == 3,
          "vehicle command preserves false result and explicit input id");
    first->accepted = true;
    check(call("Player", "setVehicleWithInputId", {"NoObject", "-2"}) == "1" && !first->vehicle && first->inputId == -2,
          "vehicle command passes null proxy and negative input id");

    metadata("physics", "wind", 1, true, 0, 1, "Vec3");
    call("physics", "wind", {"2/3/4"});
    check(call("physics", "wind") == "0/0/0", "wind preserves distinct setter and getter storage");
    metadata("CollisionManager", "useDeferredLoading", 1, true, 0, 1, "bool");
    for (const char* value : {"0", "1"})
    { call("CollisionManager", "useDeferredLoading", {value}); check(call("CollisionManager", "useDeferredLoading") == value, "deferred loading round trip"); }
    const char* commands[] = {"create", "setActiveLod", "setGeometry", "setDrawDistance", "drawOnlyRoot",
        "drawMeshes", "drawBoundingBoxes", "drawPivots", "drawNormals", "drawTestedFaces", "drawIntersectFaces",
        "drawSoldierMesh", "drawPrimitives", "drawForces", "updateFlagsOfObjectInFocus", "setSleepinessOfObjectInFocus",
        "rotateObjectInFocusAroundAxis", "rotateObjectInFocusAroundVector"};
    const char* types[] = {"std::string", "int", "bool", "float", "float", "bool", "bool", "bool", "bool", "bool",
        "bool", "bool", "bool", "bool", "U32", "int", "uint", "Vec3"};
    for (int i = 0; i < 18; ++i)
    {
        const int argc = i == 14 || i >= 16 ? 2 : 1;
        metadata("CollisionManager", commands[i], 0, false, argc, argc, "void");
        check(std::string(row("CollisionManager", commands[i])->getArgType(0)) == types[i], "collision argument type");
        if (argc == 1)
        {
            const char* value = i == 0 ? "mesh" : i == 1 || i == 15 ? "-7" : i == 3 ? "-12.5" : i == 4 ? "-0.25" : "1";
            check(call("CollisionManager", commands[i], {value}).empty() && collision->last == i + 1, "collision void dispatch");
            check(i == 0 ? collision->name == "mesh" : i == 3 ? collision->scalar == -12.5f
                  : i == 1 || i == 15 ? collision->integer == -7 : collision->integer == 1, "collision forwarded value");
        }
        else
        {
            check(std::string(row("CollisionManager", commands[i])->getArgType(1)) == (i == 14 ? "U32" : "float"), "collision second argument type");
            check(call("CollisionManager", commands[i], {i == 17 ? "1/2/3" : "4294967295", i == 14 ? "2147483648" : "-12.5"}).empty()
                  && collision->last == i + 1, "collision two-argument dispatch");
            check(i == 14 ? collision->first == 0xffffffffu && collision->second == 0x80000000u
                  : collision->scalar == -12.5f && (i == 17 ? collision->vector.z == 3 : collision->first == 0xffffffffu),
                  "collision unsigned/vector/float values");
        }
    }
    call("CollisionManager", "drawOnlyRoot", {"0"}); check(collision->integer == 0, "zero float clears root-only draw");
    objects->setActiveObject(0); players->setActivePlayer(0); basicPhysicsSystem = 0; collisionManager = 0;
    for (const char* name : flagNames) check(!mainConsoleObjects->getConsoleObject("Object", name), "object flags require active object");
    for (const char* name : recursive) check(!mainConsoleObjects->getConsoleObject("Object", name), "recursive flags require active object");
    for (const char* name : {"name", "isAi", "isNetwork", "vehicle", "setVehicleWithInputId"})
        check(!mainConsoleObjects->getConsoleObject("Player", name), "player properties require active player");
    for (const char* name : commands) check(!mainConsoleObjects->getConsoleObject("CollisionManager", name), "collision command requires singleton");
    check(!mainConsoleObjects->getConsoleObject("physics", "wind"), "wind requires singleton");
    objectManager = 0;
    check(!mainConsoleObjects->getConsoleObject("ObjectManager", "drawStats")
          && !mainConsoleObjects->getConsoleObject("Object", "initGrid"), "manager properties require singleton");
    objectManager = oldObjects; playerManager = oldPlayers; collisionManager = oldCollision; basicPhysicsSystem = oldPhysics;
    heightmapCluster = oldCluster;
}

// [TEMP] Exposes the actual receiver fields and records virtual dispatch; no engine startup.
struct EngineFields : EngineTemplate
{
    using EngineTemplate::m_heatIncrement;
    using EngineTemplate::m_coolingFactor;
    using EngineTemplate::m_inverseHeatBar;
    using EngineTemplate::m_heatBarType;
    using EngineTemplate::m_trackTurnLowAmplitude;
    using EngineTemplate::m_trackTurnLowOffset;
    using EngineTemplate::m_trackTurnHighAmplitude;
    using EngineTemplate::m_trackTurnHighOffset;
    using EngineTemplate::m_sprintGear1Dampen;
    using EngineTemplate::m_sprintGear2Dampen;
    using EngineTemplate::m_sprintGear3Dampen;
    using EngineTemplate::m_sprintGear4Dampen;
    using EngineTemplate::m_sprintGear5Dampen;
    using EngineTemplate::m_dampenSprintRotationalForceInAirMod;
    using EngineTemplate::m_alwaysPlaySound;
};
struct ForceFields : ForceObjectTemplate
{
    using ForceObjectTemplate::rotationalForce;
    using ForceObjectTemplate::isCounterForce;
};
struct OvergrowthTemplate : SimpleObjectTemplate
{
    bool value = false;
    int writes = 0;
    void setIsOvergrowth(bool input) override { value = input; ++writes; }
    bool getIsOvergrowth() const override { return value; }
};
struct WheelEffectTemplate : WheelEffectBundleTemplate
{
    int writes = 0;
    void setEmitDirectionZFromSpeedDof(bool input) override
    { ++writes; WheelEffectBundleTemplate::setEmitDirectionZFromSpeedDof(input); }
};
struct EffectFields : EffectBundle
{
    explicit EffectFields(const EffectBundleTemplate* value) : EffectBundle(value) {}
    void attach(geom::IParticleSystemInstance* value) { m_instances.push_back(value); }
    float soundIntensity() const { return m_soundIntensity; }
};
static void commandMetadata(const char* object, const char* name, int category, const char* type)
{
    auto* binding = row(object, name);
    check(binding->getAccess() == 2 && binding->getCategory() == category && !binding->isDynamic()
          && !binding->isSetGet() && !binding->hasRange() && binding->getMinNoArgs() == 1
          && binding->getMaxNoArgs() == 1 && std::string(binding->getReturnType()) == "void"
          && std::string(binding->getArgType(0)) == type, "template command metadata");
}
// [TEMP] Only model the hierarchy links the ELF engine search reads. Never publish these
// objects to a manager or run object lifecycle callbacks; the fixture owns them until exit.
struct EngineSearchObject : Object
{
    explicit EngineSearchObject(const IObjectTemplate* t) : Object(nullptr)
    { m_template = t; m_sibling = nullptr; }
    IObject* child = nullptr;
    IObject* getChild() const override { return child; }
    void sibling(IObject* value) { m_sibling = value; }
    void objectTemplate(const IObjectTemplate* value) { m_template = value; }
};

static void templateBindingChecks(SimpleObjectTemplate* simple)
{
    auto* engine = new EngineFields;
    // ELF 0x082A61F4..0x082A6201 and table 0x088C1C38: adjusted IBase + seven pairs.
    auto* face = static_cast<IEngineTemplate*>(engine->queryInterface(0x8C230));
    check(face == static_cast<IEngineTemplate*>(engine), "engine query returns its secondary interface");
    const int originalType = engine->getEngineType();
    if (face) {
        face->setEngineType(33);
        check(face->getEngineType() == 33 && engine->getEngineType() == 33,
              "secondary engine setter/getter dispatch to the real template fields");
        // ELF 0x081A3B90: self first, sibling recursion before virtual child lookup.
        auto* root = new EngineSearchObject(nullptr);
        auto* sibling = new EngineSearchObject(engine);
        auto* child = new EngineSearchObject(engine);
        root->sibling(sibling); root->child = child;
        check(!findHelicopterMainEngineObject(nullptr), "engine search accepts null");
        check(findHelicopterMainEngineObject(root) == sibling, "engine search visits sibling before child");
        root->sibling(nullptr);
        check(findHelicopterMainEngineObject(root) == child, "engine search falls through to child");
        root->objectTemplate(engine);
        check(findHelicopterMainEngineObject(root) == root, "engine search prefers self");
        face->setEngineType(1);
        check(!findHelicopterMainEngineObject(root), "engine search requires type 33");
        face->setEngineType(originalType);
    }
    objectTemplateManager->setActiveObjectTemplate(engine);
    check(std::string(row("ObjectTemplate", "accumulate")->getArgType(0)) == "bool",
          "accumulate parses Boolean despite its float target signature");
    call("ObjectTemplate", "accumulate", {"1"});
    check(call("ObjectTemplate", "accumulate") == "1" && engine->getAccumulate() == 1,
          "accumulate formats its Boolean result");
    call("ObjectTemplate", "accumulate", {"0.5"});
    check(call("ObjectTemplate", "accumulate") == "0" && engine->getAccumulate() == 0,
          "accumulate reads the integer Boolean prefix of a fractional token");
    check(std::string(row("ObjectTemplate", "remoteEngineInput")->getArgType(0)) == "int",
          "remote engine input parses integers");
    call("ObjectTemplate", "remoteEngineInput", {"9"});
    check(call("ObjectTemplate", "remoteEngineInput") == "9", "remote input formats an integer");
    call("ObjectTemplate", "remoteEngineInput", {"PIThrottle"});
    check(call("ObjectTemplate", "remoteEngineInput") == "9", "remote input rejects named input tokens");
    const struct { const char* name; float EngineFields::*member; } floats[] = {
        {"heatIncrement", &EngineFields::m_heatIncrement},
        {"coolingFactor", &EngineFields::m_coolingFactor},
        {"trackTurnLowAmplitude", &EngineFields::m_trackTurnLowAmplitude},
        {"trackTurnLowOffset", &EngineFields::m_trackTurnLowOffset},
        {"trackTurnHighAmplitude", &EngineFields::m_trackTurnHighAmplitude},
        {"trackTurnHighOffset", &EngineFields::m_trackTurnHighOffset},
        {"sprintGear1Dampen", &EngineFields::m_sprintGear1Dampen},
        {"sprintGear2Dampen", &EngineFields::m_sprintGear2Dampen},
        {"sprintGear3Dampen", &EngineFields::m_sprintGear3Dampen},
        {"sprintGear4Dampen", &EngineFields::m_sprintGear4Dampen},
        {"sprintGear5Dampen", &EngineFields::m_sprintGear5Dampen},
        {"dampenSprintRotationalForceInAirMod", &EngineFields::m_dampenSprintRotationalForceInAirMod}
    };
    for (const auto& entry : floats)
    {
        propertyMetadata(entry.name, 1, "float");
        check(std::string(row("ObjectTemplate", entry.name)->getArgType(0)) == "float", "float argument metadata");
        for (const char* value : {"-2.5", "3.75"})
        {
            check(call("ObjectTemplate", entry.name, {value}).empty(), "float setter publishes no result");
            check(engine->*entry.member == std::stof(value)
                  && std::stof(call("ObjectTemplate", entry.name)) == std::stof(value), "unclamped engine float round trip");
        }
    }
    propertyMetadata("inverseHeatBar", 1, "bool");
    for (const char* value : {"1", "0"})
    {
        call("ObjectTemplate", "inverseHeatBar", {value});
        check(engine->m_inverseHeatBar == (value[0] == '1')
              && call("ObjectTemplate", "inverseHeatBar") == value, "inverse heat byte round trip");
    }
    commandMetadata("ObjectTemplate", "setHeatBarType", 1, "heatBarType");
    // ELF ConsoleClass57 / BF2.exe 577278 and 439A64 use integer streams here;
    // EngineType's named writer belongs to makeScript, not this property query.
    propertyMetadata("engineType", 1, "int");
    for (const char* value : {"1", "2", "6", "9", "17", "25", "33", "66", "70", "194", "0"})
    {
        call("ObjectTemplate", "engineType", {value});
        check(call("ObjectTemplate", "engineType") == value, "engine binding retains integer text");
    }
    for (const auto& entry : {std::make_pair("r", 5), {"R", 5}, {"0", 4}, {"4", 4},
                              {"g", 4}, {"G", 4}, {"1", 4}, {"5", 4},
                              {"b", 4}, {"B", 4}, {"2", 4}, {"6", 4}, {"unknown", 4}, {"R", 5}, {"", 4}})
    {
        call("ObjectTemplate", "setHeatBarType", {entry.first});
        check(engine->m_heatBarType == entry.second && !row("ObjectTemplate", "setHeatBarType")->hasReturnValue(),
              "retail heat colour comparison branches");
    }
    objectTemplateManager->setActiveObjectTemplate(simple);
    for (const auto& entry : floats)
        check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", entry.name), "engine float class gate");
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "inverseHeatBar")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "setHeatBarType"), "engine heat class gate");

    auto* spring = new SpringTemplate;
    objectTemplateManager->setActiveObjectTemplate(spring);
    for (const char* name : {"setPositionalFixation", "setAxisFixation"})
    { commandMetadata("ObjectTemplate", name, 1, "Math::Vec3"); call("ObjectTemplate", name, {"-2/3.5/4"}); }
    check(spring->m_positionalFixation.x == -2 && spring->m_positionalFixation.y == 3.5f
          && spring->m_positionalFixation.z == 4 && spring->m_axisFixation.x == -2
          && spring->m_axisFixation.y == 3.5f && spring->m_axisFixation.z == 4, "spring vector field writes");
    auto* force = new ForceFields;
    objectTemplateManager->setActiveObjectTemplate(force);
    propertyMetadata("rotationalForce", 1, "Vec3");
    call("ObjectTemplate", "rotationalForce", {"-1/2.5/3"});
    check(call("ObjectTemplate", "rotationalForce") == "-1/2.5/3"
          && force->rotationalForce[0] == -1 && force->rotationalForce[1] == 2.5f
          && force->rotationalForce[2] == 3, "force vector round trip");
    propertyMetadata("isCounterForce", 1, "bool");
    for (const char* value : {"1", "0"})
    {
        call("ObjectTemplate", "isCounterForce", {value});
        check(force->isCounterForce == (value[0] == '1')
              && call("ObjectTemplate", "isCounterForce") == value, "counter force byte round trip");
    }
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "setPositionalFixation")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "setAxisFixation"), "spring class gate");
    auto* camera = new CameraTemplate;
    objectTemplateManager->setActiveObjectTemplate(camera);
    propertyMetadata("pcoId", 8, "int");
    for (const char* value : {"-27", "42"})
    {
        call("ObjectTemplate", "pcoId", {value});
        check(camera->getDefaultPcoId() == std::stoi(value) && call("ObjectTemplate", "pcoId") == value, "camera pcoId round trip");
    }
    auto* overgrowth = new OvergrowthTemplate;
    objectTemplateManager->setActiveObjectTemplate(overgrowth);
    // ELF ConsoleClass113: defaults 0x08672FF5, category 0.
    propertyMetadata("isOvergrowth", 0, "bool");
    call("ObjectTemplate", "isOvergrowth", {"1"});
    check(overgrowth->writes == 1 && call("ObjectTemplate", "isOvergrowth") == "1", "overgrowth virtual dispatch");
    objectTemplateManager->setActiveObjectTemplate(simple);
    call("ObjectTemplate", "isOvergrowth", {"1"});
    check(call("ObjectTemplate", "isOvergrowth") == "0", "base overgrowth setter remains a no-op");
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "pcoId")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "rotationalForce")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "isCounterForce"), "camera and force class gates");

    auto* air = new AirDraftEffectBundleTemplate;
    objectTemplateManager->setActiveObjectTemplate(air);
    // ELF ConsoleClass437: defaults 0x086B750C, category 1.
    propertyMetadata("alignEffectTransformation", 1, "bool");
    for (const char* value : {"1", "0"})
    {
        call("ObjectTemplate", "alignEffectTransformation", {value});
        check(air->m_byte2D0 == (value[0] == '1')
              && call("ObjectTemplate", "alignEffectTransformation") == value, "air-draft alignment round trip");
    }
    auto* wheel = new WheelEffectTemplate;
    objectTemplateManager->setActiveObjectTemplate(wheel);
    // ELF ConsoleClass483: defaults 0x086B4A1A, category 25.
    propertyMetadata("emitDirectionZFromSpeedDof", 25, "bool");
    for (const char* value : {"0", "1"})
    {
        call("ObjectTemplate", "emitDirectionZFromSpeedDof", {value});
        check(call("ObjectTemplate", "emitDirectionZFromSpeedDof") == value
              && wheel->m_emitDirectionZFromSpeedDof == (value[0] == '1'), "wheel direction round trip");
    }
    check(wheel->writes == 2 && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "alignEffectTransformation"),
          "wheel setter dispatch and air-draft gate");
    objectTemplateManager->setActiveObjectTemplate(air);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "emitDirectionZFromSpeedDof"), "wheel class gate");

    objectTemplateManager->setActiveObjectTemplate(0);
    auto* sound = row("Sound", "startEngines");
    check(!sound->isDynamic() && sound->isSetGet() && !sound->hasRange() && sound->getAccess() == 2
          && sound->getCategory() == 0 && sound->getMinNoArgs() == 0 && sound->getMaxNoArgs() == 1
          && std::string(sound->getArgType(0)) == "bool" && std::string(sound->getReturnType()) == "bool", "static engine sound flag metadata");
    for (const char* value : {"1", "0"})
    {
        call("Sound", "startEngines", {value});
        check(EngineFields::m_alwaysPlaySound == (value[0] == '1') && call("Sound", "startEngines") == value,
              "static engine sound flag round trip without an active template");
    }

    auto* effectTemplate = new EffectBundleTemplate;
    auto* effect = new EffectFields(effectTemplate);
    auto* first = new geom::ConsoleEffectProbe;
    auto* second = new geom::ConsoleEffectProbe;
    effect->attach(first); effect->attach(second);
    objectManager->setActiveObject(effect);
    const char* methods[] = {"setAlphaIntensityForAllEffects", "setEmitScaleFactorForAllEffects",
        "setEmitSpeedScaleFactorForAllEffects", "setAgeScaleFactorForAllEffects", "setStartAgeForAllEffects"};
    const int slots[] = {22, 24, 26, 30, 32};
    for (unsigned int i = 0; i < 5; ++i)
    {
        commandMetadata("effectTweak", methods[i], 0, "float");
        check(call("effectTweak", methods[i], {"-2.5"}).empty()
              && !row("effectTweak", methods[i])->hasReturnValue(), "effect tweak returns void");
        check(first->writes.back() == std::make_pair(slots[i], -2.5f)
              && first->writes == second->writes && first->writes.size() == i + 1, "effect tweak reaches every instance in its list");
    }
    commandMetadata("effectTweak", "setSoundIntensity", 0, "float");
    for (const auto& entry : {std::make_pair("-2", 0.0f), {"0.375", 0.375f}, {"2", 1.0f}})
    {
        call("effectTweak", "setSoundIntensity", {entry.first});
        check(effect->soundIntensity() == entry.second && !row("effectTweak", "setSoundIntensity")->hasReturnValue(), "sound intensity clamps without playing sound");
    }
    objectManager->setActiveObject(new Bundle(new BundleTemplate));
    for (const char* name : methods)
        check(!mainConsoleObjects->getConsoleObject("effectTweak", name), "effect tweak exact template gate");
    check(!mainConsoleObjects->getConsoleObject("effectTweak", "setSoundIntensity"), "sound intensity exact template gate");
    objectManager->setActiveObject(0);
    objectTemplateManager->setActiveObjectTemplate(simple);
}

// [TEMP] Typed receivers for mixed input mappings and isolated component properties.
struct ShapeControlMap : io::ControlMap
{
    int writes = 0, input = 0;
    io::InputDeviceFlags second = io::IDFNone;
    bool alternate = false;
    bool addAxisMapping(int id, io::InputDeviceFlags device, io::InputDeviceKeys key,
                        io::InputDeviceFlags device2, io::InputDeviceButtons button, bool alt) override
    {
        check(device == io::IDFKeyboard && key == io::IDKey_W && button == io::IDButton_0,
              "key/button mapping preserves argument types");
        ++writes; input = id; second = device2; alternate = alt; return false;
    }
    bool addAxisMapping(int id, io::InputDeviceFlags device, io::InputDeviceButtons button,
                        io::InputDeviceFlags device2, io::InputDeviceKeys key, bool alt) override
    {
        check(device == io::IDFMouse && button == io::IDButton_0 && key == io::IDKey_W,
              "button/key mapping preserves argument types");
        ++writes; input = id; second = device2; alternate = alt; return false;
    }
};
struct ShapeComponentOwner : SimpleObjectTemplate
{
    unsigned int iid = 0;
    IObjectTemplateComponent* component = 0;
    IObjectTemplateComponent* queryComponent(unsigned int value) override
    { return value == iid ? component : 0; }
};
static void bindingShapeChecks()
{
    // Numeric bounds/text and borrowed member pointers, from the original getObjectRange hooks.
    struct Range { const char* tag; const char* name; int maximum; bool floating; int count; };
    const Range ranges[] = {
        {"world.objTemplBase", "physicsType", 4, false, 1},
        {"world.objTemplBase", "inputToYaw", 64, false, 1},
        {"world.objTemplBase", "inputToPitch", 64, false, 1},
        {"world.objTemplBase", "inputToRoll", 64, false, 1},
        {"world.objTemplFx", "physicsType", 4, false, 1},
        {"world.objTemplVehicle", "remoteEngineInput", 64, false, 1},
        {"world.objTemplVehicle", "input", 64, false, 1},
        {"world.objectManager", "layer", 20, false, 1},
        {"world.objTemplGame", "sprintLimit", 1, true, 1},
        {"world.objTemplGame", "fire.fireInput", 64, false, 1},
        {"world.objTemplGame", "fire.altFireInput", 64, false, 1},
        {"world.objTemplGame", "fire.ignoreFireButton", 64, false, 1},
        {"world.objTemplGame", "ammo.replenishingType", 2, false, 1},
        {"world.objTemplGame", "zoom.zoomInput", 64, false, 1},
        {"world.objTemplGame", "recoil.recoilGraphExponent", 10, true, 1},
        {"world.objTemplGame", "target.targetInput", 64, false, 1},
        {"world.objTemplGame", "target.targetSystem", 6, false, 1},
        {"world.objTemplGame", "detonation.triggerType", 4, false, 1},
        {"world.objTemplGame", "seek.targetType", 4, false, 2},
        {"world.objTemplGame", "seek.directionBonus", 1, true, 1},
        {"world.objTemplGame", "vehicleCategory", 3, false, 1},
        {"world.objTemplGame", "controlsCategory", 4, false, 1}
    };
    for (const auto& expected : ranges)
    {
        int found = 0;
        for (auto* binding : consoleBindingList(expected.tag))
        {
            if (binding->getFunctionName() != std::string(expected.name) || !binding->hasRange()) continue;
            ++found;
            check(binding->getType() == 1 && binding->isDynamic() && binding->getMinNoArgs() == 0
                  && binding->getMaxNoArgs() == 1, "ranged property shape");
            check(binding->getRangeAsString() == std::make_pair(std::string("0"), std::to_string(expected.maximum)),
                  expected.name);
            const auto bounds = binding->getRange();
            if (expected.floating)
                check(*static_cast<const float*>(bounds.first) == 0
                      && *static_cast<const float*>(bounds.second) == expected.maximum, "float range pointers");
            else
                check(*static_cast<const int*>(bounds.first) == 0
                      && *static_cast<const int*>(bounds.second) == expected.maximum, "numeric enum/int range pointers");
        }
        check(found == expected.count, expected.name);
    }
    auto* savedTemplate = objectTemplateManager->getActiveObjectTemplate();
    auto* savedObject = objectManager->getActiveObject();
    auto* rotation = new RotationalBundleTemplate;
    objectTemplateManager->setActiveObjectTemplate(rotation);
    call("ObjectTemplate", "inputToYaw", {"PIFire"});
    check(rotation->getInputToYaw() == io::PIFire, "ranged field retains enum token conversion");
    call("ObjectTemplate", "inputToPitch", {"unknown-input"});
    check(static_cast<int>(rotation->getInputToPitch()) == 64, "input range includes the unknown-name sentinel");
    check(call("Console", "getRange", {"ObjectTemplate", "inputToYaw"}) == "0 64",
          "console reflection publishes numeric enum bounds");

    auto* componentOwner = new ShapeComponentOwner;
    auto* animation = new DefaultAnimationCompTemplate;
    componentOwner->iid = IID_IWeaponAnimationCompTemplate;
    componentOwner->component = animation;
    objectTemplateManager->setActiveObjectTemplate(componentOwner);
    check(std::string(row("ObjectTemplate", "animation.loopingFire")->getArgType(0)) == "float",
          "loopingFire parses float despite its Boolean target");
    call("ObjectTemplate", "animation.loopingFire", {"0.25"});
    check(animation->getLoopingFire() && call("ObjectTemplate", "animation.loopingFire") == "1",
          "nonzero loopingFire float becomes true and formats numerically");
    call("ObjectTemplate", "animation.loopingFire", {"0"});
    check(!animation->getLoopingFire(), "zero loopingFire float becomes false");
    auto* seek = new SeekClosestTargetCompTemplate;
    auto* recoil = new SoldierBasedRecoilCompTemplate;
    auto* soldier = new SoldierTemplate;
    struct FloatRange { const char* name; IObjectTemplate* owner; unsigned int iid;
                        IObjectTemplateComponent* component; float maximum; };
    const FloatRange floats[] = {
        {"seek.directionBonus", componentOwner, IID_IProjectileSeekCompTemplate, seek, 1},
        {"recoil.recoilGraphExponent", componentOwner, IID_IWeaponRecoilCompTemplate, recoil, 10},
        {"sprintLimit", soldier, 0, 0, 1}
    };
    for (const auto& entry : floats)
    {
        componentOwner->iid = entry.iid; componentOwner->component = entry.component;
        objectTemplateManager->setActiveObjectTemplate(entry.owner);
        auto* binding = static_cast<ConsoleObjectBaseImpl*>(row("ObjectTemplate", entry.name));
        for (const auto& test : {std::make_pair("-2", 0.0f), std::make_pair("0.25", 0.25f),
                                 std::make_pair("100", entry.maximum)})
        {
            check(call("ObjectTemplate", entry.name, {test.first}).empty() && !binding->hasReturnValue(),
                  "clamped float write publishes no value");
            check(std::stof(call("ObjectTemplate", entry.name)) == test.second && binding->hasReturnValue(),
                  "float range clamps both ends and retains interior values");
        }
        // The hook's false arm leaves the persistent parsed argument untouched; true clamps it.
        call("ObjectTemplate", entry.name, {"0.5"});
        binding->setArgFromString(1, "-2"); binding->checkObjectRange(false); binding->executeObjectMethod();
        check(std::stof(call("ObjectTemplate", entry.name)) == -2, "false range check does not clamp");
        call("ObjectTemplate", entry.name, {"0.5"});
        binding->setArgFromString(1, "-2"); binding->checkObjectRange(true); binding->executeObjectMethod();
        check(std::stof(call("ObjectTemplate", entry.name)) == 0, "true range check clamps parsed storage");
    }
    objectManager->setActiveObject(new ConsoleWorldObject(new BundleTemplate));
    auto* position = row("Object", "absolutePosition");
    check(position->hasRange() && position->getRangeAsString() == std::make_pair(
        std::string("-4096/-4096/-4096"), std::string("4096/4096/4096"))
        && position->getDeltaAsString() == "0.001/0.001/0.001", "absolute position range and delta text");
    call("Object", "absolutePosition", {"5000/-6000/7000"});
    check(call("Object", "absolutePosition") == "5000/-6000/7000", "absolute position range is informational");
    call("Object", "layer", {"-1"}); check(call("Object", "layer") == "0", "layer clamps low");
    call("Object", "layer", {"999"}); check(call("Object", "layer") == "20", "layer clamps high");
    check(row("Object", "layer")->getDeltaAsString() == "1", "layer delta text");
    objectTemplateManager->setActiveObjectTemplate(savedTemplate); objectManager->setActiveObject(savedObject);

    mainConsoleObjects->registerConsoleObjects(consoleBindingList("hfe.game"));
    check(call("Console", "isDynamic", {"Vars", "set"}) == "0", "static method flag reaches console reflection");
    check(call("Console", "isDynamic", {"FileManager", "copyFile"}) == "1", "returning dynamic method is preserved");
    auto* host = declared("hfe.game", "hostServer");
    check(!host->isDynamic() && std::string(host->getReturnType()) == "bool"
          && host->getMinNoArgs() == 1 && host->getMaxNoArgs() == 2 && !host->hasReturnValue(),
          "hostServer advertises bool without publishing a result");
    for (auto* binding : consoleBindingList("sound.bfsound"))
        if (binding->getType() == 0 && std::string(binding->getFunctionName()) != "getAllSoundTemplates")
            check(!binding->isDynamic(), "sound methods are static even when they advertise discarded results");

    auto* savedFiles = io::fileManager; io::fileManager = 0;
    check(!declared("io.FileManager", "mountArchive")->isActive(), "archive mounting requires the file manager");
    io::fileManager = savedFiles;
    auto* savedCluster = heightmapCluster; heightmapCluster = 0;
    for (auto* binding : consoleBindingList("world.physics.heightmap"))
        if (std::string(binding->getFunctionName()) != "create")
            check(!binding->isActive(), "heightmap methods require the cluster or active tile");
    heightmapCluster = savedCluster;

    auto* savedMaps = io::controlMapManager;
    auto* maps = new io::ControlMapManager; auto* map = new ShapeControlMap;
    io::controlMapManager = maps; maps->setActive(map);
    auto* mixed = row("ControlMap", "addKeyAndButtonToAxisMapping");
    check(std::string(mixed->getArgType(3)) == "InputDeviceFlags" && !mixed->isDynamic(), "fourth mapping argument is device flags");
    call("ControlMap", "addKeyAndButtonToAxisMapping", {"4", "IDFKeyboard", "IDKey_W", "IDFMouse", "IDButton_0"});
    check(map->writes == 1 && map->input == 4 && map->second == io::IDFMouse && !map->alternate,
          "key/button mapping parses device flags and supplies the omitted false");
    call("ControlMap", "addButtonAndKeyToAxisMapping", {"5", "IDFMouse", "IDButton_0", "IDFKeyboard", "IDKey_W", "1"});
    check(map->writes == 2 && map->input == 5 && map->second == io::IDFKeyboard && map->alternate,
          "button/key mapping parses device flags and forwards explicit bool");
    io::controlMapManager = savedMaps;
    auto* savedDevices = io::inputDeviceManager;
    auto* devices = new Devices; devices->device = new Device; io::inputDeviceManager = devices;
    auto* scale = row("InputDevices", "setAxisScale");
    check(!scale->isDynamic() && std::string(scale->getReturnType()) == "bool", "axis scale is a static returning method");
    check(call("InputDevices", "setAxisScale", {"IDFGameController_0", "IDAxis_7", "0.75"}) == "1"
          && scale->hasReturnValue() && devices->device->scale == 0.75f && devices->device->axis == io::IDAxis_7,
          "static flag retains bool result publication and typed dispatch");
    io::inputDeviceManager = savedDevices;
}

#include "console_receiver_bindings_runtime.h"

static void bindingModuleOwnership()
{
    // ELF 0x0852592F/0x085259B7 owns the whole 0x08ACC02C list, including setKit.
    auto* kitBinding = declared("hfe.gameLogic", "setKit");
    const auto& registered = mainConsoleObjects->getConsoleObjects();
    const auto kitBefore = std::count(registered.begin(), registered.end(), kitBinding);
    ModuleGameLogic logicModule;
    logicModule.init();
    check(std::count(registered.begin(), registered.end(), kitBinding) == kitBefore + 1,
          "ModuleGameLogic publishes the gameLogic kit binding");
    logicModule.close();
    check(std::count(registered.begin(), registered.end(), kitBinding) == kitBefore,
          "ModuleGameLogic withdraws the same gameLogic kit binding");

    for (const char* tag : {"world.objTemplGame", "world.objectManager"})
        for (auto* binding : consoleBindingList(tag))
            check(std::string(binding->getFunctionName()) != "maxTriggerDistance"
                  && std::string(binding->getFunctionName()) != "refreshTerrainSampling",
                  "moved bindings are absent from the former module lists");

    auto* savedObjects = objectManager;
    auto* objects = new ConsoleWorldManager;
    objectManager = objects;
    auto* terrain = declared("world.object", "refreshTerrainSampling");
    check(!terrain->isDynamic() && terrain->getAccess() == 2 && terrain->getCategory() == 0
          && terrain->getMinNoArgs() == 0 && terrain->getMaxNoArgs() == 0
          && std::string(terrain->getReturnType()) == "void", "terrain binding metadata");
    ObjectModule objectModule;
    check(!mainConsoleObjects->getConsoleObject("Terrain", "refreshTerrainSampling"),
          "terrain binding waits for ObjectModule init");
    objectModule.init();
    check(row("Terrain", "refreshTerrainSampling") == terrain, "ObjectModule publishes its terrain binding");
    check(call("Terrain", "refreshTerrainSampling").empty() && objects->terrainRefreshes == 1,
          "terrain binding dispatches to ObjectManager");
    objectManager = 0;
    check(!mainConsoleObjects->getConsoleObject("Terrain", "refreshTerrainSampling"),
          "terrain binding requires ObjectManager");
    objectManager = savedObjects;
    objectModule.close();
    check(!mainConsoleObjects->getConsoleObject("Terrain", "refreshTerrainSampling"),
          "ObjectModule close withdraws the terrain binding");

    auto* savedTemplates = objectTemplateManager;
    auto* templates = new ObjectTemplateManager;
    objectTemplateManager = templates;
    auto* ground = new GroundEffectBundleTemplate;
    templates->setActiveObjectTemplate(ground);
    GameLogicObjTemplFxModule fxModule;
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "maxTriggerDistance"),
          "ground-effect binding waits for FX module init");
    fxModule.init();
    check(row("ObjectTemplate", "maxTriggerDistance") == declared("world.objTemplFx", "maxTriggerDistance"),
          "FX module publishes the ground-effect binding");
    propertyMetadata("maxTriggerDistance", 1, "float");
    check(call("ObjectTemplate", "maxTriggerDistance") == "3", "ground-effect distance default");
    call("ObjectTemplate", "maxTriggerDistance", {"12.5"});
    check(ground->m_maxTriggerDistance == 12.5f && call("ObjectTemplate", "maxTriggerDistance") == "12.5",
          "ground-effect distance reads and writes its template field");
    templates->setActiveObjectTemplate(new AirDraftEffectBundleTemplate);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "maxTriggerDistance"),
          "ground-effect distance rejects another effect family");
    templates->setActiveObjectTemplate(ground);
    fxModule.close();
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "maxTriggerDistance"),
          "FX module close withdraws the ground-effect binding");
    objectTemplateManager = savedTemplates;
}

int main()
{
    checkRetailRecordChecks(check);
    console_tool_bindings::run(check);
    eventManager = new EventManager;
    settings = new SettingsRepostitory;
    classManager = new ClassManager;
    classManager->registerServer(new ObjectModule);
    auto* templates = new Templates;
    objectTemplateManager = templates;
    objectManager = new ObjectManager;
    playerManager = new PlayerManager;
    auto* console = new io::OldConsole;
    io::mainConsole = console;
    io::fileManager = new io::FileManager;
    io::fileManager->setBaseSystem(new io::UnixFileSystem);
    bindingModuleOwnership();
    for (const char* tag : {"io.FileManager", "world.objTemplBase", "world.objTemplGame", "world.objTemplVehicle",
                            "world.objTemplFx", "world.object", "world.objectManager", "tool.moduleToolObject",
                            "world.physics", "world.physics.collisionManager", "world.physics.heightmap", "hfe.gameLogic",
                            "menu.swiffHost", "hfe.ai.kitTemplate"})
        mainConsoleObjects->registerConsoleObjects(std::string(tag) == "world.objTemplFx"
            ? world::objTemplFxConsoleObjects() : consoleBindingList(tag));

    console_bf_bindings::run(check);

    // ModuleGameLogic, ModuleGame and AIInterfaceModule register each spelling once.
    for (const char* name : {
            "squadManager.joinSquad", "squadManager.leaveSquad", "squadManager.makeMeCommander",
            "squadManager.popNextCommanderApplicant", "pythonHost.reinitialize", "kitTemplate.active",
            "kitTemplate.getStrategicStrength", "kitTemplate.getBattleStrength", "aiCheats.code",
            "gameLogic.togglePause", "gameLogic.reset", "gameLogic.refreshTriggerables",
            "gameLogic.becomeSquadLeader", "gameLogic.hitIndicationThreshold", "gameLogic.feslEnvironment",
            "gameLogic.teleport", "gameLogic.setAirMouseInverted", "gameLogic.setAirMouseSensitivity",
            "gameLogic.remoteCommand", "gameLogic.outputPlayerStats", "gameLogic.spawnPlayers",
            "gameLogic.spawnAtCameraPosition", "gameLogic.printCameraCoordToConsole",
            "gameLogic.getDefaultNumberOfTickets", "gameLogic.setNumberOfTickets",
            "gameLogic.defaultTimeToNextAIWave", "gameLogic.timeToNextAIWave", "gameLogic.getTicketLossPerMin",
            "gameLogic.damageForBeingOutSideWorld", "gameLogic.timeAllowedOutSideWorld", "gameLogic.roundNr",
            "gameLogic.spawnObjectSpeed", "player.isAlive", "player.team", "player.spawnGroup", "player.setFov"})
    {
        unsigned count = 0;
        for (auto* binding : mainConsoleObjects->getConsoleObjects())
            if (std::string(binding->getObjectName()) + "." + binding->getFunctionName() == name) ++count;
        check(count == 1, name);
    }
    consoleWorldPhysicsBindings();
    console_receivers::run();

    for (const char* name : {"workingPath", "echo", "echoErrors", "maxLineSize", "maxHistorySize",
                             "maxCommandHistorySize", "useRelativePaths", "listVariables", "listConstants",
                             "run", "bindKeyToConsoleScript"})
    {
        auto* binding = row("Console", name);
        check(binding->getAccess() == 2 && binding->getCategory() == 0 && !binding->isDynamic(), "Console metadata");
    }
    for (const char* name : {"echo", "echoErrors", "useRelativePaths"})
    {
        call("Console", name, {"0"}); check(call("Console", name) == "0", "bool set/get false");
        call("Console", name, {"1"}); check(call("Console", name) == "1", "bool set/get true");
    }
    call("Console", "workingPath", {"subdir/"});
    check(call("Console", "workingPath") == "subdir/", "working path round trip");
    call("Console", "workingPath", {""}); call("Console", "useRelativePaths", {"0"});
    for (const char* name : {"maxLineSize", "maxHistorySize", "maxCommandHistorySize"})
    { call("Console", name, {"321"}); check(call("Console", name) == "321", "integer state round trip"); }
    console->addVariable("v_fixture", "value"); console->addVariable("other", "second");
    console->addConstant("c_fixture", "constant");
    check(call("Console", "listVariables") == "v_fixture value\n", "default variable prefix");
    check(call("Console", "listVariables", {"oth"}) == "other second\n", "explicit variable prefix");
    check(call("Console", "listConstants") == "c_fixture constant\n", "default constant prefix");
    check(call("Console", "listConstants", {"missing"}).empty(), "empty constant selection");
    check(call("Console", "bindKeyToConsoleScript", {"1", "script.con"}) == "1", "bind first key");
    check(call("Console", "bindKeyToConsoleScript", {"12", ""}) == "1", "clear last key");
    check(call("Console", "bindKeyToConsoleScript", {"0", "script.con"}) == "0", "reject key below range");
    check(call("Console", "bindKeyToConsoleScript", {"13", "script.con"}) == "0", "reject key above range");

    mkdir("files", 0700);
    call("FileManager", "addPath", {"files/"});
    std::ofstream("files/source.txt") << "binding data";
    check(io::fileManager->fileExists("source.txt"), "added path reaches loose file");
    check(call("FileManager", "copyFile", {"source.txt", "copy.txt"}) == "1", "real file copy");
    check(call("FileManager", "copyFile", {"source.txt", "copy.txt"}) == "0", "existing destination refused");
    check(call("FileManager", "moveFile", {"copy.txt", "moved.txt"}) == "1", "real file move");
    check(!io::fileManager->fileExists("copy.txt") && io::fileManager->fileExists("moved.txt"), "move updates paths");
    check(call("FileManager", "deleteFile", {"moved.txt"}) == "1", "real file delete");
    check(call("FileManager", "deleteFile", {"moved.txt"}) == "0", "missing delete refused");
    std::ofstream("files/script.con") << "Console.maxLineSize v_arg1\n";
    // ELF 0x0850D015..0x0850D042; BF2.exe 0x0069181A..0x00691820:
    // assigning the Boolean as char yields one raw byte, including NUL on failure.
    check(call("Console", "run", {"script.con", "87"}) == std::string(1,'\1') && console->getMaxLineSize() == 87, "run forwards script arguments");
    check(call("Console", "run", {"missing.con"}) == std::string(1,'\0'), "run reports missing script");

    io::inputDeviceManager = 0;
    check(call("InputDevices", "setInvertAxis", {"IDFGameController_0", "IDAxis_7", "1"}) == "0", "missing device manager");
    auto* devices = new Devices; io::inputDeviceManager = devices;
    check(call("InputDevices", "setInvertAxis", {"IDFGameController_0", "IDAxis_7", "1"}) == "0", "unavailable device");
    devices->device = new Device;
    check(call("InputDevices", "setInvertAxis", {"IDFGameController_0", "IDAxis_7", "1"}) == "1", "available device");
    check(devices->device->writes == 1 && devices->device->axis == io::IDAxis_7 && devices->device->inverted, "axis and inversion forwarded");

    auto* simple = new Simple; simple->setName("simple"); objectTemplateManager->setActiveObjectTemplate(simple);
    templateBindingChecks(simple);
    const char* grips[] = {"PGFNoGrip", "PGFContactGrip", "PGFRollGrip", "PGFEngineGrip",
        "PGFRollGripWhenOccupied", "PGFDummyGrip", "PGFStaticFriction", "PGFEngineDummyGrip"};
    for (unsigned int i = 0; i < 8; ++i)
    {
        call("ObjectTemplate", "grip", {grips[i]});
        check(simple->grip() == (1u << i) && call("ObjectTemplate", "grip") == grips[i], "named grip round trip");
        call("ObjectTemplate", "grip", {std::string("c_") + grips[i]});
        check(simple->grip() == (1u << i), "constant grip spelling");
        call("ObjectTemplate", "grip", {std::to_string(1u << i)});
        check(simple->grip() == (1u << i), "numeric grip normalization");
    }
    call("ObjectTemplate", "grip", {"3"}); check(simple->grip() == 1, "unnamed numeric grip selects NoGrip");
    call("ObjectTemplate", "grip", {"pgfEngineGrip"}); check(simple->grip() == 1, "grip is case-sensitive");
    auto* grip = row("ObjectTemplate", "grip");
    check(grip->hasRange() && call("Console", "getRange", {"ObjectTemplate", "grip"}) == "0 7", "numeric grip reflection range");
    check(grip->getDeltaAsString() == "PGFNoGrip", "grip delta text");
    const auto range = grip->getRange();
    check(*static_cast<const unsigned int*>(range.first) == 0 && *static_cast<const unsigned int*>(range.second) == 7,
          "grip range pointers carry dword bounds");
    call("ObjectTemplate", "grip", {"128"});
    static_cast<ConsoleObjectBaseImpl*>(grip)->checkObjectRange(true);
    static_cast<ConsoleObjectBaseImpl*>(grip)->executeObjectMethod();
    check(simple->grip() == 128, "grip range metadata does not clamp valid flags");
    check(call("Console", "getEnumName", {"ObjectTemplate", "grip", "8"}) == "PGFEngineGrip"
          && simple->grip() == 128, "enum reflection restores the original grip");
    call("ObjectTemplate", "grip", {""}); check(simple->grip() == 1, "empty grip uses the reader fallback");

    auto* pco = new Pco; pco->setName("pco"); objectTemplateManager->setActiveObjectTemplate(pco);
    // ELF 0x0844381B..0x08443873 / 0x08443398..0x084433F0 format
    // the second min/max metadata read, including the trailing exclamation.
    std::string arityText;
    check(console->handleCommand("ObjectTemplate.seatInformation",arityText,static_cast<AccessType>(2)) == 0 &&
          arityText == "Too few arguments, the min no of arguments is 3!", "seatInformation minimum text");
    check(console->handleCommand("ObjectTemplate.seatInformation a b c d",arityText,static_cast<AccessType>(2)) == 0 &&
          arityText == "Too many arguments, the max no of arguments is 3!", "seatInformation maximum text");
    // ELF string 0x088DBD63; no exit callback is installed by this fixture.
    check(console->handleCommand("quit",arityText,static_cast<AccessType>(2)) == 0 &&
          arityText == "*** Game will exit! ***", "quit reply text");
    // ELF 0x08805120 / 0x08811B60 bind Object / Editor; dedicated PE
    // constructors 0x006D26B0 / 0x006D66E0 agree on those owners.
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate","listObjectsOfTemplate"),
          "instance-list binding belongs to Object and Editor");
    call("ObjectTemplate", "setToolTipType", {"TTHeavyTank"}); check(pco->getToolTipType() == 0, "tooltip full name");
    call("ObjectTemplate", "setToolTipType", {"M3GMC"}); check(pco->getToolTipType() == 21, "tooltip short name");
    const char* const tooltipNames[] = {"HeavyTank", "LightTank", "Artillery", "Apc", "ScoutCar", "Fighter",
        "DiveBomber", "Bomber", "AAGun", "StationaryMG", "Destroyer", "Battleship", "Carrier", "Submarine",
        "Lcvp", "DefGun", "BF110", "Mosquito", "ATGun", "ArmoredCar", "SturmGeschutz", "M3GMC"};
    for (int i = 0; i < 22; ++i)
    {
        call("ObjectTemplate", "setToolTipType", {tooltipNames[i]});
        check(pco->getToolTipType() == i, "tooltip short-name binding");
        call("ObjectTemplate", "setToolTipType", {std::string("TT") + tooltipNames[i]});
        check(pco->getToolTipType() == i, "tooltip full-name binding");
    }
    call("ObjectTemplate", "setToolTipType", {"unknown"}); check(pco->getToolTipType() == 22, "unknown tooltip sentinel");
    call("ObjectTemplate", "setToolTipType", {"heavyTank"}); check(pco->getToolTipType() == 22, "tooltip is case-sensitive");
    call("ObjectTemplate", "setToolTipType", {""}); check(pco->getToolTipType() == 22, "empty tooltip uses the reader fallback");
    call("ObjectTemplate", "setToolTipType", {"0"}); check(pco->getToolTipType() == 22, "tooltip has no numeric arm");
    check(row("ObjectTemplate", "setToolTipType")->getCategory() == 9, "tooltip Hud category");
    for (int i = -1; i < 4; ++i)
    {
        call("ObjectTemplate", "vehicleCameraShake", {std::to_string(i)});
        check(pco->getVehicleCameraShake() == i, "numeric camera shake");
    }
    call("ObjectTemplate", "vehicleCameraShake", {"cstexplosion"});
    check(pco->getVehicleCameraShake() == 0 && call("ObjectTemplate", "vehicleCameraShake") == "CstExplosion", "camera shake name and display");
    call("ObjectTemplate", "vehicleCameraShake", {"unknown"}); check(pco->getVehicleCameraShake() == 0, "unknown shake retains parsed value");
    check(row("ObjectTemplate", "vehicleCameraShake")->getCategory() == 15, "shake PlayerControlObject category");
    propertyMetadata("shakeFactor", 15, "float");
    auto* vehicle = new PlayerControlObject(pco);
    for (const char* value : {"4", "3", "1", "-0.5"})
    {
        call("ObjectTemplate", "shakeFactor", {value});
        check(vehicle->getShakeFactor() == std::stof(value)
              && std::stof(call("ObjectTemplate", "shakeFactor")) == std::stof(value),
              "shake factor reaches live vehicle reader");
    }

    propertyMetadata("seatPosition", 15, "Vec3"); propertyMetadata("seatRotation", 15, "Vec3");
    call("ObjectTemplate", "seatPosition", {"1/2/3"});
    check(call("ObjectTemplate", "seatPosition") == "1/2/3", "seat position round trip");
    call("ObjectTemplate", "seatRotation", {"10/20/30"});
    check(call("ObjectTemplate", "seatPosition") == "1/2/3", "seat rotation retains translation");
    const std::string firstRotation = call("ObjectTemplate", "seatRotation");
    call("ObjectTemplate", "seatRotation", {"40/50/60"});
    check(call("ObjectTemplate", "seatRotation") == firstRotation, "seat rotation retains shipped first-call cache");
    auto* secondSeat = new Pco; secondSeat->setSeatRotation(Vec3{0, 0, 0});
    objectTemplateManager->setActiveObjectTemplate(secondSeat);
    check(call("ObjectTemplate", "seatRotation") == firstRotation, "seat rotation cache is shared across templates");
    objectTemplateManager->setActiveObjectTemplate(pco);
    call("ObjectTemplate", "seatPosition", {"-4/5/-6"});
    check(pco->getSeatPosition().x == -4 && pco->getSeatPosition().z == -6, "seat position reaches matrix");
    for (const char* name : {"listenerObstruction", "groundContactVolume", "damagedAmbientSoundLimit"})
    {
        propertyMetadata(name, 15, "float");
        for (const char* value : {"-1", "0", "0.45", "1", "2", "-0"})
        {
            check(call("ObjectTemplate", name, {value}).empty(), "sound setter has no return");
            const float input = std::stof(value);
            const float expected = input < 0 ? 0 : (input > 1 ? 1 : input);
            check(std::stof(call("ObjectTemplate", name)) == expected, "sound property clamps to unit interval");
        }
    }
    check(std::signbit(pco->m_groundContactVolume) && std::signbit(pco->m_damagedAmbientSoundLimit)
          && std::signbit(pco->getListenerObstruction()), "sound setters preserve negative zero");
    auto* rootVehicle = new Vehicle(pco);
    auto* retainedSound = new RetainedSound;
    ISound* savedNullSound = g_nullSound; g_nullSound = retainedSound;
    rootVehicle->initGroundContact();
    check(!rootVehicle->groundContact(), "zero ground volume does not allocate");
    pco->m_groundContactVolume = FLT_EPSILON;
    rootVehicle->initGroundContact();
    check(!rootVehicle->groundContact(), "epsilon ground volume does not allocate");
    pco->m_groundContactVolume = std::numeric_limits<float>::quiet_NaN();
    rootVehicle->initGroundContact();
    check(!rootVehicle->groundContact(), "unordered ground volume does not allocate");
    call("ObjectTemplate", "groundContactVolume", {"1"});
    setDedicated(true); rootVehicle->initGroundContact(); setDedicated(false);
    check(!rootVehicle->groundContact(), "runtime dedicated mode does not allocate");
    rootVehicle->attachTo(vehicle); rootVehicle->initGroundContact(); rootVehicle->attachTo(0);
    check(!rootVehicle->groundContact(), "child vehicle does not allocate ground sound");
    rootVehicle->initGroundContact();
    check(rootVehicle->groundContact() && retainedSound->retains == 1,
          "authored positive volume constructs ground carrier and retains null sound");
    g_nullSound = savedNullSound;
    call("ObjectTemplate", "listenerObstruction", {"0.45"});
    call("ObjectTemplate", "damagedAmbientSoundLimit", {"0.15"});
    check(pco->getListenerObstruction() == 0.45f && pco->m_damagedAmbientSoundLimit == 0.15f,
          "vehicle sound reader inputs receive authored settings");

    auto* zipline = new ZiplineTemplate; objectTemplateManager->setActiveObjectTemplate(zipline);
    for (const char* name : {"MaxZiplineLength", "EntryRadius", "collisionStartRadius", "heightOffset", "distanceCannotEnter"})
        propertyMetadata(name, 15, "float");
    // Use the content spellings through the real console, including its set-prefix aliases.
    std::ofstream("files/rope.con") << "ObjectTemplate.setMaxZiplineLength 75.0\n"
        "ObjectTemplate.setEntryRadius 3.0\nObjectTemplate.collisionStartRadius 1.5\n"
        "ObjectTemplate.heightOffset -1.0\nObjectTemplate.distanceCannotEnter 3.5\n";
    check(call("Console", "run", {"rope.con"}) == std::string(1,'\1'), "zipline content script opens");
    check(zipline->m_searchRadius == 75 && zipline->m_entryRadius == 3
          && zipline->m_collisionStartRadius == 1.5f && zipline->m_creationHeightOffset == -1
          && zipline->m_minZiplineLength == 3.5f, "zipline script reaches placement and entry inputs");
    check(call("ObjectTemplate", "MaxZiplineLength") == "75"
          && call("ObjectTemplate", "heightOffset") == "-1", "zipline getters read authored values");
    call("ObjectTemplate", "EntryRadius", {"2.25"});
    check(zipline->m_entryRadius == 2.25f && call("ObjectTemplate", "EntryRadius") == "2.25", "entry radius changes from its default");
    float* const riderHeight = Vars::getFloat("zipline-soldier-height", 1.49f);
    zipline->setZiplineSoldierHeight(2.5f);
    check(*riderHeight == 2.5f && zipline->m_ziplineSoldierHeight == 2.5f,
          "zipline height setter updates shared rider handle and template");
    auto* secondZipline = new ZiplineTemplate;
    secondZipline->setZiplineSoldierHeight(-1.0f);
    check(*riderHeight == -1 && secondZipline->m_ziplineSoldierHeight == -1
          && zipline->m_ziplineSoldierHeight == 2.5f, "height Vars is shared while template heights remain independent");
    auto* ziplineRope = new ZiplineRopeTemplate; objectTemplateManager->setActiveObjectTemplate(ziplineRope);
    propertyMetadata("ropeScaleFactor", 15, "float");
    call("ObjectTemplate", "ropeScaleFactor", {"0.985"});
    check(ziplineRope->m_lengthScale == 0.985f, "rope scale reaches link geometry input");
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "MaxZiplineLength"), "zipline selector excludes rope template");
    auto* grappling = new Grappling; objectTemplateManager->setActiveObjectTemplate(grappling);
    propertyMetadata("MaxRopeLength", 15, "float"); propertyMetadata("NumberOfLinks", 15, "int");
    std::ofstream("files/rope.con") << "ObjectTemplate.setMaxRopeLength 14.0\nObjectTemplate.setNumberOfLinks 26\n";
    call("Console", "run", {"rope.con"});
    check(grappling->length() == 14 && grappling->links() == 26, "grappling script reaches simulation dimensions");
    call("ObjectTemplate", "MaxRopeLength", {"18"});
    check(grappling->length() == 18 && call("ObjectTemplate", "MaxRopeLength") == "18"
          && call("ObjectTemplate", "NumberOfLinks") == "26", "rope length and integer count getters");

    auto* dynamic = new DynamicBundleTemplate; objectTemplateManager->setActiveObjectTemplate(dynamic);
    propertyMetadata("respawnDelay", 14, "float");
    check(call("ObjectTemplate", "respawnDelay") == "-1", "dynamic respawn default");
    call("ObjectTemplate", "respawnDelay", {"3600"});
    check(dynamic->respawnDelay == 3600 && call("ObjectTemplate", "respawnDelay") == "3600", "dynamic bundle respawn input");
    auto* windows = new DestroyableWindowsBundleTemplate; objectTemplateManager->setActiveObjectTemplate(windows);
    propertyMetadata("respawnDelay", 0, "float");
    call("ObjectTemplate", "respawnDelay", {"12.5"});
    check(windows->respawnDelay == 12.5f && call("ObjectTemplate", "respawnDelay") == "12.5", "window respawn input");
    auto* destroyable = new DestroyableObjectTemplate; objectTemplateManager->setActiveObjectTemplate(destroyable);
    call("ObjectTemplate", "respawnDelay", {"9"});
    check(destroyable->respawnDelay == 9 && dynamic->respawnDelay == 3600 && windows->respawnDelay == 12.5f,
          "respawn overloads select distinct template storage");
    objectTemplateManager->setActiveObjectTemplate(simple);
    for (const char* name : {"MaxZiplineLength", "EntryRadius", "collisionStartRadius", "heightOffset",
                             "distanceCannotEnter", "ropeScaleFactor", "MaxRopeLength", "NumberOfLinks", "shakeFactor", "respawnDelay",
                             "seatPosition", "seatRotation", "listenerObstruction", "groundContactVolume", "damagedAmbientSoundLimit"})
        check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", name), "gameplay bindings reject unrelated templates");

    auto* zoom = new ToggleCameraCompTemplate;
    simple->setComponent(zoom->getInterfaceID(), static_cast<IObjectTemplateComponent*>(zoom));
    objectTemplateManager->setActiveObjectTemplate(simple);
    const char* views[] = {"CVMFirstPerson", "CVMInside", "CVMNose", "CVMChase", "CVMFrontChase", "CVMFlyBy", "CVMTrace", "CVMExternTrace"};
    for (const char* name : {"zoom.startCameraViewMode", "zoom.changeCameraViewMode"})
        for (int i = 0; i < 8; ++i)
        {
            call("ObjectTemplate", name, {views[i]}); check(call("ObjectTemplate", name) == views[i], "camera view name round trip");
            call("ObjectTemplate", name, {std::to_string(i)}); check(call("ObjectTemplate", name) == views[i], "camera view numeric round trip");
        }

    auto* sprite = new Sprite; sprite->setName("sprite");
    auto* descriptor = new geom::SaveDescriptor0;
    sprite->attach(descriptor); objectTemplateManager->setActiveObjectTemplate(sprite);
    for (const char* name : {"nearCullingEnable", "isStaticSystem"})
    {
        auto* binding = row("ObjectTemplate", name);
        check(binding->getAccess() == 2 && binding->getCategory() == 21 && binding->isDynamic(), "particle metadata");
        call("ObjectTemplate", name, {"1"}); check(call("ObjectTemplate", name) == "1", "particle flag true");
        call("ObjectTemplate", name, {"0"}); check(call("ObjectTemplate", name) == "0", "particle flag false");
        call("ObjectTemplate", name, {"1"});
    }
    check(descriptor->getNearCullingEnable(), "near flag reaches typed renderer descriptor slot");
    check(descriptor->getIsStaticSystem(), "static flag reaches typed renderer descriptor slot");
    particleReadRefusal<ParticleSystemEmitterTemplate>();
    particleReadRefusal<SpriteParticleSystemTemplate>();
    particleReadRefusal<MeshParticleSystemTemplate>();
    particleReadRefusal<TrailSystemTemplate>();
    particleReadRefusal<NonScreenAlignedParticleSystemTemplate>();
    particleLight<SpriteParticleSystemTemplate, geom::SaveDescriptor0>();
    particleLight<MeshParticleSystemTemplate, geom::SaveDescriptor1>();
    particleLight<TrailSystemTemplate, geom::SaveDescriptor2>();
    particleLight<NonScreenAlignedParticleSystemTemplate, geom::SaveDescriptor4>();
    auto* emitter = new ParticleSystemEmitterTemplate; objectTemplateManager->setActiveObjectTemplate(emitter);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "LightAffectionFactor")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "isStaticSystem"), "sprite-base properties exclude emitters");
    objectTemplateManager->setActiveObjectTemplate(simple);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "nearCullingEnable"), "near culling rejects non-sprites");
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "LightAffectionFactor"), "light affection rejects unrelated templates");
    objectTemplateManager->setActiveObjectTemplate(0);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "NumberOfLinks")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "LightAffectionFactor"), "new bindings reject missing active template");
    objectTemplateManager->setActiveObjectTemplate(simple);

    objectTemplateManager->registerTemplateClass(10, "First"); objectTemplateManager->registerTemplateClass(20, "Second");
    check(call("ObjectTemplate", "listTemplateClasses") == "First\nSecond\n", "template class listing");
    playerManager->registerPlayerClass(10, "PlayerFirst");
    // The module-ownership check registered retail's Player class (ELF CID 0xC3EA),
    // which sorts after this fixture's id 10 in PlayerManager's class map.
    check(call("Player", "listPlayerClasses") == "PlayerFirst\nPlayer\n", "player class listing");
    call("Terrain", "refreshTerrainSampling");
    check(call("Editor", "getActiveObjectTemplate") == "simple", "active template proxy");
    check(call("Editor", "getActiveObject") == "NoObject", "null active object proxy");
    for (const char* name : {"getNameOfObjectInFocus", "identityRotateObjectInFocus", "buildDebugCollisionMeshes"})
    {
        auto* binding = declared("world.physics.collisionManager", name);
        check(!binding->isDynamic() && binding->getMinNoArgs() == 0 && binding->getMaxNoArgs() == 0
              && std::string(binding->getReturnType()) == "void", "collision command metadata");
        check(!binding->isActive(), "collision command rejects missing manager");
    }
    auto* physics = declared("world.physics", "listProperties");
    check(physics->isDynamic() && std::string(physics->getReturnType()) == "std::string"
          && !physics->isActive(), "physics listing metadata and singleton guard");
    check(!mainConsoleObjects->getConsoleObject("Object", "setAsSkyLight")
          && !mainConsoleObjects->getConsoleObject("Object", "getLightSourceMask"), "object inspection requires an active object");
    check(!mainConsoleObjects->getConsoleObject("Object", "addAbsolutePoint"), "area editing needs an active object");
    auto* bundle = new BundleTemplate;
    bundle->setName("bundle"); objectTemplateManager->setActiveObjectTemplate(bundle);
    auto* childQuery = row("ObjectTemplate", "getTemplate");
    // ELF ConsoleClass186/195/196: defaults 0x0866EFB4, category 14.
    check(childQuery->getAccess() == 2 && childQuery->getCategory() == 14 && childQuery->isDynamic()
          && childQuery->getMinNoArgs() == 0 && childQuery->getMaxNoArgs() == 1
          && std::string(childQuery->getReturnType()) == "std::string", "child query metadata");
    check(call("ObjectTemplate", "getTemplate").empty(), "empty bundle child query");
    bundle->addTemplate("first"); bundle->addTemplate("second");
    bundle->setPosition(Vec3{1, -2, 3.5f}, 0);
    bundle->setPosition(Vec3{4, 5, -6}, 1);
    bundle->setRotation(Vec3{12, 23, 34}, 0);
    bundle->setRotation(Vec3{-11, 22, -33}, 1);
    for (const char* name : {"getPosition", "getRotation"})
    {
        auto* query = row("ObjectTemplate", name);
        check(query->getAccess() == 2 && query->getCategory() == 14 && query->isDynamic()
              && !query->isSetGet() && !query->hasRange() && query->getMinNoArgs() == 0
              && query->getMaxNoArgs() == 1 && std::string(query->getArgType(0)) == "int"
              && std::string(query->getReturnType()) == "Math::Vec3", "bundle vector query metadata");
        for (const char* index : {"0", "1"})
        {
            Vec3 parsed;
            std::istringstream input(call("ObjectTemplate", name, {index})); input >> parsed;
            const Vec3 expected = std::string(name) == "getPosition" ? bundle->getPosition(std::stoi(index))
                : bundle->getRotation(std::stoi(index));
            check(std::fabs(parsed.x - expected.x) < 0.001f && std::fabs(parsed.y - expected.y) < 0.001f
                  && std::fabs(parsed.z - expected.z) < 0.001f, "bundle indexed vector result");
        }
        check(call("ObjectTemplate", name) == call("ObjectTemplate", name, {"1"}), "omitted index follows child selection");
        for (const char* index : {"-1", "2"})
        {
            Vec3 parsed;
            std::istringstream input(call("ObjectTemplate", name, {index})); input >> parsed;
            check(parsed.x == 0 && parsed.y == 0 && parsed.z == 0, "invalid vector index returns zero");
        }
    }
    check(call("ObjectTemplate", "getTemplate") == "second", "child query follows addTemplate selection");
    check(call("ObjectTemplate", "getTemplate", {"0"}) == "first", "explicit child index");
    check(call("ObjectTemplate", "getTemplate") == "second", "explicit query does not change selection");
    bundle->setActiveTemplate(0);
    check(call("ObjectTemplate", "getPosition") == "1/-2/3.5"
          && call("ObjectTemplate", "getRotation") == call("ObjectTemplate", "getRotation", {"0"}), "vector query follows setActiveTemplate");
    check(call("ObjectTemplate", "getTemplate") == "first", "child query follows setActiveTemplate selection");
    check(call("ObjectTemplate", "getTemplate", {"-1"}).empty()
          && call("ObjectTemplate", "getTemplate", {"2"}).empty(), "invalid child indices return empty text");
    objectTemplateManager->setActiveObjectTemplate(simple);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "getTemplate"), "child query rejects simple template");
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "getPosition")
          && !mainConsoleObjects->getConsoleObject("ObjectTemplate", "getRotation"), "vector query rejects simple template");
    auto* engine = new EngineTemplate;
    engine->setName("engine"); objectTemplateManager->setActiveObjectTemplate(engine);
    auto* heat = row("ObjectTemplate", "getHeatBarType");
    check(heat->getAccess() == 2 && heat->getCategory() == 1 && !heat->isDynamic()
          && heat->getMinNoArgs() == 0 && heat->getMaxNoArgs() == 0
          && std::string(heat->getReturnType()) == "int", "heat command metadata");
    check(call("ObjectTemplate", "getHeatBarType").empty() && !heat->hasReturnValue(), "retail heat command publishes no result");
    objectTemplateManager->setActiveObjectTemplate(simple);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", "getHeatBarType"), "heat command rejects non-engine template");

    auto* lightTemplate = new LightSourceTemplate;
    auto* light = new SkyLight(lightTemplate);
    objectManager->setActiveObject(light);
    auto* sky = row("Object", "setAsSkyLight");
    check(sky->getAccess() == 2 && sky->getCategory() == 0 && !sky->isDynamic()
          && sky->getMinNoArgs() == 0 && sky->getMaxNoArgs() == 0
          && std::string(sky->getReturnType()) == "void", "sky command metadata");
    check(call("Object", "setAsSkyLight").empty() && light->selections == 1, "sky command dispatches typed light virtual");
    check(!mainConsoleObjects->getConsoleObject("Object", "addAbsolutePoint"), "area command rejects light template");
    auto* areaTemplate = new AreaObjectTemplate;
    areaTemplate->setTriggerRadius(2);
    auto* area = new AreaObject(areaTemplate);
    area->setAbsolutePosition(Vec3{4, 7, -9});
    objectManager->setActiveObject(area);
    check(!mainConsoleObjects->getConsoleObject("Object", "setAsSkyLight"), "sky command rejects non-light runtime class");
    auto* areaCommand = row("Object", "addAbsolutePoint");
    check(areaCommand->getAccess() == 2 && areaCommand->getCategory() == 0 && !areaCommand->isDynamic()
          && areaCommand->getMinNoArgs() == 0 && areaCommand->getMaxNoArgs() == 0
          && std::string(areaCommand->getReturnType()) == "void", "area command metadata");
    call("Object", "addAbsolutePoint");
    check(areaTemplate->m_linePoints.size() == 1 && areaTemplate->m_linePoints[0].x == -4
          && areaTemplate->m_linePoints[0].y == 9, "area command appends negative absolute x/z");
    auto* arrowTemplate = new ArrowTemplate;
    arrowTemplate->area = area; templates->directionArrow = arrowTemplate;
    call("Object", "addAbsolutePoint");
    check(areaTemplate->m_linePoints.size() == 2 && arrowCalls == std::vector<int>({0, 1, 2}),
          "area marker creation, initialization and position order");
    check(arrowTemplate->arrow->position.x == 6 && arrowTemplate->arrow->position.y == 11
          && arrowTemplate->arrow->position.z == 21, "area marker resamples position after init");
    objectManager->setActiveObject(0);
    check(!mainConsoleObjects->getConsoleObject("HeightmapCluster", "compileWaterMeshesIntoHeightmap"), "water bake requires a cluster");

    game = new ConsoleGameProbe;
    spawnManager = new SpawnManager;
    auto* squads = new SquadManager; squadManager = squads;
    for (const char* name : {"firstCommanderSelectDelay", "commanderSelectDelay"})
        check(!mainConsoleObjects->getConsoleObject("LocalPlayer", name), "election delays unavailable with absent server setting");
    settings->boolSet("GSIsServer", true);
    check(call("LocalPlayer", "firstCommanderSelectDelay") == "15"
          && call("LocalPlayer", "commanderSelectDelay") == "10", "election delay defaults");
    for (const char* name : {"firstCommanderSelectDelay", "commanderSelectDelay"})
    {
        auto* binding = row("LocalPlayer", name);
        check(binding->getAccess() == 2 && binding->getCategory() == 0 && binding->isDynamic()
              && binding->isSetGet() && !binding->hasRange() && binding->getMinNoArgs() == 0
              && binding->getMaxNoArgs() == 1 && std::string(binding->getReturnType()) == "float", "election delay metadata");
        for (const char* value : {"-2", "0", "3.5", "80"})
        {
            check(call("LocalPlayer", name, {value}).empty(), "election setter has no return");
            check(std::stof(call("LocalPlayer", name)) == std::stof(value), "election delay raw round trip");
        }
    }
    check(squads->getFirstCommanderSelectDelay() == 80 && squads->getCommanderSelectDelay() == 80,
          "election readers see authored settings");
    settings->boolSet("GSIsServer", false);
    check(!mainConsoleObjects->getConsoleObject("LocalPlayer", "firstCommanderSelectDelay"), "client setting hides election delays");
    settings->boolSet("GSIsServer", true); squadManager = 0;
    check(!mainConsoleObjects->getConsoleObject("LocalPlayer", "commanderSelectDelay"), "missing squad manager hides election delays");

    auto* spawnerTemplate = new ObjectSpawnerTemplate;
    auto* spawner = new Spawner(spawnerTemplate);
    objectManager->setActiveObject(spawner);
    auto* teamBinding = row("Object", "setTeam");
    check(teamBinding->getAccess() == 2 && teamBinding->getCategory() == 0 && !teamBinding->isDynamic()
          && !teamBinding->isSetGet() && teamBinding->getMinNoArgs() == 1 && teamBinding->getMaxNoArgs() == 1
          && std::string(teamBinding->getReturnType()) == "void", "live spawner team method metadata");
    call("Object", "team", {"1"});
    check(call("Object", "setTeam", {"2"}).empty() && spawner->writes == 1 && spawner->liveTeam == 2,
          "spawner method dispatches through typed secondary interface");
    check(call("Object", "team") == "1", "setTeam and team select distinct operations");
    objectManager->setActiveObject(vehicle);
    check(!mainConsoleObjects->getConsoleObject("Object", "setTeam"), "setTeam rejects non-spawner active object");
    objectManager->setActiveObject(0);
    check(!mainConsoleObjects->getConsoleObject("Object", "setTeam"), "setTeam rejects missing active object");

    bindingShapeChecks();
    std::remove("files/script.con"); std::remove("files/source.txt"); std::remove("files/rope.con");
    std::printf("console bindings: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
#endif
