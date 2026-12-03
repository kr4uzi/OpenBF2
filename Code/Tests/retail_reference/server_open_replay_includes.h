// [TEMP] Test scaffolding: headers of the batch-1 replay (server_open_replay.inc), included by
// retail_reference_check.cpp at file scope when BF2_RR_SERVER_OPEN is set.
#ifndef TESTS_RETAIL_REFERENCE_SERVER_OPEN_REPLAY_INCLUDES_H
#define TESTS_RETAIL_REFERENCE_SERVER_OPEN_REPLAY_INCLUDES_H

#include <functional>
#include <new>
#include <set>
#include <sstream>

#if !defined(_WIN32)
#include <cerrno>
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "../../BF2/AI/AIInterface/BFKnowledge/AITemplate.h"
#include "../../BF2/AI/AIInterface/BFKnowledge/AITemplateMobile.h"
#include "../../BF2/AI/AIInterface/BFKnowledge/AITemplatePhysical.h"
#include "../../BF2/AI/AIInterface/BFKnowledge/AITemplateUnit.h"
#include "../../BF2/Core/ConsoleObjectBase.h"
#include "../../BF2/Core/ConsoleObjectMacro.h"
#include "../../BF2/Core/Debug.h"
#include "../../BF2/Core/EventManager.h"
#include "../../BF2/Game/GameLogic/CombatAreaManager.h"
#include "../../BF2/Game/GameLogic/GameLogic.h"
#include "../../BF2/Game/GameLogic/TicketHistory.h"
#include "../../BF2/Game/Main/BF2Window.h"
#include "../../BF2/Game/Objects/Game/KitTemplate.h"
#include "../../BF2/Game/Objects/PlayerControlObjectTemplate.h"
#include "../../BF2/Game/Objects/Projectiles/IProjectileObject.h"
#include "../../BF2/Game/Python/PyRef.h"
#include "../../BF2/Game/Python/PythonHost.h"
#include "../../BF2/IO/Input/PlayerInput.h"
#include "../../BF2/Physics/CollisionMeshTemplate.h"
#include "../../BF2/Sound/EngineSoundTemplate.h"
#include "../../BF2/AI/AIDLL/AI/Main/IAIPathfinding.h"
#include "../../BF2/Core/ClassManager.h"
#include "../../BF2/Core/ConsoleObjects.h"
#include "../../BF2/Core/Modules.h"
#include "../../BF2/Core/MD5String.h"
#include "../../BF2/Game/MatchMaking/Server/MatchMakingServer.h"
#include "../../BF2/Game/Objects/Fx/CObjectTickManager.h"
#include "../../BF2/Game/Objects/Networkables/Networkables.h"
#include "../../BF2/IO/Input/InputHandler.h"
#include "../../BF2/Physics/CollisionGeometry.h"
#include "../../BF2/VoipServer/VoipPackets.h"
#include "../../BF2/IO/Console/Console.h"
#include "../../BF2/IO/Stream/MemStream.h"
#include "../../BF2/Physics/CollisionManager.h"
#include "../../BF2/Physics/ModulePhysics.h"
#include "../../BF2/Core/Ids.h"
#include "../../BF2/Game/MapList.h"
#include "../../BF2/Game/Python/py/PyArg.h"
#include "../../BF2/IO/Console/IConsoleSaveable.h"
#include "../../BF2/Scene/Object/ObjectPredicator.h"
#include <memory>
#include <type_traits>
#include "../../BF2/Game/Objects/IObject.h"
#include "../../BF2/Game/Objects/IObjectTemplate.h"
#include "../../BF2/Game/Objects/EngineTemplate.h"
#include "../../BF2/Game/Objects/Projectiles/GenericProjectile.h"
#include "../../BF2/Game/Objects/Projectiles/GenericProjectileTemplate.h"
#include "../../BF2/Math/LocalBoundingBox.h"
#include "../../BF2/Physics/HeightmapCluster.h"
#include "../../BF2/Physics/ICollisionMesh.h"
#include "../../BF2/Physics/IPhysicsNode.h"
#include "../../BF2/Physics/PhysicsNodeManager.h"
#include "../../BF2/Core/Random.h"

