// [TEMP] Test scaffolding: open2 records whose functions talk to engine objects (cone, culler,
// findHelicopterMainEngineObject, getIsAttached, uf_* helpers, NoMobilePredicate::predicate,
// getActiveHeightmap with a cluster). Included by server_open2_replay.inc (same anonymous namespace
// and rules).
//
// Doubles: every object a function receives is a subclass of the tree's real interface class
// (strict_doubles.inc, generated: every virtual overridden, an unconfigured call fails the case).
// The adapters below override only the slots the record's fake objects configured and answer what
// those fakes answered. Every call goes into ONE ordered trace per case, written in the record's own
// format ([label, ELF slot offset, recorded argument words]); the record's offsets are the retail
// vtable offsets, and each configured override names the slot it stands for (header slot comments).
// Private IObject fields the functions read raw (+0x14 template, +0x28 parent, +0x2C sibling,
// +0x40 collision mesh, +0x44 physics node) are set by the doubles themselves: they are protected
// members of IObject, which a derived class may write; no engine header is touched.

// A double member that hides an interface virtual without `override` would silently answer a slot.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic error "-Winconsistent-missing-override"
#pragma clang diagnostic error "-Woverloaded-virtual"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wsuggest-override"
#pragma GCC diagnostic error "-Woverloaded-virtual"
#endif

#if BF2_RR_SEAMS
float floatOf(unsigned int bits);                  // server_open2_seams.inc
float ext80ToFloat(const std::string& hex);        // server_open2_seams.inc
#endif

namespace rr_doubles {

using namespace dice::hfe;
using namespace dice::hfe::world;
using namespace dice::hfe::io;
using dice::hfe::geom::IParticleSystemTemplate;

std::string hex8(unsigned int value)
{
    char text[12];
    std::snprintf(text, sizeof text, "%08x", value);
    return text;
}

std::string slotText(unsigned int offset)
{
    char text[12];
    std::snprintf(text, sizeof text, "0x%x", offset);
    return text;
}

// One ordered call trace per case.
class RrTrace
{
public:
    std::vector<std::vector<std::string> > entries;
    void add(const char* label, unsigned int offset)
    {
        entries.push_back(std::vector<std::string>(1, label));
        entries.back().push_back(slotText(offset));
    }
    void add(const char* label, unsigned int offset, const std::string& a)
    {
        add(label, offset);
        entries.back().push_back(a);
    }
    void add(const char* label, unsigned int offset, const std::string& a, const std::string& b)
    {
        add(label, offset, a);
        entries.back().push_back(b);
    }
    void unconfigured(const char* label, const char* method)
    {
        entries.push_back(std::vector<std::string>(1, label));
        entries.back().push_back(std::string("unconfigured ") + method);
    }
};

// The value-initialised result of an unconfigured call (the case fails on the trace anyway).
template <class T> struct RrValue { static T get() { return T(); } };
template <class T> struct RrValue<T&>
{
    static T& get()
    {
        static typename std::remove_const<T>::type value = typename std::remove_const<T>::type();
        return value;
    }
};
template <class T> T rrValue() { return RrValue<T>::get(); }

#include "strict_doubles.inc"

// Structural form of a call list: each entry as its element count, then each element length-prefixed,
// so a different split of the same words (fewer, longer elements) never compares equal.
std::string joinCalls(const std::vector<std::vector<std::string> >& calls)
{
    std::string out;
    char head[32];
    for (size_t i = 0; i < calls.size(); ++i)
    {
        std::snprintf(head, sizeof head, "%s%u[", i ? " | " : "", static_cast<unsigned int>(calls[i].size()));
        out += head;
        for (size_t k = 0; k < calls[i].size(); ++k)
        {
            std::snprintf(head, sizeof head, "%s%u:", k ? "," : "", static_cast<unsigned int>(calls[i][k].size()));
            out += head + calls[i][k];
        }
        out += "]";
    }
    return out;
}

// The record's call list: an array of arrays of strings, at least [label, offset].
bool recordedCalls(CaseCheck& check, const Json& calls, std::vector<std::vector<std::string> >& out)
{
    if (!needAll(check, calls, "calls", 'a')) return false;
    for (size_t i = 0; i < calls.items.size(); ++i)
    {
        if (!needAll(check, calls[i], "call", 's') || calls[i].items.size() < 2)
        {
            check.integer("call entry has a label and an offset", 1, 0);
            return false;
        }
        std::vector<std::string> entry;
        for (size_t k = 0; k < calls[i].items.size(); ++k) entry.push_back(calls[i][k].text);
        out.push_back(entry);
    }
    return true;
}

void compareCalls(CaseCheck& check, const Json& calls, const std::vector<std::vector<std::string> >& ours)
{
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, calls, retail)) return;
    check.text("ordered call trace", joinCalls(retail), joinCalls(ours));
}

float floatBits(unsigned int bits) { float f; std::memcpy(&f, &bits, 4); return f; }
bool needFloats(CaseCheck& check, const Json& object, const char* key, size_t count)
{
    return need(check, object, key, Json::Array) && needAll(check, object[key], key, 's', static_cast<long>(count));
}
Vec3 vec3Of(const Json& array)
{
    Vec3 v;
    v.x = floatBits(word(array[0])); v.y = floatBits(word(array[1])); v.z = floatBits(word(array[2]));
    return v;
}

// IObject's constructor leaves the raw fields to Object; the doubles start from null/zero for every
// one of them, and each adapter then sets the fields its record describes (null links included).
struct RrObject : StrictIObject
{
    RrObject(RrTrace& trace, const char* label) : StrictIObject(trace, label)
    {
        m_flags = 0; m_cachedRootParent = 0; m_objectId = 0; m_template = 0; m_unknown18 = 0;
        m_parent = 0; m_sibling = 0; m_child = 0; m_aiObject = 0; m_geometry = 0; m_armorComponent = 0;
        m_collisionMesh = 0; m_physicsNode = 0; m_responsePhysics = 0; m_networkable = 0;
        m_postProcessComponent = 0; m_vehicleHudComponent = 0; m_helpHudComponent = 0; m_weaponHudComponent = 0;
        m_abilityHudComponent = 0; m_abilityGLComponent = 0; m_radioGLComponent = 0; m_warningHudComponent = 0;
        m_windAffector = 0; m_strategicObjectComponent = 0; m_createdOnLoad = false;
    }
};

// ---- tanf recorder ------------------------------------------------------------------------------
//
// isObjectWithinCone calls tanf (an import of the retail image). The retail record answered each
// call from a binary32-rounded fptan model and recorded [input bits, output bits]. The check binary
// defines tanf (server_open_replay_includes.h); while a cone case arms it, each call is written to
// the case trace as ["tanf", input bits] and answered with the record's output for that call, so our
// code sees the retail answers and its inputs are compared bit for bit. A call beyond the recorded
// ones is traced as unconfigured and answered with NaN. Unarmed, it forwards to the platform tanf.

struct TanfAnswers
{
    RrTrace* trace;
    std::vector<unsigned int> outputs;
    size_t next;
};
TanfAnswers* g_rrTanf = 0;

float recordedTanf(float x)
{
    TanfAnswers& answers = *g_rrTanf;
    unsigned int bits;
    std::memcpy(&bits, &x, 4);
    if (answers.next >= answers.outputs.size())
    {
        answers.trace->unconfigured("tanf", ("call " + hex8(bits)).c_str());
        return std::nanf("");
    }
    answers.trace->entries.push_back(std::vector<std::string>(1, "tanf"));
    answers.trace->entries.back().push_back(hex8(bits));
    return floatBits(answers.outputs[answers.next++]);
}

// ---- open2.cone: world::isObjectWithinCone(target, owner), ELF 0x080E2040 -------------------------

struct ConeProjectile : StrictIProjectileObject
{
    float angle;
    ConeProjectile(RrTrace& trace, float a) : StrictIProjectileObject(trace, "projectile"), angle(a) {}
    float getExplosionConeAngle() const override { rrTrace().add(rrLabel(), 0xA4); return angle; }   // slot 41
};

struct ConeMesh : StrictICollisionMesh
{
    const LocalBoundingBox* box;
    ConeMesh(RrTrace& trace, const LocalBoundingBox* b) : StrictICollisionMesh(trace, "collision"), box(b) {}
    const LocalBoundingBox* getBoundingBox(int lod) override                                     // slot 22
    { rrTrace().add(rrLabel(), 0x58, hex8(static_cast<unsigned int>(lod))); return box; }
};

struct ConeOwner : RrObject
{
    IProjectileObject* projectile;
    Vec3 position;
    Mat4 inverse;
    ConeOwner(RrTrace& trace) : RrObject(trace, "owner"), projectile(0) {}
    void* queryInterface(unsigned int iid) const override                                         // IBase +0x0C
    { rrTrace().add(rrLabel(), 0x0C, hex8(iid)); return projectile; }
    const Vec3& getAbsolutePosition() const override { rrTrace().add(rrLabel(), 0x6C); return position; }        // slot 27
    const Mat4& getInvAbsoluteTransformation() const override { rrTrace().add(rrLabel(), 0x88); return inverse; } // slot 34
};

struct ConeTarget : RrObject
{
    Vec3 position;
    bool collidable;
    ConeTarget(RrTrace& trace, ICollisionMesh* mesh) : RrObject(trace, "target"), collidable(false)
    { m_collisionMesh = mesh; }                                                                  // +0x40, read raw
    const Vec3& getAbsolutePosition() const override { rrTrace().add(rrLabel(), 0x6C); return position; }        // slot 27
    bool hasCollisionLod(int lod) const override                                                 // slot 51
    { rrTrace().add(rrLabel(), 0xCC, hex8(static_cast<unsigned int>(lod))); return collidable; }
};

void runCone(const Json& record, CaseCheck& check)
{
#if defined(_WIN32)
    check.pending("the tanf recorder (server_open_replay_includes.h) is POSIX-only");
    return;
#endif
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needMember(check, in, "angle", 'S') || !needFloats(check, in, "target_local_input", 3) || !needFloats(check, in, "matrix", 16) ||
        !need(check, in, "collidable", Json::Bool) || !needFloats(check, in, "box_width_height", 2) ||
        !need(check, in, "box_radius_flag", Json::Number) || !needFloats(check, in, "box_corners", 6) ||
        !needFloats(check, in, "owner_position", 3) || !need(check, out, "result", Json::Number) ||
        !need(check, out, "calls", Json::Array) || !need(check, out, "tanf", Json::Array) || !need(check, out, "box_after_0x18", Json::String))
        return;
    const Json& tanf = out["tanf"];
    for (size_t i = 0; i < tanf.items.size(); ++i)
        if (!needAll(check, tanf[i], "tanf call", 's', 2)) return;
    const long long flag = static_cast<long long>(in["box_radius_flag"].number);
    if (flag != 0 && flag != 1) { check.integer("radius flag is a bool byte", 1, 0); return; }
    std::vector<unsigned char> boxAfter;
    if (!hexBytes(out["box_after_0x18"].text, boxAfter) || boxAfter.size() != 0x28) { check.integer("box_after_0x18 is 0x28 bytes", 1, 0); return; }

    RrTrace trace;
    // The bounding box the collision object answers: retail's 0x40-byte block (corners at +0x00,
    // flag byte +0x20, width/height +0x24/+0x28, everything else zero). Ours: the real
    // LocalBoundingBox in a zeroed 0x40-byte block, its fields set from the record.
    alignas(16) unsigned char block[0x40];
    std::memset(block, 0, sizeof block);
    LocalBoundingBox* box = new (block) LocalBoundingBox();
    const Json& corners = in["box_corners"];
    box->m_min.x = floatBits(word(corners[0])); box->m_min.y = floatBits(word(corners[1])); box->m_min.z = floatBits(word(corners[2]));
    box->m_max.x = floatBits(word(corners[3])); box->m_max.y = floatBits(word(corners[4])); box->m_max.z = floatBits(word(corners[5]));
    box->m_radiusFromOrigin = 0.0f;
    box->m_radiusFromCentre = 0.0f;
    box->m_derivedDataDirty = flag != 0;
    box->m_size.x = floatBits(word(in["box_width_height"][0]));
    box->m_size.y = floatBits(word(in["box_width_height"][1]));
    box->m_size.z = 0.0f;
    box->m_centre.x = box->m_centre.y = box->m_centre.z = 0.0f;

    ConeMesh mesh(trace, box);
    ConeTarget target(trace, &mesh);
    target.position = vec3Of(in["target_local_input"]);
    target.collidable = in["collidable"].boolean;
    ConeOwner owner(trace);
    owner.position = vec3Of(in["owner_position"]);
    for (int k = 0; k < 16; ++k) owner.inverse.m[k] = floatBits(word(in["matrix"][k]));
    ConeProjectile projectile(trace, in["angle"].kind == Json::String ? floatBits(word(in["angle"])) : 0.0f);
    if (in["angle"].kind == Json::String) owner.projectile = &projectile;

    TanfAnswers answers;
    answers.trace = &trace;
    answers.next = 0;
    for (size_t i = 0; i < tanf.items.size(); ++i) answers.outputs.push_back(word(tanf[i][1]));
    g_rrTanf = &answers;
    ::g_rrTanfHook = recordedTanf;
    const bool result = isObjectWithinCone(&target, &owner);
    ::g_rrTanfHook = 0;
    g_rrTanf = 0;

    check.integer("result", out["result"].number, result ? 1 : 0);
    // Projections of the one trace: the object calls against "calls", the tanf inputs against "tanf".
    std::vector<std::vector<std::string> > objectCalls, tanfCalls;
    for (size_t i = 0; i < trace.entries.size(); ++i)
        (trace.entries[i][0] == "tanf" ? tanfCalls : objectCalls).push_back(trace.entries[i]);
    compareCalls(check, out["calls"], objectCalls);
    // tanf: ours must make the recorded calls in order with the recorded input bits. A trailing
    // retail call ours does not make is accepted only when it repeats an earlier recorded call bit
    // for bit (same input, same output): tanf is pure, and a compiler may merge the source's two
    // identical tanf(radians) calls into one (Apple clang does: -fno-math-errno is its default).
    std::vector<std::vector<std::string> > retailTanf;
    const size_t made = tanfCalls.size();
    for (size_t i = 0; i < tanf.items.size() && i < made; ++i)
    {
        retailTanf.push_back(std::vector<std::string>(1, "tanf"));
        retailTanf.back().push_back(tanf[i][0].text);
    }
    if (made > tanf.items.size())
        for (size_t i = tanf.items.size(); i < made; ++i) retailTanf.push_back(std::vector<std::string>(1, "(no retail call)"));
    check.text("tanf calls made (input bits, in order)", joinCalls(retailTanf), joinCalls(tanfCalls));
    for (size_t j = made; j < tanf.items.size(); ++j)
    {
        bool repeat = false;
        for (size_t k = 0; k < made && k < j; ++k)
            repeat = repeat || (tanf[k][0].text == tanf[j][0].text && tanf[k][1].text == tanf[j][1].text);
        check.integer("a retail tanf call ours does not make repeats a made call bit for bit", 1, repeat ? 1 : 0);
    }
    check.bytes("box bytes +0x18..+0x40 after the call", out["box_after_0x18"].text, block + 0x18, 0x28);
    box->~LocalBoundingBox();
}

#if BF2_RR_SEAMS

// ---- open2.culler: CollisionTestCuller::cull(object, distance), ELF 0x08372AA0 -------------------

struct CullerTemplate : StrictIObjectTemplate
{
    unsigned int classId;
    CullerTemplate(RrTrace& trace, unsigned int cid) : StrictIObjectTemplate(trace, "template"), classId(cid) {}
    unsigned int getClassID() const override { rrTrace().add(rrLabel(), 0x10); return classId; }           // +0x10
};

struct CullerObject : RrObject
{
    bool excluded;
    Vec3 position;
    CullerObject(RrTrace& trace, const IObjectTemplate* objectTemplate) : RrObject(trace, "object"), excluded(false)
    { m_template = objectTemplate; }                                                              // +0x14, read raw
    bool isCreatedByLocalPlayer() const override { rrTrace().add(rrLabel(), 0x150); return excluded; }       // slot 84
    const Vec3& getAbsolutePosition() const override { rrTrace().add(rrLabel(), 0x6C); return position; }    // slot 27
};

void runCuller(const Json& record, CaseCheck& check)
{
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "enabled", Json::Number) || !needFloats(check, in, "centre", 3) || !need(check, in, "radius", Json::String) ||
        !need(check, in, "excluded", Json::Number) || !needFloats(check, in, "position", 3) || !need(check, in, "lod_distance", Json::String) ||
        !need(check, in, "distance", Json::String) || !in.has("template_class") || !need(check, out, "result", Json::Number) ||
        !need(check, out, "calls", Json::Array))
        return;
    const Json& cid = in["template_class"];
    if (cid.kind != Json::Null && cid.kind != Json::Number && !(cid.kind == Json::String && cid.text == "proj"))
    { check.integer("template_class is null, a number or \"proj\"", 1, 0); return; }
    const long long enabled = static_cast<long long>(in["enabled"].number), excluded = static_cast<long long>(in["excluded"].number);
    if ((enabled != 0 && enabled != 1) || (excluded != 0 && excluded != 1)) { check.integer("enabled / excluded are bool bytes", 1, 0); return; }

    RrTrace trace;
    CullerTemplate objectTemplate(trace, cid.kind == Json::String ? CID_GenericProjectileTemplate
                                         : static_cast<unsigned int>(cid.kind == Json::Number ? cid.number : 0));
    CullerObject object(trace, cid.kind == Json::Null ? 0 : &objectTemplate);
    object.excluded = excluded != 0;
    object.position = vec3Of(in["position"]);
    // The ELF reads the LOD distance through the reference g_lodCollisionMinLodDistance; the tree
    // keeps it in s_cullMinRadius (seam accessor). Set for the call, then restored.
    float& minimum = retail_seam::collisionCullMinRadius();
    const float savedMinimum = minimum;
    minimum = floatBits(word(in["lod_distance"]));
    const bool result = retail_seam::collisionCull(enabled != 0, vec3Of(in["centre"]), floatBits(word(in["radius"])), &object,
                                                   floatBits(word(in["distance"])));
    minimum = savedMinimum;
    check.integer("result", out["result"].number, result ? 1 : 0);
    compareCalls(check, out["calls"], trace.entries);
}

// ---- open2.objects: helicopter engine search, getIsAttached, uf_* helpers, NoMobilePredicate ------

struct EngineDouble : StrictIEngineTemplate
{
    int engineType;
    EngineDouble(RrTrace& trace, const char* label, int type) : StrictIEngineTemplate(trace, label), engineType(type) {}
    int getEngineType() const override { rrTrace().add(rrLabel(), 0x14); return engineType; }                // IEngineTemplate +0x14
};

struct EngineObjectTemplate : StrictIObjectTemplate
{
    unsigned int classId;
    IEngineTemplate* engine;
    EngineObjectTemplate(RrTrace& trace, const char* label, unsigned int cid, IEngineTemplate* e)
        : StrictIObjectTemplate(trace, label), classId(cid), engine(e) {}
    unsigned int getClassID() const override { rrTrace().add(rrLabel(), 0x10); return classId; }           // +0x10
    void* queryInterface(unsigned int iid) const override                                          // IBase +0x0C
    { rrTrace().add(rrLabel(), 0x0C, hex8(iid)); return engine; }
};

struct TreeObject : RrObject
{
    IObject* child;
    std::vector<std::string>* visits;           // uf_*: the arguments each updateFlags call received
    TreeObject(RrTrace& trace, const char* label) : RrObject(trace, label), child(0), visits(0) {}
    void fieldTemplate(const IObjectTemplate* t) { m_template = t; }                                // +0x14, read raw
    void fieldSibling(IObject* s) { m_sibling = s; }                                                // +0x2C, read raw
    void fieldCollisionMesh(void* mesh) { m_collisionMesh = mesh; }                                 // +0x40, read raw
    void fieldPhysicsNode(void* node) { m_physicsNode = node; }                                     // +0x44, read raw
    IObject* getChild() const override { rrTrace().add(rrLabel(), 0xF0); return child; }                    // slot 60
    void updateFlags(unsigned int set, unsigned int clear) override                                  // slot 24
    {
        if (!visits) { StrictIObject::updateFlags(set, clear); return; }
        rrTrace().add(rrLabel(), 0x60);
        char line[64];
        std::snprintf(line, sizeof line, "%s %u %u", rrLabel(), set, clear);
        visits->push_back(line);
    }
};

void runHelicopter(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "tree", Json::Array) || !need(check, in, "engine_class_id", Json::String) || !needMember(check, out, "result", 'S') ||
        !need(check, out, "calls", Json::Array))
        return;
    const Json& tree = in["tree"];
    // The image's CID_EngineTemplate word must be the tree's: the doubles answer the recorded words.
    check.integer("retail CID_EngineTemplate equals the tree's", word(in["engine_class_id"]), CID_EngineTemplate);
    // Nodes: [label, the template's class-id word (null: no template), engine type, child, sibling].
    std::map<std::string, size_t> index;
    for (size_t i = 0; i < tree.items.size(); ++i)
    {
        const Json& n = tree[i];
        if (n.kind != Json::Array || n.items.size() != 5 || n[0].kind != Json::String ||
            !kindMatches(n[1], 'S') || n[2].kind != Json::Number || !kindMatches(n[3], 'S') || !kindMatches(n[4], 'S'))
        { check.integer("shape of tree node", 1, 0); return; }
        if (index.count(n[0].text)) { check.integer("tree labels unique", 1, 0); return; }
        index[n[0].text] = i;
    }
    for (size_t i = 0; i < tree.items.size(); ++i)
        for (int k = 3; k <= 4; ++k)
            if (tree[i][k].kind == Json::String && !index.count(tree[i][k].text)) { check.integer("tree link names a node", 1, 0); return; }
    if (!tree.items.empty() && tree[0][0].text != "root") { check.integer("first tree node is root", 1, 0); return; }

    RrTrace trace;
    // Labels must outlive the doubles: kept in one vector sized up front.
    std::vector<std::string> labels;
    labels.reserve(tree.items.size() * 3);
    std::vector<std::unique_ptr<TreeObject> > objects;
    std::vector<std::unique_ptr<EngineDouble> > engines;
    std::vector<std::unique_ptr<EngineObjectTemplate> > templates;
    for (size_t i = 0; i < tree.items.size(); ++i)
    {
        labels.push_back(tree[i][0].text);
        objects.emplace_back(new TreeObject(trace, labels.back().c_str()));
    }
    for (size_t i = 0; i < tree.items.size(); ++i)
    {
        const Json& n = tree[i];
        objects[i]->fieldTemplate(0);
        if (n[1].kind == Json::String)
        {
            labels.push_back(n[0].text + ".engine");
            engines.emplace_back(new EngineDouble(trace, labels.back().c_str(), static_cast<int>(n[2].number)));
            labels.push_back(n[0].text + ".template");
            // Like the retail fakes, every template answers its class-id word and the interface
            // query, and every engine its type, whatever the class id is.
            templates.emplace_back(new EngineObjectTemplate(trace, labels.back().c_str(), word(n[1]), engines.back().get()));
            objects[i]->fieldTemplate(templates.back().get());
        }
        objects[i]->child = n[3].kind == Json::String ? objects[index[n[3].text]].get() : 0;
        objects[i]->fieldSibling(n[4].kind == Json::String ? objects[index[n[4].text]].get() : 0);
    }
    IObject* root = objects.empty() ? 0 : objects[0].get();
    IObject* found = retail_seam::findHelicopterMainEngineObject(root);
    std::string foundLabel = "null";
    for (size_t i = 0; i < objects.size(); ++i)
        if (found == objects[i].get()) foundLabel = objects[i]->rrLabel();
    if (found && foundLabel == "null") foundLabel = "an object outside the tree";
    check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text, foundLabel);
    compareCalls(check, out["calls"], trace.entries);
}

// IPhysicsNode's constructor and destructor read world::physicsNodeManager's node list (the node
// stores, then compares, its end()); the check has no physics world, so a real PhysicsNodeManager is
// installed for the doubles' lifetime when none exists, then removed. Declare it before the nodes.
struct PhysicsNodeManagerScope
{
    PhysicsNodeManager* saved;
    PhysicsNodeManager local;
    PhysicsNodeManagerScope() : saved(physicsNodeManager) { if (!saved) physicsNodeManager = &local; }
    ~PhysicsNodeManagerScope() { physicsNodeManager = saved; }
};

struct AttachedNode : StrictIPhysicsNode
{
    bool separate, enabled;
    AttachedNode(RrTrace& trace, bool s, bool e) : StrictIPhysicsNode(trace, "node"), separate(s), enabled(e) {}
    bool getHasSeparatePhysicsUpdate() const override { rrTrace().add(rrLabel(), 0x104); return separate; }   // +0x104
    bool getEnabled() const override { rrTrace().add(rrLabel(), 0x1C); return enabled; }                     // +0x1C
};

// The real GenericProjectile (getIsAttached reads its +0x28 parent field raw), its parent set by this
// subclass (IObject::m_parent is protected). Retail's projectile was plain memory without a vtable,
// so every virtual of the class and its bases is trapped (TrapGenericProjectile, generated): armed
// around the tested call, a call is traced as unconfigured and fails the case; unarmed it aborts.
struct ProjectileWithParent : TrapGenericProjectile
{
    ProjectileWithParent(const GenericProjectileTemplate* t, IObject* parent) : TrapGenericProjectile(t) { m_parent = parent; }
};

void runGetIsAttached(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "node", Json::Bool) || !need(check, in, "projectile_0x28", Json::Number) || !need(check, in, "slot_104", Json::Number) ||
        !need(check, in, "slot_1c", Json::Number) || !need(check, out, "result", Json::Number) || !need(check, out, "calls", Json::Array))
        return;
    const bool hasNode = in["node"].boolean;
    const long long parentWord = static_cast<long long>(in["projectile_0x28"].number);
    const long long s104 = static_cast<long long>(in["slot_104"].number), s1c = static_cast<long long>(in["slot_1c"].number);
    if ((s104 != 0 && s104 != 1) || (s1c != 0 && s1c != 1)) { check.integer("slot answers are canonical bools", 1, 0); return; }
    // The projectile and its template are built in a child: Object's constructor and destructor
    // talk to the object manager and the template (lifecycle invariants), which a test must not
    // leave behind in the parent.
    std::string report;
    if (!childText(check, [=]() {
            PhysicsNodeManagerScope physics;
            RrTrace trace;
            TreeObject parent(trace, "parent");                 // strict: any call on the parent fails
            GenericProjectileTemplate objectTemplate;
            // The constructor fills the template's material cache from materialManager when it is
            // empty; a non-null cache skips that lookup (the cache pointer itself is never read).
            objectTemplate.m_field198 = reinterpret_cast<Material*>(g_identity + 26);
            ProjectileWithParent* projectile = new ProjectileWithParent(&objectTemplate, parentWord ? &parent : 0);
            AttachedNode node(trace, s104 != 0, s1c != 0);
            projectile->rrArm(&trace, "projectile");
            const bool result = retail_seam::getIsAttached(hasNode ? &node : 0, projectile);
            projectile->rrArm(0, 0);
            childReport(std::string(result ? "1" : "0") + "\n" + joinCalls(trace.entries) + "\n");
            // The projectile is not destroyed: the child exits here.
        }, report))
        return;
    const size_t newline = report.find('\n');
    if (newline == std::string::npos || report.size() < newline + 2 || report[report.size() - 1] != '\n')
    { check.integer("child report", 1, 0); return; }
    check.integer("result", out["result"].number, report[0] == '1' ? 1 : report[0] == '0' ? 0 : -1);
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, out["calls"], retail)) return;
    check.text("ordered call trace", joinCalls(retail), report.substr(newline + 1, report.size() - newline - 2));
}

