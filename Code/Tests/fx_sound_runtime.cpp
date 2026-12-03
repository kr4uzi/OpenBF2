// [TEMP] [CHOSEN, not recovered] Synthetic curves, script lists and renderer inputs.
// Uses the production dedicated bodies without game startup, files, sockets or content.
#include "Core/Ids.h"
#include "Core/RandomSample.h"
#include "Core/ClassManager.h"
#include "Core/EventManager.h"
#include "Game/Objects/Base/SimpleSoundTemplate.h"
#include "Game/Objects/EngineTemplate.h"
#include "Game/Objects/Fx/ParticleTemplate.h"
#include "Game/Objects/Fx/ParticleSystemBase.h"
#include "Game/Objects/Fx/ParticleSystemTemplates.h"
#include "Game/Objects/Fx/EffectBundle.h"
#include "Game/Objects/Fx/EffectBundleTemplate.h"
#include "Game/Objects/Fx/EditableEnvMapObject.h"
#include "Game/Objects/TemplateLeaves.h"
#include "Geom/ParticleSystem/ParticleSystemManager.h"
#include "IO/Stream/IStream.h"
#include "Physics/CollisionMeshTemplate.h"
#include "Physics/ResponsePhysicsManager.h"
#include "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "Scene/Object/ObjectManager.h"
#include "Scene/Object/BinTreeCuller.h"
#include "Scene/Object/QuadTreeCuller.h"
#include "retail_seams/collision_culler.h"
#include "Platform/X87Compat.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <csignal>
#include <execinfo.h>
#include <unistd.h>