namespace dice { namespace hfe {
namespace world { class IObject; }
// Game/Objects/Networkables/PlayerControlObjectNetworkable.cpp (no header declares it).
int getWeaponIndex(const std::vector<world::IObject*>& weapons, world::IObject* weapon);
extern ClassManager* classManager;
namespace world { extern IBase* heightmapCluster; class IHeightmap; IHeightmap* getActiveHeightmap(); }
namespace tool { std::string getAsString(io::IMemStream* stream); bool makeConsoleScript(const IBase* object, io::IStream* stream); }
namespace world { bool isObjectWithinCone(IObject* object, IObject* sourceProjectile); }   // GameLogicExplosion.cpp
namespace world { extern PhysicsNodeManager* physicsNodeManager; }                            // Core/Globals.cpp
} }

#if !defined(_WIN32)
#include <dlfcn.h>
#if !defined(RTLD_NEXT) && defined(__APPLE__)
#define RTLD_NEXT ((void*)-1)   // <dlfcn.h>'s value, hidden there when _POSIX_C_SOURCE is defined
#endif
// [TEMP] tanf recorder for the open2.cone replay (server_open2_doubles.inc): while g_rrTanfHook is
// set, the check binary's tanf (which the engine archive's calls bind to at link time) hands each
// call to it; otherwise it forwards to the platform's tanf (the next definition in lookup order).
float (*g_rrTanfHook)(float) = 0;
#ifdef __THROW
#define RR_LIBM_THROW __THROW
#else
#define RR_LIBM_THROW
#endif
extern "C" float tanf(float x) RR_LIBM_THROW
{
    if (g_rrTanfHook) return g_rrTanfHook(x);
    static float (*platform)(float) = reinterpret_cast<float (*)(float)>(dlsym(RTLD_NEXT, "tanf"));
    if (!platform) std::abort();
    return platform(x);
}
// [TEMP] log recorder for the arith.randomNormal replay, same scheme as tanf.
double (*g_rrLogHook)(double) = 0;
extern "C" double log(double x) RR_LIBM_THROW
{
    if (g_rrLogHook) return g_rrLogHook(x);
    static double (*platform)(double) = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "log"));
    if (!platform) std::abort();
    return platform(x);
}
// [TEMP] logf recorder for the arith.timeToLive / recoil replays, same scheme.
float (*g_rrLogfHook)(float) = 0;
extern "C" float logf(float x) RR_LIBM_THROW
{
    if (g_rrLogfHook) return g_rrLogfHook(x);
    static float (*platform)(float) = reinterpret_cast<float (*)(float)>(dlsym(RTLD_NEXT, "logf"));
    if (!platform) std::abort();
    return platform(x);
}
#endif