void runUfHelper(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "tree", Json::Object) || !need(check, in, "flags", Json::Array) || !needAll(check, in["flags"], "flags", 'n', 2) ||
        !need(check, out, "visits", Json::Array) || !need(check, out, "calls", Json::Array))
        return;
    const Json& tree = in["tree"];
    if (!tree.has("root")) { check.integer("tree has a root", 1, 0); return; }
    std::vector<std::string> names;
    for (std::map<std::string, Json>::const_iterator it = tree.members.begin(); it != tree.members.end(); ++it) names.push_back(it->first);
    for (size_t i = 0; i < names.size(); ++i)
    {
        const Json& kids = tree[names[i]];
        if (!needAll(check, kids, "children", 's')) return;
        for (size_t k = 0; k < kids.items.size(); ++k)
            if (!tree.has(kids[k].text.c_str())) { check.integer("child names a node", 1, 0); return; }
    }
    RrTrace trace;
    std::vector<std::string> visits;
    std::map<std::string, std::unique_ptr<TreeObject> > objects;
    for (size_t i = 0; i < names.size(); ++i)
    {
        objects[names[i]].reset(new TreeObject(trace, names[i].c_str()));
        objects[names[i]]->visits = &visits;
    }
    // The record's layout: first child from +0xF0, the next sibling in +0x2C, and the root's own
    // sibling field holding another object ("root-sibling") that must not be visited.
    TreeObject rootSibling(trace, "root-sibling");
    for (size_t i = 0; i < names.size(); ++i)
    {
        const Json& kids = tree[names[i]];
        objects[names[i]]->child = kids.items.empty() ? 0 : objects[kids[0].text].get();
        for (size_t k = 0; k < kids.items.size(); ++k)
            objects[kids[k].text]->fieldSibling(k + 1 < kids.items.size() ? objects[kids[k + 1].text].get() : 0);
    }
    objects["root"]->fieldSibling(&rootSibling);
    const unsigned int set = static_cast<unsigned int>(in["flags"][0].number), clear = static_cast<unsigned int>(in["flags"][1].number);
    if (record["id"].text == "uf_childrenHelper") retail_seam::ufChildren(objects["root"].get(), set, clear);
    else if (record["id"].text == "uf_recurseHelper") retail_seam::ufRecurse(objects["root"].get(), set, clear);
    else { check.integer("known uf helper", 1, 0); return; }
    compareCalls(check, out["calls"], trace.entries);
    std::string retailVisits;
    for (size_t i = 0; i < out["visits"].items.size(); ++i)
    {
        const Json& v = out["visits"][i];
        if (!needShape(check, v, "visit", "snn")) return;
        char line[64];
        std::snprintf(line, sizeof line, "%s %u %u", v[0].text.c_str(), static_cast<unsigned int>(v[1].number), static_cast<unsigned int>(v[2].number));
        retailVisits += (i ? " | " : "") + std::string(line);
    }
    std::string ourVisits;
    for (size_t i = 0; i < visits.size(); ++i) ourVisits += (i ? " | " : "") + visits[i];
    check.text("updateFlags arguments per visit", retailVisits, ourVisits);
}

struct MobilityNode : StrictIPhysicsNode
{
    bool mobile;
    MobilityNode(RrTrace& trace, bool m) : StrictIPhysicsNode(trace, "physics"), mobile(m) {}
    bool getIsMobile() const override { rrTrace().add(rrLabel(), 0x134); return mobile; }                     // +0x134
};

void runNoMobilePredicate(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "field_0x40", Json::Bool) || !need(check, in, "field_0x44", Json::Bool) || !need(check, in, "isMobile", Json::Number) ||
        !need(check, out, "result", Json::Number) || !need(check, out, "calls", Json::Array))
        return;
    const long long mobile = static_cast<long long>(in["isMobile"].number);
    if (mobile != 0 && mobile != 1) { check.integer("isMobile is a canonical bool", 1, 0); return; }
    PhysicsNodeManagerScope physics;
    RrTrace trace;
    StrictICollisionMesh mesh(trace, "collision");       // only tested for null; any call fails
    MobilityNode node(trace, mobile != 0);
    TreeObject object(trace, "object");                   // no slot configured: any call fails
    object.fieldCollisionMesh(in["field_0x40"].boolean ? static_cast<ICollisionMesh*>(&mesh) : 0);
    object.fieldPhysicsNode(in["field_0x44"].boolean ? static_cast<IPhysicsNode*>(&node) : 0);
    // TreeObject configures getChild / updateFlags; the predicate must call neither (the trace
    // would show them, and the record's object had no vtable at all).
    const bool result = retail_seam::noMobilePredicate(&object);
    check.integer("result", out["result"].number, result ? 1 : 0);
    compareCalls(check, out["calls"], trace.entries);
}

#endif // BF2_RR_SEAMS

// ---- open2.globals getActiveHeightmap/cluster: world::getActiveHeightmap(), ELF 0x08841730 --------

struct ClusterDouble : StrictIHeightmapCluster
{
    IHeightmap* active;
    ClusterDouble(RrTrace& trace, IHeightmap* a) : StrictIHeightmapCluster(trace, "cluster"), active(a) {}
    IHeightmap* getActiveHeightmap() const override { rrTrace().add(rrLabel(), 0x40); return active; }       // slot 16
};

void runActiveHeightmapCluster(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "cluster", Json::Bool) || !in["cluster"].boolean || !needMember(check, out, "result", 'S') ||
        !need(check, out, "calls", Json::Array))
        return;
    RrTrace trace;
    // The heightmap is compared by identity only (the record's heightmap fake received no call).
    IHeightmap* const heightmap = reinterpret_cast<IHeightmap*>(g_identity + 27);
    ClusterDouble cluster(trace, heightmap);
    IBase* const saved = heightmapCluster;
    heightmapCluster = static_cast<IHeightmapCluster*>(&cluster);
    IHeightmap* const result = getActiveHeightmap();
    heightmapCluster = saved;
    check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text,
               result == heightmap ? "heightmap" : result ? "another pointer" : "null");
    compareCalls(check, out["calls"], trace.entries);
}


// ---- arith.randomNormal: Random::getNormal(), ELF 0x08166D70 --------------------------------------
//
// Each case runs in a child (the second-deviate cache is a function-static of the tree's code and
// starts empty in a fresh child, as the record's cases start with the flag byte clear). The log
// import is answered from the record (its model: FLDLN2/FYL2X rounded to binary64) and every input
// is traced; results are compared as binary32 bits against retail's st(0) rounded to binary32.

struct LogAnswers { RrTrace* trace; std::vector<unsigned long long> outputs; size_t next; };
LogAnswers* g_rrLog = 0;

std::string hex16(unsigned long long value)
{
    char text[20];
    std::snprintf(text, sizeof text, "%016llx", value);
    return text;
}

double recordedLog(double x)
{
    LogAnswers& answers = *g_rrLog;
    unsigned long long bits;
    std::memcpy(&bits, &x, 8);
    if (answers.next >= answers.outputs.size())
    {
        answers.trace->unconfigured("log", ("call " + hex16(bits)).c_str());
        return std::nan("");
    }
    answers.trace->entries.push_back(std::vector<std::string>(1, "log"));
    answers.trace->entries.back().push_back(hex16(bits));
    double out;
    std::memcpy(&out, &answers.outputs[answers.next++], 8);
    return out;
}

#if BF2_RR_SEAMS && !defined(_WIN32)
std::string cacheText();   // below, with the sampler replays
#endif
void runRandomNormal(const Json& record, CaseCheck& check)
{
#if defined(_WIN32) || !BF2_RR_SEAMS
    check.pending("the log recorder and the child process are POSIX-only");
    return;
#endif
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "state", Json::String) || !need(check, in, "flag", Json::Number) || !need(check, in, "calls", Json::Number) ||
        !need(check, out, "calls", Json::Array) || out["calls"].items.size() != static_cast<size_t>(in["calls"].number))
    { check.integer("record shape", 1, 0); return; }
    if (in["flag"].number != 0) { check.integer("case starts without a cached deviate", 1, 0); return; }
    std::vector<unsigned long long> outputs;
    std::string retailLog;
    for (size_t i = 0; i < out["calls"].items.size(); ++i)
    {
        const Json& c = out["calls"][i];
        if (!need(check, c, "st0", Json::String) || !need(check, c, "state", Json::String) || !need(check, c, "log", Json::Array)) return;
        for (size_t k = 0; k < c["log"].items.size(); ++k)
        {
            if (!needAll(check, c["log"][k], "log call", 's', 2)) return;
            outputs.push_back(std::strtoull(c["log"][k][1].text.c_str(), 0, 16));
        }
    }
    const unsigned int seed = word(in["state"]);
    const unsigned int cachedPreset = in.has("cached") && in["cached"].kind == Json::String ? word(in["cached"]) : 0xA5A5A5A5u;
    const int calls = static_cast<int>(in["calls"].number);
    std::string report;
    if (!childText(check, [=]() {
            RrTrace trace;
            LogAnswers answers = { &trace, outputs, 0 };
            dice::hfe::Random random;
            random.m_seed = seed;
#if BF2_RR_SEAMS && !defined(_WIN32)
            retail_seam::setNormalRandomCache(false, floatBits(cachedPreset));   // the record's start
#endif
            std::string text, caches;
            for (int i = 0; i < calls; ++i)
            {
                trace.entries.clear();
                g_rrLog = &answers;
                ::g_rrLogHook = recordedLog;
                const float value = random.getNormal();
                ::g_rrLogHook = 0;
                g_rrLog = 0;
                char line[64];
                std::snprintf(line, sizeof line, "%08x %08x ", bitsOf(value), random.m_seed);
                text += line + joinCalls(trace.entries) + "\n";
#if BF2_RR_SEAMS && !defined(_WIN32)
                caches += cacheText() + "\n";
#endif
            }
            text += caches;
            childReport(text);
        }, report))
        return;
    std::istringstream lines(report);
    std::vector<unsigned int> values;
    std::vector<int> computed;
    for (int i = 0; i < calls; ++i)
    {
        const Json& c = out["calls"][static_cast<size_t>(i)];
        std::string line;
        unsigned int value = 0, state = 0;
        if (!std::getline(lines, line) || std::sscanf(line.c_str(), "%x %x", &value, &state) != 2 || line.size() < 18)
        { check.integer("child report line", 1, 0); return; }
        values.push_back(value);
        computed.push_back(line.substr(18).empty() ? 0 : 1);
        const float expected = ext80ToFloat(c["st0"].text);
        char what[64];
        std::snprintf(what, sizeof what, "call %d result (retail st0 rounded to binary32)", i + 1);
        if (expected != expected) check.integer(what, 1, floatOf(value) != floatOf(value) ? 1 : 0);
        else check.integer(what, bitsOf(expected), value);
        std::snprintf(what, sizeof what, "call %d generator state after", i + 1);
        check.integer(what, word(c["state"]), state);
        std::vector<std::vector<std::string> > retail;
        for (size_t k = 0; k < c["log"].items.size(); ++k)
        {
            retail.push_back(std::vector<std::string>(1, "log"));
            retail.back().push_back(c["log"][k][0].text);
        }
        std::snprintf(what, sizeof what, "call %d log inputs (binary64 bits, in order)", i + 1);
        check.text(what, joinCalls(retail), line.substr(18));
    }
#if BF2_RR_SEAMS && !defined(_WIN32)
    // The cache itself through retail_seam normal_random, after every call.
    for (int i = 0; i < calls; ++i)
    {
        std::string line;
        if (!std::getline(lines, line)) { check.integer("child cache line", 1, 0); return; }
        const Json& c = out["calls"][static_cast<size_t>(i)];
        if (!need(check, c, "flag", Json::Number) || !need(check, c, "cached", Json::String)) return;
        char expected[24], what[80];
        std::snprintf(expected, sizeof expected, "%d %s", static_cast<int>(c["flag"].number), c["cached"].text.c_str());
        std::snprintf(what, sizeof what, "call %d getNormal cache after (valid byte, cached float)", i + 1);
        check.text(what, expected, line);
    }
#endif
    // Also through their effects: the flag byte after call i says whether call i computed a pair
    // (ours: it made log calls), and a set flag's cached float is what call i + 1 returns.
    for (int i = 0; i < calls; ++i)
    {
        const Json& c = out["calls"][static_cast<size_t>(i)];
        if (!need(check, c, "flag", Json::Number) || !need(check, c, "cached", Json::String)) return;
        char what[96];
        std::snprintf(what, sizeof what, "call %d cache flag after (retail byte; ours: the call computed a pair)", i + 1);
        check.integer(what, c["flag"].number, computed[static_cast<size_t>(i)]);
        if (c["flag"].number == 1 && i + 1 < calls)
        {
            std::snprintf(what, sizeof what, "call %d cached deviate (retail global) = call %d result", i + 1, i + 2);
            check.integer(what, word(c["cached"]), values[static_cast<size_t>(i + 1)]);
        }
    }
}

// ---- arith.effectSpeed: EffectBundle::setSpeedForAllEffects(), ELF 0x081FA110 ---------------------

#if BF2_RR_SEAMS
// The real EffectBundle on a default EffectBundleTemplate, constructed while
// retail_seam::EffectBundleFixture keeps a real ObjectManager installed (the fixture's own bundle is
// unused here: the speed cases also need the protected instance list, which this subclass sets).
// The particle-system instances are strict IParticleSystemInstance doubles. ELF slots: +0x50
// reserved19(float), +0x44 reserved16(const Vec3&) (the header's PE offsets + GCC's second
// destructor slot). Built in a child; neither bundle nor fixture is torn down (the child exits).

struct SpeedInstance : StrictIParticleSystemInstance
{
    SpeedInstance(RrTrace& trace, const char* label) : StrictIParticleSystemInstance(trace, label) {}
    void reserved19(float value) override { rrTrace().add(rrLabel(), 0x50, hex8(bitsOf(value))); }
    void reserved16(const Vec3& v) override
    {
        rrTrace().add(rrLabel(), 0x44, hex8(bitsOf(v.x)), hex8(bitsOf(v.y)));
        rrTrace().entries.back().push_back(hex8(bitsOf(v.z)));
    }
};

// The bundle traps every virtual of EffectBundle and its bases (TrapEffectBundle, generated): retail's
// bundle was a fake object whose every slot recorded a call, and the records show none except
// +0x6C (getAbsolutePosition) on the root-other paths, which this subclass answers when the record
// configured it. Armed only around setSpeedForAllEffects; any other virtual call is traced as
// unconfigured and fails the case (unarmed it aborts, so the adapter reads fields directly).
struct SpeedBundle : TrapEffectBundle
{
    explicit SpeedBundle(const EffectBundleTemplate* t) : TrapEffectBundle(t), trace(0), hasPosition(false) { position.x = position.y = position.z = 0; }
    RrTrace* trace;
    bool hasPosition;
    Vec3 position;
    void set(const Vec3& speed, bool own, const std::vector<geom::IParticleSystemInstance*>& instances)
    { m_speed = speed; m_hasSpeed = own; m_instances = instances; }
    // getRootParent's inputs, read raw by retail: flags bit 24 (own root), +0x0C cached root, +0x28 parent.
    void setRoot(bool ownRoot, IObject* parent, IObject* cached)
    {
        m_flags = ownRoot ? (m_flags | 0x01000000u) : (m_flags & ~0x01000000u);
        m_parent = parent;
        m_cachedRootParent = cached;
    }
    void clearInstances() { m_instances.clear(); }
    const Vec3& speed() const { return m_speed; }
    unsigned int flags() const { return m_flags; }
    IObject* parent() const { return m_parent; }
    IObject* cachedRoot() const { return m_cachedRootParent; }
    const Vec3& getAbsolutePosition() const override                                                   // +0x6C
    {
        if (!hasPosition) return TrapEffectBundle::getAbsolutePosition();
        trace->add("bundle", 0x6C);
        return position;
    }
};

// The record's root: own-root flag (bit 24) set, physics node at +0x44 (or none); no slot configured.
struct SpeedRoot : RrObject
{
    SpeedRoot(RrTrace& trace, void* node) : RrObject(trace, "root") { m_flags = 0x01000000u; m_physicsNode = node; }
    IObject* cachedRoot() const { return m_cachedRootParent; }
};

struct TangentNode : StrictIPhysicsNode
{
    Vec3 answer;
    TangentNode(RrTrace& trace, const Vec3& a) : StrictIPhysicsNode(trace, "node"), answer(a) {}
    const Vec3& getTangentSpeed(const Vec3& p) override                                                // +0xA4
    {
        rrTrace().add(rrLabel(), 0xA4, hex8(bitsOf(p.x)), hex8(bitsOf(p.y)));
        rrTrace().entries.back().push_back(hex8(bitsOf(p.z)));
        return answer;
    }
};

std::string labelOrNull(const Json& value) { return value.kind == Json::Null ? "null" : value.text; }

void runEffectSpeed(const Json& record, CaseCheck& check)
{
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "own_speed_flag", Json::Number) || !needFloats(check, in, "speed", 3) || !need(check, in, "children", Json::Number) ||
        !need(check, out, "child_calls", Json::Array) || !need(check, out, "calls", Json::Array))
        return;
    const bool own = in["own_speed_flag"].number != 0;
    // Root cases (own speed flag clear): self (flags bit 24), none (no flag, no parent, no cache),
    // other-node / other-cached (a parent root with a physics node; the bundle's position and the
    // node's tangent speed answered from the record), other-no-node.
    std::string root = "own";
    Vec3 position = { 0, 0, 0 }, tangent = { 0, 0, 0 };
    bool newRootCase = false;
    if (!own)
    {
        if (!need(check, in, "root", Json::String)) return;
        root = in["root"].text;
        if (root != "self" && root != "none" && root != "other-node" && root != "other-cached" && root != "other-no-node")
        { check.integer("known root case", 1, 0); return; }
        newRootCase = out.has("cached_root_after");
        if (newRootCase && (!needMember(check, out, "cached_root_after", 'S') || !needMember(check, out, "root_cached_root_after", 'S') ||
                            !needFloats(check, out, "speed_after", 3)))
            return;
        if (root == "other-node" || root == "other-cached")
        {
            if (!needFloats(check, in, "position", 3) || !needFloats(check, in, "tangent_speed", 3)) return;
            position = vec3Of(in["position"]);
            tangent = vec3Of(in["tangent_speed"]);
        }
        if (!newRootCase && root != "self") { check.integer("root case records the cached roots", 1, 0); return; }
    }
    else if (!needFloats(check, out, "speed_after", 3)) return;
    const bool checkSpeedAfter = own || newRootCase;
    const Vec3 speed = vec3Of(in["speed"]);
    const int children = static_cast<int>(in["children"].number);
    if (children < 0 || children > 4) { check.integer("children 0..4", 1, 0); return; }
    std::string report;
    if (!childText(check, [=]() {
            PhysicsNodeManagerScope physics;
            RrTrace trace;
            EffectBundleTemplate* objectTemplate = new EffectBundleTemplate;
            retail_seam::EffectBundleFixture* fixture = new retail_seam::EffectBundleFixture(objectTemplate);
            (void)fixture;
            SpeedBundle* bundle = new SpeedBundle(objectTemplate);
            std::vector<geom::IParticleSystemInstance*> raw;
            static const char* const labels[] = { "child0", "child1", "child2", "child3" };
            for (int k = 0; k < children; ++k) raw.push_back(new SpeedInstance(trace, labels[k]));
            bundle->set(speed, own, raw);
            TangentNode* node = 0;
            SpeedRoot* rootObject = 0;
            if (root == "other-node" || root == "other-cached" || root == "other-no-node")
            {
                if (root != "other-no-node") node = new TangentNode(trace, tangent);
                rootObject = new SpeedRoot(trace, node ? static_cast<void*>(static_cast<IPhysicsNode*>(node)) : 0);
                bundle->setRoot(false, rootObject, root == "other-cached" ? rootObject : 0);
                bundle->trace = &trace;
                bundle->hasPosition = true;
                bundle->position = position;
            }
            else if (root == "none") bundle->setRoot(false, 0, 0);
            // root "self" and the own-speed cases keep the constructed state (flags 0x01008200: bit
            // 24 set, no parent, no cached root), which is retail's root-is-self input.
            const unsigned int flagsBefore = bundle->flags();
            const int parentBefore = bundle->parent() ? 1 : 0;
            bundle->rrArm(&trace, "bundle");
            bundle->setSpeedForAllEffects();
            bundle->rrArm(0, 0);
            const IObject* cached = bundle->cachedRoot();
            const char* cachedText = !cached ? "null" : cached == bundle ? "bundle" : cached == rootObject ? "root" : "another pointer";
            const IObject* rootCached = rootObject ? rootObject->cachedRoot() : 0;
            const char* rootCachedText = !rootCached ? "null" : rootCached == rootObject ? "root" : "another pointer";
            char line[160];
            std::snprintf(line, sizeof line, "%08x %08x %08x %08x %d %s %s\n", bitsOf(bundle->speed().x), bitsOf(bundle->speed().y),
                          bitsOf(bundle->speed().z), flagsBefore, parentBefore, cachedText, rootCachedText);
            // Line 2: the whole trace (arguments included); line 3: every entry cut to [label, slot]
            // (an unconfigured entry keeps its "unconfigured ..." text in the slot position).
            std::vector<std::vector<std::string> > projected(trace.entries);
            for (size_t i = 0; i < projected.size(); ++i) if (projected[i].size() > 2) projected[i].resize(2);
            childReport(line + joinCalls(trace.entries) + "\n" + joinCalls(projected) + "\n");
            bundle->clearInstances();
        }, report))
        return;
    unsigned int after[3] = { 0, 0, 0 }, flags = 0;
    int hasParent = -1;
    char cachedText[32] = "", rootCachedText[32] = "";
    std::istringstream lines(report);
    std::string head, full, projected;
    if (!std::getline(lines, head) || !std::getline(lines, full) || !std::getline(lines, projected) ||
        std::sscanf(head.c_str(), "%x %x %x %x %d %31s %31s", &after[0], &after[1], &after[2], &flags, &hasParent, cachedText, rootCachedText) != 7)
    { check.integer("child report", 1, 0); return; }
    if (root == "self") check.integer("fixture state: root flag set and no parent (the record's root-is-self)", 1, (flags & 0x01000000u) && !hasParent ? 1 : 0);
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, out["child_calls"], retail)) return;
    check.text("ordered calls with arguments (instances, bundle position, node tangent speed)", joinCalls(retail), full);
    // Every call any retail fake object received (the record's "calls": label and slot, in order)
    // against every entry of our trace: a trapped bundle virtual or an unconfigured strict-double
    // call appears there as [label, "unconfigured ..."], which no record contains.
    std::vector<std::vector<std::string> > retailAll;
    if (!recordedCalls(check, out["calls"], retailAll)) return;
    for (size_t i = 0; i < retailAll.size(); ++i)
        if (retailAll[i].size() != 2) { check.integer("record calls are [label, slot]", 1, 0); return; }
    check.text("every fake-object call (label, slot) in order", joinCalls(retailAll), projected);
    if (checkSpeedAfter) for (int k = 0; k < 3; ++k) check.integer("own speed (+0x170) unchanged", word(out["speed_after"][k]), after[k]);
    if (newRootCase)
    {
        check.text("bundle cached root (+0x0C) after", labelOrNull(out["cached_root_after"]), cachedText);
        check.text("root's cached root (+0x0C) after", labelOrNull(out["root_cached_root_after"]), rootCachedText);
    }
}
#else
void runEffectSpeed(const Json&, CaseCheck& check) { check.pending("needs the EffectBundle fixture (BF2_RR_SEAMS)"); }
#endif


// ---- open2.globals: the console helpers through their seams (combat_area, bone_animation,
// input_console, squad_console). Engine globals are set for the call and restored; every object the
// helpers reach is a strict double or a real engine object; identities are compared by label.

struct ControlMapManagerDouble : StrictIControlMapManager
{
    io::IControlMap* active;
    ControlMapManagerDouble(RrTrace& trace, io::IControlMap* a) : StrictIControlMapManager(trace, "controlMapManager"), active(a) {}
    io::IControlMap* getActive() const override { rrTrace().add(rrLabel(), 0x34); return active; }                 // +0x34
};

struct InputDeviceDouble : StrictIAdvancedInputDevice
{
    InputDeviceDouble(RrTrace& trace) : StrictIAdvancedInputDevice(trace, "device") {}
    void setInvertAxis(io::InputDeviceAxes axis, bool invert) override                                          // +0x3C
    { rrTrace().add(rrLabel(), 0x3C, hex8(static_cast<unsigned int>(axis)), hex8(invert ? 1u : 0u)); }
    void setAxisScale(io::InputDeviceAxes axis, float scale) override                                           // +0x44
    { rrTrace().add(rrLabel(), 0x44, hex8(static_cast<unsigned int>(axis)), hex8(bitsOf(scale))); }
};

struct InputDeviceManagerDouble : StrictIInputDeviceManager
{
    io::IInputDevice* device;
    InputDeviceManagerDouble(RrTrace& trace, io::IInputDevice* d) : StrictIInputDeviceManager(trace, "inputDeviceManager"), device(d) {}
    io::IInputDevice* getInputDevice(io::InputDeviceFlags flags) const override                                  // +0x14
    { rrTrace().add(rrLabel(), 0x14, hex8(static_cast<unsigned int>(flags))); return device; }
};

struct SettingsDouble : TrapSettingsRepostitory
{
    bool answer;
    SettingsDouble() : answer(false) {}
    const bool& boolGet(const std::string& key, const bool& fallback) override                                  // +0x50
    {
        rrTrace().entries.push_back(std::vector<std::string>(1, "settings"));
        rrTrace().entries.back().push_back("0x50");
        rrTrace().entries.back().push_back(key);
        rrTrace().entries.back().push_back(fallback ? "1" : "0");
        return answer;
    }
    RrTrace& rrTrace() { return *trace; }
    RrTrace* trace;
};

