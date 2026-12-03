// [TEMP] [CHOSEN, not recovered] Receiver-selection checks without world or renderer startup.
// Real templates own authored fields; typed descriptor observers record renderer forwarding only.
#include "../BF2/Game/Objects/FreeCameraTemplate.h"
#include "../BF2/Game/Objects/ItemTemplate.h"
#include "../BF2/Game/Objects/RotationalBundleLeaves.h"
#include "../BF2/Game/Objects/ControlPointTemplate.h"
#include "../BF2/Game/Objects/SupplyObjectTemplate.h"
#include "../BF2/Game/Objects/Game/SupplyDepot.h"
#include "../BF2/Game/Objects/SpawnPointTemplate.h"
#include "../BF2/Game/Objects/Projectiles/GenericProjectileTemplate.h"
#include "../BF2/Game/Objects/Weapons/DeviationComponents/SimpleDeviationComp.h"
#include "../BF2/Game/Objects/Weapons/DeviationComponents/TargetDeviationComp.h"
#include "../BF2/Game/Objects/Weapons/AnimationComponents/DefaultAnimationComp.h"
#include "../BF2/Game/Objects/Fx/DecalTemplate.h"
#include "../BF2/Game/Objects/Fx/ParticleTemplate.h"
#include "../BF2/RendMisc/EnvMapSystem/EnvMapObject.h"
#include "../BF2/Animation/BoneAnimation/AnimationSystem.h"
#include <console_decal_probe.h>

