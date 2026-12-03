// [TEMP] [CHOSEN, not recovered] Content-free seam linkage and ELF-derived checks.
#include "collision_culler.h"
#include "demo_camera.h"
#include "sound_quality.h"
#include "terrain_edges.h"
#include "player_id.h"
#include "unix_file_info.h"
#include "object_predicate.h"
#include "message_wrappers.h"
#include "null_nametag.h"
#include "helicopter_engine.h"
#include "projectile_attachment.h"
#include "object_flags.h"
#include "map_list.h"
#include "object_environment.h"
#include "python_fields.h"
#include "memory_allocator.h"
#include "memory_alloc_info.h"
#include "memory_trace.h"
#include "memory_pools.h"
#include "md5.h"
#include "combat_area.h"
#include "bone_animation.h"
#include "input_console.h"
#include "squad_console.h"
#include "effect_bundle_fixture.h"
#include "../../BF2/Game/Objects/Fx/EffectBundleTemplate.h"
#include "../../BF2/Core/ConsoleObject.h"

#include <cstdio>
#include <cstring>
#include <list>
#include <cfenv>
#include <limits>
#include "../../BF2/Platform/X87Compat.h"

namespace dice { namespace hfe { namespace world {
// [TEMP] Production list accessors already declared in ModuleRegistry.cpp.
std::list<ConsoleObject*>& objTemplBaseConsoleObjects();
std::list<ConsoleObject*>& objTemplVehicleConsoleObjects();
} } }

namespace dice { namespace hfe { namespace memory {
// The engine's CRT instrumentation hooks, independently defined in BF2Log/BF2Engine.
void nextVisualFrame();
void register_err_callback(void (*)(bool, const char*));
} } }

namespace {
int failures;
void check(bool condition, const char* message)
{
    if (!condition) { ++failures; std::fprintf(stderr, "FAIL %s\n", message); }
}
unsigned int bits(float value)
{
    unsigned int result;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}
}

