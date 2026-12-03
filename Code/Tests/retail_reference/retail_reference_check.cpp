// [TEMP] Test scaffolding: replays the retail reference result set against this tree's code.
//
// The result files (data/*.jsonl) hold inputs and outputs that tools/retail_reference/extract.py
// recorded by running the retail images' functions under an x86 emulator. This program runs the
// same inputs through the reconstructed functions and compares the outputs:
//
//   - integers, bytes and bit positions must match exactly;
//   - binary32 results must match bit for bit, except in cases the extractor flagged
//     "transcendental" (the retail path executed FSIN/FCOS/FPATAN or similar, whose low bits
//     differ between CPUs, C libraries and the emulator), where 1 ulp is accepted;
//   - cases of functions this tree does not have yet (server_open_batch1/2.jsonl) are counted as
//     "pending" with the function they wait for; a pending case does not fail the check while its
//     suite replays at least one case, but a suite with pending cases and no replayed case (exact,
//     within tolerance or documented deviation) fails it ("ONLY PENDING"); suites another check
//     replays are counted as "replayed by another check", not as pending.
//
// One binary per image: built with DEDICATED=1 it replays the server suites (Linux dedicated
// server, 64-bit x87 precision), with DEDICATED=0 the client suites (RendDX9 at 24-bit
// precision), and with DEDICATED=0 and BF2_RR_MENU=1 the menu suites, which link the BFMeme
// node code. With DEDICATED=1 and BF2_RR_SERVER_OPEN=1 (bf2_retail_reference_server_open_check,
// linked against the dedicated engine archive) it replays the first two server work batches
// (server_open_batch1.jsonl and server_open_batch2.jsonl, adapters and the pending table in
// server_open_replay.inc) instead of the numeric suites.
// Usage: <check> [data directory] [--verbose]. Exit status 0 when every case passes.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#if BF2_RR_PBHOOK
#include "../punkbuster_hook_seam.h"
// The seam's trap: records every forwarded command (text up to its NUL, and the length argument).
std::string g_pbTraps;
void PbServerTrapConsole(char* text, int length)
{
    const std::string t = text ? text : "";
    g_pbTraps += std::to_string(t.size()) + ":" + t + " " + std::to_string(length) + "\n";
}
#elif BF2_RR_MEMORY
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>
#include "../../BF2/Memory/MemoryInternal.h"
#elif BF2_RR_MENU
#include "../../BF2/Menu/Bf2CompassNode.h"
#include "../../BF2/External/BFMeme/Quad.h"
#include "../../BF2/External/BFMeme/System.h"
#elif DEDICATED
#include "../../BF2/Core/OverTimeDistribution.h"
#include "../../BF2/IO/BitStream.h"
#include "../../BF2/Math/Quat.h"
#else
#include "../../BF2/RendDX9/RendDX9Math.h"
#endif

#if DEDICATED && BF2_RR_SERVER_OPEN
#include "server_open_replay_includes.h"
#endif

#ifndef BF2_RETAIL_REFERENCE_DATA
#define BF2_RETAIL_REFERENCE_DATA "data"
#endif

namespace {

// ---- a small JSON reader: objects, arrays, strings, integers, booleans, null ----------------

struct Json
{
    enum Kind { Null, Bool, Number, String, Array, Object } kind;
    bool boolean;
    long long number;
    std::string text;
    std::vector<Json> items;
    std::map<std::string, Json> members;

    Json() : kind(Null), boolean(false), number(0) {}

    const Json& operator[](const std::string& key) const
    {
        static const Json missing;
        std::map<std::string, Json>::const_iterator it = members.find(key);
        return it == members.end() ? missing : it->second;
    }
    const Json& operator[](size_t index) const { return items.at(index); }
    bool has(const char* key) const { return members.count(key) != 0; }
};

class JsonParser
{
public:
    explicit JsonParser(const std::string& text) : m_text(text), m_pos(0), m_ok(true) {}