namespace dice { namespace hfe { extern ClassManager* classManager; } }
namespace dice { namespace hfe { bf2x87::Real randomNormalExtended(Random& random); } }
namespace dice { namespace hfe { namespace world { extern ResponsePhysicsManager* responsePhysicsManager; } } }
using namespace dice::hfe;
using namespace dice::hfe::world;
int checkTailParticles();
namespace {
int checks = 0, failures = 0;
void check(bool condition, const char* text)
{
    ++checks;
    if (!condition) { ++failures; std::fprintf(stderr, "FAIL %s\n", text); }
}
struct Sink : io::IStream
{
    std::string text;
    unsigned int writes = 0;
    bool shortWrite = false;
    void addRef() override {}
    int getRef() override { return 1; }
    int release() override { return 1; }
    void* queryInterface(unsigned int) const override { return 0; }
    unsigned int read(void*, unsigned int) override { std::abort(); }
    unsigned int write(const void* data, unsigned int size) override
    {
        ++writes;
        const unsigned int count = shortWrite && size ? size - 1 : size;
        text.append(static_cast<const char*>(data), count);
        return count;
    }
    int skip(unsigned int) override { std::abort(); }
    int getAvailableBytes() override { return 0; }
    io::IStream* clone() override { std::abort(); }
    bool canRead() override { return false; }
    bool canWrite() override { return true; }
};
struct Paths : ObjectTemplateManager
{
    std::string file = "Objects/test/Object.con";
    mutable unsigned int lookups = 0;
    const std::string& getWorkingFolderAndFile(const std::string& name) const override
    { check(name == "test", "sound writer forwards template name"); ++lookups; return file; }
};
struct Scripts : SimpleSoundTemplate
{
    void add(const std::string& name) { m_soundScripts.push_back(name); }
    unsigned int count() const { return static_cast<unsigned int>(m_soundScripts.size()); }
};
struct EngineCurves : EngineTemplate
{
    using EngineTemplate::m_distributionA;
    using EngineTemplate::m_distributionB;
};

// [TEMP] Complete renderer interface; only the lifecycle methods used below may run.
struct Instance : geom::IParticleSystemInstance
{
    bool running = false;
    unsigned int starts = 0, stops = 0, transforms = 0;
    const void* transform = 0;
    int reserved01() const override { std::abort(); }
    void reserved02() const override { std::abort(); }
    void reserved03(bool firstPerson) override { check(!firstPerson, "root system starts outside first-person view"); ++starts; running = true; }
    void reserved04() override { ++stops; running = false; }
    bool reserved05() const override { return running; }
    void setPaused(bool) override { std::abort(); }
    bool reserved07() const override { std::abort(); }
    void reserved08() override { std::abort(); }
    void reserved09(bool) override { std::abort(); }
    bool reserved10() const override { std::abort(); }
    void reserved11(intptr_t) override { std::abort(); }
    intptr_t reserved12() const override { std::abort(); }
    void reserved13(intptr_t) override { std::abort(); }
    void* reserved14(const void* value) override { ++transforms; transform = value; return 0; }
    const void* reserved15() const override { std::abort(); }
    void reserved16(const Vec3&) override { std::abort(); }
    const Vec3& reserved17() const override { std::abort(); }
    void reserved18(const void*) override { std::abort(); }
    void reserved19(float) override { std::abort(); }
    float reserved20() const override { std::abort(); }
    void reserved21(int, int) override { std::abort(); }
    void reserved22(float) override { std::abort(); }
    float reserved23() const override { std::abort(); }
    void reserved24(float) override { std::abort(); }
    float reserved25() const override { std::abort(); }
    void reserved26(float) override { std::abort(); }
    float reserved27() const override { std::abort(); }
    void reserved28(const Vec3&) override { std::abort(); }
    const Vec3& reserved29() const override { std::abort(); }
    void reserved30(float) override { std::abort(); }
    float reserved31() const override { std::abort(); }
    void reserved32(float) override { std::abort(); }
    float reserved33() const override { std::abort(); }
    int reserved34() const override { std::abort(); }
    geom::IParticleSystemTemplate* getTemplate() const override { std::abort(); }
    void reserved36(const Vec3&) override { std::abort(); }
    void reserved37() override { std::abort(); }
    float reserved38() const override { return 7.5f; }
    int reserved39() const override { std::abort(); }
    const Vec3& getPosition() const override { std::abort(); }
    void reserved41(float) override { std::abort(); }
    void reserved42(bool) override { std::abort(); }
    float getGasCloudRadius() const override { std::abort(); }
    void setPlayer(void*) override { std::abort(); }
    void* getPlayer() const override { std::abort(); }
    void setMaterial(int) override { std::abort(); }
    int getMaterial() const override { std::abort(); }
    void setEffectController(IEffectController*) override { std::abort(); }
    IEffectController* getEffectController() const override { std::abort(); }
    bool getWaterSide() const override { std::abort(); }
};
struct Services : ClassManager
{
    unsigned int instanceManagerLookups = 0;
    IBase* createInstance(unsigned int cid, unsigned int iid, IBase* outer) override
    {
        if (cid == CID_BinTreeCuller) return BinTreeCuller::create(iid, outer);
        if (cid == CID_QuadTreeCuller) return QuadTreeCuller::create(iid, outer);
        std::abort();
    }
    IBase* getSingleton(const std::string& name) override
    {
        if (name == "ParticleSystemManager") ++instanceManagerLookups;
        return 0;
    }
};
struct System : ParticleSystemBase
{
    explicit System(const ParticleSystemTemplateBase* value) : ParticleSystemBase(value) {}
    mutable geom::IParticleSystemInstance* replacement = 0;
    void attach(geom::IParticleSystemInstance* instance) { m_instance = instance; }
    void parent(IObject* object) { m_parent = object; }
    const Mat4& getRelativeTransformation() const override
    {
        if (replacement) const_cast<System*>(this)->m_instance = replacement;
        return Mat4::getIdentity();
    }
};

// [TEMP] Only the two virtual queries made by the positive-radius culler arm.
struct CullerPosition : Object
{
    explicit CullerPosition(const IObjectTemplate* t) : Object(t) {}
    Vec3 position = {1.0f, 0.0001220703125f, 0.0f};
    const Vec3& getAbsolutePosition() const override { return position; }
    bool isCreatedByLocalPlayer() const override { return false; }
};

// [TEMP] Expose only the constructor's sampled TTL for the instruction-derived case.
struct SampledBundle : EffectBundle
{
    explicit SampledBundle(const EffectBundleTemplate* t) : EffectBundle(t) {}
    float timeToLive() const { return m_timeToLive; }
};

void particleLifecycle(Services& services)
{
    ResponsePhysicsManager responses;
    responsePhysicsManager = &responses;
    ObjectManager manager;
    objectManager = &manager;
    SpriteParticleSystemTemplate objectTemplate;
    {
        const unsigned int saved = Rand.m_seed;
        Rand.m_seed = 12345;
        bf2x87::Real first = randomNormalExtended(Rand);
        if (Rand.m_seed == 12345) // Consume a pre-existing shared cached sample.
            first = randomNormalExtended(Rand);
        const double carrier = bf2x87::storeDouble(first);
        unsigned long long bits;
        std::memcpy(&bits, &carrier, sizeof(bits));
        Random other; other.m_seed = 77;
        const float second = other.getNormal();
        unsigned int cachedBits;
        std::memcpy(&cachedBits, &second, sizeof(cachedBits));
        // ELF 0x08166EE6..0x08166F31: double radius, float scale,
        // extended first product; float second product shared across instances.
        check(bits == 0x3fe7c56d006f6800ULL && cachedBits == 0x3f8ca43fu &&
              Rand.m_seed == 0x6227807au && other.m_seed == 77,
              "normal carrier retains the first product and shares the float cache");
        Rand.m_seed = saved;
    }
    {
        // ELF 0x08166CF3/0x08166D2D use SAR for state high halves.
        // Recorded original 0x08166D70 results, rounded only for this float check.
        const unsigned int seeds[] = {0x80000000u, 0xffffffffu};
        const unsigned int expected[] = {0xbf5ee730u, 0x3f777015u};
        for (unsigned int i = 0; i != 2; ++i)
        {
            Random random;
            random.m_seed = seeds[i];
            const float value = random.getNormal();
            unsigned int result;
            std::memcpy(&result, &value, sizeof(result));
            check(result == expected[i], "normal generator accepts high-bit seeds with arithmetic shifts");
            random.getNormal(); // Consume the shared cached float before the next seed.
        }
    }
    {
        Random random;
        random.m_seed = 12345;
        // ELF 0x08166F25..0x08166F31 returns the exact first product
        // 0x3FE7C56D006F6800 (binary64 carrier); 0x082845AB/AE multiply
        // by binary32 0.2 and add binary32 -0.1 before the first float store.
        const float sampled = bf2x87::store(normalSample(random, -0.1f, 0.2f));
        unsigned int result;
        std::memcpy(&result, &sampled, sizeof(result));
        check(result == 0x3d46f14d, "normal distribution keeps the extended return through multiply and add");
        random.getNormal();
    }
    {
        EffectBundleTemplate t;
        t.m_dist2E0.distribution = CRD_UNIFORM;
        t.m_dist2E0.value = 2; t.m_dist2E0.variation = 4; t.m_dist2E0.relative = true;
        const unsigned int saved = Rand.m_seed;
        Rand.m_seed = 12345;
        SampledBundle value(&t);
        unsigned int bits;
        const float ttl = value.timeToLive();
        std::memcpy(&bits, &ttl, sizeof(bits));
        // ELF 0x08166CE0: draws 0x57174B77 then 0x6227807A. C2
        // 0x081F9349..0x081F937E samples first, 0x081F913A draws the sign.
        check(bits == 0x4057174c && Rand.m_seed == 0x6227807a,
              "relative bundle sample rounds before its later sign draw");
        value.destroy(true);
        Rand.m_seed = saved;
    }
    {
        CullerPosition value(&objectTemplate);
        // ELF 0x08372B83..0x08372BA2 keeps 1 + 2^-26 above radius^2=1;
        // binary32 intermediate arithmetic rounds that sum to 1 and misses it.
        check(retail_seam::collisionCull(true, Vec3{0, 0, 0}, 0, &value, 1),
              "collision culler keeps extended squared distance");
        value.destroy(true);
    }
    {
        System value(&objectTemplate);
        check(!value.getParticleSystemInstance() && (value.getFlags() & 0x1802) == 0x1802,
              "world particle starts with no renderer instance and the shipped update flags");
        value.init();
        check(value.getVisualBoundingRadius() == 0, "null particle instance has zero visual radius");
        value.handleUpdate(1, 0); value.handleVisualUpdate(1, 0);
        value.handleMessage(static_cast<TemplateMessage>(64), 0, false);
        Instance first, second;
        value.attach(&first);
        value.handleMessage(static_cast<TemplateMessage>(64), 0, false);
        check(first.starts == 1 && !(value.getFlags() & 1) && value.getVisualBoundingRadius() == 7.5f,
              "start message enables a root particle and exposes its running radius");
        value.handleMessage(static_cast<TemplateMessage>(65), 0, false);
        check(first.stops == 1 && (value.getFlags() & 1) && value.getVisualBoundingRadius() == 0,
              "stop message disables the particle before stopping its instance");
        value.parent(&value);
        value.handleMessage(static_cast<TemplateMessage>(64), 0, false);
        check(first.starts == 1, "parented particle ignores root start message");
        value.parent(0);
        value.replacement = &second;
        value.handleUpdate(1, 0);
        check(first.transforms == 0 && second.transforms == 1 && second.transform == &Mat4::getIdentity(),
              "simulation update reloads the instance after the virtual transform query");
        value.attach(&first);
        value.handleVisualUpdate(1, 0);
        check(first.transforms == 0 && second.transforms == 2,
              "visual update also reloads the instance after the transform query");
        value.replacement = 0;
        const unsigned int before = services.instanceManagerLookups;
        value.destroy(false);
        check(value.isObjectDestroyed() && value.getParticleSystemInstance() == &second &&
              services.instanceManagerLookups == before + 1,
              "destroy tolerates missing renderer manager and retains the instance pointer");
    }
    objectManager = 0;
    Object::mObjectManager = 0;
    responsePhysicsManager = 0;
}

void scripts(Paths& paths)
{
    Scripts value;
    check(!value.getAttachToListener(), "sound listener attachment defaults false");
    value.setAttachToListener(true);
    Sink empty;
    check(value.makeScript(&empty, "test") && empty.text.empty() && empty.writes == 1 && paths.lookups == 1,
          "empty sound list still resolves provenance and performs a zero-length write");
    value.loadSoundScript("ignored"); value.reloadSoundScript(); value.releaseSoundScript();
    check(value.count() == 0 && value.getAttachToListener(), "dedicated script methods leave state untouched");
    value.add("Objects/test/z.con"); value.add("Objects/test/a.con");
    Sink out;
    check(value.makeScript(&out, "test") && out.text ==
          "ObjectTemplate.setAttachToListener 1\nObjectTemplate.loadSoundScript z.con\nObjectTemplate.loadSoundScript a.con\n",
          "sound scripts preserve insertion order and strip the defining directory");
    value.releaseSoundScript(); value.reloadSoundScript(); value.loadSoundScript("ignored");
    check(value.count() == 2, "empty shipped script methods do not clear an existing list");
    value.setAttachToListener(false);
    Sink shortOutput; shortOutput.shortWrite = true;
    check(!value.makeScript(&shortOutput, "test") && shortOutput.writes == 1,
          "sound writer rejects a short write");
    paths.file = "Object.con";
    Sink noSlash;
    check(value.makeScript(&noSlash, "test") && noSlash.text ==
          "ObjectTemplate.loadSoundScript Objects/test/z.con\nObjectTemplate.loadSoundScript Objects/test/a.con\n",
          "slash-free provenance keeps full script paths");
    paths.file = "Objects/test/Object.con";
    Scripts shortName; shortName.add("x");
    Sink refused;
    bool threw = false;
    try { shortName.makeScript(&refused, "test"); } catch (const std::out_of_range&) { threw = true; }
    check(threw && refused.writes == 0, "shorter script path retains the substring exception");
}

void distributions()
{
    ParticleTemplate p;
    p.m_timeToLive.random.m_seed = 17;
    p.setTimeToLive(CRD_UNIFORM, 4, -2, true);
    check(p.m_timeToLive.value == 2 && p.m_timeToLive.variation == 4 &&
          !p.m_timeToLive.relative && p.m_timeToLive.random.m_seed == 17,
          "lifetime normalizes and orders endpoints without reseeding");
    p.setSize(CRD_NORMAL, -4, -2, true);
    check(p.m_size.distribution == CRD_NORMAL && p.m_size.value == 0 && p.m_size.variation == 2 &&
          !p.m_size.relative, "size clips negative lower endpoint and ignores relative");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    p.setSize(CRD_NONE, nan, 2, true);
    check(std::isnan(p.m_size.value) && p.m_size.variation == 2, "endpoint comparisons retain NaN");
    p.setDrag(CRD_NORMAL, -5, -7, true);
    check(p.m_drag.value == -5 && p.m_drag.variation == -7 && p.m_drag.relative,
          "drag retains signed parameters and relative flag");
    const unsigned int saved = Rand.m_seed;
    Rand.m_seed = 12345;
    p.setGravityModifier(CRD_NONE, -3, 8, false);
    check(p.m_sampledValue == -3 && Rand.m_seed == 12345, "constant gravity resamples without a random draw");
    Random expected; expected.m_seed = 12345;
    const unsigned int signDraw = expected.getRaw();
    p.setGravityModifier(CRD_NONE, 3, -4, true);
    const bool negative = static_cast<float>(static_cast<int>((signDraw >> 7 | 1u) + 1u)) /
                          16777216.0f <= 0.5f;
    check(p.m_sampledValue == (negative ? -3 : 3) && Rand.m_seed == expected.m_seed,
          "relative constant gravity consumes one sign draw");
    Rand.m_seed = expected.m_seed = 12345;
    const long double unit = static_cast<float>(static_cast<int>((expected.getRaw() >> 7 | 1u) + 1u)) /
                             16777216.0L;
    const float sample = static_cast<float>((9.0L - 2.0L) * unit + 2.0L);
    const bool sign = static_cast<float>(static_cast<int>((expected.getRaw() >> 7 | 1u) + 1u)) /
                      16777216.0L <= 0.5L;
    p.setGravityModifier(CRD_UNIFORM, 2, 9, true);
    check(p.m_sampledValue == (sign ? -sample : sample) && Rand.m_seed == expected.m_seed,
          "uniform gravity draws value before relative sign");
    p.setGravityModifier(static_cast<ContRandDist>(77), 2, 9, false);
    check(p.m_sampledValue == 0, "unknown gravity distribution produces the shipped zero sample");
    Rand.m_seed = saved;
}

void curves()
{
    // ELF 0x082013A0 / BF2.exe 0x00561F8A: tail search and inclusive interpolation.
    OverTimeDistribution empty(3.0f);
    empty.m_samples[101] = 9;
    empty.generateDistribution();
    bool constant = true;
    for (float sample : empty.m_samples) constant = constant && sample == 3;
    std::ostringstream emptyText;
    emptyText << empty;
    check(constant && emptyText.str().empty() && empty.m_authored[3] == 0,
          "empty curve extends sample zero without authoring the tail");

    OverTimeDistribution single;
    std::istringstream singleText("50/2;");
    singleText >> single;
    bool tail = true;
    for (int i = 50; i <= 101; ++i) tail = tail && single.m_samples[i] == 2;
    std::ostringstream authoredText;
    authoredText << single;
    check(single.m_samples[0] == 1 && single.m_samples[25] == 1.5f && tail &&
          authoredText.str() == "50/2" && singleText.eof() == false && singleText.peek() == EOF,
          "one parsed key interpolates from zero and holds through 101 without serializing generated samples");

    OverTimeDistribution atZero;
    atZero.setKey(0, 2);
    atZero.generateDistribution();
    check(atZero.m_samples[1] == 2 && atZero.m_samples[101] == 2,
          "a lone key at zero fills the entire tail");

    OverTimeDistribution two;
    std::istringstream twoText("20/3|50/6;");
    twoText >> two;
    check(two.m_samples[10] == 2 && two.m_samples[20] == 3 && two.m_samples[35] == 4.5f &&
          two.m_samples[50] == 6 && two.m_samples[75] == 6 && two.m_samples[101] == 6,
          "two parsed keys retain both segments and extend the final value");

    OverTimeDistribution at100;
    at100.setKey(100, 5);
    at100.generateDistribution();
    check(at100.m_samples[50] == 3 && at100.m_samples[100] == 5 && at100.m_samples[101] == 1,
          "key 100 returns before the fallback can touch sample 101");
    at100.setKey(101, 7);
    at100.setKey(50, 3);
    at100.generateDistribution();
    check(at100.m_samples[100] == 5 && at100.m_samples[101] == 7 &&
          (at100.m_authored[3] & 32), "an authored 101 survives the return at key 100");

    OverTimeDistribution at101;
    at101.setKey(101, 102);
    at101.generateDistribution();
    check(at101.m_samples[0] == 1 && at101.m_samples[50] == 51 && at101.m_samples[101] == 102,
          "an authored 101 is an interpolation endpoint");
    at101.setKey(50, 51);
    at101.generateDistribution();
    check(at101.m_samples[75] == 76 && at101.m_samples[101] == 102,
          "the final segment preserves authored 101 instead of copying the preceding key");

    OverTimeDistribution rounded;
    rounded.setKey(0, 0.1f); rounded.setKey(99, 0.9f);
    rounded.generateDistribution();
    unsigned int bits;
    std::memcpy(&bits, &rounded.m_samples[1], sizeof(bits));
    check(bits == 0x3ddd5979u, "x87 products and quotient narrow only at the sample store");

    OverTimeDistribution infinite;
    infinite.setKey(0, std::numeric_limits<float>::infinity());
    infinite.setKey(1, 2);
    infinite.generateDistribution();
    check(std::isinf(infinite.m_samples[0]) && std::isnan(infinite.m_samples[1]) &&
          std::isnan(infinite.m_samples[101]),
          "inclusive endpoint arithmetic retains zero-times-infinity and propagates its NaN");
    OverTimeDistribution signedZero(-0.0f);
    signedZero.generateDistribution();
    check(std::signbit(signedZero.m_samples[0]) && std::signbit(signedZero.m_samples[101]),
          "inclusive empty-curve arithmetic preserves negative zero");

    EngineCurves engine;
    check(engine.m_distributionA.m_samples[100] == 0.7f && engine.m_distributionA.m_samples[101] == 0.85f &&
          engine.m_distributionB.m_samples[100] == 0.94f && engine.m_distributionB.m_samples[101] == 1.1f,
          "engine defaults retain the tail propagated before authoring key 100");

    ParticleTemplate p;
    p.setSizeOverTime(0, -2);
    check(p.m_sizeOverTime.m_samples[50] == 2 && p.m_sizeOverTime.m_samples[101] == 2,
          "a single particle key changes the full unauthored tail");
    p.setSizeOverTime(100, -6);
    check(p.m_sizeOverTime.m_samples[0] == 2 && p.m_sizeOverTime.m_samples[50] == 4 &&
          p.m_sizeOverTime.m_samples[100] == 6 && p.m_sizeOverTime.m_samples[101] == 2,
          "size curve stores absolute keys and leaves the previous tail at key 100");
    p.setSizeOverTime(101, -0.0f);
    check(!std::signbit(p.m_sizeOverTime.m_samples[101]), "size key clears negative-zero sign");
    p.setGravityModifierOverTime(31, -2); p.setGravityModifierOverTime(32, -3);
    check((p.m_gravityModifierOverTime.m_authored[0] & 0x80000000u) &&
          (p.m_gravityModifierOverTime.m_authored[1] & 1) &&
          p.m_gravityModifierOverTime.m_samples[32] == -3, "gravity curve crosses authored-mask word boundary");
    p.setDragOverTime(101, -7);
    check(p.m_dragOverTime.m_samples[101] == -7, "drag accepts signed key at upper boundary");
    const OverTimeDistribution before = p.m_dragOverTime;
    p.setDragOverTime(-1, 22); p.setDragOverTime(102, 33);
    p.clearDragOverTime(-1, 10); p.clearDragOverTime(10, 102); p.clearDragOverTime(10, 9);
    check(std::memcmp(&before, &p.m_dragOverTime, sizeof(before)) == 0, "invalid curve edits do nothing");
    p.clearGravityModifierOverTime(31, 32);
    check(p.m_gravityModifierOverTime.m_authored[0] == 0 && p.m_gravityModifierOverTime.m_authored[1] == 0 &&
          p.m_gravityModifierOverTime.m_samples[32] == 1, "clear restores the curve default and authored bits");
    p.clearDragOverTime(0, 101);
    check(p.m_dragOverTime.m_samples[101] == 1 && p.m_dragOverTime.m_authored[3] == 0,
          "clear includes upper endpoint");
    p.clearSizeOverTime(0, 100);
    check(p.m_sizeOverTime.m_samples[100] == 1.0f / 101.0f && p.m_sizeOverTime.m_samples[101] == 0 &&
          (p.m_sizeOverTime.m_authored[3] & 32), "each clear regenerates before removing the next key");
}

void envAndCollision()
{
    EnvMapTemplate value;
    value.setSize(7); value.setIsStatic(false);
    check(value.getSize() == 0 && value.getIsStatic(), "absent environment descriptor retains zero/static defaults");
    CollisionMeshTemplate mesh;
    mesh.debugInfoToLog(7);
    check(mesh.m_lods.empty(), "empty collision diagnostic walk leaves geometry untouched");
}
}

int main()
{
    std::signal(SIGSEGV, [](int) {
        void* frames[40];
        const int count = backtrace(frames, 40);
        backtrace_symbols_fd(frames, count, STDERR_FILENO);
        _exit(139);
    });
    std::fprintf(stderr, "fx/sound: fixture services\n");
    eventManager = new EventManager;
    Services services;
    classManager = &services;
    Paths paths;
    ObjectTemplateManager* previous = objectTemplateManager;
    objectTemplateManager = &paths;
    std::fprintf(stderr, "fx/sound: scripts\n");
    scripts(paths);
    std::fprintf(stderr, "fx/sound: distributions\n");
    distributions();
    std::fprintf(stderr, "fx/sound: curves\n");
    curves();
    std::fprintf(stderr, "fx/sound: environment and collision\n");
    envAndCollision();
    std::fprintf(stderr, "fx/sound: particle lifecycle\n");
    particleLifecycle(services);
    const int particleFailures = checkTailParticles();
    objectTemplateManager = previous;
    std::printf("fx/sound: %d checks, %d failures\n", checks, failures);
    return failures || particleFailures ? 1 : 0;
}