// Returns true when the record was one of these helpers.
bool runGlobalsSeam(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const std::string& id = record["id"].text;
    if (idStarts(id, "CAM_acc_active/"))
    {
        if (!need(check, in, "manager", Json::Bool) || !need(check, in, "active_area", Json::Bool) || !needMember(check, out, "result", 'S')) return true;
        if (CombatAreaManager::getInstance()) { check.integer("no combat area manager before the case", 1, 0); return true; }
        CombatArea* const area = reinterpret_cast<CombatArea*>(g_identity + 28);    // identity only
        CombatAreaManager* manager = 0;
        if (in["manager"].boolean)
        {
            manager = new CombatAreaManager;                   // the first manager becomes the instance
            manager->m_activeArea = in["active_area"].boolean ? area : 0;
        }
        CombatArea* const result = retail_seam::activeCombatArea();
        delete manager;                                        // clears the instance again
        check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text,
                   !result ? "null" : result == area ? "the active area" : "another pointer");
        return true;
    }
    if (idStarts(id, "activeAnimation/"))
    {
        if (!need(check, in, "manager", Json::Bool) || !need(check, in, "animation", Json::Bool) ||
            !needMember(check, out, "getActiveAnimationManager", 'S') || !needMember(check, out, "getActiveAnimation", 'S'))
            return true;
        dice::anim::BoneAnimation* const animation = reinterpret_cast<dice::anim::BoneAnimation*>(g_identity + 29);   // identity only
        // A real AnimationManager; never destroyed here (its destructor unregisters from the file
        // change manager, which the check does not have). One instance serves every case.
        static dice::anim::AnimationManager& real = *new dice::anim::AnimationManager;
        real.setActiveAnimation(in["animation"].boolean ? animation : 0);
        dice::anim::AnimationManager* const saved = dice::anim::animationManager;
        dice::anim::animationManager = in["manager"].boolean ? &real : 0;
        dice::anim::AnimationManager* const gotManager = retail_seam::activeAnimationManager();
        dice::anim::BoneAnimation* const gotAnimation = retail_seam::activeAnimation();
        dice::anim::animationManager = saved;
        check.text("getActiveAnimationManager", out["getActiveAnimationManager"].kind == Json::Null ? "null" : out["getActiveAnimationManager"].text,
                   !gotManager ? "null" : gotManager == &real ? "manager" : "another pointer");
        check.text("getActiveAnimation", out["getActiveAnimation"].kind == Json::Null ? "null" : out["getActiveAnimation"].text,
                   !gotAnimation ? "null" : gotAnimation == animation ? "animation (+0x10)" : "another pointer");
        real.setActiveAnimation(0);
        return true;
    }
    if (id == "getActiveControlMap/manager")
    {
        if (!need(check, in, "manager", Json::Bool) || !in["manager"].boolean || !needMember(check, out, "result", 'S') ||
            !need(check, out, "calls", Json::Array))
            return true;
        RrTrace trace;
        io::IControlMap* const map = reinterpret_cast<io::IControlMap*>(g_identity + 30);   // identity only
        ControlMapManagerDouble manager(trace, map);
        IBase* const saved = io::controlMapManager;
        // Module.cpp reads the global through static_cast<void*>: store the interface address.
        io::controlMapManager = reinterpret_cast<IBase*>(static_cast<void*>(static_cast<io::IControlMapManager*>(&manager)));
        io::IControlMap* const result = retail_seam::activeControlMap();
        io::controlMapManager = saved;
        check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text,
                   !result ? "null" : result == map ? "controlMap" : "another pointer");
        compareCalls(check, out["calls"], trace.entries);
        return true;
    }
    if (idStarts(id, "inputDevice/"))
    {
        if (!need(check, in, "manager", Json::Bool) || !need(check, in, "device", Json::Bool) || !need(check, in, "flags", Json::Number) ||
            !need(check, in, "axis", Json::Number) || !need(check, in, "invert_native_bool", Json::Bool) || !need(check, in, "scale", Json::String) ||
            !needMember(check, out, "getInputDevice", 'S') || !need(check, out, "setInvertAxis", Json::Number) ||
            !need(check, out, "setAxisScale", Json::Number) || !need(check, out, "calls", Json::Array))
            return true;
        RrTrace trace;
        InputDeviceDouble device(trace);
        InputDeviceManagerDouble manager(trace, in["device"].boolean ? static_cast<io::IInputDevice*>(&device) : 0);
        IBase* const saved = io::inputDeviceManager;
        io::inputDeviceManager = in["manager"].boolean
            ? reinterpret_cast<IBase*>(static_cast<void*>(static_cast<io::IInputDeviceManager*>(&manager))) : 0;
        const io::InputDeviceFlags flags = static_cast<io::InputDeviceFlags>(in["flags"].number);
        const io::InputDeviceAxes axis = static_cast<io::InputDeviceAxes>(in["axis"].number);
        io::IInputDevice* const got = retail_seam::inputDevice(flags);
        const bool inverted = retail_seam::inputDeviceSetInvertAxis(flags, axis, in["invert_native_bool"].boolean);
        const bool scaled = retail_seam::inputDeviceSetAxisScale(flags, axis, floatBits(word(in["scale"])));
        io::inputDeviceManager = saved;
        check.text("getInputDevice", out["getInputDevice"].kind == Json::Null ? "null" : out["getInputDevice"].text,
                   !got ? "null" : got == static_cast<io::IInputDevice*>(&device) ? "device" : "another pointer");
        check.integer("setInvertAxis", out["setInvertAxis"].number, inverted ? 1 : 0);
        check.integer("setAxisScale", out["setAxisScale"].number, scaled ? 1 : 0);
        compareCalls(check, out["calls"], trace.entries);
        return true;
    }
    if (idStarts(id, "getServerSquadManager/"))
    {
        if (!need(check, in, "setting_byte", Json::Number) || !needMember(check, out, "result", 'S') || !need(check, out, "setting_queries", Json::Array))
            return true;
        const long long byte = static_cast<long long>(in["setting_byte"].number);
        if (byte != 0 && byte != 1) { check.integer("canonical bool (the others are ineligible)", 1, 0); return true; }
        RrTrace trace;
        SettingsDouble settingsDouble;
        settingsDouble.trace = &trace;
        settingsDouble.answer = byte != 0;
        settingsDouble.rrArm(&trace, "settings");
        IBase* const squad = reinterpret_cast<IBase*>(g_identity + 31);   // identity only
        SettingsRepostitory* const savedSettings = settings;
        IBase* const savedSquad = squadManager;
        settings = &settingsDouble;
        squadManager = squad;
        SquadManager* const result = retail_seam::serverSquadManager();
        settings = savedSettings;
        squadManager = savedSquad;
        settingsDouble.rrArm(0, 0);
        // The squad manager as the helper types it (pointer conversions only; nothing is read).
        SquadManager* const typed = static_cast<SquadManager*>(static_cast<ISquadManager*>(squad));
        check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text,
                   !result ? "null" : result == typed ? "squadManager" : "another pointer");
        std::vector<std::vector<std::string> > expected;
        for (size_t i = 0; i < out["setting_queries"].items.size(); ++i)
        {
            const Json& q = out["setting_queries"][i];
            if (!needShape(check, q, "setting query", "sn")) return true;
            std::vector<std::string> entry(1, "settings");
            entry.push_back("0x50");
            entry.push_back(q[0].text);
            entry.push_back(q[1].number ? "1" : "0");
            expected.push_back(entry);
        }
        check.text("settings queries (slot, key, default)", joinCalls(expected), joinCalls(trace.entries));
        // string_frees: the x86 COW string's allocator count, not expressible natively.
        return true;
    }
    return false;
}


// ---- open1.effectBundle: EffectBundle::getWorkOnMaterials(), ELF 0x081FB9E0 ------------------------
// The fixture's bundle (child): the function returns the template's material vector, which retail
// addresses as template + 0x318 (this tree's EffectBundleTemplate::m_vec318, per its header).
void runEffectBundleMaterials(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!in.has("field_0x14") || !need(check, out, "result_minus_field_0x14", Json::String) || !need(check, out, "written", Json::Array)) return;
    if (in["field_0x14"].kind == Json::Null)
    {
        check.pending("a null template: retail returns 0 + 0x318; the C++ member reference through a null template is undefined");
        return;
    }
    if (in["field_0x14"].kind != Json::String || in["field_0x14"].text != "pointer") { check.integer("field_0x14 shape", 1, 0); return; }
    if (out["result_minus_field_0x14"].text != "0x318" || !out["written"].items.empty()) { check.integer("record: +0x318, nothing written", 1, 0); return; }
    std::string report;
    if (!childText(check, [=]() {
            EffectBundleTemplate* objectTemplate = new EffectBundleTemplate;
            retail_seam::EffectBundleFixture* fixture = new retail_seam::EffectBundleFixture(objectTemplate);
            // Retail wrote nothing: every byte of the receiver (the whole bundle object), of the
            // template object and of the vector's elements is snapshotted and compared after the call.
            // A non-empty vector makes the element bytes observable.
            objectTemplate->m_vec318.push_back(0x11223344u);
            objectTemplate->m_vec318.push_back(0x55667788u);
            EffectBundle* const bundle = fixture->get();
            const unsigned char* const bundleBytes = reinterpret_cast<const unsigned char*>(bundle);
            const unsigned char* const templateBytes = reinterpret_cast<const unsigned char*>(objectTemplate);
            const std::vector<unsigned char> bundleBefore(bundleBytes, bundleBytes + sizeof(EffectBundle));
            const std::vector<unsigned char> templateBefore(templateBytes, templateBytes + sizeof(EffectBundleTemplate));
            const std::vector<unsigned int> elementsBefore(objectTemplate->m_vec318);
            const std::vector<unsigned int>& result = bundle->getWorkOnMaterials();
            const bool bundleSame = std::memcmp(&bundleBefore[0], bundleBytes, bundleBefore.size()) == 0;
            const bool templateSame = std::memcmp(&templateBefore[0], templateBytes, templateBefore.size()) == 0;
            const bool elementsSame = objectTemplate->m_vec318 == elementsBefore;
            char line[64];
            std::snprintf(line, sizeof line, "%d %d %d %d\n", &result == &objectTemplate->m_vec318 ? 1 : 0, bundleSame ? 1 : 0,
                          templateSame ? 1 : 0, elementsSame ? 1 : 0);
            childReport(line);
        }, report))
        return;
    int same = -1, bundleSame = -1, templateSame = -1, elementsSame = -1;
    if (std::sscanf(report.c_str(), "%d %d %d %d", &same, &bundleSame, &templateSame, &elementsSame) != 4) { check.integer("child report", 1, 0); return; }
    check.integer("returns the template's material vector (retail template + 0x318)", 1, same);
    check.integer("receiver (bundle object bytes) unchanged: retail wrote nothing", 1, bundleSame);
    check.integer("template object bytes unchanged: retail wrote nothing", 1, templateSame);
    check.integer("material vector elements unchanged: retail wrote nothing", 1, elementsSame);
#else
    check.pending("needs the EffectBundle fixture (BF2_RR_SEAMS)");
#endif
}


// ---- arith.gravityModifier: ParticleTemplate::setGravityModifier, ELF 0x0820B750 -------------------
// The real ParticleTemplate (child per case: getNormal's cache is a function static); the global
// Rand (ELF 0x08ABBCB0) is seeded from the record; log answers from the record.
void runGravityModifier(const Json& record, CaseCheck& check)
{
#if defined(_WIN32) || !BF2_RR_SEAMS
    check.pending("needs the log recorder and a child process (POSIX)");
    return;
#endif
    if (!needInOut(check, record)) return;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, in, "rand_state", Json::String) || !need(check, in, "distribution", Json::Number) || !need(check, in, "value", Json::String) ||
        !need(check, in, "variation", Json::String) || !need(check, in, "relative", Json::Number) || !need(check, out, "sampled_0x98", Json::String) ||
        !needFloats(check, out, "field_0xf0", 3) || !need(check, out, "relative_byte_0xfc", Json::Number) ||
        !need(check, out, "rand_state_after", Json::String) || !need(check, out, "log", Json::Array))
        return;
    std::vector<unsigned long long> outputs;
    std::vector<std::vector<std::string> > retailLog;
    for (size_t k = 0; k < out["log"].items.size(); ++k)
    {
        if (!needAll(check, out["log"][k], "log call", 's', 2)) return;
        outputs.push_back(std::strtoull(out["log"][k][1].text.c_str(), 0, 16));
        retailLog.push_back(std::vector<std::string>(1, "log"));
        retailLog.back().push_back(out["log"][k][0].text);
    }
    const unsigned int seed = word(in["rand_state"]);
    const int distribution = static_cast<int>(in["distribution"].number);
    const float value = floatBits(word(in["value"])), variation = floatBits(word(in["variation"]));
    const bool relative = in["relative"].number != 0;
    std::string report;
    if (!childText(check, [=]() {
            RrTrace trace;
            LogAnswers answers = { &trace, outputs, 0 };
            ParticleTemplate* t = new ParticleTemplate;
            Rand.m_seed = seed;
            g_rrLog = &answers;
            ::g_rrLogHook = recordedLog;
            t->setGravityModifier(static_cast<ContRandDist>(distribution), value, variation, relative);
            ::g_rrLogHook = 0;
            g_rrLog = 0;
            char line[128];
            std::snprintf(line, sizeof line, "%08x %08x %08x %08x %d %08x\n", bitsOf(t->m_sampledValue),
                          static_cast<unsigned int>(t->m_gravityModifier.distribution), bitsOf(t->m_gravityModifier.value),
                          bitsOf(t->m_gravityModifier.variation), t->m_gravityModifier.relative ? 1 : 0, Rand.m_seed);
            childReport(line + joinCalls(trace.entries) + "\n");
        }, report))
        return;
    unsigned int sampled = 0, dist = 0, v = 0, w = 0, after = 0;
    int rel = -1;
    const size_t newline = report.find('\n');
    if (newline == std::string::npos || std::sscanf(report.c_str(), "%x %x %x %x %d %x", &sampled, &dist, &v, &w, &rel, &after) != 6)
    { check.integer("child report", 1, 0); return; }
    check.integer("sampled value (+0x98)", word(out["sampled_0x98"]), sampled);
    check.integer("distribution (+0xF0)", word(out["field_0xf0"][0]), dist);
    check.integer("value (+0xF4)", word(out["field_0xf0"][1]), v);
    check.integer("variation (+0xF8)", word(out["field_0xf0"][2]), w);
    check.integer("relative (+0xFC)", out["relative_byte_0xfc"].number, rel);
    check.integer("Rand state after", word(out["rand_state_after"]), after);
    check.text("log inputs (binary64 bits, in order)", joinCalls(retailLog), report.substr(newline + 1, report.size() - newline - 2));
}

// ---- Sampler replays through the fixtures (Code/Tests/retail_seams: sampler_fixture,
// deviation_table, ricochet_random, penetrate_random). Every case runs in a child: Random::getNormal's
// second-deviate cache is a function static that must start empty, and the fixtures install globals.
// log / logf are answered from the record (their inputs are traced and compared); a call beyond the
// recorded ones fails, except where noted (the Particle constructor keeps drawing after its TTL block).

bool needKeys(CaseCheck& check, const Json& object, const char* const* keys)
{
    for (; *keys; ++keys)
        if (!object.has(*keys)) { check.text("record field present", *keys, "missing"); return false; }
    return true;
}

bool needArith(const Json& record, CaseCheck& check, const char* const* inKeys, const char* const* outKeys)
{
    return needInOut(check, record) && needKeys(check, record["in"], inKeys) && needKeys(check, record["out"], outKeys);
}

#if BF2_RR_SEAMS && !defined(_WIN32)

// log answers: the record's [input, output] pairs; after them either fail (strict) or forward to the
// platform log (passThrough, counted).
struct ArithLog
{
    std::vector<unsigned long long> outputs;
    size_t next;
    bool passThrough;
    int extra;
    std::vector<std::string> inputs;
};
ArithLog* g_arithLog = 0;
double arithLog(double x)
{
    ArithLog& a = *g_arithLog;
    unsigned long long bits;
    std::memcpy(&bits, &x, 8);
    if (a.next >= a.outputs.size())
    {
        if (a.passThrough)
        {
            ++a.extra;
            ::g_rrLogHook = 0;
            const double r = std::log(x);
            ::g_rrLogHook = arithLog;
            return r;
        }
        a.inputs.push_back("unrecorded:" + hex16(bits));
        return std::nan("");
    }
    a.inputs.push_back(hex16(bits));
    double out;
    std::memcpy(&out, &a.outputs[a.next++], 8);
    return out;
}
struct ArithLogf { std::vector<unsigned int> outputs; size_t next; std::vector<std::string> inputs; };
ArithLogf* g_arithLogf = 0;
float arithLogf(float x)
{
    ArithLogf& a = *g_arithLogf;
    if (a.next >= a.outputs.size()) { a.inputs.push_back("unrecorded:" + hex8(bitsOf(x))); return std::nanf(""); }
    a.inputs.push_back(hex8(bitsOf(x)));
    return floatBits(a.outputs[a.next++]);
}

// The record's log / logf lists: answers for the hooks and the expected input text.
bool logLists(CaseCheck& check, const Json& list, std::vector<unsigned long long>& outputs, std::string& expected)
{
    if (list.kind != Json::Array) { check.integer("log list is an array", 1, 0); return false; }
    for (size_t k = 0; k < list.items.size(); ++k)
    {
        if (!needAll(check, list[k], "log call", 's', 2)) return false;
        outputs.push_back(std::strtoull(list[k][1].text.c_str(), 0, 16));
        expected += (k ? " " : "") + list[k][0].text;
    }
    return true;
}
std::string joinWords(const std::vector<std::string>& words)
{
    std::string out;
    for (size_t i = 0; i < words.size(); ++i) out += (i ? " " : "") + words[i];
    return out;
}

struct HookScope
{
    ArithLog log;
    ArithLogf logf;
    HookScope(const std::vector<unsigned long long>& logOut, const std::vector<unsigned long long>& logfOut, bool passThrough)
    {
        log.outputs = logOut; log.next = 0; log.passThrough = passThrough; log.extra = 0;
        logf.next = 0;
        for (size_t i = 0; i < logfOut.size(); ++i) logf.outputs.push_back(static_cast<unsigned int>(logfOut[i]));
    }
    void arm() { g_arithLog = &log; g_arithLogf = &logf; ::g_rrLogHook = arithLog; ::g_rrLogfHook = arithLogf; }
    void disarm() { ::g_rrLogHook = 0; ::g_rrLogfHook = 0; g_arithLog = 0; g_arithLogf = 0; }
};

// getNormal's second-deviate cache (retail_seam normal_random: valid byte and cached float).
std::string cacheText()
{
    bool valid = false;
    float value = 0;
    retail_seam::normalRandomCache(valid, value);
    char text[24];
    std::snprintf(text, sizeof text, "%d %08x", valid ? 1 : 0, bitsOf(value));
    return text;
}
void compareCache(CaseCheck& check, const Json& out, const std::string& ours, const char* when)
{
    char expected[24];
    std::snprintf(expected, sizeof expected, "%d %s", static_cast<int>(out["cache_flag_after"].number), out["cached_after"].text.c_str());
    check.text((std::string("getNormal cache (valid byte, cached float) ") + when).c_str(), expected, ours);
}

// The x87 80-bit value as the record writes it (10 bytes, sign/exponent first).
std::string ext80Hex(const bf2x87::Real& value)
{
#if defined(BF2X87_NATIVE_EXTENDED) || (defined(LDBL_MANT_DIG) && LDBL_MANT_DIG == 64)
    long double v = static_cast<long double>(value);
    unsigned char bytes[sizeof(long double)] = {};
    std::memcpy(bytes, &v, 10);
    std::string out;
    char two[4];
    for (int i = 9; i >= 0; --i) { std::snprintf(two, sizeof two, "%02x", bytes[i]); out += two; }
    return out;
#else
    (void)value;
    return "no-native-extended";
#endif
}

RandomDistribution distributionOf(long long dist, unsigned int value, unsigned int variation, long long relative)
{
    RandomDistribution d;
    d.distribution = static_cast<ContRandDist>(dist);
    d.value = floatBits(value);
    d.variation = floatBits(variation);
    d.relative = relative != 0;
    return d;
}

// Child report: "key value" lines; values without spaces except the last field of a line.
std::map<std::string, std::string> reportMap(const std::string& report)
{
    std::map<std::string, std::string> out;
    std::istringstream lines(report);
    std::string line;
    while (std::getline(lines, line))
    {
        const size_t space = line.find(' ');
        out[line.substr(0, space)] = space == std::string::npos ? "" : line.substr(space + 1);
    }
    return out;
}
std::string line2(const char* key, const std::string& value) { return std::string(key) + " " + value + "\n"; }

// A child with Debug type 6 (error) turned off, as the records were made (the emulator's Debug stub
// had type 6 off; with it on, retail's error Debug aborts, as this tree's does): the negative-TTL
// warning then returns and the constructor goes on to store 0.5f.
bool childTextDebug(CaseCheck& check, const std::function<void()>& body, std::string& report, int& debugs)
{
    int signal = 0;
    bool faulted = false;
    std::vector<DebugSeen> seen;
    const bool ran = runChild(body, false, signal, seen, &report, true, &faulted);
    debugs = static_cast<int>(seen.size());
    if (!ran || faulted || signal)
    {
        check.integer("child ran to completion and reported", 1, 0);
        if (g_verbose) std::printf("      child: ran %d faulted %d signal %d report %s\n", ran ? 1 : 0, faulted ? 1 : 0, signal, report.c_str());
        return false;
    }
    return true;
}

#endif