#if BF2_RR_SEAMS
#include <cstdlib>
#include <sys/stat.h>
#include "../retail_seams/demo_camera.h"
#include "../retail_seams/sound_quality.h"
#include "../retail_seams/terrain_edges.h"
#include "../retail_seams/player_id.h"
#include "../retail_seams/unix_file_info.h"
#include "../retail_seams/message_wrappers.h"
#include "../retail_seams/null_nametag.h"
#include "../retail_seams/map_list.h"
#include "../retail_seams/object_environment.h"
#include "../retail_seams/python_fields.h"
#include "../retail_seams/memory_allocator.h"
#include "../retail_seams/memory_alloc_info.h"
#include "../retail_seams/memory_trace.h"
#include "../retail_seams/memory_pools.h"
#include "../retail_seams/object_predicate.h"
#include "../retail_seams/collision_culler.h"
#include "../retail_seams/helicopter_engine.h"
#include "../retail_seams/projectile_attachment.h"
#include "../retail_seams/object_flags.h"
#include "../retail_seams/combat_area.h"
#include "../retail_seams/bone_animation.h"
#include "../retail_seams/input_console.h"
#include "../retail_seams/squad_console.h"
#include "../retail_seams/effect_bundle_fixture.h"
#include "../retail_seams/sampler_fixture.h"
#include "../retail_seams/tracked_friction.h"
#include "../retail_seams/component_state.h"
#include "../retail_seams/component_callbacks.h"
#include "../retail_seams/refill_player_boundary.h"
#include "../retail_seams/spawn_height.h"
#include "../retail_seams/physics_state.h"
#include "../retail_seams/movement_state.h"
#include "../../BF2/Physics/PointResponsePhysics.h"
#include "../../BF2/Game/Objects/SpawnObjectFireCompTemplate.h"
#include "../../BF2/Scene/Object/ObjectManager.h"
#include "../retail_seams/member_access.h"
#include "../../BF2/Game/Objects/GenericFireArmTemplate.h"
#include "../../BF2/Game/Objects/Projectiles/GenericProjectile.h"
// Test-side access to AmmoCompTemplate +0x24 (m_changeMagAt) for arith.doReload (the seams' idiom).
namespace retail_seam { namespace access {
struct RrChangeMagAt { using Type = float dice::hfe::world::AmmoCompTemplate::*; friend Type member(RrChangeMagAt); };
} }
template struct retail_seam::access::Expose<retail_seam::access::RrChangeMagAt, &dice::hfe::world::AmmoCompTemplate::m_changeMagAt>;
// ... and to GenericProjectile +0x1C0 (m_damage) and +0x1A8 (m_startPos) for arith.getDamage.
namespace retail_seam { namespace access {
struct RrProjectileDamage { using Type = float dice::hfe::world::GenericProjectile::*; friend Type member(RrProjectileDamage); };
struct RrProjectileStart { using Type = dice::hfe::Vec3 dice::hfe::world::GenericProjectile::*; friend Type member(RrProjectileStart); };
} }
template struct retail_seam::access::Expose<retail_seam::access::RrProjectileDamage, &dice::hfe::world::GenericProjectile::m_damage>;
template struct retail_seam::access::Expose<retail_seam::access::RrProjectileStart, &dice::hfe::world::GenericProjectile::m_startPos>;
// ... and to DefaultDetonationComp +0x24 / +0x28 / +0x2C / +0x30 for arith.detonationUpdate (no seam setter).
#include "../../BF2/Game/Objects/Projectiles/DetonationComponents/DefaultDetonationComp.h"
#include "../../BF2/Game/Utility/Vars.h"
namespace retail_seam { namespace access {
struct RrDetPoll { using Type = float dice::hfe::world::DefaultDetonationComp::*; friend Type member(RrDetPoll); };
struct RrDet28 { using Type = float dice::hfe::world::DefaultDetonationComp::*; friend Type member(RrDet28); };
struct RrDet2C { using Type = bool dice::hfe::world::DefaultDetonationComp::*; friend Type member(RrDet2C); };
struct RrDet30 { using Type = float dice::hfe::world::DefaultDetonationComp::*; friend Type member(RrDet30); };
} }
template struct retail_seam::access::Expose<retail_seam::access::RrDetPoll, &dice::hfe::world::DefaultDetonationComp::m_pollTimer>;
template struct retail_seam::access::Expose<retail_seam::access::RrDet28, &dice::hfe::world::DefaultDetonationComp::m_float28>;
template struct retail_seam::access::Expose<retail_seam::access::RrDet2C, &dice::hfe::world::DefaultDetonationComp::m_byte2C>;
template struct retail_seam::access::Expose<retail_seam::access::RrDet30, &dice::hfe::world::DefaultDetonationComp::m_timeUntilCanDetonate>;
#include "../../BF2/Game/Objects/Weapons/AmmoComponents/DefaultAmmoComp.h"
#include "../../BF2/Game/Objects/AmmoCompTemplate.h"
#include "../../BF2/Game/Objects/DefaultAmmoCompTemplate.h"
#include "../../BF2/Game/Objects/SingleFireCompTemplate.h"
#include "../../BF2/Game/Objects/ExplosivesFireCompTemplate.h"
#include "../../BF2/Game/Objects/FireCompTemplate.h"
#include "../../BF2/Game/Objects/Weapons/FireComponents/LPFireComp.h"
#include "../../BF2/Game/Objects/ThrownFireCompTemplate.h"
#include "../../BF2/Game/Objects/Weapons/TargetComponents/LPTargetComp.h"
#include "../../BF2/Game/Objects/Weapons/TargetComponents/MultiFireArmTargetComp.h"
#include "../../BF2/Game/Objects/Weapons/AnimationComponents/DefaultAnimationComp.h"
#include "../../BF2/Game/Objects/Projectiles/GenericProjectileTemplate.h"
#include "../../BF2/Game/Objects/Projectiles/ProjectileCompTemplates.h"
#include "../../BF2/Game/Objects/Weapons/ZoomComponents/DefaultZoomComp.h"
#include "../retail_seams/deviation_table.h"
#include "../retail_seams/ricochet_random.h"
#include "../retail_seams/penetrate_random.h"
#include "../retail_seams/normal_random.h"
#include "../../BF2/Game/Objects/Projectiles/ProjectileCompTemplates.h"
#include "../../BF2/Game/Objects/Projectiles/GenericProjectile.h"
#include "../../BF2/Game/Objects/Weapons/FireComponents/FireComp.h"
#include "../../BF2/Game/Objects/Weapons/RecoilComponents/SoldierBasedRecoilComp.h"
#include "../../BF2/Game/Objects/Weapons/DeviationComponents/DeviationCompTemplate.h"
#include "../../BF2/Game/Objects/Fx/Particle.h"
#include "../../BF2/Physics/PointPhysicsNode.h"
#include "../../BF2/Game/IGame.h"
#include "../../BF2/Physics/Material.h"
#include "../../BF2/Physics/MaterialManager.h"
#include "../../BF2/Core/System.h"
#include "../../BF2/Animation/BoneAnimation/AnimationManager.h"
#include "../../BF2/Game/GameLogic/SquadManager/SquadManager.h"
#include "../../BF2/Core/SettingsRepostitory.h"
#include "../../BF2/Game/Objects/Fx/ParticleTemplate.h"
#include "../../BF2/Game/Objects/Fx/EffectBundleTemplate.h"
#include "../../BF2/Geom/ParticleSystem/ParticleSystemManager.h"
namespace dice { namespace hfe {
extern IBase* squadManager;                                                    // Core/Globals.cpp
namespace io { extern IBase* controlMapManager; extern IBase* inputDeviceManager; }   // Core/Globals.cpp
} }
// Deallocation observer for the seams' deleting destructors: the replaced global operator delete
// counts frees of one watched pointer (allocation itself is unchanged: malloc/free).
// The observer is armed only around the watched call (g_rrWatchedDelete set, then cleared); otherwise
// both operators pass straight through to malloc/free, which is what the default operators do on
// this platform, so no other suite's behaviour depends on the replacement.
void* g_rrWatchedDelete = 0;
int g_rrWatchedDeletes = 0;
void* operator new(std::size_t n) { void* p = std::malloc(n ? n : 1); if (!p) throw std::bad_alloc(); return p; }
void operator delete(void* p) noexcept { if (g_rrWatchedDelete && p == g_rrWatchedDelete) ++g_rrWatchedDeletes; std::free(p); }
void operator delete(void* p, std::size_t) noexcept { if (g_rrWatchedDelete && p == g_rrWatchedDelete) ++g_rrWatchedDeletes; std::free(p); }
#endif
#endif