int main()
{
    using namespace retail_seam;
    using namespace dice::hfe;
    // ELF 0x08372AA0: disabled culling returns before reading the object.
    Vec3 origin = {0, 0, 0};
    check(!collisionCull(false, origin, 0, nullptr, 1), "disabled culler");
    // ELF 0x08166ECE / 0x08372B52: FUCOMI/FUCOMPI with quiet NaN does not raise invalid.
    const auto nan = bf2x87::wide(std::numeric_limits<float>::quiet_NaN());
    std::feclearexcept(FE_ALL_EXCEPT);
    check(!bf2x87::quietGreater(nan, bf2x87::wide(1)) &&
          !bf2x87::quietLess(nan, bf2x87::wide(1)) && !std::fetestexcept(FE_INVALID),
          "quiet unordered comparisons");
    // ELF 0x085258F0/0x08818750/0x084FF670..0x084FF730: absent owners.
    check(!activeCombatArea() && !activeAnimationManager() && !activeAnimation(), "absent authoring cursors");
    check(!inputDevice(static_cast<io::InputDeviceFlags>(0)) &&
          !inputDeviceSetInvertAxis(static_cast<io::InputDeviceFlags>(0), static_cast<io::InputDeviceAxes>(0), true) &&
          !inputDeviceSetAxisScale(static_cast<io::InputDeviceFlags>(0), static_cast<io::InputDeviceAxes>(0), 2),
          "absent input devices");
    auto volatile controlMap = &activeControlMap;
    auto volatile squads = &serverSquadManager;
    (void)controlMap; (void)squads;
    {
        world::EffectBundleTemplate objectTemplate;
        objectTemplate.m_vec318.push_back(17);
        EffectBundleFixture fixture(&objectTemplate);
        // ELF 0x081FB9E0 returns the template vector; 0x081FA110 visits no
        // particle instances when its instance vector is empty.
        check(&fixture.get()->getWorkOnMaterials() == &objectTemplate.m_vec318, "bundle material ownership");
        fixture.speed(Vec3{1, 2, 3}, true, 4);
        fixture.get()->setSpeedForAllEffects();
    }
    // ELF 0x08154630/0x08154690: (1-t)*a+t*b, including extrapolation.
    check(lerpFloat(2, 10, 0.25f) == 4 && lerpFloat(2, 10, 2) == 18, "scalar lerp");
    Vec3 a = {2, 4, 6}, b = {10, 12, 14};
    Vec3 v = lerpVec3(a, b, 0.25f);
    check(v.x == 4 && v.y == 6 && v.z == 8, "vector lerp");
    // ELF 0x08154690/0x08154630 retains (1-t), both products and the sum.
    // The original instruction sequence rounds 0.1/0.2/0.3 once to 0x3E051EB9.
    check(bits(lerpFloat(0.1f, 0.2f, 0.3f)) == 0x3e051eb9, "scalar lerp extended precision");
    a = Vec3{0.1f, -0.8f, 0.5f};
    b = Vec3{0.2f, 1.1f, -0.5f};
    v = lerpVec3(a, b, 0.3f);
    check(bits(v.x) == 0x3e051eb9 && bits(v.y) == 0xbe6b851d && bits(v.z) == 0x3e4ccccc,
          "vector lerp extended precision");
    // ELF 0x083D6AC0: only 0, 1 and 2 have named qualities.
    check(std::strcmp(retail_seam::qualityToString(static_cast<SoundQuality>(0)), "High") == 0 &&
          std::strcmp(retail_seam::qualityToString(static_cast<SoundQuality>(1)), "Medium") == 0 &&
          std::strcmp(retail_seam::qualityToString(static_cast<SoundQuality>(2)), "Low") == 0 &&
          std::strcmp(retail_seam::qualityToString(static_cast<SoundQuality>(-1)), "Unknown") == 0,
          "quality names");
    // ELF 0x0840C860: signed arithmetic, without dimension validation.
    check(edgesSize(3, 4) == 23 && edgesSize(0, 0) == 1, "terrain edges");
    // ELF 0x083028E0: empty passes; only ASCII decimal digits pass.
    check(isUint("") && isUint("00123") && !isUint("-1") && !isUint("1a") &&
          !isUint(std::string(1, static_cast<char>(0xff))), "unsigned id spelling");
    // ELF 0x084A6810: mode/size only, zero every timestamp, retain supplied name.
    struct stat status = {};
    status.st_mode = S_IFDIR;
    status.st_size = 123;
    io::FileInfo info;
    info.name = "kept";
    info.creationTimeLow = info.creationTimeHigh = info.lastAccessTimeLow =
        info.lastAccessTimeHigh = info.lastWriteTimeLow = info.lastWriteTimeHigh = 99;
    retail_seam::buildFileInfo(&info, &status);
    check(info.name == "kept" && info.isDirectory && info.size == 123 &&
          !(info.creationTimeLow | info.creationTimeHigh | info.lastAccessTimeLow |
            info.lastAccessTimeHigh | info.lastWriteTimeLow | info.lastWriteTimeHigh), "file info");
    // ELF 0x085B7010/0x085B7020: constants, no argument dereference.
    check(noMobileFlags() == 0x1000000 && noMobilePerformCulling(nullptr), "predicate constants");
    // ELF Base insertions 0x0866DF94/0x0866EC2B and Vehicle 0x0877CEDD
    // belong to separate lists; defaults 0x0866EFB4/0x08783DDB give categories 14/1.
    int baseLists = 0, vehicleLists = 0, baseRespawns = 0;
    for (ConsoleObject* binding : world::objTemplBaseConsoleObjects()) {
        if (std::strcmp(binding->getFunctionName(), "listTemplates") == 0) {
            ++baseLists;
            check(binding->getAccess() == 2 && binding->getCategory() == 14, "Base list metadata");
        }
        if (std::strcmp(binding->getFunctionName(), "respawnDelay") == 0) {
            ++baseRespawns;
            check(binding->getAccess() == 2 && binding->getCategory() == 14, "Base respawn metadata");
        }
    }
    bool sawWingList = false;
    for (ConsoleObject* binding : world::objTemplVehicleConsoleObjects()) {
        if (std::strcmp(binding->getFunctionName(), "listTemplates") == 0) {
            ++vehicleLists;
            sawWingList = true;
            check(binding->getAccess() == 2 && binding->getCategory() == 1, "Vehicle list metadata");
        }
        if (std::strcmp(binding->getFunctionName(), "pitchOffset") == 0)
            check(sawWingList, "Wing list precedes pitchOffset");
    }
    check(baseLists == 1 && vehicleLists == 1 && baseRespawns == 1, "separate console list ownership");
    // ELF 0x080B9600/9750/9800/9910 and deleting variants: borrowed events.
    destroyRadioMessageEW(makeRadioMessageEW(nullptr));
    destroyServerRadioMessageEW(makeServerRadioMessageEW(nullptr));
    destroyStringMessageEW(makeStringMessageEW(nullptr));
    destroyServerStringMessageEW(makeServerStringMessageEW(nullptr));
    EventWrapper* wrappers[] = {makeRadioMessageEW(nullptr), makeServerRadioMessageEW(nullptr),
                               makeStringMessageEW(nullptr), makeServerStringMessageEW(nullptr)};
    destructRadioMessageEW(wrappers[0]);
    destructServerRadioMessageEW(wrappers[1]);
    destructStringMessageEW(wrappers[2]);
    destructServerStringMessageEW(wrappers[3]);
    for (EventWrapper* wrapper : wrappers) ::operator delete(wrapper);
    // ELF 0x08303F00/FC0/FD0/FF0: null/false without reads; 0x08303FE0 returns map address.
    INametagManager* null = makeNullNametagManager();
    check(!nullNametagAddTarget(null, nullptr) && !nullNametagRenderer(null) &&
          !nullOrderMarkertagRenderer(null) && !nullNametagTestAngle(null, nullptr, 1) &&
          null->getItems(), "null nametag tail");
    destroyNullNametagManager(null);
    null = makeNullNametagManager();
    destructNullNametagManager(null);
    ::operator delete(null);
    // ELF 0x081A3B90: null terminates traversal before any access.
    check(!retail_seam::findHelicopterMainEngineObject(nullptr), "empty helicopter tree");
    // ELF 0x08060670/0x08060690: signed word bits and a two-byte cursor step.
    alignas(4) unsigned char bytes[32] = {};
    unsigned char* out = bytes;
    writeRaw(out, static_cast<short>(-1));
    const std::string text("a\0b", 3);
    writeRaw(out, text);
    const unsigned char* in = bytes;
    short word = 0;
    std::string decoded;
    readRaw(in, &word);
    readRaw(in, &decoded);
    check(word == -1 && decoded == text && in == out && bytes[0] == 0xff && bytes[2] == 3,
          "raw word and embedded terminator");
    // ELF 0x0840A100: invalid signed index leaves all fields untouched.
    ai::triple<int, int, int> triple = {1, 2, 3};
    const int element = 9;
    insertInTriple(triple, -1, element);
    check(triple.first == 1 && triple.second == 2 && triple.third == 3, "negative triple index");
    insertInTriple(triple, 1, element);
    check(triple.first == 1 && triple.second == 9 && triple.third == 3, "triple assignment");
    // ELF 0x08162B60/0x08162C00: attribute conversion and pending-error early return.
    Py_NoSiteFlag = 1; // No Python library imports are needed for these built-in objects.
    Py_Initialize();
    PyObject* object = PyModule_New(const_cast<char*>("seam_fields"));
    PyObject* number = PyInt_FromLong(7);
    PyObject_SetAttrString(object, const_cast<char*>("value"), number);
    Py_DECREF(number);
    double real = -1;
    int integer = -1;
    check(extractDoubleField(object, "value", real) && real == 7 &&
          extractIntField(object, "value", integer) && integer == 7, "Python int conversions");
    PyErr_SetString(PyExc_RuntimeError, "pending");
    integer = 123;
    check(!extractIntField(object, "value", integer) && integer == 123 && PyErr_Occurred(),
          "pending Python error");
    PyErr_Clear();
    Py_DECREF(object);
    Py_Finalize();
    // ELF 0x0804F5B0/0x08050710/0x08051210 use the same current-thread primitive.
    check(allocInfoThreadId() == memoryThreadId() && memoryTraceThreadId() == memoryThreadId(),
          "TU thread helpers");
    // Force both sets of symbols into this strict link, including under dead stripping.
    auto volatile engineFrame = &memory::nextVisualFrame;
    auto volatile replayFrame = &memory_image::nextVisualFrame;
    auto volatile engineCallback = &memory::register_err_callback;
    auto volatile replayCallback = &memory_image::register_err_callback;
    check(engineFrame != replayFrame && engineCallback != replayCallback, "independent allocator image hooks");
    // Direct pool access is test-only. Linux retail leaves these inactive at startup.
    if (!memory_image::ChunkPools::isActive()) memory_image::ChunkPools::init();
    memory_image::MemoryPool* oldHead = setChunkPoolFreeHead(32, nullptr);
    check(chunkPoolForSize(32)->m_freeHead == nullptr, "preset free head");
    setChunkPoolFreeHead(32, oldHead);
    // ELF 0x083C5B30/0x083C5B90: little-endian words, unsigned bytes.
    unsigned int words[2] = {0x89abcdef, 0x01234567}, roundtrip[2] = {};
    unsigned char encoded[8];
    md5Encode(encoded, words, 8);
    md5Decode(roundtrip, encoded, 8);
    check(encoded[0] == 0xef && encoded[7] == 1 && roundtrip[0] == words[0] &&
          roundtrip[1] == words[1], "MD5 codecs");

    // Keep all remaining forwarding APIs in this strict link. Their object graphs
    // and full retail cases are supplied by the separate replay target.
    auto volatile attached = &getIsAttached;
    auto volatile children = &ufChildren;
    auto volatile recurse = &ufRecurse;
    auto volatile predicate = &noMobilePredicate;
    auto volatile minimumRadius = &collisionCullMinRadius;
    auto volatile transform = &md5Transform;
    (void)attached; (void)children; (void)recurse; (void)predicate;
    (void)minimumRadius; (void)transform;
    std::printf("retail seam access: %s\n", failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}