// ---- arith.fireStartDelay: FireComp::getFireStartDelayInTicks (ELF 0x08265190), FireDelayFixture ------
void runFireStartDelay(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "owner_0x1c4", "distribution", "value", "variation", "relative", 0 };
    static const char* const out[] = { "ticks", "state_after", "log", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    std::vector<unsigned long long> logOut;
    std::string logExpected;
    if (!logLists(check, o["log"], logOut, logExpected)) return;
    const int seed = static_cast<int>(word(i["owner_0x1c4"]));
    const RandomDistribution d = distributionOf(static_cast<long long>(i["distribution"].number), word(i["value"]),
                                                word(i["variation"]), static_cast<long long>(i["relative"].number));
    std::string report;
    if (!childText(check, [=]() {
            // Destroyed again now (the fixture keeps the animation-template and event
            // managers alive through the template's destruction); the report follows the teardown,
            // so a teardown fault fails the case.
            std::string text;
            {
                retail_seam::FireDelayFixture fixture(seed, d);
                HookScope hooks(logOut, std::vector<unsigned long long>(), false);
                hooks.arm();
                const int ticks = fixture.get()->getFireStartDelayInTicks();
                hooks.disarm();
                char number[64];
                std::snprintf(number, sizeof number, "%d", ticks);
                text = line2("ticks", number) + line2("state", hex8(fixture.randomState())) + line2("log", joinWords(hooks.log.inputs));
            }
            childReport(text);
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("ticks", static_cast<long long>(o["ticks"].number), std::strtoll(r["ticks"].c_str(), 0, 10));
    check.text("generator state after (this +0x88)", o["state_after"].text, r["state"]);
    check.text("log inputs (binary64 bits, in order)", logExpected, r["log"]);
#else
    check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.timeToLive: GenericProjectile::getTimeToLive (ELF 0x082843F0), ProjectileLifetimeFixture ----
void runTimeToLive(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "rand_state", "distribution", "value", "variation", "relative", "launch_time_0x190", "world_time", 0 };
    static const char* const out[] = { "st0", "rand_state_after", "cache_flag_after", "cached_after", "log", "logf", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    std::vector<unsigned long long> logOut, logfOut;
    std::string logExpected, logfExpected;
    if (!logLists(check, o["log"], logOut, logExpected) || !logLists(check, o["logf"], logfOut, logfExpected)) return;
    if (!need(check, o, "st0", Json::String)) return;
    const unsigned int seed = word(i["rand_state"]);
    const float launch = floatBits(word(i["launch_time_0x190"]));
    double world;
    {
        const unsigned long long bits = std::strtoull(i["world_time"].text.c_str(), 0, 16);
        std::memcpy(&world, &bits, 8);
    }
    const RandomDistribution d = distributionOf(static_cast<long long>(i["distribution"].number), word(i["value"]),
                                                word(i["variation"]), static_cast<long long>(i["relative"].number));
    std::string report;
    if (!childText(check, [=]() {
            retail_seam::ProjectileLifetimeFixture fixture(launch, d);
            Rand.m_seed = seed;
            WorldPref::resetWorldTime(world);
            retail_seam::setNormalRandomCache(false, floatBits(0xA5A5A5A5u));   // the record's preset
            HookScope hooks(logOut, logfOut, false);
            hooks.arm();
            const float ttl = fixture.get()->getTimeToLive();
            hooks.disarm();
            childReport(line2("ttl", hex8(bitsOf(ttl))) + line2("rand", hex8(Rand.m_seed)) + line2("log", joinWords(hooks.log.inputs)) +
                        line2("logf", joinWords(hooks.logf.inputs)) + line2("cache", cacheText()));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    // Retail returns st(0): the extended difference of the binary32 store and the binary32 world time.
    check.integer("returned time to live (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(o["st0"].text)),
                  std::strtoul(r["ttl"].c_str(), 0, 16));
    check.text("global Rand state after", o["rand_state_after"].text, r["rand"]);
    check.text("log inputs (binary64 bits, in order)", logExpected, r["log"]);
    check.text("logf inputs (binary32 bits, in order)", logfExpected, r["logf"]);
    compareCache(check, o, r["cache"], "after the call");
#else
    check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.recoil: SoldierBasedRecoilComp::calcRecoil (ELF 0x0827CCD0) through retail_seam::calculateRecoil.
// The component is a subclass of the real one whose four virtuals the ELF calls on `this` (+0xAC
// getRandomRecoilForceUp, +0xB0 getRandomRecoilForceLeftRight, +0xB4 getHasRandomRecoilForce, +0xB8
// getRecoilForceModifier) answer the record and trace; dice::hfe::game is a strict IGame double
// answering +0x6C getCurrentInputIndex.
#if BF2_RR_SEAMS && !defined(_WIN32)
struct RecoilDouble : SoldierBasedRecoilComp
{
    RrTrace* trace;
    bool active;
    RandomDistribution up, side;
    float modifier;
    explicit RecoilDouble(SoldierBasedRecoilCompTemplate* t) : SoldierBasedRecoilComp(t), trace(0), active(false), modifier(0) {}
    const RandomDistribution& getRandomRecoilForceUp() const override { trace->add("recoil", 0xAC); return up; }
    const RandomDistribution& getRandomRecoilForceLeftRight() const override { trace->add("recoil", 0xB0); return side; }
    bool getHasRandomRecoilForce() const override { trace->add("recoil", 0xB4); return active; }
    float getRecoilForceModifier() const override { trace->add("recoil", 0xB8); return modifier; }
};
struct TimerDouble : StrictIGame
{
    int tick;
    TimerDouble(RrTrace& trace, int t) : StrictIGame(trace, "timer"), tick(t) {}
    int getCurrentInputIndex() override { rrTrace().add(rrLabel(), 0x6C); return tick; }
};
#endif

void runRecoil(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tick", "active", "first", "second", "multiplier_0xb8", 0 };
    static const char* const out[] = { "field_0x90", "field_0x94", "calls", "cache_flag_after", "cached_after", "log", "logf", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    if (!needShape(check, i["first"], "first distribution", "nssn") || !needShape(check, i["second"], "second distribution", "nssn")) return;
    std::vector<unsigned long long> logOut, logfOut;
    std::string logExpected, logfExpected;
    if (!logLists(check, o["log"], logOut, logExpected) || !logLists(check, o["logf"], logfOut, logfExpected)) return;
    std::vector<std::vector<std::string> > retailCalls;
    if (!recordedCalls(check, o["calls"], retailCalls)) return;
    const Json& a = i["first"];
    const Json& b = i["second"];
    const RandomDistribution up = distributionOf(static_cast<long long>(a[0].number), word(a[1]), word(a[2]), static_cast<long long>(a[3].number));
    const RandomDistribution side = distributionOf(static_cast<long long>(b[0].number), word(b[1]), word(b[2]), static_cast<long long>(b[3].number));
    const int tick = static_cast<int>(word(i["tick"]));
    const bool active = i["active"].number != 0;
    const float modifier = floatBits(word(i["multiplier_0xb8"]));
    std::string report;
    if (!childText(check, [=]() {
            RrTrace trace;
            SoldierBasedRecoilCompTemplate* t = new SoldierBasedRecoilCompTemplate;
            RecoilDouble* c = new RecoilDouble(t);
            c->trace = &trace; c->active = active; c->up = up; c->side = side; c->modifier = modifier;
            TimerDouble timer(trace, tick);
            float pitch0 = 0, yaw0 = 0, pitch = 0, yaw = 0;
            retail_seam::recoilSamples(*c, pitch0, yaw0);
            retail_seam::setNormalRandomCache(false, floatBits(0xA5A5A5A5u));   // the record's preset
            HookScope hooks(logOut, logfOut, false);
            hooks.arm();
            retail_seam::calculateRecoil(*c, &timer, false);
            hooks.disarm();
            retail_seam::recoilSamples(*c, pitch, yaw);
            childReport(line2("p0", hex8(bitsOf(pitch0))) + line2("y0", hex8(bitsOf(yaw0))) + line2("p", hex8(bitsOf(pitch))) +
                        line2("y", hex8(bitsOf(yaw))) + line2("log", joinWords(hooks.log.inputs)) +
                        line2("logf", joinWords(hooks.logf.inputs)) + line2("calls", joinCalls(trace.entries)) +
                        line2("cache", cacheText()));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    if (o["field_0x90"].text == "a5a5a5a5" && o["field_0x94"].text == "a5a5a5a5")
    {
        // Retail wrote neither field (its preset stayed): ours must leave its values unchanged too.
        check.text("pitch recoil (+0x90) unchanged", r["p0"], r["p"]);
        check.text("yaw recoil (+0x94) unchanged", r["y0"], r["y"]);
    }
    else
    {
        check.text("pitch recoil (+0x90, binary32)", o["field_0x90"].text, r["p"]);
        check.text("yaw recoil (+0x94, binary32)", o["field_0x94"].text, r["y"]);
    }
    check.text("ordered virtual calls (component +0xAC/+0xB0/+0xB4/+0xB8, game +0x6C)", joinCalls(retailCalls), r["calls"]);
    check.text("log inputs (binary64 bits, in order)", logExpected, r["log"]);
    check.text("logf inputs (binary32 bits, in order)", logfExpected, r["logf"]);
    compareCache(check, o, r["cache"], "after the call");
#else
    check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.deviationTable: the DeviationComp constructor through retail_seam::makeDeviation ---------
void runDeviationTable(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "initialised_byte", "cache_flag", "cached", "template", 0 };
    static const char* const out[] = { "object_words", "table", "initialised_after", "cache_flag_after", "cached_after", "log", 0 };
    if (!needArith(record, check, in, out)) return;
    const Json& i = record["in"];
    const Json& o = record["out"];
    if (!needAll(check, o["object_words"], "object words", 's', 12) || o["table"].text.size() != 8192) { check.integer("record shape", 1, 0); return; }
#if BF2_RR_SEAMS && !defined(_WIN32)
    std::vector<unsigned long long> logOut;
    std::string logExpected;
    if (!logLists(check, o["log"], logOut, logExpected)) return;
    const bool initialised = i["initialised_byte"].number != 0;
    const bool cacheValid = i["cache_flag"].number != 0;
    const unsigned int cachePreset = word(i["cached"]);
    std::string report;
    if (!childText(check, [=]() {
            retail_seam::setDeviationTableInitialized(initialised);
            retail_seam::setNormalRandomCache(cacheValid, floatBits(cachePreset));
            const std::vector<float> before(retail_seam::deviationNormalTable(), retail_seam::deviationNormalTable() + 1024);
            DeviationCompTemplate* t = new SoldierDeviationCompTemplate;   // any concrete template: the constructor only stores it
            HookScope hooks(logOut, std::vector<unsigned long long>(), false);
            hooks.arm();
            DeviationComp* d = retail_seam::makeDeviation(t);
            hooks.disarm();
            const float* table = retail_seam::deviationNormalTable();
            std::string tableHex;
            for (int k = 0; k < 1024; ++k)
            {
                unsigned int w = bitsOf(table[k]);
                char bytes[12];
                std::snprintf(bytes, sizeof bytes, "%02x%02x%02x%02x", w & 0xFF, (w >> 8) & 0xFF, (w >> 16) & 0xFF, w >> 24);
                tableHex += bytes;
            }
            const bool unchanged = std::memcmp(&before[0], table, 4096) == 0;
            const std::string cache = cacheText();
            float fields[4] = { 0, 0, 0, 0 };
            DeviationCompTemplate* storedTemplate = 0;
            retail_seam::deviationFields(d, fields, storedTemplate);
            std::string fieldText;
            for (int k = 0; k < 4; ++k) fieldText += (k ? " " : "") + hex8(bitsOf(fields[k]));
            // The done byte after the call, through its effect: a second constructor must draw nothing.
            HookScope none(std::vector<unsigned long long>(), std::vector<unsigned long long>(), false);
            none.arm();
            DeviationComp* second = retail_seam::makeDeviation(t);
            none.disarm();
            childReport(line2("state", hex8(retail_seam::deviationRandomState(d))) + line2("table", tableHex) +
                        line2("unchanged", unchanged ? "1" : "0") + line2("second_log", joinWords(none.log.inputs)) +
                        line2("second_state", hex8(retail_seam::deviationRandomState(second))) + line2("log", joinWords(hooks.log.inputs)) +
                        line2("cache", cache) + line2("fields", fieldText) + line2("template", storedTemplate == t ? "same" : "other"));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("generator state after (+0x24)", o["object_words"][9].text, r["state"]);
    if (initialised) check.integer("table untouched (retail: preset words stayed)", 1, r["unchanged"] == "1" ? 1 : 0);
    else check.text("g_syncedRandomMap (1024 binary32, little endian)", o["table"].text, r["table"]);
    check.text("log inputs (binary64 bits, in order)", logExpected, r["log"]);
    // initialised_after = 1: a later constructor finds the table built (no draw, default seed kept).
    check.integer("done byte set after (record)", 1, static_cast<long long>(o["initialised_after"].number));
    check.text("a second constructor draws nothing (done byte set)", "", r["second_log"]);
    check.text("a second constructor keeps the default seed (+0x24)", "759dc150", r["second_state"]);
    compareCache(check, o, r["cache"], "after the constructor");
    check.text("+0x14..+0x20 (binary32)", o["object_words"][5].text + " " + o["object_words"][6].text + " " + o["object_words"][7].text + " " +
               o["object_words"][8].text, r["fields"]);
    check.text("+0x28 the constructor's template argument", "same", r["template"]);
#else
    check.pending("needs the deviation_table seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.particleTtl: the Particle constructor's TTL block through ParticleLifetimeFixture --------
void runParticleTtl(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "rand_state", "distribution", "value", "variation", "relative", 0 };
    static const char* const out[] = { "field_0x13c", "negative_branch", "debug_messages", "rand_state_after", "cache_flag_after",
                                       "cached_after", "log", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    std::vector<unsigned long long> logOut;
    std::string logExpected;
    if (!logLists(check, o["log"], logOut, logExpected)) return;
    const unsigned int seed = word(i["rand_state"]);
    const RandomDistribution d = distributionOf(static_cast<long long>(i["distribution"].number), word(i["value"]),
                                                word(i["variation"]), static_cast<long long>(i["relative"].number));
    const size_t recorded = logOut.size();
    std::string report;
    int debugs = -1;
    if (!childTextDebug(check, [=]() {
            Rand.m_seed = seed;
            // The constructor keeps drawing after its TTL block: further log calls are answered by the
            // platform log and counted, not compared.
            retail_seam::setNormalRandomCache(false, floatBits(0xA5A5A5A5u));   // the record's preset
            HookScope hooks(logOut, std::vector<unsigned long long>(), true);
            hooks.arm();
            retail_seam::ParticleLifetimeFixture fixture(d);
            hooks.disarm();
            char extra[16];
            std::snprintf(extra, sizeof extra, "%d", hooks.log.extra);
            childReport(line2("ttl", hex8(bitsOf(fixture.lifetime()))) + line2("log", joinWords(hooks.log.inputs)) +
                        line2("cache", cacheText()) + line2("extra", extra));
        }, report, debugs))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("time to live (+0x13C, binary32)", o["field_0x13c"].text, r["ttl"]);
    // The TTL block's log calls come first; later ones belong to other distributions (pass-through).
    std::string ours = r["log"];
    std::string prefix;
    {
        std::istringstream words(ours);
        std::string w;
        for (size_t k = 0; k < recorded && words >> w; ++k) prefix += (k ? " " : "") + w;
    }
    check.text("TTL block log inputs (binary64 bits, in order)", logExpected, prefix);
    // The cache after the whole constructor equals the TTL block's when no later distribution draws
    // a normal (every later log call would be one); otherwise it is not comparable.
    if (r["extra"] == "0") compareCache(check, o, r["cache"], "after the constructor (no later normal draw)");
    // negative_branch / debug_messages: with type 6 off the warning is not emitted, so its count is not
    // observable here; the branch shows in +0x13C (0.5f, compared above).
    (void)debugs;
#else
    check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.ricochetRandom / arith.penetrateRandom: the inline generators ------------------------------
// Direct: the seam's step function (two steps: the record's steps 1-2, then 3-4 from step 2) and its
// deviation function (binary32; retail keeps the derived value extended, compared rounded to binary32).
// Full: the production ricochet() / penetrate() with WorldPref::mTickCount = the record's tick, reading
// the state global after (= step 4): covers tick % 0x3FF and the store, for every case.
#if BF2_RR_SEAMS && !defined(_WIN32)
enum GeneratorKind { GeneratorRicochet, GeneratorPenetrate };

std::string runGeneratorFull(GeneratorKind kind, unsigned int tick)
{
    System* local = 0;
    if (!g_system) { local = new System; g_system = local; }
    RandomDistribution lifetime;
    retail_seam::ProjectileLifetimeFixture fixture(0.0f, lifetime);
    WorldPref::mTickCount = tick;
    Vec3 offset = { 0, 0, 0 }, incoming = { 1, -1, 0 }, normal = { 0, 1, 0 }, outPosition = { 0, 0, 0 };
    float lastTime = 0, damage = 0;
    if (kind == GeneratorRicochet)
    {
        retail_seam::setRicochetRandomState(static_cast<int>(0xA5A5A5A5u));
        DefaultRicochetCompTemplate* t = new DefaultRicochetCompTemplate;
        DefaultRicochetComp* c = retail_seam::makeRicochet(t, fixture.get());
        // baseProjectileDamage 0 passes the energy gate (0 * 0.1 > damage is false), so the draw runs.
        c->ricochet(offset, incoming, normal, 1.0f, 0.0f, 1.0f, lastTime, outPosition, damage);
        return hex8(static_cast<unsigned int>(retail_seam::ricochetRandomState()));
    }
    retail_seam::setPenetrateRandomState(static_cast<int>(0xA5A5A5A5u));
    Material* m = fixture.materials()->getMaterialPtr(0u);
    m->setOverrideNeverPenetrate(true);   // skip the solid/water gates
    m->setHasWaterPhysics(true);          // a null target is accepted only on water
    m->setDamageLoss(0.0f);
    m->setPenetrationDeviation(0.3f);
    DefaultPenetrateCompTemplate* t = new DefaultPenetrateCompTemplate;
    DefaultPenetrateComp* c = retail_seam::makePenetrate(t, fixture.get());
    c->penetrate(0, offset, 0, 0, 1.0f, 0.0f, 1.0f, lastTime, outPosition, damage);
    return hex8(static_cast<unsigned int>(retail_seam::penetrateRandomState()));
}

void runGenerator(const Json& record, CaseCheck& check, GeneratorKind kind)
{
    const Json& i = record["in"];
    const Json& o = record["out"];
    if (!needAll(check, o["steps"], "steps", 's', 4) || !needAll(check, o["draw_floats"], "draw floats", 's', 2) ||
        !need(check, o, "derived_first_st0", Json::String))
        return;
    const unsigned int tick = word(i["tick"]);
    const unsigned int seed = word(o["seed"]);
    if (seed != tick % 0x3FFu) { check.integer("record: seed = tick % 0x3FF", 1, 0); return; }
    // All four reductions and both draw floats (the seam's draw helper, which does not touch the stream).
    unsigned int steps[4] = { 0, 0, 0, 0 };
    float raw[2] = { 0, 0 };
    if (kind == GeneratorRicochet) retail_seam::ricochetRandomDraws(static_cast<int>(seed), steps, raw);
    else retail_seam::penetrateRandomDraws(static_cast<int>(seed), steps, raw);
    for (int k = 0; k < 4; ++k)
    {
        char what[48];
        std::snprintf(what, sizeof what, "step %d state", k + 1);
        check.text(what, o["steps"][static_cast<size_t>(k)].text, hex8(steps[k]));
    }
    check.text("draw 1 float ((step2 >> 7) | 1) + 1", o["draw_floats"][0].text, hex8(bitsOf(raw[0])));
    check.text("draw 2 float ((step4 >> 7) | 1) + 1", o["draw_floats"][1].text, hex8(bitsOf(raw[1])));
    // The production step function too (two reductions per call).
    const int step2 = kind == GeneratorRicochet ? retail_seam::ricochetRandomStep(static_cast<int>(seed))
                                                : retail_seam::penetrateRandomStep(static_cast<int>(seed));
    check.text("step function from the seed (state after step 2)", o["steps"][1].text, hex8(static_cast<unsigned int>(step2)));
    const int step4 = kind == GeneratorRicochet ? retail_seam::ricochetRandomStep(word(o["steps"][1]))
                                                : retail_seam::penetrateRandomStep(word(o["steps"][1]));
    check.text("step function from step 2 (state after step 4)", o["steps"][3].text, hex8(static_cast<unsigned int>(step4)));
    // The first derived value at extended width (retail st(0) at 0x082993E7 / 0x0829A9AE).
    const bf2x87::Real derived = kind == GeneratorRicochet
        ? retail_seam::ricochetRandomDeviationExtended(static_cast<int>(word(o["steps"][1])))
        : retail_seam::penetrateRandomDeviationExtended(static_cast<int>(word(o["steps"][1])), 0.3f);
    check.text("first deviation (0.5 - draw1 * 2^-24) * k, extended (80-bit)", o["derived_first_st0"].text, ext80Hex(derived));
    std::string report;
    if (!childText(check, [=]() { childReport(runGeneratorFull(kind, tick)); }, report)) return;
    check.text(kind == GeneratorRicochet ? "DefaultRicochetComp::m_random after ricochet() (tick % 0x3FF, four steps)"
                                         : "DefaultPenetrateComp::m_random after penetrate() (tick % 0x3FF, four steps)",
               o["state_global_after"].text, report);
}

// ---- arith.ricochetFull / arith.penetrateFull: the production functions on a real projectile -------
// ProjectileLifetimeFixture's projectile carries the case's matrix (setAbsoluteTransformation) and
// node speed (its PointPhysicsNode); launch time, world time, the scalar arguments and WorldPref tick
// from the record (launch 100.0 / world 101.5 / 1, 0, 2 except the time/* cases).
// Retail's fake projectile answered getAbsolutePosition with the matrix's translation, getDamage
// with 1.0f; ours computes its own damage (the gate passes with base damage 0), so damage outputs
// are not compared. Compared: the matrix the function leaves on the projectile (retail: the last
// +0x8C argument), the node speed (retail: the +0x68 argument), the world / exit position, the time
// output, the result and the generator state; also the postMessage arguments (object,
// message, delay; seam lastPostMessage, before the queue) and the unsnapped speed argument (seam
// lastSpeedArgument, before the node's snap and clamp). The seam keeps the LAST setPositionalSpeed
// argument and has no reset: the fixture's own initial setPositionalSpeed (the record's node_speed)
// also passes through it, so "not called" is indistinguishable from "called with node_speed".
std::string runFull(GeneratorKind kind, const Json& in)
{
    System* local = 0;
    if (!g_system) { local = new System; g_system = local; }
    RandomDistribution lifetime;
    // Launch time (+0x190) and world time per record (time output cases).
    retail_seam::ProjectileLifetimeFixture fixture(floatBits(word(in["launch_time_0x190"])), lifetime);
    {
        const unsigned long long bits = std::strtoull(in["world_time"].text.c_str(), 0, 16);
        double world;
        std::memcpy(&world, &bits, sizeof world);
        WorldPref::resetWorldTime(world);
    }
    WorldPref::mTickCount = word(in["tick"]);
    Mat4 m;
    for (int k = 0; k < 16; ++k) m.m[k] = floatBits(word(in["matrix"][static_cast<size_t>(k)]));
    fixture.get()->setAbsoluteTransformation(m);
    fixture.physics()->setPositionalSpeed(vec3Of(in["node_speed"]));
    const Vec3 incoming = vec3Of(in["incoming"]), normal = vec3Of(in["normal"]), offset = vec3Of(in["offset"]);
    Vec3 outPosition = { 0, 0, 0 };
    float outTime = floatBits(0xA5A5A5A5u), damage = 0;
    bool result;
    unsigned int state;
    if (kind == GeneratorRicochet)
    {
        retail_seam::setRicochetRandomState(static_cast<int>(0xA5A5A5A5u));
        DefaultRicochetComp* c = retail_seam::makeRicochet(new DefaultRicochetCompTemplate, fixture.get());
        result = c->ricochet(offset, incoming, normal, floatBits(word(in["retained"])), floatBits(word(in["base_damage"])),
                             floatBits(word(in["sampled_lifetime"])), outTime, outPosition, damage);
        state = static_cast<unsigned int>(retail_seam::ricochetRandomState());
    }
    else
    {
        retail_seam::setPenetrateRandomState(static_cast<int>(0xA5A5A5A5u));
        Material* material = fixture.materials()->getMaterialPtr(0u);
        material->setOverrideNeverPenetrate(true);
        material->setHasWaterPhysics(true);
        material->setDamageLoss(0.0f);
        material->setMinDamageLoss(0.0f);
        material->setPenetrationDeviation(floatBits(word(in["penetration_deviation"])));
        DefaultPenetrateComp* c = retail_seam::makePenetrate(new DefaultPenetrateCompTemplate, fixture.get());
        result = c->penetrate(0, offset, 0, 0, floatBits(word(in["damage_scale"])), floatBits(word(in["min_damage"])),
                              floatBits(word(in["time_scale"])), outTime, outPosition, damage);
        state = static_cast<unsigned int>(retail_seam::penetrateRandomState());
    }
    const Mat4& after = fixture.get()->getAbsoluteTransformation();
    const Vec3& speed = fixture.physics()->getPositionalSpeed();
    std::string text = line2("result", result ? "1" : "0") + line2("state", hex8(state));
    {
        IObject* postedObject = 0;
        unsigned int message = 0;
        float delay = 0;
        if (fixture.lastPostMessage(postedObject, message, delay))
            text += line2("post", std::string(postedObject == static_cast<IObject*>(fixture.get()) ? "projectile" : "other") +
                                      " " + hex8(message) + " " + hex8(bitsOf(delay)));
        else
            text += line2("post", "none");
        Vec3 argument = { 0, 0, 0 };
        if (fixture.lastSpeedArgument(argument))
            text += line2("speedarg", hex8(bitsOf(argument.x)) + " " + hex8(bitsOf(argument.y)) + " " + hex8(bitsOf(argument.z)));
        else
            text += line2("speedarg", "none");
    }
    std::string words;
    for (int k = 0; k < 16; ++k) words += (k ? " " : "") + hex8(bitsOf(after.m[k]));
    text += line2("matrix", words);
    text += line2("speed", hex8(bitsOf(speed.x)) + " " + hex8(bitsOf(speed.y)) + " " + hex8(bitsOf(speed.z)));
    text += line2("position", hex8(bitsOf(outPosition.x)) + " " + hex8(bitsOf(outPosition.y)) + " " + hex8(bitsOf(outPosition.z)));
    text += line2("time", hex8(bitsOf(outTime)));
    return text;
}

void runFullSuite(const Json& record, CaseCheck& check, GeneratorKind kind)
{
    static const char* const in[] = { "tick", "matrix", "node_speed", "incoming", "normal", "offset", 0 };
    static const char* const out[] = { "result", "recorded", "calls", "state_global_after", 0 };
    if (!needArith(record, check, in, out)) return;
    const Json& i = record["in"];
    const Json& o = record["out"];
    if (!needFloats(check, i, "matrix", 16) || !needFloats(check, i, "node_speed", 3) || !needFloats(check, i, "incoming", 3) ||
        !needFloats(check, i, "normal", 3) || !needFloats(check, i, "offset", 3))
        return;
    if (kind == GeneratorPenetrate && !need(check, i, "penetration_deviation", Json::String)) return;
    if (!need(check, i, "launch_time_0x190", Json::String) || !need(check, i, "world_time", Json::String)) return;
    if (kind == GeneratorRicochet && (!need(check, i, "retained", Json::String) || !need(check, i, "base_damage", Json::String) ||
                                      !need(check, i, "sampled_lifetime", Json::String)))
        return;
    if (kind == GeneratorPenetrate && (!need(check, i, "damage_scale", Json::String) || !need(check, i, "min_damage", Json::String) ||
                                       !need(check, i, "time_scale", Json::String)))
        return;
    // The record's last matrix, the speed it set (snapped and raw) and the last posted message.
    std::string matrix, speed, speedRaw, post = "none";
    for (size_t k = 0; k < o["recorded"].items.size(); ++k)
    {
        const Json& e = o["recorded"][k];
        if (!needAll(check, e, "recorded call", 's') || e.items.size() < 2) return;
        std::string words;
        for (size_t w = 2; w < e.items.size(); ++w) words += (w > 2 ? " " : "") + e[w].text;
        if (e[0].text == "projectile" && e[1].text == "0x8c") matrix = words;
        if (e[0].text == "node" && e[1].text == "0x68")
        {
            // Ours is read back from the fixture's real PointPhysicsNode, whose setter ends with its
            // epsilon snap (|c| < 1e-6f -> +0.0f) and a 1500 magnitude clamp: the same snap is applied
            // to retail's argument (no recorded speed reaches the clamp).
            speed.clear();
            speedRaw = words;
            for (size_t w = 2; w < e.items.size(); ++w)
            {
                const float c = floatBits(word(e[w]));
                speed += (w > 2 ? " " : "") + hex8(std::fabs(c) < 0.000001f ? 0u : bitsOf(c));
            }
        }
    }
    for (size_t k = 0; k < o["recorded"].items.size(); ++k)
    {
        const Json& e = o["recorded"][k];
        if (e[0].text != "objectManager" || e[1].text != "0xd0") continue;
        if (e.items.size() != 5) { check.text("recorded postMessage entry", "objectManager 0xd0 object message delay", "other shape"); return; }
        post = e[2].text + " " + e[3].text + " " + e[4].text;
    }
    const Json& position = kind == GeneratorRicochet ? o["world_position"] : o["out_position"];
    const Json& time = kind == GeneratorRicochet ? o["last_ricochet_time"] : o["out_time"];
    if (!needAll(check, position, "position", 's', 3) || !need(check, kind == GeneratorRicochet ? o : o,
                                                                 kind == GeneratorRicochet ? "last_ricochet_time" : "out_time", Json::String))
        return;
    std::string report;
    const Json inCopy = i;
    if (!childText(check, [=]() { childReport(runFull(kind, inCopy)); }, report)) return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("result", static_cast<long long>(o["result"].number), std::strtoll(r["result"].c_str(), 0, 10));
    check.text("generator state global after", o["state_global_after"].text, r["state"]);
    check.text("matrix left on the projectile (retail: last setAbsoluteTransformation argument)", matrix, r["matrix"]);
    check.text("node speed (retail: setPositionalSpeed argument, node snap applied)", speed, r["speed"]);
    check.text("setPositionalSpeed argument before the node's snap (seam lastSpeedArgument)", speedRaw, r["speedarg"]);
    check.text("postMessage object / message / delay bits (seam lastPostMessage)", post, r["post"]);
    check.text(kind == GeneratorRicochet ? "ricochetWorldPosition" : "outPosition",
               position[0].text + " " + position[1].text + " " + position[2].text, r["position"]);
    check.text(kind == GeneratorRicochet ? "lastRicochetTime (g_system exact time 0.0)" : "outTime (g_system exact time 0.0)",
               time.text, r["time"]);
}
#endif


// ---- arith.trackedFriction: Engine::handleUpdate's tracked-turn arm (ELF 0x082A10F7..0x082A120E, ratio
// 0x082A0C5B..0x082A0C61) through retail_seam::trackedFriction. Compared: accepted (the +0x7C call
// made) and the vector passed to +0x7C. Not reachable through the seam: the stored ratio (-0x160), the
// stored threshold and turn (-0x198), the next-input store (-0x1B8) and the order of the node calls.
void runTrackedFriction(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "sum_0x210", "count_0x214", "speed_limit_0x604", "rotational_speed_y", "sum_after_query",
                                      "count_after_query", "turn_acceleration_0x600", "rotation_x_0x140", "max_rotation_x_0x188",
                                      "next_input", "acceleration", 0 };
    static const char* const out[] = { "ratio_slot", "accepted", "recorded", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS
    const Json& i = record["in"];
    const Json& o = record["out"];
    if (!needFloats(check, i, "acceleration", 3)) return;
    retail_seam::TrackedFrictionInput input;
    input.sum = floatBits(word(i["sum_0x210"]));
    input.count = static_cast<int>(word(i["count_0x214"]));
    input.speedLimit = floatBits(word(i["speed_limit_0x604"]));
    input.rotationalSpeedY = floatBits(word(i["rotational_speed_y"]));
    input.reloadedSum = floatBits(word(i["sum_after_query"]));
    input.reloadedCount = static_cast<int>(word(i["count_after_query"]));
    input.turnAcceleration = floatBits(word(i["turn_acceleration_0x600"]));
    input.rotationX = floatBits(word(i["rotation_x_0x140"]));
    input.maxRotationX = floatBits(word(i["max_rotation_x_0x188"]));
    input.nextInput = floatBits(word(i["next_input"]));
    input.acceleration = vec3Of(i["acceleration"]);
    Vec3 output;
    std::memset(&output, 0xA5, sizeof output);
    const Vec3 untouched = output;
    const bool accepted = retail_seam::trackedFriction(input, output);
    check.integer("accepted (+0x7C called)", static_cast<long long>(o["accepted"].number), accepted ? 1 : 0);
    std::string expected = "none", ours = "none";
    if (o["recorded"].items.size() == 1)
    {
        const Json& e = o["recorded"][0];
        if (!needAll(check, e, "recorded call", 's', 5)) return;
        expected = e[2].text + " " + e[3].text + " " + e[4].text;
    }
    if (accepted)
        ours = hex8(bitsOf(output.x)) + " " + hex8(bitsOf(output.y)) + " " + hex8(bitsOf(output.z));
    else if (std::memcmp(&output, &untouched, sizeof output) != 0)
        ours = "output written on refusal";
    check.text("vector passed to +0x7C", expected, ours);
    // the production composition (trackedFrictionState): stored ratio (-0x160), the turn (-0x198 when
    // applied), applied, the vector, and the order of the node calls (record: the fake node's calls).
    const retail_seam::TrackedFrictionResult st = retail_seam::trackedFrictionState(input);
    check.text("stored ratio (-0x160, composition)", o["ratio_slot"].text, hex8(bitsOf(st.ratio)));
    check.integer("applied (composition)", static_cast<long long>(o["accepted"].number), st.applied ? 1 : 0);
    if (st.applied && o.has("turn_slot") && o["turn_slot"].kind == Json::String)
        check.text("stored turn (-0x198, composition)", o["turn_slot"].text, hex8(bitsOf(st.turn)));
    std::string expCalls, ourCalls;
    for (size_t k = 0; o.has("calls") && k < o["calls"].items.size(); ++k)
        if (o["calls"][k].items.size() >= 2 && o["calls"][k][0].text == "node") expCalls += (expCalls.empty() ? "" : " ") + o["calls"][k][1].text;
    for (unsigned int k = 0; k < st.callCount && k < 3; ++k)
    {
        char t[16]; std::snprintf(t, sizeof t, "0x%x", st.nodeCalls[k]);
        ourCalls += (ourCalls.empty() ? "" : " ") + std::string(t);
    }
    check.text("node call order (composition)", expCalls, ourCalls);
    if (st.applied)
        check.text("vector passed to +0x7C (composition)", expected,
                   hex8(bitsOf(st.acceleration.x)) + " " + hex8(bitsOf(st.acceleration.y)) + " " + hex8(bitsOf(st.acceleration.z)));
#else
    check.pending("needs retail_seam::trackedFriction (BF2_RR_SEAMS)");
#endif
}


// ---- arith.tickSetters: template seconds-to-ticks setters (TickConversion sites) ---------------
// The real template (default constructor, child process), the real setter, the tick field read back
// through an access-exempt member pointer; compared with the record word at the field's ELF offset
// (the changed word that is not the float copy of the input).
} // namespace rr_doubles
struct TickTag0 { typedef int dice::hfe::world::AmmoCompTemplate::*type; friend type memberOf(TickTag0); };
template struct MemberAccess<TickTag0, &dice::hfe::world::AmmoCompTemplate::m_reloadTimeTimes30>;
struct TickTag1 { typedef int dice::hfe::world::AmmoCompTemplate::*type; friend type memberOf(TickTag1); };
template struct MemberAccess<TickTag1, &dice::hfe::world::AmmoCompTemplate::m_extraReloadTimeFirstTimes30>;
struct TickTag2 { typedef int dice::hfe::world::AmmoCompTemplate::*type; friend type memberOf(TickTag2); };
template struct MemberAccess<TickTag2, &dice::hfe::world::AmmoCompTemplate::m_lastShotExtraTimeTimes30>;
struct TickTag3 { typedef int dice::hfe::world::AmmoCompTemplate::*type; friend type memberOf(TickTag3); };
template struct MemberAccess<TickTag3, &dice::hfe::world::AmmoCompTemplate::m_minimumTimeToReloadTimes30>;
struct TickTag4 { typedef int dice::hfe::world::ExplosivesFireCompTemplate::*type; friend type memberOf(TickTag4); };
template struct MemberAccess<TickTag4, &dice::hfe::world::ExplosivesFireCompTemplate::m_toggleWeaponTimeTimes30>;
struct TickTag5 { typedef int dice::hfe::world::ExplosivesFireCompTemplate::*type; friend type memberOf(TickTag5); };
template struct MemberAccess<TickTag5, &dice::hfe::world::ExplosivesFireCompTemplate::m_triggerChargesTimeTimes30>;
struct TickTag6 { typedef int dice::hfe::world::ExplosivesFireCompTemplate::*type; friend type memberOf(TickTag6); };
template struct MemberAccess<TickTag6, &dice::hfe::world::ExplosivesFireCompTemplate::m_showWeaponAfterReloadDelayTimes30>;
struct TickTag7 { typedef int dice::hfe::world::FireCompTemplate::*type; friend type memberOf(TickTag7); };
template struct MemberAccess<TickTag7, &dice::hfe::world::FireCompTemplate::m_fireLaunchDelayTimes30>;
struct TickTag8 { typedef int dice::hfe::world::LPFireCompTemplate::*type; friend type memberOf(TickTag8); };
template struct MemberAccess<TickTag8, &dice::hfe::world::LPFireCompTemplate::m_radioMessageDelayTimes30>;
struct TickTag9 { typedef int dice::hfe::world::ThrownFireCompTemplate::*type; friend type memberOf(TickTag9); };
template struct MemberAccess<TickTag9, &dice::hfe::world::ThrownFireCompTemplate::m_fireLaunchDelaySoftTimes30>;
struct TickTag10 { typedef int dice::hfe::world::ThrownFireCompTemplate::*type; friend type memberOf(TickTag10); };
template struct MemberAccess<TickTag10, &dice::hfe::world::ThrownFireCompTemplate::m_showWeaponAfterReloadDelayTimes30>;
struct TickTag11 { typedef int dice::hfe::world::ThrownFireCompTemplate::*type; friend type memberOf(TickTag11); };
template struct MemberAccess<TickTag11, &dice::hfe::world::ThrownFireCompTemplate::m_pullbackTimeTimes30>;
struct TickTag12 { typedef float dice::hfe::world::ThrownFireCompTemplate::*type; friend type memberOf(TickTag12); };
template struct MemberAccess<TickTag12, &dice::hfe::world::ThrownFireCompTemplate::m_inverseStrengthPerTick>;
struct TickTag13 { typedef int dice::hfe::world::LPTargetCompTemplate::*type; friend type memberOf(TickTag13); };
template struct MemberAccess<TickTag13, &dice::hfe::world::LPTargetCompTemplate::m_updateIntervalTicks>;
struct TickTag14 { typedef int dice::hfe::world::MultiFireArmTargetCompTemplate::*type; friend type memberOf(TickTag14); };
template struct MemberAccess<TickTag14, &dice::hfe::world::MultiFireArmTargetCompTemplate::m_lockDelayTicks>;
struct TickTag15 { typedef int dice::hfe::world::MultiFireArmTargetCompTemplate::*type; friend type memberOf(TickTag15); };
template struct MemberAccess<TickTag15, &dice::hfe::world::MultiFireArmTargetCompTemplate::m_loseLockDelayTicks>;
struct TickTag16 { typedef int dice::hfe::world::DefaultAnimationCompTemplate::*type; friend type memberOf(TickTag16); };
template struct MemberAccess<TickTag16, &dice::hfe::world::DefaultAnimationCompTemplate::m_shiftDelayInTicks>;
struct TickTag17 { typedef int dice::hfe::world::GenericProjectileTemplate::*type; friend type memberOf(TickTag17); };
template struct MemberAccess<TickTag17, &dice::hfe::world::GenericProjectileTemplate::m_armingDelayTicks>;
struct TickTag18 { typedef int dice::hfe::world::FixedTargetCompTemplate::*type; friend type memberOf(TickTag18); };
template struct MemberAccess<TickTag18, &dice::hfe::world::FixedTargetCompTemplate::m_trackingDelayTick>;
struct TickTag19 { typedef int dice::hfe::world::SeekClosestTargetCompTemplate::*type; friend type memberOf(TickTag19); };
template struct MemberAccess<TickTag19, &dice::hfe::world::SeekClosestTargetCompTemplate::m_trackingDelayTick>;
struct TickTag20 { typedef int dice::hfe::world::SeekClosestTargetCompTemplate::*type; friend type memberOf(TickTag20); };
template struct MemberAccess<TickTag20, &dice::hfe::world::SeekClosestTargetCompTemplate::m_reLockDelayTick>;
struct TickTag21 { typedef int dice::hfe::world::DefaultZoomCompTemplate::*type; friend type memberOf(TickTag21); };
template struct MemberAccess<TickTag21, &dice::hfe::world::DefaultZoomCompTemplate::m_zoomDelayInTicks>;
struct TickTag22 { typedef int dice::hfe::world::DefaultZoomCompTemplate::*type; friend type memberOf(TickTag22); };
template struct MemberAccess<TickTag22, &dice::hfe::world::DefaultZoomCompTemplate::m_changeFovDelayInTicks>;
namespace rr_doubles {
std::string tickSetterRun(int which, float seconds)
{
    using namespace dice::hfe::world;
    unsigned int bits = 0;
    switch (which)
    {
    case 0: { AmmoCompTemplate* t = new DefaultAmmoCompTemplate; t->setReloadTime(seconds); int v = t->*memberOf(TickTag0()); std::memcpy(&bits, &v, 4); break; }
    case 1: { AmmoCompTemplate* t = new DefaultAmmoCompTemplate; t->setExtraReloadTimeFirst(seconds); int v = t->*memberOf(TickTag1()); std::memcpy(&bits, &v, 4); break; }
    case 2: { AmmoCompTemplate* t = new DefaultAmmoCompTemplate; t->setExtraReloadTimeLast(seconds); int v = t->*memberOf(TickTag2()); std::memcpy(&bits, &v, 4); break; }
    case 3: { AmmoCompTemplate* t = new DefaultAmmoCompTemplate; t->setMinimumTimeToReload(seconds); int v = t->*memberOf(TickTag3()); std::memcpy(&bits, &v, 4); break; }
    case 4: { ExplosivesFireCompTemplate* t = new ExplosivesFireCompTemplate; t->setToggleWeaponTime(seconds); int v = t->*memberOf(TickTag4()); std::memcpy(&bits, &v, 4); break; }
    case 5: { ExplosivesFireCompTemplate* t = new ExplosivesFireCompTemplate; t->setTriggerChargesTime(seconds); int v = t->*memberOf(TickTag5()); std::memcpy(&bits, &v, 4); break; }
    case 6: { ExplosivesFireCompTemplate* t = new ExplosivesFireCompTemplate; t->setShowWeaponAfterReloadDelay(seconds); int v = t->*memberOf(TickTag6()); std::memcpy(&bits, &v, 4); break; }
    case 7: { FireCompTemplate* t = new SingleFireCompTemplate; t->setFireLaunchDelay(seconds); int v = t->*memberOf(TickTag7()); std::memcpy(&bits, &v, 4); break; }
    case 8: { LPFireCompTemplate* t = new LPFireCompTemplate; t->setRadioMessageDelay(seconds); int v = t->*memberOf(TickTag8()); std::memcpy(&bits, &v, 4); break; }
    case 9: { ThrownFireCompTemplate* t = new ThrownFireCompTemplate; t->setFireLaunchDelaySoft(seconds); int v = t->*memberOf(TickTag9()); std::memcpy(&bits, &v, 4); break; }
    case 10: { ThrownFireCompTemplate* t = new ThrownFireCompTemplate; t->setShowWeaponAfterReloadDelay(seconds); int v = t->*memberOf(TickTag10()); std::memcpy(&bits, &v, 4); break; }
    case 11: { ThrownFireCompTemplate* t = new ThrownFireCompTemplate; t->setPullbackTime(seconds); int v = t->*memberOf(TickTag11()); std::memcpy(&bits, &v, 4); break; }
    case 12: { ThrownFireCompTemplate* t = new ThrownFireCompTemplate; t->setTimeToReachMaxStrengthSlow(seconds); float v = t->*memberOf(TickTag12()); std::memcpy(&bits, &v, 4); break; }
    case 13: { LPTargetCompTemplate* t = new LPTargetCompTemplate; t->setUpdateInterval(seconds); int v = t->*memberOf(TickTag13()); std::memcpy(&bits, &v, 4); break; }
    case 14: { MultiFireArmTargetCompTemplate* t = new MultiFireArmTargetCompTemplate; t->setLockDelay(seconds); int v = t->*memberOf(TickTag14()); std::memcpy(&bits, &v, 4); break; }
    case 15: { MultiFireArmTargetCompTemplate* t = new MultiFireArmTargetCompTemplate; t->setLoseLockDelay(seconds); int v = t->*memberOf(TickTag15()); std::memcpy(&bits, &v, 4); break; }
    case 16: { DefaultAnimationCompTemplate* t = new DefaultAnimationCompTemplate; t->setShiftDelay(seconds); int v = t->*memberOf(TickTag16()); std::memcpy(&bits, &v, 4); break; }
    case 17: { GenericProjectileTemplate* t = new GenericProjectileTemplate; t->setArmingDelay(seconds); int v = t->*memberOf(TickTag17()); std::memcpy(&bits, &v, 4); break; }
    case 18: { FixedTargetCompTemplate* t = new FixedTargetCompTemplate; t->setTrackingDelay(seconds); int v = t->*memberOf(TickTag18()); std::memcpy(&bits, &v, 4); break; }
    case 19: { SeekClosestTargetCompTemplate* t = new SeekClosestTargetCompTemplate; t->setTrackingDelay(seconds); int v = t->*memberOf(TickTag19()); std::memcpy(&bits, &v, 4); break; }
    case 20: { SeekClosestTargetCompTemplate* t = new SeekClosestTargetCompTemplate; t->setReLockDelay(seconds); int v = t->*memberOf(TickTag20()); std::memcpy(&bits, &v, 4); break; }
    case 21: { DefaultZoomCompTemplate* t = new DefaultZoomCompTemplate; t->setZoomDelay(seconds); int v = t->*memberOf(TickTag21()); std::memcpy(&bits, &v, 4); break; }
    case 22: { DefaultZoomCompTemplate* t = new DefaultZoomCompTemplate; t->setChangeFovDelay(seconds); int v = t->*memberOf(TickTag22()); std::memcpy(&bits, &v, 4); break; }
    default: return "unknown";
    }
    return hex8(bits);
}
int tickSetterIndex(const std::string& id)
{
    static const char* const names[] = {
        "16AmmoCompTemplate13setReloadTimeEf",
        "16AmmoCompTemplate23setExtraReloadTimeFirstEf",
        "16AmmoCompTemplate22setExtraReloadTimeLastEf",
        "16AmmoCompTemplate22setMinimumTimeToReloadEf",
        "26ExplosivesFireCompTemplate19setToggleWeaponTimeEf",
        "26ExplosivesFireCompTemplate21setTriggerChargesTimeEf",
        "26ExplosivesFireCompTemplate29setShowWeaponAfterReloadDelayEf",
        "16FireCompTemplate18setFireLaunchDelayEf",
        "18LPFireCompTemplate20setRadioMessageDelayEf",
        "22ThrownFireCompTemplate22setFireLaunchDelaySoftEf",
        "22ThrownFireCompTemplate29setShowWeaponAfterReloadDelayEf",
        "22ThrownFireCompTemplate15setPullbackTimeEf",
        "22ThrownFireCompTemplate29setTimeToReachMaxStrengthSlowEf",
        "20LPTargetCompTemplate17setUpdateIntervalEf",
        "30MultiFireArmTargetCompTemplate12setLockDelayEf",
        "30MultiFireArmTargetCompTemplate16setLoseLockDelayEf",
        "28DefaultAnimationCompTemplate13setShiftDelayEf",
        "25GenericProjectileTemplate14setArmingDelayEf",
        "23FixedTargetCompTemplate16setTrackingDelayEf",
        "29SeekClosestTargetCompTemplate16setTrackingDelayEf",
        "29SeekClosestTargetCompTemplate14setReLockDelayEf",
        "23DefaultZoomCompTemplate12setZoomDelayEf",
        "23DefaultZoomCompTemplate17setChangeFovDelayEf",
        0 };
    const std::string name = id.substr(0, id.find('/'));
    for (int k = 0; names[k]; ++k)
        if (name == names[k]) return k;
    return -1;
}
void runTickSetter(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "seconds", 0 };
    static const char* const out[] = { "changed_words", 0 };
    if (!needArith(record, check, in, out)) return;
#if !defined(_WIN32)
    const int which = tickSetterIndex(record["id"].text);
    if (which < 0) { check.text("setter", record["id"].text, "not in the replay table"); return; }
    const std::string x = record["in"]["seconds"].text;
    // the tick (or reciprocal) word: the changed word that is not the float copy (last changed word)
    const Json& changed = record["out"]["changed_words"];
    if (changed.items.size() != 2 || !needAll(check, changed[1], "changed word", 's', 2)) { check.text("record shape", "two changed words", "other"); return; }
    const std::string expected = changed[1][1].text;
    if (changed[0][1].text != x) { check.text("float copy (first changed word)", x, changed[0][1].text); return; }
    std::string report;
    if (!childText(check, [=]() { childReport(line2("tick", tickSetterRun(which, floatBits(static_cast<unsigned int>(std::strtoul(x.c_str(), 0, 16)))))); }, report)) return;
    check.text("tick field (ELF changed word)", expected, reportMap(report)["tick"]);
#else
    check.pending("needs a child process (POSIX)");
#endif
}


// ---- arith.ammoMags: ReplenishingAmmoComp::getMaxNrOfMags (0x0825B250) on the real component and template
// (component fixture: setAmmoState for the magazine vector, template setNrOfMags / setAbilityCost).
// getMagVectorSize (0x0825B2A0) calls getAbility (+0xF4), which needs a soldier or the owner's root parent:
// no seam answers it, so those cases stay pending.
void runAmmoMags(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tmpl_0x5c", "tmpl_0x34", "current_0x14", 0 };
    static const char* const out[] = { "eax", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    if (idStarts(record["id"].text, "magVectorSize/"))
    {
        // ReplenishingFixture answers getAbility (+0xF4) through the test's callback.
        if (!need(check, i, "vtable_0xf4", Json::String)) return;
        const float ability = floatBits(word(i["vtable_0xf4"]));
        const float cost = floatBits(word(i["tmpl_0x5c"]));
        const int mags = static_cast<int>(word(i["tmpl_0x34"])), current = static_cast<int>(word(i["current_0x14"]));
        long long expectedCalls = 0;
        for (size_t k = 0; record["out"].has("calls") && k < record["out"]["calls"].items.size(); ++k)
            if (record["out"]["calls"][k].items.size() >= 2 && record["out"]["calls"][k][1].text == "0xf4") ++expectedCalls;
        std::string report;
        if (!childText(check, [=]() {
                struct Answer { static float get(void* c) { return *static_cast<const float*>(c); } };
                float value = ability;
                retail_seam::ReplenishingFixture fixture(&Answer::get, &value);
                fixture.objectTemplate()->setNrOfMags(mags);
                fixture.objectTemplate()->setAbilityCost(cost);
                retail_seam::AmmoState state = retail_seam::ammoState(*fixture.get());
                state.magazines.assign(1, current);
                retail_seam::setAmmoState(*fixture.get(), state);
                const int r = fixture.get()->ReplenishingAmmoComp::getMagVectorSize();
                char calls[16]; std::snprintf(calls, sizeof calls, "%u", fixture.abilityCalls());
                childReport(line2("eax", hex8(static_cast<unsigned int>(r))) + line2("calls", calls));
            }, report))
            return;
        std::map<std::string, std::string> r = reportMap(report);
        check.text("returned vector size (eax)", record["out"]["eax"].text, r["eax"]);
        check.integer("getAbility (+0xF4) calls", expectedCalls, std::atoll(r["calls"].c_str()));
        return;
    }
    const float cost = floatBits(word(i["tmpl_0x5c"]));
    const int mags = static_cast<int>(word(i["tmpl_0x34"]));
    const int current = static_cast<int>(word(i["current_0x14"]));
    std::string report;
    if (!childText(check, [=]() {
            // the template's fields are set after construction: the constructor sizes the magazine
            // vector from +0x34 (0x7FFFFFFF would exhaust memory); getMaxNrOfMags reads them at the call
            world::ReplenishingAmmoCompTemplate objectTemplate;
            world::ReplenishingAmmoComp object(&objectTemplate);
            objectTemplate.setNrOfMags(mags);
            objectTemplate.setAbilityCost(cost);
            retail_seam::AmmoState state = retail_seam::ammoState(object);
            state.magazines.assign(1, current);
            retail_seam::setAmmoState(object, state);
            const int r = object.ReplenishingAmmoComp::getMaxNrOfMags();
            childReport(line2("eax", hex8(static_cast<unsigned int>(r))));
        }, report))
        return;
    check.text("returned magazine count (eax)", record["out"]["eax"].text, reportMap(report)["eax"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.soldierMaxDeviation: SoldierDeviationComp::getMaxDeviation (0x0825E560) on the real component;
// the template's six fields through its public setters (+0x10 fireDevMax, +0x14 minDev, +0x2C turnDevMax,
// +0x3C speedDevMax, +0x48 miscDevMax, +0x4C devModStand). Retail returns st(0); compared rounded to binary32.
void runSoldierMaxDeviation(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tmpl_terms", "tmpl_0x4c", 0 };
    static const char* const out[] = { "st0", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    if (!needAll(check, i["tmpl_terms"], "template terms", 's', 5) || !need(check, record["out"], "st0", Json::String)) return;
    float t[5];
    for (int k = 0; k < 5; ++k) t[k] = floatBits(word(i["tmpl_terms"][k]));
    const float mod = floatBits(word(i["tmpl_0x4c"]));
    std::string report;
    if (!childText(check, [=]() {
            world::SoldierDeviationCompTemplate objectTemplate;
            objectTemplate.setFireDevMax(t[0]);
            objectTemplate.setMinDev(t[1]);
            objectTemplate.setTurnDevMax(t[2]);
            objectTemplate.setSpeedDevMax(t[3]);
            objectTemplate.setMiscDevMax(t[4]);
            objectTemplate.setDevModStand(mod);
            world::SoldierDeviationComp object(&objectTemplate);
            const float r = object.SoldierDeviationComp::getMaxDeviation();
            std::string wide = "-";
#if defined(BF2X87_NATIVE_EXTENDED)
            // the native extended companion (the live st0 of the ELF return), 80-bit, MSB first.
            const long double e = static_cast<long double>(object.SoldierDeviationComp::getMaxDeviationExtended());
            unsigned char raw[16] = {0};
            std::memcpy(raw, &e, 10);
            wide.clear();
            for (int b = 9; b >= 0; --b) { char t[3]; std::snprintf(t, sizeof t, "%02x", raw[b]); wide += t; }
#endif
            childReport(line2("max", hex8(bitsOf(r))) + line2("wide", wide));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("maximum deviation (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(record["out"]["st0"].text)),
                  std::strtoul(r["max"].c_str(), 0, 16));
    if (r["wide"] != "-")
        check.text("maximum deviation at register width (getMaxDeviationExtended, 80-bit)", record["out"]["st0"].text, r["wide"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.canTK: GenericProjectile::canTK (ELF 0x08284320) on the ProjectileLifetimeFixture's real projectile:
// template +0x1AC (m_timeToRemoveTK), launch time +0x190 (fixture input), world time (WorldPref).
void runCanTK(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tk_tmpl_0x1ac", "world_time", "launch_time_0x190", 0 };
    static const char* const out[] = { "eax", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const float tk = floatBits(word(i["tk_tmpl_0x1ac"]));
    const float launch = floatBits(word(i["launch_time_0x190"]));
    double world;
    {
        const unsigned long long bits = std::strtoull(i["world_time"].text.c_str(), 0, 16);
        std::memcpy(&world, &bits, 8);
    }
    std::string report;
    if (!childText(check, [=]() {
            retail_seam::ProjectileLifetimeFixture fixture(launch, RandomDistribution{});
            fixture.objectTemplate()->m_timeToRemoveTK = tk;
            WorldPref::resetWorldTime(world);
            const bool r = fixture.get()->GenericProjectile::canTK();
            childReport(line2("tk", r ? "1" : "0"));
        }, report))
        return;
    check.integer("canTK (al)", static_cast<long long>(record["out"]["eax"].number), std::atoi(reportMap(report)["tk"].c_str()));
#else
    check.pending("needs the projectile fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.reloadLeft: AmmoComp::getReloadTimeLeftInPercent (ELF 0x08257C30) on a real DefaultAmmoComp: the
// record's +0xC8 answer (getIsReloading) is reproduced with reload state 2 (ELF getIsReloading 0x08259360:
// state +0x48 > 1) or 0; +0x2C reload-done tick, template +0x10 reload ticks (setAmmoTicks), WorldPref tick.
void runReloadLeft(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "is_reloading_0xc8", "reload_done_0x2c", "tick", "reload_ticks_tmpl_0x10", 0 };
    static const char* const out[] = { "st0", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    if (!need(check, record["out"], "st0", Json::String)) return;
    const bool reloading = i["is_reloading_0xc8"].number != 0;
    const unsigned int done = word(i["reload_done_0x2c"]), tick = word(i["tick"]);
    const int ticks = static_cast<int>(word(i["reload_ticks_tmpl_0x10"]));
    std::string report;
    if (!childText(check, [=]() {
            world::DefaultAmmoCompTemplate objectTemplate;
            world::DefaultAmmoComp object(&objectTemplate);
            retail_seam::AmmoState state = retail_seam::ammoState(object);
            state.magazines.assign(2, 30);
            state.reloadDone = done;
            state.reloadState = static_cast<world::ReloadState>(reloading ? 2 : 0);
            retail_seam::setAmmoState(object, state);
            retail_seam::setAmmoTicks(objectTemplate, ticks, 0, 0, 0);
            WorldPref::resetTickCount(tick);
            const bool isReloading = object.AmmoComp::getIsReloading();
            const float r = object.AmmoComp::getReloadTimeLeftInPercent();
            childReport(line2("r", hex8(bitsOf(r))) + line2("reloading", isReloading ? "1" : "0"));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("getIsReloading with reload state 2 / 0 (the record's +0xC8 answer)", reloading ? 1 : 0, std::atoi(r["reloading"].c_str()));
    check.integer("returned fraction (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(record["out"]["st0"].text)),
                  std::strtoul(r["r"].c_str(), 0, 16));
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.refillPercent: AmmoComp::refillPercent (ELF 0x082573C0) on a real DefaultAmmoComp whose this +0x0C (WeaponComp::init) is the
// FireDelayFixture's GenericFireArm (getPlayer answers null, like the record's owner +0x1C0 = 0); template
// setNrOfMags (+0x34) / setMagSize (+0x38); state through setAmmoState. Compared: the return (st0 rounded to
// binary32), the carry (+0x3C), last refill tick (+0x38), the magazine vector and outOfAmmo (+0x4D).
void runRefillPercent(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "percent", "test_only", "magazines", "nr_of_mags_tmpl_0x34", "mag_size_tmpl_0x38",
                                      "last_refill_0x38", "carry_0x3c", "tick", "player", 0 };
    static const char* const out[] = { "st0", "magazines", "changed_words", 0 };
    if (!needArith(record, check, in, out)) return;
    const Json& i = record["in"];
    const Json& o = record["out"];
    // Linked-player records (seams): the FireDelayFixture weapon's getPlayer answers a RefillPlayerFixture
    // (observes +0x230 setGaveAmmoAtTick(tick, giving)); gameLogic is a CoolingFixture answering +0x13C isServer with
    // the record's is_server. The order of the gameLogic / player calls is compared with the record's call list.
    const bool linkedPlayer = i["player"].number != 0;
    const bool server = i["is_server"].number != 0;
#if BF2_RR_SEAMS && !defined(_WIN32)
    if (!need(check, o, "st0", Json::String)) return;
    std::string expCalls;
    for (size_t k = 0; k < o["calls"].items.size(); ++k)
    {
        const Json& c = o["calls"][k];
        if (c.kind != Json::Array || c.items.empty() || c[0].text == "owner") continue;
        if (c[0].text == "gameLogic") expCalls += "isServer;";
        else if (c[0].text == "linkedObject" && c.items.size() == 4) expCalls += "stamp " + c[2].text + " " + c[3].text + ";";
        else expCalls += c[0].text + "?;";
    }
    const float percent = floatBits(word(i["percent"]));
    const bool testOnly = i["test_only"].number != 0;
    std::vector<int> mags;
    for (size_t k = 0; k < i["magazines"].items.size(); ++k) mags.push_back(static_cast<int>(word(i["magazines"][k])));
    const int nmags = static_cast<int>(word(i["nr_of_mags_tmpl_0x34"])), size = static_cast<int>(word(i["mag_size_tmpl_0x38"]));
    const unsigned int last = word(i["last_refill_0x38"]), tick = word(i["tick"]);
    const float carry = floatBits(word(i["carry_0x3c"]));
    // expected state: the record's changed words (this +0x38, +0x3C, +0x4C..+0x4F) over the inputs
    std::string expLast = hex8(last), expCarry = hex8(word(i["carry_0x3c"])), expEmpty = "1";
    for (size_t k = 0; k < o["changed_words"].items.size(); ++k)
    {
        const Json& e = o["changed_words"][k];
        if (!needAll(check, e, "changed word", 's', 2)) return;
        if (e[0].text == "0x38") expLast = e[1].text;
        else if (e[0].text == "0x3c") expCarry = e[1].text;
        else if (e[0].text == "0x4c") expEmpty = ((word(e[1]) >> 8) & 0xFF) ? "1" : "0";
        else if (e[0].text == "0x18") continue;   // vector end: compared through the magazine list
        else { check.text("changed word in a compared field", "0x18 0x38 0x3c 0x4c", e[0].text); return; }
    }
    std::string expMags;
    for (size_t k = 0; k < o["magazines"].items.size(); ++k) expMags += (k ? " " : "") + o["magazines"][k].text;
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::FireDelayFixture weapon(0, distribution);
            static std::string calls;
            calls.clear();
            static bool serverAnswer;
            serverAnswer = server;
            retail_seam::RefillPlayerFixture player([](void*, unsigned int t, bool giving) {
                calls += "stamp " + hex8(t) + " " + hex8(giving ? 1u : 0u) + ";"; }, nullptr);
            std::unique_ptr<retail_seam::CoolingFixture> logic;
            if (linkedPlayer)
            {
                weapon.playerAnswer(player.get());
                logic.reset(new retail_seam::CoolingFixture([](void*) { calls += "isServer;"; return serverAnswer; }, nullptr));
            }
            // template fields after construction (the constructor sizes the vector from them)
            world::DefaultAmmoCompTemplate objectTemplate;
            world::DefaultAmmoComp object(&objectTemplate);
            objectTemplate.setNrOfMags(nmags);
            objectTemplate.setMagSize(size);
            object.WeaponComp::init(weapon.owner());   // this +0x0C (m_initObject): the firearm
            retail_seam::AmmoState state = retail_seam::ammoState(object);
            state.magazines = mags;
            state.lastRefill = last;
            state.refillCarry = carry;
            state.swapped = state.outOfAmmo = state.reloadCompleteSignal = state.reloadSignal = true;
            state.linkedWeapon = nullptr;
            retail_seam::setAmmoState(object, state);
            WorldPref::resetTickCount(tick);
            const float r = object.AmmoComp::refillPercent(percent, testOnly);
            const retail_seam::AmmoState after = retail_seam::ammoState(object);
            std::string m;
            for (size_t k = 0; k < after.magazines.size(); ++k) m += (k ? " " : "") + hex8(static_cast<unsigned int>(after.magazines[k]));
            childReport(line2("r", hex8(bitsOf(r))) + line2("last", hex8(after.lastRefill)) + line2("carry", hex8(bitsOf(after.refillCarry))) +
                        line2("empty", after.outOfAmmo ? "1" : "0") + line2("mags", m.empty() ? "-" : m) +
                        line2("calls", calls.empty() ? "-" : calls));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("returned value (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(o["st0"].text)), std::strtoul(r["r"].c_str(), 0, 16));
    check.text("refill carry +0x3C", expCarry, r["carry"]);
    check.text("last refill tick +0x38", expLast, r["last"]);
    check.text("magazine vector +0x14", expMags.empty() ? "-" : expMags, r["mags"]);
    check.text("outOfAmmo +0x4D", expEmpty, r["empty"]);
    check.text("gameLogic +0x13C / player +0x230 calls in order", expCalls.empty() ? "-" : expCalls, r["calls"]);
#else
    (void)linkedPlayer; (void)server;
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- updateDeviation (no owner), doReload, getTotalReloadTimeLeftInPercent, coolWeapon ----------------
// Test-side member access (the seams' explicit-instantiation idiom) for the one template field without a plain
// setter: AmmoCompTemplate +0x24 m_changeMagAt.
// (declared at global scope in server_open_replay_includes.h: RrChangeMagAt)

// A record's changed words (this offsets) as a map of hex text.
std::map<std::string, std::string> changedWords(CaseCheck& check, const Json& out, bool& ok)
{
    std::map<std::string, std::string> m;
    ok = true;
    for (size_t k = 0; k < out["changed_words"].items.size(); ++k)
    {
        const Json& e = out["changed_words"][k];
        if (!needAll(check, e, "changed word", 's', 2)) { ok = false; break; }
        m[e[0].text] = e[1].text;
    }
    return m;
}
std::string wordOr(const std::map<std::string, std::string>& m, const char* key, const std::string& fallback)
{
    std::map<std::string, std::string>::const_iterator it = m.find(key);
    return it == m.end() ? fallback : it->second;
}

// arith.updateDeviation: SoldierDeviationComp::updateDeviation (ELF 0x0825DFE0), no-owner arm, on the real component:
// template setFireDevSub (+0x0C) / setMinDev (+0x14); fields through setDeviationFields / setSoldierDeviationState;
// compared: +0x14 and +0x18 (deviationFields) and that +0x30..+0x40 stay as set.
void runUpdateDeviation(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "f18", "t0c", "t14", "f30", "f34", "f38", "f3c", "f40", "skip_decay", 0 };
    static const char* const out[] = { "changed_words", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    bool ok;
    const std::map<std::string, std::string> ch = changedWords(check, record["out"], ok);
    if (!ok) return;
    for (std::map<std::string, std::string>::const_iterator it = ch.begin(); it != ch.end(); ++it)
        if (it->first != "0x14" && it->first != "0x18") { check.text("changed word in a compared field", "0x14 0x18", it->first); return; }
    const float f18 = floatBits(word(i["f18"])), t0c = floatBits(word(i["t0c"])), t14 = floatBits(word(i["t14"]));
    const float f30 = floatBits(word(i["f30"])), f34 = floatBits(word(i["f34"])), f38 = floatBits(word(i["f38"]));
    const float f3c = floatBits(word(i["f3c"])), f40 = floatBits(word(i["f40"]));
    const bool skip = i["skip_decay"].number != 0;
    std::string report;
    if (!childText(check, [=]() {
            world::SoldierDeviationCompTemplate objectTemplate;
            objectTemplate.setFireDevSub(t0c);
            objectTemplate.setMinDev(t14);
            world::SoldierDeviationComp object(&objectTemplate);
            object.setObject(nullptr);
            object.WeaponComp::init(nullptr);
            const float a5 = floatBits(0xA5A5A5A5u);
            const float base[4] = { a5, f18, a5, a5 };
            retail_seam::setDeviationFields(&object, base);
            retail_seam::setSoldierDeviationState(object, { f30, f34, f38, f3c, f40, true, a5 });
            object.SoldierDeviationComp::updateDeviation(io::PlayerInput{}, false, skip);
            float values[4];
            world::DeviationCompTemplate* t = 0;
            retail_seam::deviationFields(&object, values, t);
            const retail_seam::SoldierDeviationState s = retail_seam::soldierDeviationState(object);
            const bool same = bitsOf(s.turn) == bitsOf(f30) && bitsOf(s.speed) == bitsOf(f34) && bitsOf(s.misc) == bitsOf(f38) &&
                              bitsOf(s.pose) == bitsOf(f3c) && bitsOf(s.zoom) == bitsOf(f40);
            childReport(line2("dev", hex8(bitsOf(values[0]))) + line2("fire", hex8(bitsOf(values[1]))) + line2("state", same ? "same" : "changed"));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("deviation +0x14", wordOr(ch, "0x14", "a5a5a5a5"), r["dev"]);
    check.text("fire deviation +0x18", wordOr(ch, "0x18", i["f18"].text), r["fire"]);
    check.text("accumulators +0x30..+0x40", "same", r["state"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// arith.doReload: AmmoComp::doReload (ELF 0x08257AF0) on a real DefaultAmmoComp; template ticks through setAmmoTicks,
// +0x24 through test-side member access, +0x3C setReloadAmount; compared: +0x28, +0x2C, +0x40, +0x48, +0x4C, +0x50.
void runDoReload(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "start", "t10", "t18", "t20", "t24", "t3c", "left", "total", "change", "done", "state", 0 };
    static const char* const out[] = { "changed_words", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    bool ok;
    const std::map<std::string, std::string> ch = changedWords(check, record["out"], ok);
    if (!ok) return;
    const unsigned int start = static_cast<unsigned int>(i["start"].number);
    const int t10 = static_cast<int>(static_cast<unsigned int>(i["t10"].number)), t18 = static_cast<int>(static_cast<unsigned int>(i["t18"].number));
    const int t20 = static_cast<int>(static_cast<unsigned int>(i["t20"].number)), t3c = static_cast<int>(static_cast<unsigned int>(i["t3c"].number));
    const float t24 = floatBits(word(i["t24"]));
    const int left = static_cast<int>(static_cast<unsigned int>(i["left"].number)), total = static_cast<int>(static_cast<unsigned int>(i["total"].number));
    const unsigned int change = static_cast<unsigned int>(i["change"].number), done = static_cast<unsigned int>(i["done"].number);
    const int state = static_cast<int>(i["state"].number);
    std::string report;
    if (!childText(check, [=]() {
            world::DefaultAmmoCompTemplate objectTemplate;
            world::DefaultAmmoComp object(&objectTemplate);
            retail_seam::setAmmoTicks(objectTemplate, t10, t18, t20, 0);
            objectTemplate.*member(retail_seam::access::RrChangeMagAt{}) = t24;
            objectTemplate.setReloadAmount(t3c);
            retail_seam::AmmoState s = retail_seam::ammoState(object);
            s.magazines.assign(1, 30);
            s.changeMag = change; s.reloadDone = done; s.stepsLeft = left; s.stepsTotal = total;
            s.reloadState = static_cast<world::ReloadState>(state);
            s.swapped = s.outOfAmmo = s.reloadCompleteSignal = s.reloadSignal = s.autoReloadPending = true;
            retail_seam::setAmmoState(object, s);
            object.AmmoComp::doReload(start);
            const retail_seam::AmmoState a = retail_seam::ammoState(object);
            childReport(line2("change", hex8(a.changeMag)) + line2("done", hex8(a.reloadDone)) +
                        line2("left", hex8(static_cast<unsigned int>(a.stepsLeft))) + line2("state", hex8(static_cast<unsigned int>(a.reloadState))) +
                        line2("swapped", a.swapped ? "1" : "0") + line2("pending", a.autoReloadPending ? "1" : "0") +
                        line2("others", (a.outOfAmmo && a.reloadCompleteSignal && a.reloadSignal) ? "1" : "0"));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("change magazine tick +0x28", wordOr(ch, "0x28", hex8(change)), r["change"]);
    check.text("reload done tick +0x2C", wordOr(ch, "0x2c", hex8(done)), r["done"]);
    check.text("steps left +0x40", wordOr(ch, "0x40", hex8(static_cast<unsigned int>(left))), r["left"]);
    check.text("reload state +0x48", wordOr(ch, "0x48", hex8(static_cast<unsigned int>(state))), r["state"]);
    const unsigned int w4c = static_cast<unsigned int>(std::strtoul(wordOr(ch, "0x4c", "01010101").c_str(), 0, 16));
    const unsigned int w50 = static_cast<unsigned int>(std::strtoul(wordOr(ch, "0x50", "a5a5a501").c_str(), 0, 16));
    check.text("magazine swapped +0x4C", (w4c & 0xFF) ? "1" : "0", r["swapped"]);
    check.text("+0x4D..+0x4F untouched", ((w4c >> 8) & 0xFFFFFF) == 0x010101 ? "1" : "0", r["others"]);
    check.text("auto reload pending +0x50", (w50 & 0xFF) ? "1" : "0", r["pending"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// arith.totalReload: AmmoComp::getTotalReloadTimeLeftInPercent (ELF 0x08257C80) on a real DefaultAmmoComp
// (setAmmoTicks reload +0x10 / minimum +0x30, setAutoReload +0x28, autoReloadStart +0x34, the manual branch's
// real getReloadTimeLeftInPercent with reload state 2 / 0). Compared: the return rounded to binary32.
void runTotalReload(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "t10", "t30", "auto_start", "tick", "auto", "reloading", "done", 0 };
    static const char* const out[] = { "st0", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    if (!need(check, record["out"], "st0", Json::String)) return;
    const int t10 = static_cast<int>(static_cast<unsigned int>(i["t10"].number)), t30 = static_cast<int>(static_cast<unsigned int>(i["t30"].number));
    const unsigned int start = static_cast<unsigned int>(i["auto_start"].number), tick = static_cast<unsigned int>(i["tick"].number);
    const unsigned int done = static_cast<unsigned int>(i["done"].number);
    const bool automatic = i["auto"].number != 0, reloading = i["reloading"].number != 0;
    std::string report;
    if (!childText(check, [=]() {
            world::DefaultAmmoCompTemplate objectTemplate;
            world::DefaultAmmoComp object(&objectTemplate);
            retail_seam::setAmmoTicks(objectTemplate, t10, 0, 0, t30);
            objectTemplate.setAutoReload(automatic);
            retail_seam::AmmoState s = retail_seam::ammoState(object);
            s.magazines.assign(2, 30);
            s.autoReloadStart = start; s.reloadDone = done;
            s.reloadState = static_cast<world::ReloadState>(reloading ? 2 : 0);
            retail_seam::setAmmoState(object, s);
            WorldPref::resetTickCount(tick);
            const float r = object.AmmoComp::getTotalReloadTimeLeftInPercent();
            childReport(line2("r", hex8(bitsOf(r))));
        }, report))
        return;
    check.integer("returned fraction (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(record["out"]["st0"].text)),
                  std::strtoul(reportMap(report)["r"].c_str(), 0, 16));
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// arith.coolWeapon: GenericFireArm::coolWeapon (ELF 0x082547E0) on the FireDelayFixture's real weapon and template
// (m_coolDownPerSec +0x1B4), heat state through setWeaponHeat; gameLogic is a GameLogic test subclass whose
// m_isServer is the record's +0x13C answer. Compared: +0x1A0, +0x1A4, +0x1A8 (weaponHeat).
struct RrServerFlagGameLogic : ::TestGameLogic { void setServer(bool v) { m_isServer = v; } };
void runCoolWeapon(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tick", "heat_tick", "baseline", "rate", "server", 0 };
    static const char* const out[] = { "changed_words", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    bool ok;
    const std::map<std::string, std::string> ch = changedWords(check, record["out"], ok);
    if (!ok) return;
    const unsigned int tick = static_cast<unsigned int>(i["tick"].number), heatTick = static_cast<unsigned int>(i["heat_tick"].number);
    const float baseline = floatBits(word(i["baseline"])), rate = floatBits(word(i["rate"]));
    const bool server = i["server"].number != 0;
    std::string report;
    if (!childText(check, [=]() {
            // never destroyed: its teardown would meet the GameLogic listener on this child's EventManager
            retail_seam::FireDelayFixture& fixture = *new retail_seam::FireDelayFixture(0, RandomDistribution{});
            dice::hfe::eventManager = new dice::hfe::EventManager;
            RrServerFlagGameLogic* logic = new RrServerFlagGameLogic;
            logic->setServer(server);
            dice::hfe::gameLogic = logic;
            fixture.ownerTemplate()->m_coolDownPerSec = rate;
            retail_seam::setWeaponHeat(*fixture.owner(), { floatBits(0xA5A5A5A5u), baseline, static_cast<int>(heatTick) });
            WorldPref::resetTickCount(tick);
            fixture.owner()->GenericFireArm::coolWeapon(0.1f);
            const retail_seam::WeaponHeatState h = retail_seam::weaponHeat(*fixture.owner());
            childReport(line2("heat", hex8(bitsOf(h.heat))) + line2("baseline", hex8(bitsOf(h.baseline))) +
                        line2("tick", hex8(static_cast<unsigned int>(h.tick))));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("heat +0x1A0", wordOr(ch, "0x1a0", "a5a5a5a5"), r["heat"]);
    check.text("baseline +0x1A4", wordOr(ch, "0x1a4", i["baseline"].text), r["baseline"]);
    check.text("heat tick +0x1A8", wordOr(ch, "0x1a8", hex8(heatTick)), r["tick"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// arith.getDamage: GenericProjectile::getDamage (ELF 0x082848D0) on the ProjectileLifetimeFixture's real projectile:
// m_damage / m_startPos through test-side member access, the template's public damage fields, setUnderWater for the
// record's +0x264 answer (checked back through getUnderWater). Compared: the return rounded to binary32.
void runGetDamage(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "damage", "tmpl_default", "tmpl_min", "tmpl_start", "tmpl_end", "launch_x", "launch_y",
                                      "launch_z", "point_x", "point_y", "point_z", "underwater", 0 };
    static const char* const out[] = { "st0", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    if (!need(check, record["out"], "st0", Json::String)) return;
    float v[12];
    for (int k = 0; k < 12; ++k) v[k] = floatBits(word(i[in[k]]));
    std::string report;
    if (!childText(check, [=]() {
            retail_seam::ProjectileLifetimeFixture fixture(0.0f, RandomDistribution{});
            world::GenericProjectileTemplate* t = fixture.objectTemplate();
            t->m_projectileDamage = v[1]; t->m_minDamage = v[2]; t->m_distToStartLoseDamage = v[3]; t->m_distToMinDamage = v[4];
            world::GenericProjectile* p = fixture.get();
            p->*member(retail_seam::access::RrProjectileDamage{}) = v[0];
            p->*member(retail_seam::access::RrProjectileStart{}) = Vec3{v[5], v[6], v[7]};
            p->setUnderWater(v[11]);
            const float uw = p->getUnderWater();
            const float r = p->GenericProjectile::getDamage(Vec3{v[8], v[9], v[10]});
            childReport(line2("r", hex8(bitsOf(r))) + line2("uw", hex8(bitsOf(uw))));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("getUnderWater answers the record's +0x264 value", i["underwater"].text, r["uw"]);
    check.integer("returned damage (retail st0 rounded to binary32)", bitsOf(ext80ToFloat(record["out"]["st0"].text)),
                  std::strtoul(r["r"].c_str(), 0, 16));
#else
    check.pending("needs the projectile fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.thrownLaunch: ThrownFireComp::launchProjectile (ELF 0x0826F830; recorded fragment 0x0826F965..0x0826FC48)
// through the seam (launchThrown runs the production launch including FireComp::launchProjectile(-1)):
// template batch size 0 so the base launch creates nothing; the ProjectileLifetimeFixture's projectile is preseeded in
// getFiredProjectiles; its absolute frame row +0x20 is the record's launch direction and the weapon velocity
// (+0x32C) is 1.0f, so the stored products (ELF 0x0826F8EB..0x0826F914) are the record's direction exactly; the
// weapon (this +0x0C, its own root parent) gets a PointPhysicsNode subclass at +0x44 whose +0x60 answers the
// record's parent speed unchanged; strength +0x12C and the projectile's +0x10 word through the seam; template +0x98 and
// +0x9C..+0xA4 through the public setters. Compared: the +0x68 argument, the +0x6C argument (or that +0x6C is not
// called when rotation <= 0), the +0x10 word after; records on the nonzero start-rotation arm (stop 0x0826FC54)
// compare the speed argument only (the fragment ends there).
void runThrownLaunch(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "dir_x", "dir_y", "dir_z", "parent_x", "parent_y", "parent_z", "q_x", "q_y", "q_z",
                                      "rotation_0x98", "state", "strength_0x12c", 0 };
    static const char* const out[] = { "speed_0x68", "spin_0x6c", "state_after", "calls", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    float v[12];
    for (int k = 0; k < 12; ++k) v[k] = floatBits(word(i[in[k]]));
    const unsigned int seed = word(i["state"]);
    const bool qNonZero = !(v[6] == 0.0f && v[7] == 0.0f && v[8] == 0.0f);
    std::string expSpeed = "-", expSpin = "-";
    if (o["speed_0x68"].kind == Json::Array)
        expSpeed = o["speed_0x68"][0].text + " " + o["speed_0x68"][1].text + " " + o["speed_0x68"][2].text;
    if (o["spin_0x6c"].kind == Json::Array)
        expSpin = o["spin_0x6c"][0].text + " " + o["spin_0x6c"][1].text + " " + o["spin_0x6c"][2].text;
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::FireDelayFixture weapon(1, distribution);
            retail_seam::ProjectileLifetimeFixture projectile(0.0f, distribution);
            struct Throw : world::ThrownFireComp {
                Mat4 origin = Mat4::getIdentity();
                explicit Throw(world::ThrownFireCompTemplate* t) : ThrownFireComp(t) {}
                const Mat4& getProjectileOrigin() const override { return origin; }
            };
            world::ThrownFireCompTemplate objectTemplate;
            objectTemplate.setBatchSize(0);
            objectTemplate.setRandomRotationSpeed(v[9]);
            objectTemplate.setProjectileStartRotation(Vec3{v[6], v[7], v[8]});
            Throw object(&objectTemplate);
            object.setObject(weapon.owner());
            object.WeaponComp::init(weapon.owner());
            weapon.ownerTemplate()->m_velocity = 1.0f;
            // parent speed: a point node on the weapon (its own root parent) whose +0x60 answers the record's vector
            // as given (the real setter snaps tiny components), never released (child process)
            struct ParentNode : world::PointPhysicsNode {
                Vec3 answer{0, 0, 0};
                const Vec3& getPositionalSpeed() const override { return answer; }
            };
            ParentNode* parent = new ParentNode;
            parent->setObject(weapon.owner());
            weapon.owner()->setComponent(IID_IPhysicsNode, parent);
            parent->answer = Vec3{v[3], v[4], v[5]};
            const Vec3 ps = static_cast<world::IPhysicsNode*>(parent)->getPositionalSpeed();
            Mat4 frame = Mat4::getIdentity();
            frame.m[8] = v[0]; frame.m[9] = v[1]; frame.m[10] = v[2];
            projectile.get()->setAbsoluteTransformation(frame);
            object.getFiredProjectiles()->push_back(projectile.get());
            retail_seam::setThrownStrength(object, v[11]);
            const unsigned int savedSeed = projectile.get()->getObjectId();
            retail_seam::setThrownProjectileSeed(*projectile.get(), seed);
            projectile.resetSpeedArguments();
            Vec3 spin0{0, 0, 0};
            const bool hadSpin0 = projectile.lastRotationArgument(spin0);
            const bool result = retail_seam::launchThrown(object);
            Vec3 speed{0, 0, 0}, spin{0, 0, 0};
            const bool hasSpeed = projectile.lastSpeedArgument(speed);
            const bool hasSpin = projectile.lastRotationArgument(spin) &&
                                 !(hadSpin0 && bitsOf(spin.x) == bitsOf(spin0.x) && bitsOf(spin.y) == bitsOf(spin0.y) && bitsOf(spin.z) == bitsOf(spin0.z));
            const unsigned int after = projectile.get()->getObjectId();
            retail_seam::setThrownProjectileSeed(*projectile.get(), savedSeed);
            childReport(line2("result", result ? "1" : "0") + line2("speeds", std::to_string(projectile.speedArgumentCount())) +
                        line2("speed", hasSpeed ? hex8(bitsOf(speed.x)) + " " + hex8(bitsOf(speed.y)) + " " + hex8(bitsOf(speed.z)) : "-") +
                        line2("spin", hasSpin ? hex8(bitsOf(spin.x)) + " " + hex8(bitsOf(spin.y)) + " " + hex8(bitsOf(spin.z)) : "-") +
                        line2("state", hex8(after)) +
                        line2("parent", hex8(bitsOf(ps.x)) + " " + hex8(bitsOf(ps.y)) + " " + hex8(bitsOf(ps.z))));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("parent node speed as set (fixture)", i["parent_x"].text + " " + i["parent_y"].text + " " + i["parent_z"].text, r["parent"]);
    check.text("speed argument (projectile node +0x68)", expSpeed, r["speed"]);
    check.text("speed argument count", "1", r["speeds"]);
    if (!qNonZero)
        check.text("spin argument (projectile node +0x6C)", expSpin, r["spin"]);
    check.text("projectile +0x10 word after (not written back)", o["state_after"].text, r["state"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.recoilTimers: WeaponBasedRecoilComp::postFire's timers (ELF 0x0827EB07..0x0827EB73) through the
// seam: real component and template (force +0x0C = 0, so the timer block is reached; periods +0x1C / +0x20 through
// setWeaponRecoilPeriods), null owner (this +0x0C = 0: the block after 0x0827EB73 is skipped), both deadlines
// nonzero before the call (0x0827EAF0..0x0827EAFC go straight to the tick query, as the record's fragment).
// Compared: +0x6C and +0x70 after postFire, and the saved position +0x60 untouched.
void runRecoilTimers(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tick", "recoil_period_tmpl_0x1c", "return_period_tmpl_0x20", 0 };
    static const char* const out[] = { "recoil_end_0x6c", "return_end_0x70", "eax", "calls", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    const unsigned int tick = word(i["tick"]);
    const float period = floatBits(word(i["recoil_period_tmpl_0x1c"])), back = floatBits(word(i["return_period_tmpl_0x20"]));
    std::string report;
    if (!childText(check, [=]() {
            world::WeaponBasedRecoilCompTemplate objectTemplate;
            objectTemplate.setRecoilForce(0.0f);
            world::WeaponBasedRecoilComp object(&objectTemplate);
            object.setObject(nullptr);
            object.WeaponComp::init(nullptr);
            const float a5 = floatBits(0xA5A5A5A5u);
            retail_seam::setWeaponRecoilState(object, { Vec3{a5, a5, a5}, 0xA5A5A5A5u, 0xA5A5A5A5u });
            retail_seam::setWeaponRecoilPeriods(objectTemplate, period, back);
            WorldPref::resetTickCount(tick);
            world::WeaponFireEvent event{};
            object.postFire(event);
            const retail_seam::WeaponRecoilState s = retail_seam::weaponRecoilState(object);
            const bool same = bitsOf(s.savedPosition.x) == 0xA5A5A5A5u && bitsOf(s.savedPosition.y) == 0xA5A5A5A5u &&
                              bitsOf(s.savedPosition.z) == 0xA5A5A5A5u;
            childReport(line2("recoil", hex8(s.recoilEnd)) + line2("return", hex8(s.returnEnd)) + line2("saved", same ? "same" : "changed"));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("recoil end tick +0x6C", o["recoil_end_0x6c"].text, r["recoil"]);
    check.text("return end tick +0x70", o["return_end_0x70"].text, r["return"]);
    check.text("saved position +0x60 untouched", "same", r["saved"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.detonationUpdate: DefaultDetonationComp::updateComponent (ELF 0x0828DEF0), whole function, on the real
// component (subclass observing detonate, vtable +0x48) and real template (detonation distance +0x58, trigger radius
// +0x54 = 0); owner = the ProjectileLifetimeFixture's projectile whose position (+0x6C) and material (+0xD0) answers
// come from positionAnswers (first position query -> position 1, later -> position 2); target = a GenericProjectile
// subclass answering +0x6C; poll interval through Vars "weapon-detonationTriggerFreq" (ELF 0x08AB0278), debug word 0;
// +0x24 / +0x28 / +0x2C / +0x30 through test-side member access. mutate1 changes position 1's storage during the
// target query, mutate2 position 2's storage during the material query (as the recording). Compared: the four fields
// and the call sequence (owner / target position queries, material, detonate with its argument words).
// Records with a weak block whose object is null (target 2) run with no target (no seam for a dangling handle).
struct RrDetContext
{
    std::string log;
    int positions = 0;
    Vec3 p1{0, 0, 0}, p2{0, 0, 0}, t{0, 0, 0};
    bool mutate1 = false, mutate2 = false;
    int material = 0;
};
struct RrDetonationProbe : world::DefaultDetonationComp
{
    RrDetContext* context;
    RrDetonationProbe(world::DefaultDetonationCompTemplate* t, RrDetContext* c) : DefaultDetonationComp(t), context(c) {}
    void detonate(world::IObject* source, int material, Vec3 p, unsigned int tick, Vec3 n, world::CollisionFaceInfo* face) override
    {
        context->log += "component 0x48 " + std::string(source ? "nonnull" : "00000000") + " " + hex8(static_cast<unsigned int>(material)) +
                        " " + hex8(bitsOf(p.x)) + " " + hex8(bitsOf(p.y)) + " " + hex8(bitsOf(p.z)) + " " + hex8(tick) + " " +
                        hex8(bitsOf(n.x)) + " " + hex8(bitsOf(n.y)) + " " + hex8(bitsOf(n.z)) + " " + std::string(face ? "nonnull" : "00000000") + ";";
    }
};
struct RrDetTarget : world::GenericProjectile
{
    RrDetContext* context;
    RrDetTarget(world::GenericProjectileTemplate* t, RrDetContext* c) : GenericProjectile(t), context(c) { updateFlags(0x01000000u, 0); }
    const Vec3& getAbsolutePosition() const override
    {
        context->log += "target 0x6c;";
        if (context->mutate1) context->p1 = Vec3{-777.0f, 555.0f, -333.0f};
        return context->t;
    }
};
void runDetonationUpdate(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "poll_0x24", "seconds", "timer_0x28", "timer_0x30", "interval", "distance_tmpl_0x58",
                                      "owner1_x", "owner1_y", "owner1_z", "owner2_x", "owner2_y", "owner2_z",
                                      "target_x", "target_y", "target_z", "material", "target", "mutate1", "mutate2", 0 };
    static const char* const out[] = { "poll_0x24", "timer_0x28", "timer_0x30", "byte_0x2c", "calls", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    float v[15];
    for (int k = 0; k < 15; ++k) v[k] = floatBits(word(i[in[k]]));
    const int material = static_cast<int>(i["material"].number);
    const bool hasTarget = i["target"].number == 1, mutate1 = i["mutate1"].number != 0, mutate2 = i["mutate2"].number != 0;
    std::string expCalls;
    for (size_t k = 0; k < o["calls"].items.size(); ++k)
    {
        const Json& c = o["calls"][k];
        for (size_t j = 0; j < c.items.size(); ++j) expCalls += (j ? " " : "") + c[j].text;
        expCalls += ";";
    }
    std::string report;
    if (!childText(check, [=]() {
            RrDetContext& ctx = *new RrDetContext;
            ctx.p1 = Vec3{v[6], v[7], v[8]}; ctx.p2 = Vec3{v[9], v[10], v[11]}; ctx.t = Vec3{v[12], v[13], v[14]};
            ctx.mutate1 = mutate1; ctx.mutate2 = mutate2; ctx.material = material;
            RandomDistribution distribution{};
            // nothing below is destroyed: teardown order of the fixture, template and component is not under test
            retail_seam::ProjectileLifetimeFixture& fixture = *new retail_seam::ProjectileLifetimeFixture(0.0f, distribution);
            fixture.positionAnswers([](void* p) -> const Vec3& {
                RrDetContext& c = *static_cast<RrDetContext*>(p);
                c.log += "owner 0x6c;";
                return ++c.positions == 1 ? c.p1 : c.p2;
            }, [](void* p) {
                RrDetContext& c = *static_cast<RrDetContext*>(p);
                c.log += "owner 0xd0;";
                if (c.mutate2) c.p2 = Vec3{1234.0f, -4321.0f, 99.0f};
                return c.material;
            }, &ctx);
            RrDetTarget* target = new RrDetTarget(fixture.objectTemplate(), &ctx);   // never destroyed (child process)
            world::DefaultDetonationCompTemplate& objectTemplate = *new world::DefaultDetonationCompTemplate;
            objectTemplate.setEndEffect(fixture.objectTemplate());
            objectTemplate.setWaterEndEffect(fixture.objectTemplate());
            objectTemplate.setDetonateDistanceToTarget(v[5]);
            objectTemplate.setTriggerRadius(0.0f);
            *Vars::getFloat("weapon-detonationTriggerFreq", 0.25f) = v[4];
            *Vars::getInt("weapon-detonationDebug", 0) = 0;
            RrDetonationProbe* object = new RrDetonationProbe(&objectTemplate, &ctx);
            object->init(fixture.get());
            if (hasTarget) object->setTargetObject(target);
            object->*member(retail_seam::access::RrDetPoll{}) = v[0];
            object->*member(retail_seam::access::RrDet28{}) = v[2];
            object->*member(retail_seam::access::RrDet30{}) = v[3];
            object->*member(retail_seam::access::RrDet2C{}) = false;
            ctx.log.clear();
            ctx.positions = 0;
            object->updateComponent(v[1], 0);
            childReport(line2("poll", hex8(bitsOf(object->*member(retail_seam::access::RrDetPoll{})))) +
                        line2("t28", hex8(bitsOf(object->*member(retail_seam::access::RrDet28{})))) +
                        line2("t30", hex8(bitsOf(object->*member(retail_seam::access::RrDet30{})))) +
                        line2("b2c", (object->*member(retail_seam::access::RrDet2C{})) ? "1" : "0") +
                        line2("calls", ctx.log.empty() ? "-" : ctx.log));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("poll timer +0x24", o["poll_0x24"].text, r["poll"]);
    check.text("timer +0x28", o["timer_0x28"].text, r["t28"]);
    check.text("arming timer +0x30", o["timer_0x30"].text, r["t30"]);
    check.text("byte +0x2C", o["byte_0x2c"].number ? "1" : "0", r["b2c"]);
    check.text("call sequence (position / material queries, detonate arguments)", expCalls.empty() ? "-" : expCalls, r["calls"]);
#else
    check.pending("needs the projectile fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.checkHeight: SpawnObjectFireComp::checkHeight (ELF 0x0826DF10), whole function through
// retail_seam::checkSpawnHeight: the real component on the FireDelayFixture weapon. The weapon's player field (read by
// the tree's inline getPlayerByForce; a stubbed out-of-line call in the record, so that first record entry is not
// compared) holds a test player whose +0xA4 answers an object double; the object's +0x6C answers the record's
// position; heightmap double +0x6C / +0x98 (x, z) answer terrain and water; the object manager's +0x68 writes the
// record's hit count through its first argument (a non-zero count is a non-null hit object). Compared: the bool
// result, whether the ray was cast, and the ordered calls after getPlayerByForce.
#if BF2_RR_SEAMS && !defined(_WIN32)
struct HeightPlayer : RefillPlayerBoundary
{
    RrTrace* trace = nullptr;
    IObject* vehicle = nullptr;
    WeakPtr<IPlayer> self;
    HeightPlayer()
    {
        self.m_ctrl = static_cast<WeakPtr<IPlayer>::Ctrl*>(::operator new(sizeof(WeakPtr<IPlayer>::Ctrl)));
        self.m_ctrl->refCount = 1;
        self.m_ctrl->target = this;
    }
    WeakPtr<IPlayer> getWeakPtr() override { return self; }
    IObject* getDefaultVehicle() override { trace->add("player", 0xA4); return vehicle; }
};
struct HeightObject : RrObject
{
    Vec3 position;
    HeightObject(RrTrace& t) : RrObject(t, "soldier"), position() {}
    const Vec3& getAbsolutePosition() const override { rrTrace().add(rrLabel(), 0x6C); return position; }
};
struct HeightCluster : StrictIHeightmapCluster
{
    float terrain, water;
    HeightCluster(RrTrace& t, float a, float b) : StrictIHeightmapCluster(t, "heightmap"), terrain(a), water(b) {}
    float getHeightInWorldCoords(float x, float z) const override
    { rrTrace().add(rrLabel(), 0x6C, hex8(bitsOf(x)), hex8(bitsOf(z))); return terrain; }
    float getWaterLevelInWorldCoords(float x, float z) const override
    { rrTrace().add(rrLabel(), 0x98, hex8(bitsOf(x)), hex8(bitsOf(z))); return water; }
    using StrictIHeightmapCluster::getHeightInWorldCoords;
    using StrictIHeightmapCluster::getWaterLevelInWorldCoords;
};
struct HeightRay : ObjectManager
{
    RrTrace* trace = nullptr;
    unsigned int hits = 0;
    bool intersectLine(IObject*& hitObject, Vec3&, Vec3&, int&, const Vec3&, const Vec3&, ObjectPredicator*, bool, bool,
                       bool, bool, unsigned int) override
    {
        trace->add("collision", 0x68);
        hitObject = reinterpret_cast<IObject*>(static_cast<uintptr_t>(hits));
        return false;   // the extraction fake's answer (eax 0) whatever it writes to the hit output
    }
};
#endif
void runCheckHeight(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "hits", "terrain", "water", "x", "y", "z", 0 };
    static const char* const out[] = { "calls", "eax", "raycast", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, o["calls"], retail)) return;
    if (retail.empty() || retail.front().empty() || retail.front()[0] != "getPlayerByForce")
    {
        check.text("first recorded call", "getPlayerByForce", retail.empty() || retail.front().empty() ? "-" : retail.front()[0]);
        return;
    }
    retail.erase(retail.begin());
    const unsigned int hits = static_cast<unsigned int>(i["hits"].number);
    const float terrain = floatBits(word(i["terrain"])), water = floatBits(word(i["water"]));
    const Vec3 position{floatBits(word(i["x"])), floatBits(word(i["y"])), floatBits(word(i["z"]))};
    std::string report;
    const auto body = [=]() {
            RrTrace trace;
            RandomDistribution distribution{};
            retail_seam::FireDelayFixture weapon(1, distribution);
            HeightPlayer player;
            player.trace = &trace;
            HeightObject soldier(trace);
            soldier.position = position;
            player.vehicle = &soldier;
            weapon.owner()->setPlayer(&player);
            SpawnObjectFireCompTemplate objectTemplate;
            SpawnObjectFireComp object(&objectTemplate);
            object.setObject(weapon.owner());
            object.WeaponComp::init(weapon.owner());   // this +0x0C (m_initObject): the firearm
            HeightCluster cluster(trace, terrain, water);
            HeightRay* ray = new HeightRay;   // never released (child process)
            ray->trace = &trace;
            ray->hits = hits;
            trace.entries.clear();
            const bool result = retail_seam::checkSpawnHeight(object, cluster, *ray);
            bool cast = false;
            for (size_t k = 0; k < trace.entries.size(); ++k) cast = cast || trace.entries[k][0] == "collision";
            childReport(line2("result", result ? "1" : "0") + line2("raycast", cast ? "1" : "0") +
                        line2("calls", joinCalls(trace.entries)));
        };
    if (!childText(check, body, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.integer("result (al)", static_cast<long long>(o["eax"].number) & 0xFF, std::strtoll(r["result"].c_str(), 0, 10));
    check.integer("ray cast", o["raycast"].boolean ? 1 : 0, std::strtoll(r["raycast"].c_str(), 0, 10));
    check.text("ordered calls after getPlayerByForce", joinCalls(retail), r["calls"]);
#else
    check.pending("needs the component fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.followSegment: DefaultFollowComp::followTarget fragment 0x08295F50..0x08296149 through
// retail_seam::followIntermediates, which composes the production helpers of the fragment (first difference, arrival
// time, prediction, distance) for the node-present path: o = owner position, t1 / t2 = the target's first and second
// position answers, v = owner +0x23C, w = root node +0x14C, k = the prediction factor. The node-absent path
// (direction = d1, distance of d1) goes through the same helpers with a prediction that adds exactly zero
// (second target = first, w = 0, k = 0, v = (1, 0, 0)), valid while the arrival time |d1| is finite; otherwise the
// case stays pending. Compared: direction, stored distance, and with a node the arrival time and predicted position.
// The recorded virtual-call order is not observable through this seam.
void runFollowSegment(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "k", "node", "o_x", "o_y", "o_z", "t1_x", "t1_y", "t1_z", "t2_x", "t2_y", "t2_z",
                                      "v_x", "v_y", "v_z", "w_x", "w_y", "w_z", 0 };
    static const char* const out[] = { "direction", "distance", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32) && DEDICATED
    const Json& i = record["in"];
    const Json& o = record["out"];
    const auto v3 = [&](const char* p) {
        const std::string s(p);
        return Vec3{floatBits(word(i[(s + "_x").c_str()])), floatBits(word(i[(s + "_y").c_str()])),
                    floatBits(word(i[(s + "_z").c_str()]))};
    };
    const bool node = i["node"].number != 0;
    const Vec3 origin = v3("o"), first = v3("t1");
    retail_seam::FollowIntermediates got;
    if (node)
    {
        if (!needMember(check, o, "time", 's') || !need(check, o, "predicted", Json::Array)) return;
        got = retail_seam::followIntermediates(origin, first, v3("t2"), v3("v"), v3("w"), floatBits(word(i["k"])));
        check.text("arrival time [ebp-0x184]", o["time"].text, hex8(bitsOf(got.arrivalTime)));
        check.text("predicted position [ebp-0x78..-0x70]",
                   o["predicted"][0].text + " " + o["predicted"][1].text + " " + o["predicted"][2].text,
                   hex8(bitsOf(got.predictedPosition.x)) + " " + hex8(bitsOf(got.predictedPosition.y)) + " " +
                       hex8(bitsOf(got.predictedPosition.z)));
    }
    else
    {
        got = retail_seam::followIntermediates(origin, first, first, Vec3{1, 0, 0}, Vec3{0, 0, 0}, 0.0f);
        if (!std::isfinite(got.arrivalTime))
        {
            check.pending("node-absent path with a non-finite first difference: no seam for that path");
            return;
        }
    }
    check.text("direction [ebp-0x48..-0x40]", o["direction"][0].text + " " + o["direction"][1].text + " " + o["direction"][2].text,
               hex8(bitsOf(got.direction.x)) + " " + hex8(bitsOf(got.direction.y)) + " " + hex8(bitsOf(got.direction.z)));
    check.text("stored distance [ebp-0x188]", o["distance"].text, hex8(bitsOf(got.distance)));
#else
    check.pending("needs retail_seam::followIntermediates (BF2_RR_SEAMS, native dedicated)");
#endif
}

// ---- arith.positionalPhysics: PhysicsNode::updatePositionalPhysics (ELF 0x0835FBC0), whole function on a real node
// (retail_seam::setPhysicsMotion for the raw fields, exchangePhysicsTuning for the two damping globals) whose
// +0x70 / +0x48 / +0x4C answer as the record's fake: addPositionalSpeed records its vector (at the second call also
// the acceleration and friction fields) and adds it to the speed lane by lane at binary32; getAbsolutePosition
// answers the record's position; setAbsolutePosition records its vector. Under-water depth 0 (constructor value).
// Compared: the ordered calls with their vectors, both fields at the second add, speed and integration velocity
// after the call, and that acceleration, friction and both local speeds are cleared.
#if BF2_RR_SEAMS && !defined(_WIN32)
std::string vecText(const Vec3& v) { return hex8(bitsOf(v.x)) + " " + hex8(bitsOf(v.y)) + " " + hex8(bitsOf(v.z)); }
std::string vecJson(const Json& a) { return a[0].text + " " + a[1].text + " " + a[2].text; }
std::vector<std::string> vecWords(const char* label, const char* slot, const Vec3& v)
{
    std::vector<std::string> e;
    e.push_back(label); e.push_back(slot);
    e.push_back(hex8(bitsOf(v.x))); e.push_back(hex8(bitsOf(v.y))); e.push_back(hex8(bitsOf(v.z)));
    return e;
}
// Strict node base for the physics probes: every IPhysicsNode virtual (slots +0x18..+0x1BC) is overridden; while
// armed (only around the function under test) a call that the probe does not configure enters the call trace as
// {"node", slot, "unexpected"} and then runs the real body, so the trace comparison fails exactly as the extraction
// fake, which answers only its configured slots, would have refused the call. Configured callbacks override these.
template <class Base>
struct StrictNode : Base
{
    mutable std::vector<std::vector<std::string> > calls;
    bool armed = false;
    void unexpected(const char* slot) const
    {
        if (armed) calls.push_back(std::vector<std::string>{"node", slot, "unexpected"});
    }
#define RR_STRICT_NODE(R, N, P, A, C, S) R N P C override { unexpected(S); return Base::N A; }
    RR_STRICT_NODE(void, setEnabled, (bool a0), (a0), , "0x18")
    RR_STRICT_NODE(bool, getEnabled, (), (), const, "0x1c")
    RR_STRICT_NODE(void, setIsDamaged, (bool a0), (a0), , "0x20")
    RR_STRICT_NODE(bool, getIsDamaged, (), (), const, "0x24")
    RR_STRICT_NODE(void, setObject, (IObject* a0), (a0), , "0x28")
    RR_STRICT_NODE(IObject*, getObject, (), (), const, "0x2c")
    RR_STRICT_NODE(void, setParent, (IPhysicsNode* a0), (a0), , "0x30")
    RR_STRICT_NODE(IPhysicsNode*, getParent, (), (), const, "0x34")
    RR_STRICT_NODE(float, getBoundingRadius, (), (), const, "0x38")
    RR_STRICT_NODE(const Mat4&, getAbsoluteTransformation, (), (), const, "0x3c")
    RR_STRICT_NODE(void, setAbsoluteTransformation, (const Mat4& a0), (a0), , "0x40")
    RR_STRICT_NODE(const Mat4&, getRelativeTransformation, (), (), const, "0x44")
    RR_STRICT_NODE(const Vec3&, getAbsolutePosition, (), (), const, "0x48")
    RR_STRICT_NODE(void, setAbsolutePosition, (const Vec3& a0), (a0), , "0x4c")
    RR_STRICT_NODE(const Mat4&, getPrevTransformation, (), (), const, "0x50")
    RR_STRICT_NODE(void, setPrevTransformation, (const Mat4& a0), (a0), , "0x54")
    RR_STRICT_NODE(void, setOldPosition, (const Vec3& a0), (a0), , "0x58")
    RR_STRICT_NODE(const Vec3&, getRelativePosition, (), (), const, "0x5c")
    RR_STRICT_NODE(const Vec3&, getPositionalSpeed, (), (), const, "0x60")
    RR_STRICT_NODE(const Vec3&, getRotationalSpeed, (), (), const, "0x64")
    RR_STRICT_NODE(void, setPositionalSpeed, (const Vec3& a0), (a0), , "0x68")
    RR_STRICT_NODE(void, setRotationalSpeed, (const Vec3& a0), (a0), , "0x6c")
    RR_STRICT_NODE(void, addPositionalSpeed, (const Vec3& a0), (a0), , "0x70")
    RR_STRICT_NODE(void, addRotationalSpeed, (const Vec3& a0), (a0), , "0x74")
    RR_STRICT_NODE(void, setPositionalAcceleration, (const Vec3& a0), (a0), , "0x78")
    RR_STRICT_NODE(void, setRotationalAcceleration, (const Vec3& a0), (a0), , "0x7c")
    RR_STRICT_NODE(void, setPositionalFriction, (const Vec3& a0), (a0), , "0x80")
    RR_STRICT_NODE(void, setRotationalFriction, (const Vec3& a0), (a0), , "0x84")
    RR_STRICT_NODE(void, addSpeedAtAbsolutePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x88")
    RR_STRICT_NODE(void, addSpeedAtRelativePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x8c")
    RR_STRICT_NODE(void, addAccelerationAtAbsolutePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x90")
    RR_STRICT_NODE(void, addAccelerationAtRelativePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x94")
    RR_STRICT_NODE(void, addFrictionAtAbsolutePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x98")
    RR_STRICT_NODE(void, addPositionalAccelerationToRootParent, (const Vec3& a0), (a0), , "0x9c")
    RR_STRICT_NODE(void, addRotationalAccelerationAtAbsolutePosition, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0xa0")
    RR_STRICT_NODE(const Vec3&, getTangentSpeed, (const Vec3& a0), (a0), , "0xa4")
    RR_STRICT_NODE(const Vec3&, getTangentAcceleration, (const Vec3& a0), (a0), , "0xa8")
    RR_STRICT_NODE(const Vec3&, getPositionalAcceleration, (), (), const, "0xac")
    RR_STRICT_NODE(const Vec3&, getRotationalAcceleration, (), (), const, "0xb0")
    RR_STRICT_NODE(const Vec3&, getPositionalFriction, (), (), const, "0xb4")
    RR_STRICT_NODE(const Vec3&, getRotationalFriction, (), (), const, "0xb8")
    RR_STRICT_NODE(void, updatePhysics, (float a0), (a0), , "0xbc")
    RR_STRICT_NODE(void, setDrag, (float a0), (a0), , "0xc0")
    RR_STRICT_NODE(float, getDrag, (), (), const, "0xc4")
    RR_STRICT_NODE(void, setDragOffset, (const Vec3& a0), (a0), , "0xc8")
    RR_STRICT_NODE(const Vec3&, getDragOffset, (), (), const, "0xcc")
    RR_STRICT_NODE(void, setDragModifier, (const Vec3& a0), (a0), , "0xd0")
    RR_STRICT_NODE(const Vec3&, getDragModifier, (), (), const, "0xd4")
    RR_STRICT_NODE(void, setMass, (float a0), (a0), , "0xd8")
    RR_STRICT_NODE(float, getMass, (), (), const, "0xdc")
    RR_STRICT_NODE(void, setCenterOfMassOffset, (const Vec3& a0), (a0), , "0xe0")
    RR_STRICT_NODE(const Vec3&, getCenterOfMassOffset, (), (), const, "0xe4")
    RR_STRICT_NODE(void, setCenterOfCollisionOffset, (const Vec3& a0), (a0), , "0xe8")
    RR_STRICT_NODE(const Vec3&, getCenterOfCollisionOffset, (), (), const, "0xec")
    RR_STRICT_NODE(void, setInertiaModifier, (const Vec3& a0), (a0), , "0xf0")
    RR_STRICT_NODE(const Vec3&, getInertiaModifier, (), (), const, "0xf4")
    RR_STRICT_NODE(void, setGravityModifier, (float a0), (a0), , "0xf8")
    RR_STRICT_NODE(float, getGravityModifier, (), (), const, "0xfc")
    RR_STRICT_NODE(void, setHasSeparatePhysicsUpdate, (bool a0), (a0), , "0x100")
    RR_STRICT_NODE(bool, getHasSeparatePhysicsUpdate, (), (), const, "0x104")
    RR_STRICT_NODE(void, setUnderWater, (float a0), (a0), , "0x108")
    RR_STRICT_NODE(float, getUnderWater, (), (), const, "0x10c")
    RR_STRICT_NODE(void, setUnderwaterYComponent, (float a0), (a0), , "0x110")
    RR_STRICT_NODE(bool, getIsTreadingWater, (), (), const, "0x114")
    RR_STRICT_NODE(void, reset, (bool a0), (a0), , "0x118")
    RR_STRICT_NODE(bool, getIsSleeping, (), (), const, "0x11c")
    RR_STRICT_NODE(void, setIsSleeping, (), (), , "0x120")
    RR_STRICT_NODE(void, setSleepiness, (int a0), (a0), , "0x124")
    RR_STRICT_NODE(int, getSleepiness, (), (), const, "0x128")
    RR_STRICT_NODE(void, setIsSleepier, (), (), , "0x12c")
    RR_STRICT_NODE(void, setIsAwake, (), (), , "0x130")
    RR_STRICT_NODE(bool, getIsMobile, (), (), const, "0x134")
    RR_STRICT_NODE(bool, getIsPoint, (), (), const, "0x138")
    RR_STRICT_NODE(void, initLatencyCompensation, (), (), , "0x13c")
    RR_STRICT_NODE(bool, hasLatencyCompensation, (), (), , "0x140")
    RR_STRICT_NODE(void, updateLatencyState, (), (), , "0x144")
    RR_STRICT_NODE(const Mat4&, getLatencyCompensatedTransformation, (float a0, int* a1), (a0, a1), , "0x148")
    RR_STRICT_NODE(const Vec3&, getAbsolutePositionalSpeed, (), (), , "0x14c")
    RR_STRICT_NODE(IPhysicsNode*, getRootNode, (), (), , "0x150")
    RR_STRICT_NODE(void, setHandleCollisionSpeed, (float a0), (a0), , "0x154")
    RR_STRICT_NODE(float, getHandleCollisionSpeed, (), (), const, "0x158")
    RR_STRICT_NODE(const Vec3&, getInverseInertia, (), (), , "0x15c")
    RR_STRICT_NODE(void, addRelativeImpulse, (const Vec3& a0, const Vec3& a1), (a0, a1), , "0x160")
    RR_STRICT_NODE(void, setFloaterMod, (float a0), (a0), , "0x164")
    RR_STRICT_NODE(float, getFloaterMod, (), (), const, "0x168")
    RR_STRICT_NODE(const Vec3&, getLinearIntegrationVelocity, (), (), const, "0x16c")
    RR_STRICT_NODE(void, setLinearIntegrationVelocity, (const Vec3& a0), (a0), , "0x170")
    RR_STRICT_NODE(const Vec3&, getAngularIntegrationVelocity, (), (), const, "0x174")
    RR_STRICT_NODE(void, setAngularIntegrationVelocity, (const Vec3& a0), (a0), , "0x178")
    RR_STRICT_NODE(void, setTreeCollisionRadius, (float a0), (a0), , "0x17c")
    RR_STRICT_NODE(float, getTreeCollisionRadius, (), (), const, "0x180")
    RR_STRICT_NODE(void, postFrameUpdate, (), (), , "0x184")
    RR_STRICT_NODE(void, setLocalLinearSpeed, (const Vec3& a0), (a0), , "0x188")
    RR_STRICT_NODE(const Vec3&, getLocalLinearSpeed, (), (), const, "0x18c")
    RR_STRICT_NODE(void, setLocalAngularSpeed, (const Vec3& a0), (a0), , "0x190")
    RR_STRICT_NODE(const Vec3&, getLocalAngularSpeed, (), (), const, "0x194")
    RR_STRICT_NODE(void, setOtherCollisionLod, (int a0), (a0), , "0x198")
    RR_STRICT_NODE(int, getOtherCollisionLod, (), (), const, "0x19c")
    RR_STRICT_NODE(bool, getShouldGravityCompensateOnContact, (), (), const, "0x1a0")
    RR_STRICT_NODE(void, setHasContact, (bool a0), (a0), , "0x1a4")
    RR_STRICT_NODE(bool, getHasContact, (), (), const, "0x1a8")
    RR_STRICT_NODE(void, setIsInAir, (bool a0), (a0), , "0x1ac")
    RR_STRICT_NODE(bool, getIsInAir, (), (), const, "0x1b0")
    RR_STRICT_NODE(void, setSleepTimeout, (int a0), (a0), , "0x1b4")
    RR_STRICT_NODE(void, setIsPlatformPhysics, (bool a0), (a0), , "0x1b8")
    RR_STRICT_NODE(bool, getIsPlatformPhysics, (), (), const, "0x1bc")
#undef RR_STRICT_NODE
};
struct PositionalProbe : StrictNode<PhysicsNode>
{
    Vec3 position;
    int adds = 0;
    retail_seam::PhysicsMotion atSecond{};
    const Vec3& getAbsolutePosition() const override { calls.push_back(std::vector<std::string>{"node", "0x48"}); return position; }
    void setAbsolutePosition(const Vec3& value) override { calls.push_back(vecWords("node", "0x4c", value)); }
    void addPositionalSpeed(const Vec3& value) override
    {
        calls.push_back(vecWords("node", "0x70", value));
        if (++adds == 2) atSecond = retail_seam::physicsMotion(*this);
        m_positionalSpeed.x += value.x; m_positionalSpeed.y += value.y; m_positionalSpeed.z += value.z;
    }
};
#endif
void runPositionalPhysics(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "acc_x", "acc_y", "acc_z", "fric_x", "fric_y", "fric_z", "local_x", "local_y", "local_z",
                                      "speed_x", "speed_y", "speed_z", "pos_x", "pos_y", "pos_z", "dt", "damping", "ydamping", 0 };
    static const char* const out[] = { "speed", "integration", "calls", "acc_at_add2", "fric_at_add2", "cleared", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    const auto f = [&](const char* k) { return floatBits(word(i[k])); };
    const auto v3 = [&](const char* p) {
        const std::string s(p);
        return Vec3{f((s + "_x").c_str()), f((s + "_y").c_str()), f((s + "_z").c_str())};
    };
    const Vec3 acc = v3("acc"), fric = v3("fric"), local = v3("local"), speed = v3("speed"), pos = v3("pos");
    const float dt = f("dt"), damping = f("damping"), ydamping = f("ydamping");
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, o["calls"], retail)) return;
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            PositionalProbe node;
            node.position = pos;
            const float filler = floatBits(0xa5a5a5a5u);
            const auto tuning = retail_seam::exchangePhysicsTuning({damping, 0.5f, 0.5f, ydamping, 0.1f});
            retail_seam::setPhysicsMotion(node, {speed, acc, local, Vec3{filler, filler, filler}, fric, Vec3{1, 2, 3}, true, false});
            node.armed = true;
            node.updatePositionalPhysics(dt);
            node.armed = false;
            retail_seam::exchangePhysicsTuning(tuning);
            const retail_seam::PhysicsMotion after = retail_seam::physicsMotion(node);
            bool cleared = true;
            for (const Vec3* p : {&after.acceleration, &after.friction, &after.localLinear, &after.localAngular})
                cleared = cleared && bitsOf(p->x) == 0 && bitsOf(p->y) == 0 && bitsOf(p->z) == 0;
            childReport(line2("speed", vecText(after.speed)) + line2("integration", vecText(after.integration)) +
                        line2("acc2", node.adds >= 2 ? vecText(node.atSecond.acceleration) : "-") +
                        line2("fric2", node.adds >= 2 ? vecText(node.atSecond.friction) : "-") +
                        line2("cleared", cleared ? "1" : "0") + line2("calls", joinCalls(node.calls)));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("ordered calls (+0x70 vectors, +0x48, +0x4C vector)", joinCalls(retail), r["calls"]);
    check.text("acceleration +0x2C at the second add", o["acc_at_add2"].kind == Json::Array ? vecJson(o["acc_at_add2"]) : "-", r["acc2"]);
    check.text("friction +0xC4 at the second add", o["fric_at_add2"].kind == Json::Array ? vecJson(o["fric_at_add2"]) : "-", r["fric2"]);
    check.text("speed +0x20 after", vecJson(o["speed"]), r["speed"]);
    check.text("integration velocity +0x44 after", vecJson(o["integration"]), r["integration"]);
    check.integer("accumulators cleared", o["cleared"].boolean ? 1 : 0, std::strtoll(r["cleared"].c_str(), 0, 10));
#else
    check.pending("needs the physics_state seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.sleepHistory: PhysicsNode::updatePhysics (ELF 0x0835D6C0), whole function on the sleeping path, on a real
// node (retail_seam::setPhysicsHistory; rotational speed +0x94 written raw through retail_seam::physicsRotationalSpeed,
// so components below the setter's snap stay as recorded) whose virtuals answer
// as the record's fake: getRootNode the node itself, getIsSleeping true, getSleepiness 0, getAbsolutePosition the
// record's position; setIsAwake / setIsSleepier / setSleepiness / reset / getObject are recorded. The object is the
// fixture's projectile (its template is not the soldier template) with a PointResponsePhysics, whose class ends
// the function as the record's response fake does. Compared: the history after the call, the decision and the
// node's ordered virtual calls.
#if BF2_RR_SEAMS && !defined(_WIN32)
struct SleepProbe : StrictNode<PhysicsNode>
{
    Vec3 position;
    void note(const char* slot) const { calls.push_back(std::vector<std::string>{"node", slot}); }
    IPhysicsNode* getRootNode() override { note("0x150"); return this; }
    IObject* getObject() const override { note("0x2c"); return PhysicsNode::getObject(); }
    const Vec3& getAbsolutePosition() const override { note("0x48"); return position; }
    bool getIsSleeping() const override { note("0x11c"); return true; }
    int getSleepiness() const override { note("0x128"); return 0; }
    void setSleepiness(int) override { note("0x124"); }
    void setIsAwake() override { note("0x130"); }
    void setIsSleepier() override { note("0x12c"); }
    void reset(bool) override { note("0x118"); }
};
#endif
void runSleepHistory(const Json& record, CaseCheck& check)
{
    static const char* const out[] = { "old_after", "sum3", "ring3", "index3", "sum5", "ring5", "index5", "decision", "calls", 0 };
    if (!needInOut(check, record) || !needKeys(check, record["out"], out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    const auto f = [&](const std::string& k) { return floatBits(word(i[k.c_str()])); };
    const auto v3 = [&](const std::string& p) { return Vec3{f(p + "_x"), f(p + "_y"), f(p + "_z")}; };
    retail_seam::PhysicsHistory history{};
    history.oldPosition = v3("old");
    history.linearSum = v3("sum3");
    history.angularSum = v3("sum5");
    for (int k = 0; k < 3; ++k) history.linear[k] = v3("ring3_" + std::to_string(k));
    for (int k = 0; k < 5; ++k) history.angular[k] = v3("ring5_" + std::to_string(k));
    history.linearIndex = static_cast<int>(i["index3"].number);
    history.angularIndex = static_cast<int>(i["index5"].number);
    history.initialized = true;
    const Vec3 pos = v3("pos"), rot = v3("rot");
    const float dt = f("dt"), sleep = f("sleep"), rotSleep = f("rot_sleep");
    std::vector<std::vector<std::string> > retailAll, retail;
    if (!recordedCalls(check, o["calls"], retailAll)) return;
    for (size_t k = 0; k < retailAll.size(); ++k)
        if (!retailAll[k].empty() && retailAll[k][0] == "node") retail.push_back(retailAll[k]);
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            environment.get()->setComponent(IID_IResponsePhysics, new PointResponsePhysics);   // never released (child)
            SleepProbe node;
            node.setObject(environment.get());
            node.PhysicsNode::setSleepiness(0);
            retail_seam::physicsRotationalSpeed(node) = rot;
            const Vec3 rotRead = retail_seam::physicsRotationalSpeed(node);
            retail_seam::setPhysicsHistory(node, history);
            node.position = pos;
            const auto tuning = retail_seam::exchangePhysicsTuning({0.99f, sleep, rotSleep, 0.5f, 0.1f});
            node.calls.clear();
            node.armed = true;
            node.PhysicsNode::updatePhysics(dt);    // the entry itself, not through the strict +0xBC override
            node.armed = false;
            retail_seam::exchangePhysicsTuning(tuning);
            const retail_seam::PhysicsHistory h = retail_seam::physicsHistory(node);
            std::string ring3, ring5;
            for (int k = 0; k < 3; ++k) ring3 += (k ? " " : "") + vecText(h.linear[k]);
            for (int k = 0; k < 5; ++k) ring5 += (k ? " " : "") + vecText(h.angular[k]);
            std::string decision = "-";
            for (size_t k = 0; k < node.calls.size(); ++k)
                if (node.calls[k][1] == "0x130" || node.calls[k][1] == "0x12c") decision = node.calls[k][1];
            childReport(line2("rot", vecText(rotRead)) + line2("old", vecText(h.oldPosition)) + line2("sum3", vecText(h.linearSum)) +
                        line2("ring3", ring3) + line2("index3", std::to_string(h.linearIndex)) +
                        line2("sum5", vecText(h.angularSum)) + line2("ring5", ring5) +
                        line2("index5", std::to_string(h.angularIndex)) + line2("decision", decision) +
                        line2("calls", joinCalls(node.calls)));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    std::string ring3, ring5;
    for (int k = 0; k < 3; ++k) ring3 += (k ? " " : "") + vecJson(o["ring3"][k]);
    for (int k = 0; k < 5; ++k) ring5 += (k ? " " : "") + vecJson(o["ring5"][k]);
    check.text("rotational speed +0x94 as set (raw)", vecText(rot), r["rot"]);
    check.text("old position +0x148 after", vecJson(o["old_after"]), r["old"]);
    check.text("linear sum +0x1A0", vecJson(o["sum3"]), r["sum3"]);
    check.text("linear ring +0x1AC", ring3, r["ring3"]);
    check.integer("linear index +0x1D0", static_cast<long long>(o["index3"].number), std::strtoll(r["index3"].c_str(), 0, 10));
    check.text("angular sum +0x154", vecJson(o["sum5"]), r["sum5"]);
    check.text("angular ring +0x160", ring5, r["ring5"]);
    check.integer("angular index +0x19C", static_cast<long long>(o["index5"].number), std::strtoll(r["index5"].c_str(), 0, 10));
    check.text("sleep decision (+0x130 awake / +0x12C sleepier)", o["decision"].text, r["decision"]);
    check.text("ordered virtual calls on the node", joinCalls(retail), r["calls"]);
#else
    check.pending("needs the physics_state seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.rotationalPhysics / arith.rotationTransform: PhysicsNode::updateRotationalPhysics (ELF 0x0835FFA0),
// whole function on a real node (retail_seam::setPhysicsMotion for the local angular speed,
// setPhysicsAngularMotion for +0x94/+0xA0/+0xD0/+0xB8/+0x110/+0xF4, exchangeAngularTuning for the damping and
// inertia-scale globals) whose virtuals answer as the record's fake: getInverseInertia the record's vector,
// getAbsoluteTransformation the node's own matrix, addRotationalSpeed records its vector (at the second call
// also the acceleration and friction) and adds it at binary32, setAbsoluteTransformation is recorded.
// Under-water depth 0 (constructor value). rotationalPhysics compares the calls with their vectors, both fields
// at the second add, speed, integration velocity and inertia modifier after the call, the cleared
// accumulators and the counter. rotationTransform compares this tree's Mat4::rotMult on the record's own rotMult
// inputs with the retail matrix (exact), then the node's matrix after the whole function (the record's
// tolerance: the rotation comes from sinf/cosf). setRotateAboutLine's angle and axis are recorded but not
// observable here (a free function called directly).
#if BF2_RR_SEAMS && !defined(_WIN32)
struct RotationalProbe : StrictNode<PhysicsNode>
{
    Vec3 inverse;
    Mat4 matrix;
    int adds = 0;
    retail_seam::AngularMotion atSecond{};
    const Vec3& getInverseInertia() override { calls.push_back(std::vector<std::string>{"node", "0x15c"}); return inverse; }
    const Mat4& getAbsoluteTransformation() const override { calls.push_back(std::vector<std::string>{"node", "0x3c"}); return matrix; }
    void setAbsoluteTransformation(const Mat4&) override { calls.push_back(std::vector<std::string>{"node", "0x40"}); }
    void addRotationalSpeed(const Vec3& value) override
    {
        calls.push_back(vecWords("node", "0x74", value));
        retail_seam::AngularMotion motion = retail_seam::physicsAngularMotion(*this);
        if (++adds == 2) atSecond = motion;
        motion.speed.x += value.x; motion.speed.y += value.y; motion.speed.z += value.z;
        retail_seam::setPhysicsAngularMotion(*this, motion);
    }
};
std::string matText(const float* m, int count)
{
    std::string s;
    for (int k = 0; k < count; ++k) s += (k ? " " : "") + hex8(bitsOf(m[k]));
    return s;
}
std::string matJson(const Json& a)
{
    std::string s;
    for (size_t k = 0; k < a.items.size(); ++k) s += (k ? " " : "") + a[k].text;
    return s;
}
// Runs the whole function in a child; the report carries the state after the call and the node's matrix.
bool runRotationalChild(const Json& record, CaseCheck& check, std::string& report)
{
    const Json& i = record["in"];
    const auto f = [&](const std::string& k) { return floatBits(word(i[k.c_str()])); };
    const auto v3 = [&](const std::string& p) { return Vec3{f(p + "_x"), f(p + "_y"), f(p + "_z")}; };
    const Vec3 acc = v3("acc"), fric = v3("fric"), inertia = v3("inertia"), local = v3("local"), speed = v3("speed"),
               inv = v3("inv");
    Mat4 matrix;
    for (int k = 0; k < 16; ++k) matrix.m[k] = f("m" + std::to_string(k));
    const float dt = f("dt"), iscale = f("iscale"), damping = f("damping");
    return childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            RotationalProbe node;
            node.inverse = inv;
            node.matrix = matrix;
            const Vec3 zero{0, 0, 0};
            const float filler = floatBits(0xa5a5a5a5u);
            retail_seam::setPhysicsMotion(node, {zero, zero, zero, zero, zero, local, true, false});
            retail_seam::setPhysicsAngularMotion(node, {speed, acc, fric, Vec3{filler, filler, filler}, inertia, 0x55});
            const auto tuning = retail_seam::exchangeAngularTuning({damping, 0.25f, iscale});
            node.armed = true;
            node.updateRotationalPhysics(dt);
            node.armed = false;
            retail_seam::exchangeAngularTuning(tuning);
            const retail_seam::AngularMotion after = retail_seam::physicsAngularMotion(node);
            const bool cleared = bitsOf(after.acceleration.x) == 0 && bitsOf(after.acceleration.y) == 0 &&
                                 bitsOf(after.acceleration.z) == 0 && bitsOf(after.friction.x) == 0 &&
                                 bitsOf(after.friction.y) == 0 && bitsOf(after.friction.z) == 0;
            childReport(line2("speed", vecText(after.speed)) + line2("integration", vecText(after.integration)) +
                        line2("inertia", vecText(after.inertia)) +
                        line2("acc2", node.adds >= 2 ? vecText(node.atSecond.acceleration) : "-") +
                        line2("fric2", node.adds >= 2 ? vecText(node.atSecond.friction) : "-") +
                        line2("cleared", cleared ? "1" : "0") + line2("counter", std::to_string(after.counter)) +
                        line2("calls", joinCalls(node.calls)) + line2("matrix", matText(node.matrix.m, 16)));
        }, report);
}
#endif
void runRotationalPhysics(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "acc_x", "fric_x", "inertia_x", "local_x", "speed_x", "inv_x", "m0", "m15", "dt",
                                      "iscale", "damping", 0 };
    static const char* const out[] = { "speed", "integration", "inertia", "calls", "acc_at_add2", "fric_at_add2",
                                       "cleared", "counter", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& o = record["out"];
    std::vector<std::vector<std::string> > retail;
    if (!recordedCalls(check, o["calls"], retail)) return;
    std::string report;
    if (!runRotationalChild(record, check, report)) return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("ordered calls (+0x15C, +0x3C, +0x74 vectors, +0x40)", joinCalls(retail), r["calls"]);
    check.text("acceleration +0xA0 at the second add", o["acc_at_add2"].kind == Json::Array ? vecJson(o["acc_at_add2"]) : "-", r["acc2"]);
    check.text("friction +0xD0 at the second add", o["fric_at_add2"].kind == Json::Array ? vecJson(o["fric_at_add2"]) : "-", r["fric2"]);
    check.text("rotational speed +0x94 after", vecJson(o["speed"]), r["speed"]);
    check.text("angular integration velocity +0xB8 after", vecJson(o["integration"]), r["integration"]);
    check.text("inertia modifier +0x110 after", vecJson(o["inertia"]), r["inertia"]);
    check.integer("accumulators cleared", o["cleared"].boolean ? 1 : 0, std::strtoll(r["cleared"].c_str(), 0, 10));
    check.integer("counter +0xF4", static_cast<long long>(o["counter"].number), std::strtoll(r["counter"].c_str(), 0, 10));
#else
    check.pending("needs the movement_state / physics_state seams (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

void runRotationTransform(const Json& record, CaseCheck& check)
{
    static const char* const out[] = { "rotation_args", "rotmult_before", "rotmult_rotation", "matrix_after", 0 };
    if (!needInOut(check, record) || !needKeys(check, record["out"], out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& o = record["out"];
    if (o["rotmult_before"].kind == Json::Array)
    {
        Mat4 before, rotation, product;
        for (int k = 0; k < 16; ++k)
        {
            before.m[k] = floatBits(word(o["rotmult_before"][k]));
            rotation.m[k] = floatBits(word(o["rotmult_rotation"][k]));
        }
        product = before;   // rotMult writes the nine rotation elements; the rest keep this matrix
        product.rotMult(before, rotation);
        check.text("Mat4::rotMult on the record's inputs (ELF 0x083B75D0)", matJson(o["matrix_after"]), matText(product.m, 16));
    }
    std::string report;
    if (!runRotationalChild(record, check, report)) return;
    std::map<std::string, std::string> r = reportMap(report);
    float after[16];
    std::istringstream words(r["matrix"]);
    for (int k = 0; k < 16; ++k)
    {
        std::string w;
        words >> w;
        after[k] = floatBits(static_cast<unsigned int>(std::strtoul(w.c_str(), 0, 16)));
    }
    check.floats("node matrix after the whole function", o["matrix_after"], after, 16);
#else
    check.pending("needs the movement_state / physics_state seams (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.pointPositional: PointPhysicsNode::updatePositionalPhysics (ELF 0x08362990), whole function on a real
// point node (retail_seam::setPointMotion for +0x20/+0x2C/+0x38/+0x44 and enabled) whose addPositionalSpeed records
// its vector and adds it at binary32. The object is the fixture's projectile (no parent): its position is set
// before the call and read back after it, which is the vector the record's object fake received through +0x70.
// Compared: the node's ordered calls with their vectors, the position written, speed and integration velocity
// after the call, and that acceleration and local linear speed are cleared.
#if BF2_RR_SEAMS && !defined(_WIN32)
struct PointProbe : StrictNode<PointPhysicsNode>
{
    void addPositionalSpeed(const Vec3& value) override
    {
        calls.push_back(vecWords("node", "0x70", value));
        retail_seam::PointMotion motion = retail_seam::pointMotion(*this);
        motion.speed.x += value.x; motion.speed.y += value.y; motion.speed.z += value.z;
        retail_seam::setPointMotion(*this, motion);
    }
};
#endif
void runPointPositional(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "acc_x", "acc_y", "acc_z", "local_x", "local_y", "local_z", "speed_x", "speed_y",
                                      "speed_z", "pos_x", "pos_y", "pos_z", "dt", 0 };
    static const char* const out[] = { "speed", "integration", "calls", "cleared", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    const auto f = [&](const std::string& k) { return floatBits(word(i[k.c_str()])); };
    const auto v3 = [&](const std::string& p) { return Vec3{f(p + "_x"), f(p + "_y"), f(p + "_z")}; };
    const Vec3 acc = v3("acc"), local = v3("local"), speed = v3("speed"), pos = v3("pos");
    const float dt = f("dt");
    std::vector<std::vector<std::string> > retailAll, retailNode;
    if (!recordedCalls(check, o["calls"], retailAll)) return;
    std::string written = "-";
    for (size_t k = 0; k < retailAll.size(); ++k)
    {
        if (retailAll[k][0] == "node") retailNode.push_back(retailAll[k]);
        if (retailAll[k][0] == "object" && retailAll[k][1] == "0x70" && retailAll[k].size() == 5)
            written = retailAll[k][2] + " " + retailAll[k][3] + " " + retailAll[k][4];
    }
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            IObject* object = environment.get();
            object->setAbsolutePosition(pos);
            PointProbe node;
            node.setObject(object);
            const float filler = floatBits(0xa5a5a5a5u);
            const Vec3 fill{filler, filler, filler};
            retail_seam::setPointMotion(node, {speed, acc, local, fill, fill, fill, true, 0.0f, 1.0f, 1.0f, 0.0f});
            node.armed = true;
            node.updatePositionalPhysics(dt);
            node.armed = false;
            const retail_seam::PointMotion after = retail_seam::pointMotion(node);
            const bool cleared = bitsOf(after.acceleration.x) == 0 && bitsOf(after.acceleration.y) == 0 &&
                                 bitsOf(after.acceleration.z) == 0 && bitsOf(after.local.x) == 0 &&
                                 bitsOf(after.local.y) == 0 && bitsOf(after.local.z) == 0;
            childReport(line2("speed", vecText(after.speed)) + line2("integration", vecText(after.integration)) +
                        line2("cleared", cleared ? "1" : "0") + line2("calls", joinCalls(node.calls)) +
                        line2("position", vecText(object->getAbsolutePosition())));
        }, report))
        return;
    std::map<std::string, std::string> r = reportMap(report);
    check.text("ordered calls on the node (+0x70 vectors)", joinCalls(retailNode), r["calls"]);
    check.text("position written through the object's +0x70", written, r["position"]);
    check.text("speed +0x20 after", vecJson(o["speed"]), r["speed"]);
    check.text("integration velocity +0x44 after", vecJson(o["integration"]), r["integration"]);
    check.integer("accumulators cleared", o["cleared"].boolean ? 1 : 0, std::strtoll(r["cleared"].c_str(), 0, 10));
#else
    check.pending("needs the movement_state seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.addPositionalSpeed: PointPhysicsNode::addPositionalSpeed (ELF 0x08362E10), whole function on a real
// point node (retail_seam::setPointMotion for +0x20). The image reads the maximum through g_maxSpeed (a reference to
// a 1500.0f temporary); the tree has the same constant, so a record with another maximum is a failure, not a skip.
// Compared: the speed after the call.
void runAddPositionalSpeed(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "speed_x", "speed_y", "speed_z", "v_x", "v_y", "v_z", "max", 0 };
    static const char* const out[] = { "speed", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const auto f = [&](const char* k) { return floatBits(word(i[k])); };
    check.text("maximum speed (g_maxSpeed, 1500)", i["max"].text, "44bb8000");
    const Vec3 speed{f("speed_x"), f("speed_y"), f("speed_z")}, add{f("v_x"), f("v_y"), f("v_z")};
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            PointPhysicsNode node;
            retail_seam::PointMotion motion = retail_seam::pointMotion(node);
            motion.speed = speed;
            retail_seam::setPointMotion(node, motion);
            node.PointPhysicsNode::addPositionalSpeed(add);
            childReport(line2("speed", vecText(retail_seam::pointMotion(node).speed)));
        }, report))
        return;
    check.text("speed +0x20 after", vecJson(record["out"]["speed"]), reportMap(report)["speed"]);
#else
    check.pending("needs the movement_state seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

// ---- arith.dragModifier: PhysicsNode::getDragMod (0x083612C0, ids physics/...) and SoldierPhysicsNode::getDragMod
// (0x083765C0, ids soldier/...). The image returns st(0) unrounded; the tree returns its binary32 rounding, which is
// what every caller in the image stores (FSTP to the drag argument, or FSTP st(0) for the discarded call). Compared:
// the binary32 value against the record's rounding of st(0).
void runDragModifier(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "u", 0 };
    static const char* const out[] = { "st0", "stored", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const float u = floatBits(word(record["in"]["u"]));
    const bool soldier = idStarts(record["id"].text, "soldier/");
    std::string report;
    if (!childText(check, [=]() {
            RandomDistribution distribution{};
            retail_seam::ProjectileLifetimeFixture environment(0, distribution);
            float value;
            if (soldier) { SoldierPhysicsNode node; value = node.getDragMod(u); }
            else { PhysicsNode node; value = node.getDragMod(u); }
            childReport(line2("value", hex8(bitsOf(value))));
        }, report))
        return;
    check.text(soldier ? "SoldierPhysicsNode::getDragMod, stored" : "PhysicsNode::getDragMod, stored",
               record["out"]["stored"].text, reportMap(report)["value"]);
#else
    check.pending("needs a child process (POSIX) for the node constructors");
#endif
}

// ---- arith.rotMult / arith.matMult / arith.setInverse: Mat4::rotMult (0x083B75D0), Mat4::mult (0x083B5FB0),
// Mat4::setInverse (0x083B5900) as pure functions on three matrices, this aliasing the left or right operand as the
// record's "alias" says. Compared: this's 16 floats after the call (exact).
void runMatrix(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "t", "l", "alias", 0 };
    static const char* const out[] = { "m", 0 };
    static const char* const rhsKey[] = { "r", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const std::string& suite = record["suite"].text;
    const bool withRhs = suite != "arith.setInverse";
    if (withRhs && !needKeys(check, i, rhsKey)) return;
    Mat4 t, l, r;
    for (int k = 0; k < 16; ++k)
    {
        t.m[k] = floatBits(word(i["t"][k]));
        l.m[k] = floatBits(word(i["l"][k]));
        r.m[k] = withRhs ? floatBits(word(i["r"][k])) : 0.0f;
    }
    const std::string alias = i["alias"].text;
    Mat4* target = alias == "lhs" ? &l : alias == "rhs" ? &r : &t;
    if (suite == "arith.rotMult") target->rotMult(l, r);
    else if (suite == "arith.matMult") target->mult(l, r);
    else target->setInverse(l);
    check.text("this after the call", matJson(record["out"]["m"]), matText(target->m, 16));
#else
    (void)rhsKey;
    check.pending("uses the text helpers of the seam runners (BF2_RR_SEAMS, POSIX)");
#endif
}

// ---- arith.orthonormalBasis: Vec3::makeOrthonormalBasis (0x083B9840) as a pure function on three vectors. Compared:
// the return value and the three vectors after the call (exact).
void runOrthonormalBasis(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "t", "f", "u", 0 };
    static const char* const out[] = { "ret", "this", "forward", "up", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    const Json& i = record["in"];
    const Json& o = record["out"];
    const auto v3 = [&](const char* k) { return Vec3{floatBits(word(i[k][0])), floatBits(word(i[k][1])), floatBits(word(i[k][2]))}; };
    Vec3 t = v3("t"), f = v3("f"), u = v3("u");
    const int ret = t.makeOrthonormalBasis(f, u);
    check.integer("return value", static_cast<long long>(o["ret"].number), ret);
    check.text("this after", vecJson(o["this"]), vecText(t));
    check.text("forward after", vecJson(o["forward"]), vecText(f));
    check.text("up after", vecJson(o["up"]), vecText(u));
#else
    check.pending("uses the text helpers of the seam runners (BF2_RR_SEAMS, POSIX)");
#endif
}

void runRicochetRandom(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tick", 0 };
    static const char* const out[] = { "seed", "steps", "draw_floats", "derived_first_st0", "state_global_after", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    runGenerator(record, check, GeneratorRicochet);
#else
    check.pending("needs the ricochet_random seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

void runRicochetFull(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS && !defined(_WIN32)
    runFullSuite(record, check, GeneratorRicochet);
#else
    if (needInOut(check, record)) check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

void runPenetrateFull(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS && !defined(_WIN32)
    runFullSuite(record, check, GeneratorPenetrate);
#else
    if (needInOut(check, record)) check.pending("needs the sampler fixture (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

void runPenetrateRandom(const Json& record, CaseCheck& check)
{
    static const char* const in[] = { "tick", 0 };
    static const char* const out[] = { "seed", "steps", "draw_floats", "derived_first_st0", "state_global_after", 0 };
    if (!needArith(record, check, in, out)) return;
#if BF2_RR_SEAMS && !defined(_WIN32)
    runGenerator(record, check, GeneratorPenetrate);
#else
    check.pending("needs the penetrate_random seam (BF2_RR_SEAMS) and a child process (POSIX)");
#endif
}

} // namespace rr_doubles

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