    bool parse(Json& out)
    {
        value(out);
        skip();
        return m_ok && m_pos == m_text.size();
    }

private:
    void skip()
    {
        while (m_pos < m_text.size() && (m_text[m_pos] == ' ' || m_text[m_pos] == '\t' ||
                                         m_text[m_pos] == '\r' || m_text[m_pos] == '\n'))
            ++m_pos;
    }
    bool eat(char c)
    {
        skip();
        if (m_pos < m_text.size() && m_text[m_pos] == c) { ++m_pos; return true; }
        return false;
    }
    void fail() { m_ok = false; m_pos = m_text.size(); }

    void string(std::string& out)
    {
        if (!eat('"')) { fail(); return; }
        while (m_pos < m_text.size() && m_text[m_pos] != '"')
        {
            char c = m_text[m_pos++];
            if (c == '\\' && m_pos < m_text.size())
            {
                const char e = m_text[m_pos++];
                c = e == 'n' ? '\n' : e == 't' ? '\t' : e;
                if (e == 'u' && m_pos + 4 <= m_text.size())
                {
                    // The extractors write text as Latin-1, so every escape is below U+0100.
                    const unsigned long code = std::strtoul(m_text.substr(m_pos, 4).c_str(), 0, 16);
                    m_pos += 4;
                    if (code > 0xFF) { fail(); return; }
                    c = static_cast<char>(code);
                }
            }
            out += c;
        }
        if (m_pos >= m_text.size()) { fail(); return; }
        ++m_pos;
    }

    void value(Json& out)
    {
        skip();
        if (m_pos >= m_text.size()) { fail(); return; }
        const char c = m_text[m_pos];
        if (c == '{')
        {
            out.kind = Json::Object;
            ++m_pos;
            if (eat('}')) return;
            do
            {
                std::string key;
                string(key);
                if (!eat(':')) { fail(); return; }
                value(out.members[key]);
            } while (eat(','));
            if (!eat('}')) fail();
        }
        else if (c == '[')
        {
            out.kind = Json::Array;
            ++m_pos;
            if (eat(']')) return;
            do
            {
                out.items.push_back(Json());
                value(out.items.back());
            } while (eat(','));
            if (!eat(']')) fail();
        }
        else if (c == '"')
        {
            out.kind = Json::String;
            string(out.text);
        }
        else if (m_text.compare(m_pos, 4, "true") == 0) { out.kind = Json::Bool; out.boolean = true; m_pos += 4; }
        else if (m_text.compare(m_pos, 5, "false") == 0) { out.kind = Json::Bool; m_pos += 5; }
        else if (m_text.compare(m_pos, 4, "null") == 0) { m_pos += 4; }
        else
        {
            out.kind = Json::Number;
            const size_t start = m_pos;
            if (m_text[m_pos] == '-') ++m_pos;
            while (m_pos < m_text.size() && m_text[m_pos] >= '0' && m_text[m_pos] <= '9') ++m_pos;
            if (start == m_pos) { fail(); return; }
            out.number = std::strtoll(m_text.c_str() + start, 0, 10);
        }
    }