namespace console_receivers {
static std::vector<ConsoleObject*> bindings(const char* name)
{
    std::vector<ConsoleObject*> result;
    for (auto* binding : mainConsoleObjects->getConsoleObjects())
        if (std::string(binding->getObjectName()) == "objectTemplate"
            && std::string(binding->getFunctionName()) == name) result.push_back(binding);
    return result;
}
static ConsoleObject* select(const char* name, unsigned expectedActive = 1)
{
    unsigned active = 0;
    ConsoleObject* selected = 0;
    for (auto* binding : bindings(name))
        if (binding->isActive()) { ++active; selected = binding; }
    check(active == expectedActive, name);
    if (expectedActive == 1) check(row("ObjectTemplate", name) == selected, "registry selects the active receiver");
    return selected;
}
static void inactive(const char* name)
{
    select(name, 0);
    check(!mainConsoleObjects->getConsoleObject("ObjectTemplate", name), "unrelated template has no matching registration");
}
struct FreeFields : FreeCameraTemplate { using FreeCameraTemplate::m_defaultFoV; using FreeCameraTemplate::m_activeFoV; };
struct SupplyFields : SupplyObjectTemplate { using SupplyObjectTemplate::team; };
struct ForceFields : ForceObjectTemplate { using ForceObjectTemplate::startDelay; };
struct DeviationFields : SimpleDeviationCompTemplate
{ using DeviationCompTemplate::m_fireDevMax; using DeviationCompTemplate::m_fireDevAdd; using DeviationCompTemplate::m_fireDevSub; };
struct SoldierDeviationFields : SoldierDeviationCompTemplate
{ using DeviationCompTemplate::m_fireDevMax; using DeviationCompTemplate::m_fireDevAdd; using DeviationCompTemplate::m_fireDevSub; };
// Models a component exposing only the base animation CID; no component is created or run.
struct AnimationBaseOnly : DefaultAnimationCompTemplate
{
    void* queryImplementation(unsigned cid) override
    { return cid == CID_DefaultAnimationCompTemplate ? 0 : DefaultAnimationCompTemplate::queryImplementation(cid); }
};
template<class Component> static void attach(SimpleObjectTemplate* owner, Component* component)
{ owner->setComponent(component->getInterfaceID(), static_cast<IObjectTemplateComponent*>(component)); }
template<class Base> struct Frames : Base
{
    unsigned writes = 0, refreshes = 0;
    std::function<void()> onWrite;
    void setAnimationFrameWidth(unsigned value) override
    { ++writes; Base::setAnimationFrameWidth(value); if (onWrite) onWrite(); }
    void setAnimationFrameHeight(unsigned value) override
    { ++writes; Base::setAnimationFrameHeight(value); if (onWrite) onWrite(); }
    void refreshDerivedState() override { ++refreshes; }
};
template<class Template, class Descriptor> static void frames(std::vector<ConsoleObject*>& widths,
                                                             std::vector<ConsoleObject*>& heights)
{
    auto* value = new Particle<Template>;
    auto* descriptor = new Frames<Descriptor>;
    // Setter null guards are part of the recovered accessors; getters require the descriptor.
    value->setAnimationFrameWidth(7); value->setAnimationFrameHeight(9);
    value->attach(descriptor); objectTemplateManager->setActiveObjectTemplate(value);
    widths.push_back(select("animationFrameWidth")); heights.push_back(select("animationFrameHeight"));
    propertyMetadata("animationFrameWidth", 23, "int");
    propertyMetadata("animationFrameHeight", 23, "int");
    call("ObjectTemplate", "animationFrameWidth", {"37"});
    call("ObjectTemplate", "animationFrameHeight", {"41"});
    check(descriptor->valueAnimationFrameWidth == 37 && descriptor->valueAnimationFrameHeight == 41
          && call("ObjectTemplate", "animationFrameWidth") == "37"
          && call("ObjectTemplate", "animationFrameHeight") == "41", "frame dimensions reach the selected descriptor");
    check(descriptor->writes == 2 && descriptor->refreshes == 2, "frame writes refresh derived state");
    descriptor->onWrite = [value] { value->attach(0); };
    call("ObjectTemplate", "animationFrameWidth", {"43"});
    check(descriptor->writes == 3 && descriptor->refreshes == 2, "frame setter rechecks descriptor after dispatch");
    value->attach(descriptor);
}
template<class Template, class Descriptor> static ConsoleObject* particleGraph()
{
    auto* value = new Particle<Template>;
    auto* descriptor = new Descriptor;
    value->attach(descriptor); objectTemplateManager->setActiveObjectTemplate(value);
    auto* binding = select("transparencyGraph");
    call("ObjectTemplate", "transparencyGraph", {"1/2/3/4"});
    const Vec4& graph = descriptor->valueTransparencyGraph;
    check(graph.x == 1 && graph.y == 2 && graph.z == 3 && graph.w == 4,
          "particle graph writes all four descriptor components");
    check(!call("ObjectTemplate", "transparencyGraph").empty(), "particle graph read publishes a value");
    for (const char* name : {"showInFirstPerson", "showInThirdPerson"})
    {
        select(name); call("ObjectTemplate", name, {"0"});
        check(call("ObjectTemplate", name) == "0", "particle visibility round trip");
    }
    check(!value->m_byte40 && !value->m_byte41, "particle visibility uses its own flags");
    return binding;
}
static void run()
{
    auto* saved = objectTemplateManager->getActiveObjectTemplate();
    auto* savedAnimations = ::dice::anim::animationSystemTemplateManager;
    // The real manager defers script reads; no ECCore event is pumped by this fixture.
    ::dice::anim::animationSystemTemplateManager = new ::dice::anim::AnimationSystemTemplateManager;
    mainConsoleObjects->registerConsoleObjects(consoleBindingList("game.spawnSystem"));
    const struct { const char* name; unsigned count; } counts[] = {
        {"animationFrameWidth", 4}, {"animationFrameHeight", 4}, {"damage", 2},
        {"deviation.fireDevAdd", 2}, {"deviation.fireDevMax", 2}, {"deviation.fireDevSub", 2},
        {"engineName", 2}, {"insideFOV", 2}, {"isStatic", 2}, {"pcoId", 2},
        {"seatAnimationSystem", 2}, {"seek.targetType", 2}, {"setMinSpawnHeight", 2},
        {"showInFirstPerson", 2}, {"showInThirdPerson", 2}, {"soundFilter", 2},
        {"startDelay", 3}, {"team", 5}, {"transparencyGraph", 3}, {"worldFOV", 2}
    };
    for (const auto& entry : counts) check(bindings(entry.name).size() == entry.count, entry.name);

    auto* decal = new world::DecalTemplate;
    auto* decalDescriptor = new geom::ConsoleDecalProbe; decal->m_decal = decalDescriptor;
    objectTemplateManager->setActiveObjectTemplate(decal);
    std::vector<ConsoleObject*> widths{select("animationFrameWidth")}, heights{select("animationFrameHeight")};
    propertyMetadata("animationFrameWidth", 0, "int");
    propertyMetadata("animationFrameHeight", 0, "int");
    call("ObjectTemplate", "animationFrameWidth", {"11"}); call("ObjectTemplate", "animationFrameHeight", {"13"});
    check(decalDescriptor->width == 11 && decalDescriptor->height == 13
          && call("ObjectTemplate", "animationFrameWidth") == "11"
          && call("ObjectTemplate", "animationFrameHeight") == "13", "decal dimensions use the decal descriptor");
    auto* decalStatic = select("isStatic"); call("ObjectTemplate", "isStatic", {"0"});
    auto* env = new EnvMapTemplate;
    auto* envDescriptor = new Rend::EnvMapObjectTemplate("fixture"); env->m_envMap = envDescriptor;
    objectTemplateManager->setActiveObjectTemplate(env);
    check(select("isStatic") != decalStatic, "environment map has a separate static binding");
    call("ObjectTemplate", "isStatic", {"1"});
    check(envDescriptor->m_isStatic && !decalDescriptor->isStatic
          && call("ObjectTemplate", "isStatic") == "1", "static writes stay with the selected renderer template");
    frames<SpriteParticleSystemTemplate, geom::SaveDescriptor0>(widths, heights);
    frames<TrailSystemTemplate, geom::SaveDescriptor2>(widths, heights);
    frames<NonScreenAlignedParticleSystemTemplate, geom::SaveDescriptor4>(widths, heights);
    check(bindings("animationFrameWidth") == widths && bindings("animationFrameHeight") == heights,
          "frame registrations retain decal, sprite, trail, NSA declaration order");
    for (unsigned i = 0; i < widths.size(); ++i)
        for (unsigned j = i + 1; j < widths.size(); ++j)
            check(widths[i] != widths[j] && heights[i] != heights[j], "each frame class selects a distinct registration");
    check(decalDescriptor->width == 11 && decalDescriptor->height == 13, "other frame receivers leave decal state alone");

    auto* legacy = new ParticleTemplate; objectTemplateManager->setActiveObjectTemplate(legacy);
    auto* legacyGraph = select("transparencyGraph"); call("ObjectTemplate", "transparencyGraph", {"5/6/7/8"});
    const Vec4& graph = legacy->getTransparencyGraph();
    check(graph.x == 5 && graph.y == 6 && graph.z == 7 && graph.w == 8, "legacy particle graph uses its own storage");
    auto* spriteGraph = particleGraph<SpriteParticleSystemTemplate, geom::SaveDescriptor0>();
    check(spriteGraph != legacyGraph, "legacy and descriptor graph registrations differ");
    check(particleGraph<MeshParticleSystemTemplate, geom::SaveDescriptor1>() == spriteGraph
          && particleGraph<TrailSystemTemplate, geom::SaveDescriptor2>() == spriteGraph
          && particleGraph<NonScreenAlignedParticleSystemTemplate, geom::SaveDescriptor4>() == spriteGraph,
          "the four sprite-base classes share the original graph registration");
    auto* emitterGraph = particleGraph<ParticleSystemEmitterTemplate, geom::SaveDescriptor3>();
    check(emitterGraph != spriteGraph && emitterGraph != legacyGraph, "particle emitter has its own graph registration");
    auto* emitter = new EmitterTemplate; objectTemplateManager->setActiveObjectTemplate(emitter);
    for (const char* name : {"showInFirstPerson", "showInThirdPerson"})
    { select(name); call("ObjectTemplate", name, {"1"}); check(call("ObjectTemplate", name) == "1", "emitter visibility round trip"); }
    check(emitter->m_showInFirstPerson && emitter->m_showInThirdPerson, "emitter visibility uses emitter flags");

    auto* projectile = new GenericProjectileTemplate; objectTemplateManager->setActiveObjectTemplate(projectile);
    auto* projectileDamage = select("damage"); call("ObjectTemplate", "damage", {"23.5"});
    auto* projectileDelay = select("startDelay"); call("ObjectTemplate", "startDelay", {"1.5"});
    auto* obstacle = new ObstacleTemplate; objectTemplateManager->setActiveObjectTemplate(obstacle);
    check(select("damage") != projectileDamage, "obstacle has its own damage registration");
    call("ObjectTemplate", "damage", {"31.5"});
    check(obstacle->m_unknown17C == 31.5f && projectile->m_projectileDamage == 23.5f
          && call("ObjectTemplate", "damage") == "31.5", "damage fields stay independent");
    auto* wing = new WingTemplate; objectTemplateManager->setActiveObjectTemplate(wing);
    auto* wingDelay = select("startDelay"); call("ObjectTemplate", "startDelay", {"2.5"});
    auto* force = new ForceFields; objectTemplateManager->setActiveObjectTemplate(force);
    auto* forceDelay = select("startDelay"); call("ObjectTemplate", "startDelay", {"3.5"});
    check(wingDelay != forceDelay && wingDelay != projectileDelay && forceDelay != projectileDelay
          && wing->m_startDelay == 2.5f && force->startDelay == 3.5f && projectile->m_field1D4 == 1.5f,
          "all three start delays have independent registrations and fields");

    auto* rotor = new RotorTemplate; objectTemplateManager->setActiveObjectTemplate(rotor);
    auto* rotorName = select("engineName"); call("ObjectTemplate", "engineName", {"rotor-engine"});
    auto* air = new AirDraftEffectBundleTemplate; objectTemplateManager->setActiveObjectTemplate(air);
    check(select("engineName") != rotorName, "air draft has its own engine name registration");
    call("ObjectTemplate", "engineName", {"draft-engine"});
    check(rotor->m_engineName == "rotor-engine" && air->m_string2C0 == "draft-engine", "engine names stay independent");

    auto* camera = new CameraTemplate; objectTemplateManager->setActiveObjectTemplate(camera);
    auto* cameraWorld = select("worldFOV"); auto* cameraInside = select("insideFOV"); auto* cameraId = select("pcoId");
    call("ObjectTemplate", "worldFOV", {"1.75"}); call("ObjectTemplate", "insideFOV", {"2.75"});
    call("ObjectTemplate", "pcoId", {"17"});
    auto* freeCamera = new FreeFields; objectTemplateManager->setActiveObjectTemplate(freeCamera);
    check(select("worldFOV") != cameraWorld && select("insideFOV") != cameraInside, "free camera has separate FOV registrations");
    call("ObjectTemplate", "worldFOV", {"3.75"}); call("ObjectTemplate", "insideFOV", {"4.75"});
    check(camera->getWorldFOV() == 1.75f && camera->getInsideFOV() == 2.75f
          && freeCamera->m_defaultFoV == 3.75f && freeCamera->m_activeFoV == 4.75f, "camera FOV fields stay independent");

    auto* pco = new PlayerControlObjectTemplate; objectTemplateManager->setActiveObjectTemplate(pco);
    check(select("pcoId") != cameraId, "PCO has its own id registration"); call("ObjectTemplate", "pcoId", {"19"});
    auto* pcoSeat = select("seatAnimationSystem"); call("ObjectTemplate", "seatAnimationSystem", {"pco-seat"});
    auto* pcoSound = select("soundFilter"); call("ObjectTemplate", "soundFilter", {"pco-filter"});
    auto* ladder = new LadderTemplate; objectTemplateManager->setActiveObjectTemplate(ladder);
    check(select("seatAnimationSystem") != pcoSeat, "ladder has its own seat registration");
    call("ObjectTemplate", "seatAnimationSystem", {"ladder-seat"});
    auto* soldier = new SoldierTemplate; objectTemplateManager->setActiveObjectTemplate(soldier);
    check(select("soundFilter") != pcoSound, "soldier has its own sound filter registration");
    call("ObjectTemplate", "soundFilter", {"soldier-filter"});
    check(pco->getPcoId() == 19 && camera->getDefaultPcoId() == 17
          && pco->getSeatAnimationSystem() == "pco-seat" && ladder->getSeatAnimationSystem() == "ladder-seat"
          && pco->getSoundFilter() == "pco-filter" && soldier->getSoundFilter() == "soldier-filter", "id, seat and filter receivers keep independent storage");

    auto* simple = new SimpleObjectTemplate;
    auto* deviation = new DeviationFields; attach(simple, deviation);
    objectTemplateManager->setActiveObjectTemplate(simple);
    auto* deviationBinding = select("deviation.fireDevMax");
    for (const char* name : {"deviation.fireDevMax", "deviation.fireDevAdd", "deviation.fireDevSub"})
    { select(name); call("ObjectTemplate", name, {"0.25"}); check(call("ObjectTemplate", name) == "0.25", "simple deviation read/write"); }
    auto* soldierDeviation = new SoldierDeviationFields; attach(simple, soldierDeviation);
    check(select("deviation.fireDevMax") != deviationBinding, "soldier deviation has separate registrations");
    for (const char* name : {"deviation.fireDevMax", "deviation.fireDevAdd", "deviation.fireDevSub"})
    { select(name); call("ObjectTemplate", name, {"0.5"}); check(call("ObjectTemplate", name) == "0.5", "soldier deviation read/write"); }
    check(deviation->m_fireDevMax == 0.25f && deviation->m_fireDevAdd == 0.25f && deviation->m_fireDevSub == 0.25f
          && soldierDeviation->m_fireDevMax == 0.5f && soldierDeviation->m_fireDevAdd == 0.5f && soldierDeviation->m_fireDevSub == 0.5f,
          "deviation writes stay with the selected concrete component");
    auto* targetDeviation = new TargetDeviationCompTemplate; attach(simple, targetDeviation);
    for (const char* name : {"deviation.fireDevMax", "deviation.fireDevAdd", "deviation.fireDevSub"}) inactive(name);
    auto* animation = new DefaultAnimationCompTemplate; attach(simple, animation);
    select("animation.animateOnZoom"); call("ObjectTemplate", "animation.animateOnZoom", {"1"});
    check(animation->getAnimateOnZoom(), "default animation receives animate-on-zoom");
    auto* baseAnimation = new AnimationBaseOnly; attach(simple, baseAnimation);
    inactive("animation.animateOnZoom");

    auto* closest = new SeekClosestTargetCompTemplate; attach(simple, closest);
    auto* closestBinding = select("seek.targetType"); call("ObjectTemplate", "seek.targetType", {"TTHeat"});
    auto* fixed = new FixedTargetCompTemplate; attach(simple, fixed);
    check(select("seek.targetType") != closestBinding, "fixed target has a separate target-type registration");
    call("ObjectTemplate", "seek.targetType", {"TTLaser"});
    check(static_cast<int>(closest->getTargetType()) == 2 && static_cast<int>(fixed->getTargetType()) == 1,
          "seek target-type fields stay independent");

    auto* item = new ItemTemplate; objectTemplateManager->setActiveObjectTemplate(item);
    auto* itemTeam = select("team"); call("ObjectTemplate", "team", {"1"});
    auto* spawn = new ObjectSpawnerTemplate; objectTemplateManager->setActiveObjectTemplate(spawn);
    auto* spawnTeam = select("team"); call("ObjectTemplate", "team", {"2"});
    auto* depot = new SupplyDepotTemplate; objectTemplateManager->setActiveObjectTemplate(depot);
    auto* depotTeam = select("team"); call("ObjectTemplate", "team", {"3"});
    auto* supply = new SupplyFields; objectTemplateManager->setActiveObjectTemplate(supply);
    auto* supplyTeam = select("team"); call("ObjectTemplate", "team", {"4"});
    auto* point = new ControlPointTemplate; objectTemplateManager->setActiveObjectTemplate(point);
    auto* pointTeam = select("team"); call("ObjectTemplate", "team", {"5"});
    const std::vector<ConsoleObject*> teams{itemTeam, spawnTeam, depotTeam, supplyTeam, pointTeam};
    for (unsigned i = 0; i < teams.size(); ++i)
        for (unsigned j = i + 1; j < teams.size(); ++j) check(teams[i] != teams[j], "team receivers have distinct registrations");
    check(item->getTeam() == 1 && spawn->getTeam() == 2 && depot->m_team == 3 && supply->team == 4
          && point->getStartTeam() == 5 && !pointTeam->hasReturnValue(), "team writes reach all five receivers; control point is set-only");
    auto* spawnPoint = new SpawnPointTemplate; objectTemplateManager->setActiveObjectTemplate(spawnPoint);
    select("setMinSpawnHeight", 2);
    for (auto* binding : bindings("setMinSpawnHeight"))
    {
        std::string args[]{"6.5"}; binding->execute(args, 1);
        check(spawnPoint->m_minSpawnHeight == 6.5f && !binding->hasReturnValue(), "both identical spawn-height registrations write the same field");
        spawnPoint->m_minSpawnHeight = 0;
    }
    auto* unrelated = new SimpleObjectTemplate;
    for (IObjectTemplate* value : {static_cast<IObjectTemplate*>(unrelated), static_cast<IObjectTemplate*>(0)})
    {
        objectTemplateManager->setActiveObjectTemplate(value);
        for (const auto& entry : counts) inactive(entry.name);
        inactive("animation.animateOnZoom");
    }
    objectTemplateManager->setActiveObjectTemplate(saved);
    ::dice::anim::animationSystemTemplateManager = savedAnimations;
}
} // namespace console_receivers