    const std::string& m_text;
    size_t m_pos;
    bool m_ok;
};

// ---- value helpers ---------------------------------------------------------------------------

unsigned int word(const Json& hex) { return static_cast<unsigned int>(std::strtoul(hex.text.c_str(), 0, 16)); }

float asFloat(unsigned int bits)
{
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

unsigned int bitsOf(float value)
{
    unsigned int bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

void loadFloats(const Json& array, float* out, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        out[i] = asFloat(word(array[i]));
}

// Distance in binary32 units in the last place; NaNs only match identical bits.
unsigned int ulpDistance(unsigned int a, unsigned int b)
{
    if (a == b) return 0;
    if ((a & 0x7FFFFFFFu) > 0x7F800000u || (b & 0x7FFFFFFFu) > 0x7F800000u) return 0xFFFFFFFFu;
    const long long ia = (a & 0x80000000u) ? -static_cast<long long>(a & 0x7FFFFFFFu) : static_cast<long long>(a);
    const long long ib = (b & 0x80000000u) ? -static_cast<long long>(b & 0x7FFFFFFFu) : static_cast<long long>(b);
    const long long d = ia > ib ? ia - ib : ib - ia;
    return d > 0xFFFFFFFFLL ? 0xFFFFFFFFu : static_cast<unsigned int>(d);
}

// ---- comparison bookkeeping ------------------------------------------------------------------

struct Tally
{
    int exact, tolerated, failed, skipped, pending, excluded, ineligible, documented, elsewhere;
    Tally() : exact(0), tolerated(0), failed(0), skipped(0), pending(0), excluded(0), ineligible(0), documented(0),
              elsewhere(0) {}
};

bool g_verbose = false;
std::map<std::string, Tally> g_tallies;

class CaseCheck
{
public:
    CaseCheck(const Json& record)
        : m_suite(record["suite"].text), m_id(record["id"].text),
          m_tolerance(record["transcendental"].boolean ? 1u : 0u), m_worst(0), m_failed(false),
          m_pending(false), m_excluded(false), m_ineligible(false), m_documented(false), m_elsewhere(false),
          m_compared(0) {}

    void floats(const char* what, const Json& expected, const float* actual, size_t count)
    {
        ++m_compared;
        if (expected.items.size() != count) { mismatch(what, "length differs"); return; }
        for (size_t i = 0; i < count; ++i)
        {
            const unsigned int want = word(expected[i]);
            const unsigned int got = bitsOf(actual[i]);
            const unsigned int distance = ulpDistance(want, got);
            if (distance > m_worst) m_worst = distance;
            if (distance > m_tolerance || (g_verbose && distance))
            {
                char line[160];
                std::snprintf(line, sizeof line, "%s[%u] retail %08x ours %08x (%u ulp)", what,
                              static_cast<unsigned int>(i), want, got, distance);
                if (distance > m_tolerance) mismatch(line, 0);
                else note(line);
            }
        }
    }

    void integer(const char* what, long long expected, long long actual)
    {
        ++m_compared;
        if (expected == actual) return;
        char line[160];
        std::snprintf(line, sizeof line, "%s retail %lld ours %lld", what, expected, actual);
        mismatch(line, 0);
    }

    void bytes(const char* what, const std::string& expectedHex, const unsigned char* actual, size_t count)
    {
        ++m_compared;
        std::string got;
        char pair[3];
        for (size_t i = 0; i < count; ++i)
        {
            std::snprintf(pair, sizeof pair, "%02x", actual[i]);
            got += pair;
        }
        if (got == expectedHex) return;
        mismatch(what, 0);
        if (m_reported < 6)
            std::printf("      retail %s\n      ours   %s\n", expectedHex.c_str(), got.c_str());
    }

    void text(const char* what, const std::string& expected, const std::string& actual)
    {
        ++m_compared;
        if (expected == actual) return;
        mismatch(what, 0);
        if (m_reported < 6)
            std::printf("      retail \"%s\"\n      ours   \"%s\"\n", expected.c_str(), actual.c_str());
    }

    // The function under test does not exist in this tree yet; the case waits for it.
    void pending(const char* function)
    {
        m_pending = true;
        if (g_verbose) note((std::string("pending: ") + function).c_str());
    }

    // A record another check binary replays (named in the reason); not pending here.
    void elsewhere(const char* reason)
    {
        m_elsewhere = true;
        if (g_verbose) note((std::string("replayed by another check: ") + reason).c_str());
    }

    // A record that is never replayed by design (layout-only facts of the x86 image).
    void exclude(const char* reason)
    {
        m_excluded = true;
        if (g_verbose) note((std::string("excluded: ") + reason).c_str());
    }

    // A record that is instruction-level evidence only (the record says native_replay
    // "ineligible"): not replayed through native types, counted on its own.
    void ineligible(const char* reason)
    {
        m_ineligible = true;
        if (g_verbose) note((std::string("ineligible: ") + reason).c_str());
    }

    // A difference that is a documented deviation (docs/retail-fixes.md): the adapter has checked
    // that ours is exactly the documented behaviour; counted on its own, not as a failure.
    void documented(const char* reason)
    {
        m_documented = true;
        if (g_verbose) note((std::string("documented deviation: ") + reason).c_str());
    }

    void finish()
    {
        // A case that neither compared anything nor was marked pending / excluded must not count as
        // exact: an adapter that returned early without recording a failure lands here.
        if (!m_failed && !m_pending && !m_excluded && !m_ineligible && !m_documented && !m_elsewhere && m_compared == 0)
            mismatch("no comparison made (adapter returned without a result)", 0);
        Tally& tally = g_tallies[m_suite];
        if (m_elsewhere && !m_failed) ++tally.elsewhere;
        else if (m_documented && !m_failed) ++tally.documented;
        else if (m_ineligible && !m_failed) ++tally.ineligible;
        else if (m_excluded && !m_failed) ++tally.excluded;
        else if (m_pending && !m_failed) ++tally.pending;
        else if (m_failed) ++tally.failed;
        else if (m_worst) ++tally.tolerated;
        else ++tally.exact;
    }

private:
    void note(const char* text) { std::printf("  note %s/%s: %s\n", m_suite.c_str(), m_id.c_str(), text); }
    void mismatch(const char* what, const char* detail)
    {
        if (!m_failed) m_reported = 0;
        m_failed = true;
        if (m_reported++ < 6)
            std::printf("  FAIL %s/%s: %s%s%s\n", m_suite.c_str(), m_id.c_str(), what,
                        detail ? ": " : "", detail ? detail : "");
    }

    std::string m_suite, m_id;
    unsigned int m_tolerance, m_worst;
    bool m_failed, m_pending, m_excluded, m_ineligible, m_documented, m_elsewhere;
    int m_compared;
    int m_reported = 0;
};

// Access to non-public members without changing production headers: the explicit instantiation
// of a template that takes a member pointer ignores access control.
template <typename Tag, typename Tag::type Member>
struct MemberAccess
{
    friend typename Tag::type memberOf(Tag) { return Member; }
};

#if BF2_RR_PBHOOK
#include "pbhook_replay.inc"
#elif BF2_RR_MEMORY
// ---- Memory.dll suite (bf2_retail_reference_memory_check) -------------------------------------
#include "memory_replay.inc"
#elif BF2_RR_MENU
// ---- menu suites -----------------------------------------------------------------------------
using namespace dice::meme;

// The retail cases bind the value pointer directly; setValueBindingForHud would also clamp it.
struct BarValueTag { typedef float* Bf2BarNode::*type; friend type memberOf(BarValueTag); };
template struct MemberAccess<BarValueTag, &Bf2BarNode::m_value>;

// Records what drawContextTexture hands the system when no render context is installed.
struct RecordingSystem : System
{
    struct Draw { TextureHandle texture; float corners[12]; };
    std::vector<Draw> draws;
    RecordingSystem() : System(100, 100) {}
    bool drawTexture(TextureHandle texture, Quad* quad) override
    {
        Draw draw;
        draw.texture = texture;
        for (int i = 0; i < 4; ++i)
        {
            draw.corners[i * 3 + 0] = quad->corners[i].x;
            draw.corners[i * 3 + 1] = quad->corners[i].y;
            draw.corners[i * 3 + 2] = quad->corners[i].z;
        }
        draws.push_back(draw);
        return true;
    }
};

void runCompass(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    Bf2CompassNode node("compass", static_cast<int>(in["direction"].number), in["wrap"].boolean,
                        in["snap"].boolean);
    node.setTextureForHud(0x101);
    node.setTextureSizeForHud(asFloat(word(in["width"])), asFloat(word(in["height"])));
    node.setOffsetForHud(static_cast<int>(in["offset"].number));
    const Json& offsets = in["snap_offsets"];
    node.setSnapOffsetForHud(static_cast<int>(offsets[0].number), static_cast<int>(offsets[1].number),
                             static_cast<int>(offsets[2].number), static_cast<int>(offsets[3].number));
    node.setSnapTextureForHud(true, static_cast<TextureHandle>(in["snap_textures"][0].number));
    node.setSnapTextureForHud(false, static_cast<TextureHandle>(in["snap_textures"][1].number));
    node.setFillBorderForHud(0, static_cast<int>(in["fill_bottom"].number), 0,
                             static_cast<int>(in["fill_right"].number));
    float value = asFloat(word(in["value"]));
    node.*memberOf(BarValueTag()) = &value;
    Rect bounds;
    loadFloats(in["bounds"], &bounds.x, 5);
    RecordingSystem system;
    node.paintSelf(&system, 0, &bounds, &bounds, 0);

    const Json& draws = record["out"]["draws"];
    check.integer("draw count", static_cast<long long>(draws.items.size()),
                  static_cast<long long>(system.draws.size()));
    for (size_t i = 0; i < draws.items.size() && i < system.draws.size(); ++i)
    {
        char what[32];
        std::snprintf(what, sizeof what, "draws[%u]", static_cast<unsigned int>(i));
        check.integer((std::string(what) + ".texture").c_str(), draws[i]["texture"].number,
                      static_cast<long long>(system.draws[i].texture));
        check.floats((std::string(what) + ".corners").c_str(), draws[i]["corners"],
                     system.draws[i].corners, 12);
    }
}

#elif DEDICATED
// ---- server suites ---------------------------------------------------------------------------
using dice::hfe::OverTimeDistribution;
using dice::hfe::io::BitStream;

#define BF2_RR_MEMBER(TagName, Type, Name)                                                   \
    struct TagName { typedef Type BitStream::*type; friend type memberOf(TagName); };        \
    template struct MemberAccess<TagName, &BitStream::Name>;
BF2_RR_MEMBER(ReadPosTag, unsigned int, m_readBitPos)
BF2_RR_MEMBER(WritePosTag, unsigned int, m_bitPos)
BF2_RR_MEMBER(HighWaterTag, unsigned int, m_highWaterBits)
BF2_RR_MEMBER(ErrorTag, bool, m_error)
BF2_RR_MEMBER(ErrorCodeTag, int, m_errorCode)
#undef BF2_RR_MEMBER

void checkStreamState(CaseCheck& check, const char* who, const Json& expected, BitStream& stream)
{
    std::string prefix(who);
    check.integer((prefix + ".read_pos").c_str(), expected["read_pos"].number, stream.*memberOf(ReadPosTag()));
    check.integer((prefix + ".write_pos").c_str(), expected["write_pos"].number, stream.*memberOf(WritePosTag()));
    check.integer((prefix + ".high_water").c_str(), expected["high_water"].number, stream.*memberOf(HighWaterTag()));
    check.integer((prefix + ".error").c_str(), expected["error"].number, (stream.*memberOf(ErrorTag())) ? 1 : 0);
    check.integer((prefix + ".error_code").c_str(), expected["error_code"].number, stream.*memberOf(ErrorCodeTag()));
}

dice::hfe::Vec3 vec3(const Json& array)
{
    dice::hfe::Vec3 v;
    loadFloats(array, &v.x, 3);
    return v;
}

dice::hfe::Quat quat(const Json& array)
{
    float q[4];
    loadFloats(array, q, 4);
    dice::hfe::Quat out;
    out.x = q[0]; out.y = q[1]; out.z = q[2]; out.w = q[3];
    return out;
}

void runOtd(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    OverTimeDistribution distribution;
    loadFloats(in["samples"], distribution.m_samples, 102);
    for (int i = 0; i < 4; ++i)
        distribution.m_authored[i] = word(in["mask"][i]);
    distribution.generateDistribution();
    check.floats("samples", record["out"]["samples"], distribution.m_samples, 102);
}

void runBitStream(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const unsigned int size = static_cast<unsigned int>(in["size"].number);
    std::vector<unsigned char> buffer(size + 16, 0), readerBuffer(size + 16, 0);
    BitStream writer(&buffer[0], size);
    const Json& ops = in["ops"];
    for (size_t i = 0; i < ops.items.size(); ++i)
    {
        const Json& op = ops[i];
        const std::string& kind = op[0].text;
        if (kind == "bits")
        {
            const unsigned int value = word(op[1]);
            writer.writeBits(&value, static_cast<unsigned int>(op[2].number));
        }
        else if (kind == "cvec")
            writer.writeCompressedVector(vec3(op[1]), vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "hcvec")
            writer.writeHighCompressedVector(vec3(op[1]), vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "cvec2")
            writer.writeCompressedVector2(vec3(op[1]), vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "nvec")
            writer.writeNormalVector(vec3(op[1]), static_cast<int>(op[2].number));
        else if (kind == "quat")
            writer.writeUnitQuaternion(quat(op[1]), static_cast<int>(op[2].number));
        else if (kind == "quat3")
            writer.writeUnitQuaternion3Comp(quat(op[1]), static_cast<int>(op[2].number));
    }
    check.bytes("bytes", out["bytes"].text, &buffer[0], size);
    checkStreamState(check, "writer", out["writer"], writer);

    const unsigned int used = ((writer.*memberOf(HighWaterTag())) + 7) / 8;
    BitStream reader(&readerBuffer[0], size);
    reader.setData(&buffer[0], used);
    const Json& reads = out["reads"];
    for (size_t i = 0; i < ops.items.size(); ++i)
    {
        const Json& op = ops[i];
        const std::string& kind = op[0].text;
        char what[32];
        std::snprintf(what, sizeof what, "reads[%u]", static_cast<unsigned int>(i));
        if (kind == "bits")
        {
            unsigned int value = 0;
            reader.readBits(&value, static_cast<unsigned int>(op[2].number));
            check.integer(what, word(reads[i][0]), value);
            continue;
        }
        float result[4];
        size_t count = 3;
        dice::hfe::Vec3 v;
        dice::hfe::Quat q;
        if (kind == "cvec") v = reader.readCompressedVector(vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "hcvec") v = reader.readHighCompressedVector(vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "cvec2") v = reader.readCompressedVector2(vec3(op[2]), asFloat(word(op[3])));
        else if (kind == "nvec") v = reader.readNormalVector(static_cast<int>(op[2].number));
        else
        {
            q = kind == "quat" ? reader.readUnitQuaternion(static_cast<int>(op[2].number))
                               : reader.readUnitQuaternion3Comp(static_cast<int>(op[2].number));
            result[0] = q.x; result[1] = q.y; result[2] = q.z; result[3] = q.w;
            count = 4;
        }
        if (count == 3) { result[0] = v.x; result[1] = v.y; result[2] = v.z; }
        check.floats(what, reads[i], result, count);
    }
    checkStreamState(check, "reader", out["reader"], reader);
}

#if BF2_RR_SERVER_OPEN
// The batch-1 adapters link the dedicated engine archive (bf2_retail_reference_server_open_check).
#include "server_open_replay.inc"
#endif

#else
// ---- client suites ---------------------------------------------------------------------------
namespace rm = dice::hfe::rendmath;
using dice::hfe::Vec3;
using dice::hfe::Mat4;
using dice::hfe::Plane3;
using dice::hfe::Frustum;

void runRendMath(const Json& record, CaseCheck& check)
{
    const std::string name = record["suite"].text.substr(std::strlen("rendmath."));
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (name == "cross")
    {
        Vec3 a, b, r;
        loadFloats(in["a"], &a.x, 3);
        loadFloats(in["b"], &b.x, 3);
        rm::cross(r, a, b);
        check.floats("out", out["receiver"], &r.x, 3);
    }
    else if (name == "normalize")
    {
        Vec3 v;
        loadFloats(in["v"], &v.x, 3);
        const int result = rm::normalize(v);
        check.floats("v", out["receiver"], &v.x, 3);
        check.integer("eax", static_cast<int>(word(out["eax"])), result);
    }
    else if (name == "setInverse")
    {
        Mat4 m, r;
        loadFloats(in["m"], m.m, 16);
        std::memset(r.m, 0, sizeof r.m);
        rm::setInverse(r, m);
        check.floats("out", out["receiver"], r.m, 16);
    }
    else if (name == "mult")
    {
        Mat4 lhs, rhs, r;
        loadFloats(in["lhs"], lhs.m, 16);
        loadFloats(in["rhs"], rhs.m, 16);
        std::memset(r.m, 0, sizeof r.m);
        rm::mult(r, lhs, rhs);
        check.floats("out", out["receiver"], r.m, 16);
    }
    else if (name == "setRotateZDeg")
    {
        Mat4 m;
        loadFloats(in["prior"], m.m, 16);
        rm::setRotateZDeg(m, asFloat(word(in["degrees"])));
        check.floats("out", out["receiver"], m.m, 16);
    }
    else if (name == "transformPoint")
    {
        Mat4 m;
        Vec3 p, r;
        loadFloats(in["m"], m.m, 16);
        loadFloats(in["p"], &p.x, 3);
        rm::transformPoint(m, p, r);
        check.floats("out", out["arg1"], &r.x, 3);
    }
    else if (name == "frustumInside")
    {
        // Only the six planes are read; the rest of the frustum stays unconstructed storage.
        static unsigned char storage[sizeof(Frustum) + 16];
        Frustum& frustum = *reinterpret_cast<Frustum*>(storage);
        loadFloats(in["planes"], &frustum.m_planes[0].normal.x, 24);
        Vec3 p;
        loadFloats(in["p"], &p.x, 3);
        const bool inside = rm::frustumInside(frustum, p, asFloat(word(in["radius"])));
        check.integer("al", out["al"].number, inside ? 1 : 0);
    }
    else if (name == "planeTransform")
    {
        Plane3 plane, r;
        Mat4 m;
        loadFloats(in["plane"], &plane.normal.x, 4);
        loadFloats(in["m"], m.m, 16);
        rm::planeTransform(r, plane, m);
        check.floats("out", out["receiver"], &r.normal.x, 4);
    }
    else
    {
        check.integer(("unknown function " + name).c_str(), 0, 1);
    }
}
#endif

// Skipped records of the batch-1 file must be the extractor's allowlist (suite_server_open.py
// EXPECTED_SKIPS): the stops at the host libstdc++ stream classes. The batch-2 file has no expected
// skips (suite_server_open2.py EXPECTED_SKIPS is empty), so any skipped open2 record fails. Other
// suites keep the older rule (their files hold no skipped records).
bool expectedSkip(const std::string& suite, const std::string& id, const std::string& reason)
{
    if (suite.compare(0, 6, "open2.") == 0) return false;
    if (suite.compare(0, 6, "open1.") != 0) return true;
    static const char* const ids[] = {
        "combatAreaManager.addVehicleDamage/setArgFromString/1-1",
        "combatAreaManager.addVehicleDamage/setArgFromString/2-0.5",
        "combatAreaManager.addVehicleTimer/setArgFromString/1-1",
        "combatAreaManager.addVehicleTimer/setArgFromString/2-0.5",
        "objectTemplate.animation.loopingFire/getReturnValueAsString/held-1",
        "objectTemplate.animation.loopingFire/setArgFromString/1-1",
        "CollisionCheck.checkStaticCollisionMeshes/setArgFromString/1-1",
        "objectTemplate.accumulate/getReturnValueAsString/held-1",
        "objectTemplate.accumulate/setArgFromString/1-1",
        "objectTemplate.remoteEngineInput/getObjectRangeAsString",
        "objectTemplate.remoteEngineInput/getReturnValueAsString/held-1",
        "objectTemplate.remoteEngineInput/setArgFromString/1-1",
        "renderer.screenMode/getReturnValueAsString/held-1",
        "renderer.screenMode/setArgFromString/1-1",
    };
    if (suite != "open1.console" || reason != "unstubbed call: _ZNSt8ios_baseC2Ev") return false;
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i)
        if (id == ids[i]) return true;
    return false;
}

typedef void (*Runner)(const Json&, CaseCheck&);

Runner runnerFor(const std::string& suite)
{
#if BF2_RR_PBHOOK
    if (suite == "open1.pbHook") return runPbHook;
#elif BF2_RR_MEMORY
    if (suite == "open2.memory") return runMemory;
#elif BF2_RR_MENU
    if (suite == "menu.compassPaint") return runCompass;
#elif DEDICATED
    if (suite == "otd.generateDistribution") return runOtd;
    if (suite == "bitstream.script") return runBitStream;
#if BF2_RR_SERVER_OPEN
    if (Runner runner = openRunnerFor(suite)) return runner;
#endif
#else
    if (suite.compare(0, 9, "rendmath.") == 0) return runRendMath;
#endif
    return 0;
}

bool runFile(const std::string& path)
{
    std::ifstream file(path.c_str());
    if (!file)
    {
        std::printf("missing result file %s\n", path.c_str());
        return false;
    }
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line))
    {
        ++lineNumber;
        if (line.empty()) continue;
        Json record;
        JsonParser parser(line);
        if (!parser.parse(record))
        {
            std::printf("%s:%d: unreadable line\n", path.c_str(), lineNumber);
            return false;
        }
        if (record.has("meta")) continue;
        const std::string& suite = record["suite"].text;
#if BF2_RR_MEMORY || BF2_RR_PBHOOK
        if (!runnerFor(suite)) continue;        // other suites belong to the server open check
#endif
        if (record.has("skipped"))
        {
            if (!expectedSkip(suite, record["id"].text, record["skipped"].text))
            {
                std::printf("%s:%d: unexpected skipped record %s/%s: %s\n", path.c_str(), lineNumber,
                            suite.c_str(), record["id"].text.c_str(), record["skipped"].text.c_str());
                return false;
            }
            ++g_tallies[suite].skipped;
            continue;
        }
        Runner runner = runnerFor(suite);
#if BF2_RR_MEMORY || BF2_RR_PBHOOK
        if (!runner) continue;      // the other batch-2 suites belong to the server open check
#endif
        if (!runner)
        {
            std::printf("%s:%d: no runner for suite %s\n", path.c_str(), lineNumber, suite.c_str());
            return false;
        }
        CaseCheck check(record);
        if (record.has("native_replay"))
        {
            // Only one value is defined: "ineligible: <reason>" (instruction-level evidence).
            if (record["native_replay"].kind == Json::String &&
                record["native_replay"].text.compare(0, 11, "ineligible:") == 0)
                check.ineligible(record["native_replay"].text.c_str());
            else
                check.integer("native_replay value", 1, 0);
            check.finish();
            continue;
        }
        runner(record, check);
        check.finish();
    }
    return true;
}

} // namespace

int main(int argc, char** argv)
{
    std::string directory = BF2_RETAIL_REFERENCE_DATA;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--verbose") == 0) g_verbose = true;
        else directory = argv[i];
    }
#if BF2_RR_PBHOOK
    const char* files[] = { "server_open_batch1.jsonl" };
    const char* image = "PunkBuster hook seam, work batch 1";
#elif BF2_RR_MEMORY
    const char* files[] = { "server_open_batch2.jsonl" };
    const char* image = "Memory.dll, work batch 2";
#elif BF2_RR_MENU
    const char* files[] = { "menu_compass.jsonl" };
    const char* image = "client menu";
#elif DEDICATED && BF2_RR_SERVER_OPEN
    const char* files[] = { "server_open_batch1.jsonl", "server_open_batch2.jsonl", "server_arith.jsonl" };
    const char* image = "server, work batches 1 and 2, x87-width arithmetic";
#elif DEDICATED
    const char* files[] = { "server_otd.jsonl", "server_bitstream.jsonl" };
    const char* image = "server";
#else
    const char* files[] = { "render_math.jsonl" };
    const char* image = "client";
#endif
    bool ok = true;
    for (size_t i = 0; i < sizeof files / sizeof files[0]; ++i)
        ok = runFile(directory + "/" + files[i]) && ok;

    int failed = 0, pendingTotal = 0;
    std::vector<std::string> onlyPending;
    std::printf("retail reference (%s image)\n", image);
    for (std::map<std::string, Tally>::const_iterator it = g_tallies.begin(); it != g_tallies.end(); ++it)
    {
        std::printf("  %-28s exact %4d  within tolerance %4d  failed %4d  skipped %4d",
                    it->first.c_str(), it->second.exact, it->second.tolerated, it->second.failed,
                    it->second.skipped);
        if (it->second.pending) std::printf("  pending %4d", it->second.pending);
        if (it->second.excluded) std::printf("  excluded (layout only) %4d", it->second.excluded);
        if (it->second.ineligible) std::printf("  ineligible %4d", it->second.ineligible);
        if (it->second.documented) std::printf("  documented deviation %4d", it->second.documented);
        if (it->second.elsewhere) std::printf("  replayed by another check %4d", it->second.elsewhere);
        std::printf("\n");
        failed += it->second.failed;
        pendingTotal += it->second.pending;
        if (it->second.pending && it->second.exact + it->second.tolerated + it->second.documented == 0)
            onlyPending.push_back(it->first);
    }
    std::printf("  pending in all suites: %d (not failures while their suite replays a case)\n", pendingTotal);
    for (size_t i = 0; i < onlyPending.size(); ++i)
        std::printf("  ONLY PENDING %s: no case of the suite was replayed (fails the check)\n", onlyPending[i].c_str());
    return ok && failed == 0 && onlyPending.empty() ? 0 : 1;
}
