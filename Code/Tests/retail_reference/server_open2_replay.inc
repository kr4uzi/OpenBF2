// [TEMP] Test scaffolding: replay of server_open_batch2.jsonl (the second server work batch)
// against this tree's functions. Included by server_open_replay.inc (same anonymous namespace, same
// helpers and rules): the real engine function is called, every recorded field the source can
// express is compared exactly, shape rejections fail the case, records the source cannot express
// are pending with the reason, and records marked native_replay "ineligible" never reach here.

// ---- shared helpers ----------------------------------------------------------------------------

bool hexBytes(const std::string& hex, std::vector<unsigned char>& out)
{
    if (hex.size() % 2) return false;
    out.clear();
    for (size_t i = 0; i < hex.size(); i += 2)
    {
        char pair[3] = { hex[i], hex[i + 1], 0 };
        char* end = 0;
        const unsigned long v = std::strtoul(pair, &end, 16);
        if (*end) return false;
        out.push_back(static_cast<unsigned char>(v));
    }
    return true;
}

bool needHex(CaseCheck& check, const Json& object, const char* key, std::vector<unsigned char>& out)
{
    if (!need(check, object, key, Json::String)) return false;
    if (hexBytes(object[key].text, out)) return true;
    check.integer((std::string("hex text of ") + key).c_str(), 1, 0);
    return false;
}

std::string idSuffix(const std::string& id) { return id.substr(id.find('/') + 1); }
bool idStarts(const std::string& id, const char* head) { return id.compare(0, std::strlen(head), head) == 0; }

// Runs body in a child (POSIX) and returns its free-text report; false (with a failure recorded)
// when the child faulted, sent a Debug, or exited abnormally.
bool childText(CaseCheck& check, const std::function<void()>& body, std::string& report)
{
#if defined(_WIN32)
    (void)body; (void)report;
    check.pending("needs a child process (POSIX fork)");
    return false;
#else
    int signal = 0;
    bool faulted = false;
    std::vector<DebugSeen> seen;
    const bool ran = runChild(body, true, signal, seen, &report, true, &faulted);
    if (!ran || faulted || signal || !seen.empty())
    {
        check.integer("child ran to completion and reported", 1, 0);
        if (g_verbose)
            std::printf("      child: ran %d faulted %d signal %d debug %d (%s) report %s\n", ran ? 1 : 0, faulted ? 1 : 0,
                        signal, static_cast<int>(seen.size()), seen.empty() ? "" : seen[0].text.c_str(), report.c_str());
        return false;
    }
    return true;
#endif
}

#if BF2_RR_SEAMS
// Seam adapters (server_open2_seams.inc, included at the end of this file).
bool runSeamSmall(const Json& record, CaseCheck& check);
bool runSeamDtor(const Json& record, CaseCheck& check);
bool runSeamExtractField(const Json& record, CaseCheck& check);
bool runSeamNametag(const Json& record, CaseCheck& check);
#endif

// ---- open2.md5: the engine's dice::hfe::MD5* (Core/MD5String.cpp) ------------------------------------

void md5Start(dice::hfe::MD5_CTX& context)
{
    // MD5String inlines the initialisation (as retail); the records start from the RFC 1321 state.
    std::memset(&context, 0, sizeof context);
    context.state[0] = 0x67452301u;
    context.state[1] = 0xEFCDAB89u;
    context.state[2] = 0x98BADCFEu;
    context.state[3] = 0x10325476u;
}

bool md5Data(CaseCheck& check, const Json& in, std::vector<unsigned char>& data)
{
    if (!need(check, in, "data_len", Json::Number)) return false;
    const size_t length = static_cast<size_t>(in["data_len"].number);
    if (in["data"].kind == Json::String) return needHex(check, in, "data", data) && data.size() == length;
    // Long inputs carry their first eight bytes: one repeated byte, or the counting sequence.
    std::vector<unsigned char> head;
    if (!needHex(check, in, "data_pattern", head) || head.size() != 8) return false;
    bool repeated = true, counting = true;
    for (size_t i = 0; i < 8; ++i)
    {
        repeated = repeated && head[i] == head[0];
        counting = counting && head[i] == i;
    }
    if (!repeated && !counting) { check.integer("known data pattern", 1, 0); return false; }
    data.resize(length);
    for (size_t i = 0; i < length; ++i) data[i] = repeated ? head[0] : static_cast<unsigned char>(i & 0xFF);
    return true;
}

void runMd5(const Json& record, CaseCheck& check)
{
    using dice::hfe::MD5_CTX;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    static_assert(sizeof(MD5_CTX) == 0x58, "MD5 context width");
    if (idStarts(id, "transform/"))
    {
        std::vector<unsigned char> block;
        if (!need(check, in, "state", Json::Array) || !needAll(check, in["state"], "state", 's', 4) || !needHex(check, in, "block", block) ||
            block.size() != 64 || !need(check, out, "state", Json::Array) || !needAll(check, out["state"], "state after", 's', 4))
            return;
        unsigned int state[4];
        for (int i = 0; i < 4; ++i) state[i] = word(in["state"][i]);
        dice::hfe::MD5Transform(state, &block[0]);
        for (int i = 0; i < 4; ++i) check.integer("state word", word(out["state"][i]), state[i]);
        return;
    }
    if (idStarts(id, "encode/"))
    {
        if (!need(check, in, "words", Json::Array) || !needAll(check, in["words"], "words", 's', 4) || !need(check, in, "length", Json::Number) ||
            !need(check, out, "bytes", Json::String))
            return;
        unsigned int words[4];
        for (int i = 0; i < 4; ++i) words[i] = word(in["words"][i]);
        unsigned char output[20];
        std::memset(output, 0xA5, sizeof output);
        dice::hfe::MD5Encode(output, words, static_cast<unsigned int>(in["length"].number));
        check.bytes("output bytes (pattern beyond the written words)", out["bytes"].text, output, sizeof output);
        return;
    }
    if (idStarts(id, "decode/"))
    {
        std::vector<unsigned char> bytes;
        if (!needHex(check, in, "bytes", bytes) || bytes.size() < 20 || !need(check, in, "length", Json::Number) || !need(check, out, "words", Json::String))
            return;
        unsigned int words[5];
        std::memset(words, 0xA5, sizeof words);
        dice::hfe::MD5Decode(words, &bytes[0], static_cast<unsigned int>(in["length"].number));
        check.bytes("output words (pattern beyond the written words)", out["words"].text, reinterpret_cast<unsigned char*>(words), sizeof words);
        return;
    }
    std::vector<unsigned char> data;
    MD5_CTX context;
    md5Start(context);
    if (idStarts(id, "digest/"))
    {
        if (!md5Data(check, in, data) || !need(check, in, "chunks", Json::Array) || !needAll(check, in["chunks"], "chunks", 'n') ||
            !need(check, out, "digest", Json::String) || !need(check, out, "ctx_after", Json::String))
            return;
        size_t pos = 0;
        for (size_t i = 0; i < in["chunks"].items.size(); ++i)
        {
            const size_t n = static_cast<size_t>(in["chunks"][i].number);
            if (pos + n > data.size()) { check.integer("chunks within the data", 1, 0); return; }
            dice::hfe::MD5Update(&context, data.empty() ? 0 : &data[pos], static_cast<unsigned int>(n));
            pos += n;
        }
        unsigned char digest[16];
        dice::hfe::MD5Final(digest, &context);
        check.bytes("digest", out["digest"].text, digest, 16);
        check.bytes("context after MD5Final", out["ctx_after"].text, reinterpret_cast<unsigned char*>(&context), sizeof context);
        return;
    }
    if (idStarts(id, "seeded-count/") || id == "intermediate-contexts")
    {
        const bool seeded = idStarts(id, "seeded-count/");
        if (!needHex(check, in, "data", data) || !need(check, in, "chunks", Json::Array) || !needAll(check, in["chunks"], "chunks", 'n') ||
            !need(check, out, "ctx_after_each_update", Json::Array) || !needAll(check, out["ctx_after_each_update"], "contexts", 's', in["chunks"].items.size()))
            return;
        if (seeded)
        {
            if (!need(check, in, "count_low", Json::String) || !need(check, in, "count_high", Json::String) ||
                !need(check, out, "digest", Json::String) || !need(check, out, "ctx_after", Json::String))
                return;
            context.count[0] = word(in["count_low"]);
            context.count[1] = word(in["count_high"]);
        }
        size_t pos = 0;
        for (size_t i = 0; i < in["chunks"].items.size(); ++i)
        {
            const size_t n = static_cast<size_t>(in["chunks"][i].number);
            if (pos + n > data.size()) { check.integer("chunks within the data", 1, 0); return; }
            dice::hfe::MD5Update(&context, &data[pos], static_cast<unsigned int>(n));
            pos += n;
            check.bytes("context after update", out["ctx_after_each_update"][i].text,
                        reinterpret_cast<unsigned char*>(&context), sizeof context);
        }
        if (seeded)
        {
            unsigned char digest[16];
            dice::hfe::MD5Final(digest, &context);
            check.bytes("digest", out["digest"].text, digest, 16);
            check.bytes("context after MD5Final", out["ctx_after"].text, reinterpret_cast<unsigned char*>(&context), sizeof context);
        }
        return;
    }
    check.integer("unknown md5 case", 0, 1);
}

// ---- open2.tickManager -------------------------------------------------------------------------

void runTickManager(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "players", Json::Array) || !needAll(check, in["players"], "players", 'S') ||
        !need(check, out, "list", Json::Array))
        return;
    // allocations: 16-byte x86 list nodes; not compared.
    std::map<std::string, int> labels;
    std::vector<std::string> names;
    dice::hfe::world::CObjectTickManager manager;
    for (size_t i = 0; i < in["players"].items.size(); ++i)
    {
        const Json& p = in["players"][i];
        dice::hfe::world::IPlayer* player = 0;
        if (p.kind == Json::String)
        {
            if (!labels.count(p.text)) { const int n = static_cast<int>(labels.size()) + 1; labels[p.text] = n; names.push_back(p.text); }
            player = identity<dice::hfe::world::IPlayer>(labels[p.text]);
        }
        manager.add(player);
    }
    const Json& list = out["list"];
    check.integer("entries", static_cast<long long>(list.items.size()), static_cast<long long>(manager.ticks.size()));
    size_t i = 0;
    for (std::list<dice::hfe::world::CObjectTickManager::SObjectTick>::const_iterator it = manager.ticks.begin();
         it != manager.ticks.end() && i < list.items.size(); ++it, ++i)
    {
        if (!needShape(check, list[i], "list entry", "Sn")) return;
        std::string ours = "null";
        if (it->player)
            for (size_t k = 0; k < names.size(); ++k)
                if (identity<dice::hfe::world::IPlayer>(labels[names[k]]) == it->player) ours = names[k];
        check.text("player in list order", list[i][0].kind == Json::Null ? "null" : list[i][0].text, ours);
        // Retail writes zero bits in the second word.
        unsigned int bits = 0;
        static_assert(sizeof(it->tick) == 4, "second word width");
        std::memcpy(&bits, &it->tick, 4);
        check.integer("second word (bits)", list[i][1].number, bits);
    }
}

// ---- open2.small -------------------------------------------------------------------------------

void runSmall(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS
    if (needInOut(check, record) && runSeamSmall(record, check)) return;
#endif
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (idStarts(id, "qualityToString/"))
    { check.pending("qualityToString is in BfSound.cpp's anonymous namespace; its only caller formats the sound status report through a live sound system"); return; }
    if (idStarts(id, "edgesSize/"))
    { check.pending("edgesSize is in BFTerrain.cpp's anonymous namespace; its caller getAllTerrainPolygonsWithinBounds needs a heightmap-backed terrain"); return; }
    if (idStarts(id, "buildFileInfo/"))
    { check.pending("buildFileInfo is in UnixFileSystem.cpp's anonymous namespace; its callers stat real paths, so the recorded st_mode/st_size values cannot be supplied"); return; }
    if (idStarts(id, "isUint/"))
    { check.pending("isUint is in PlayerManager.cpp's anonymous namespace; getPlayerFromIdString returns null for both outcomes without players (scenario open2 covers the id strings through admin.kickPlayer)"); return; }
    if (idStarts(id, "insert_in_triple/"))
    {
        check.pending("insert_in_triple is now an implicit template instantiation local to BFObjectEnvironment.cpp (the "
                      "ELF's weak placement); the compiler inlines it, so no symbol exists for a check to call");
        return;
    }
    if (id == "InputHandler.mouse")
    {
        if (!need(check, out, "eax", Json::Number)) return;
        check.integer("result", out["eax"].number, dice::hfe::io::InputHandler::mouse(1, 2, 3) ? 1 : 0);
        return;
    }
    if (idStarts(id, "module/"))
    {
        if (!need(check, out, "eax", Json::Number)) return;
        const std::string sym = idSuffix(id);
        bool result = false;
        if (sym == "_ZN4dice3hfe2io10FileModule4initEv") result = dice::hfe::io::FileModule().init();
        else if (sym == "_ZN4dice3hfe2io14InputDX8Module4initEv") result = dice::hfe::io::InputDX8Module().init();
        else if (sym == "_ZN4dice3hfe5world17ScoreSystemModule5closeEv") result = dice::hfe::world::ScoreSystemModule().close();
        else if (sym == "_ZN4dice3hfe5world22BFMaterialSystemModule5closeEv") result = dice::hfe::world::BFMaterialSystemModule().close();
        else if (sym == "_ZN4dice3hfe18ModuleNetworkables4initEv") result = dice::hfe::ModuleNetworkables().init();
        else if (sym == "_ZN4dice3hfe5world18ObjTemplBaseModule4initEv")
        {
            if (!need(check, out, "registerConsoleObjects", Json::Array)) return;
            // registerConsoleObjects is a non-virtual member of the real ConsoleObjects: no recorder
            // can stand in. The child gives the module a fresh registry and reports init's result
            // and how many bindings it registered (retail forwards its TU list objTemplBaseList).
            std::string report;
            if (!childText(check, []() {
                    dice::hfe::mainConsoleObjects = new dice::hfe::ConsoleObjects;
                    const bool ok = dice::hfe::world::ObjTemplBaseModule().init();
                    char line[64];
                    std::snprintf(line, sizeof line, "%d %d\n", ok ? 1 : 0,
                                  static_cast<int>(dice::hfe::mainConsoleObjects->getConsoleObjects().size()));
                    childReport(line);
                }, report))
                return;
            int ok = -1, count = -1;
            if (std::sscanf(report.c_str(), "%d %d", &ok, &count) != 2) { check.integer("child report", 1, 0); return; }
            check.integer("result", out["eax"].number, ok);
            // The forwarded call (count and both arguments) is not observable: registerConsoleObjects is a
            // non-virtual member of the real registry and the list registered here is empty. Return
            // value only until a registry seam exists.
            if (g_verbose) std::printf("  note ObjTemplBaseModule::init registered %d bindings\n", count);
            return;
        }
        else { check.integer("unknown module case", 0, 1); return; }
        // written: bytes of the x86 module object; the modules have no fields to compare.
        check.integer("result", out["eax"].number, result ? 1 : 0);
        return;
    }
    if (idStarts(id, "FullRoutingDataSet.setData/"))
    {
        if (!need(check, in, "player", Json::Bool) || !need(check, in, "type", Json::Number) || !need(check, in, "flag1", Json::Number) ||
            !need(check, in, "flag2", Json::Number) || !need(check, in, "bits", Json::Number) || !need(check, in, "word", Json::Number) ||
            !needMember(check, out, "bytes", 'S'))
            return;
        BF2VoipPacketData::SetPlayerData data = {};
        data.m_team = static_cast<unsigned char>(in["type"].number);
        data.m_isCommander = static_cast<unsigned char>(in["flag1"].number);
        data.m_isSquadLeader = static_cast<unsigned char>(in["flag2"].number);
        data.m_squadIndex = static_cast<unsigned char>(in["bits"].number);
        data.m_sessionId = static_cast<unsigned short>(in["word"].number);
        BF2VoipPacketData::FullRoutingDataSet set(0);
        unsigned char storage[8];
        std::memset(storage, 0xA5, sizeof storage);
        BF2VoipPacketData::RoutingDataPlayer* player =
            in["player"].boolean ? reinterpret_cast<BF2VoipPacketData::RoutingDataPlayer*>(storage) : 0;
        set.setData(player, data);
        if (!in["player"].boolean) { check.integer("no player, no bytes", 1, out["bytes"].kind == Json::Null ? 1 : 0); return; }
        if (out["bytes"].kind != Json::String) { check.integer("bytes recorded", 1, 0); return; }
        check.bytes("player entry and the bytes after it", out["bytes"].text, storage, sizeof storage);
        return;
    }
    check.integer("unknown small case", 0, 1);
}

// ---- open2.constructors ------------------------------------------------------------------------

const unsigned char kFills[2] = { 0xA5, 0x5A };

void runConstructors(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (idStarts(id, "TriggerableTargetNetworkable.UPDATE/"))
    {
        // C1 and C2 are one constructor in the source.
        typedef dice::hfe::TriggerableTargetNetworkable::UPDATE Update;
        if (!need(check, out, "fields", Json::Object) || !need(check, out, "written", Json::Array)) return;
        const Json& f = out["fields"];
        static const char* const words[] = { "+0x00", "+0x08", "+0x0c", "+0x10", "+0x14", "+0x18", "+0x1c", "+0x20", "+0x24" };
        for (size_t i = 0; i < 9; ++i) if (!need(check, f, words[i], Json::String)) return;
        if (!need(check, f, "+0x04", Json::Number)) return;
        static_assert(sizeof(Update) == 0x28, "UPDATE record width");
        for (int pass = 0; pass < 2; ++pass)
        {
            alignas(Update) unsigned char storage[sizeof(Update)];
            std::memset(storage, kFills[pass], sizeof storage);
            Update* u = new (storage) Update;
            check.integer("time", word(f["+0x00"]), bitsOf(u->time));
            check.integer("used", f["+0x04"].number, u->used);
            for (int k = 0; k < 3; ++k)
            {
                check.integer("position", word(f[words[1 + k]]), bitsOf(u->position[k]));
                check.integer("rotation", word(f[words[4 + k]]), bitsOf(u->rotation[k]));
            }
            check.integer("+0x20", word(f["+0x20"]), static_cast<unsigned int>(u->field14C));
            check.integer("+0x24", word(f["+0x24"]), static_cast<unsigned int>(u->field154));
            // Retail leaves +0x05..+0x07 (padding after the flag) untouched.
            for (int b = 5; b < 8; ++b) check.integer("padding untouched", kFills[pass], storage[b]);
            u->~Update();
        }
        return;
    }
    if (id == "CollisionMeshTemplate.Lod")
    {
        typedef dice::hfe::world::CollisionMeshTemplate::Lod Lod;
        if (!need(check, out, "fields", Json::Object) || !need(check, out, "byte_0x8c", Json::Number) ||
            !need(check, out, "untouched", Json::Array))
            return;
        const Json& f = out["fields"];
        // The complete recorded key set (x86 offsets); every word is zero. The offsets name the
        // members below (64-bit layout differs).
        static const char* const keys[] = { "+0x00", "+0x04", "+0x08", "+0x0c", "+0x10", "+0x14", "+0x6c", "+0x70", "+0x74",
            "+0x78", "+0x7c", "+0x80", "+0x84", "+0x88", "+0x90", "+0x94", "+0x98", "+0x9c", "+0xa0", "+0xa4", "+0xac", "+0xb0",
            "+0xb4", "+0xb8", "+0xbc", "+0xc0", "+0xc4", "+0xc8", "+0xcc", "+0xd0" };
        const size_t keyCount = sizeof keys / sizeof keys[0];
        if (f.members.size() != keyCount) { check.integer("Lod field keys", static_cast<long long>(keyCount), static_cast<long long>(f.members.size())); return; }
        for (size_t k = 0; k < keyCount; ++k)
        {
            if (!need(check, f, keys[k], Json::String)) return;
            check.integer(keys[k], 0, word(f[keys[k]]));
        }
        if (!needAll(check, out["untouched"], "untouched", 's')) return;
        // Retail's untouched list: +0x19..+0x1B and +0x58..+0x63 lie inside the Bsp member (Bsp
        // constructor, outside this batch: not compared); +0x8D..+0x8F is the padding after the box's
        // dirty byte; +0xA8..+0xAB is maxBoundingRadius; +0xD4 on is past the object.
        std::string untouched;
        for (size_t k = 0; k < out["untouched"].items.size(); ++k) untouched += out["untouched"][k].text + " ";
        check.text("retail untouched ranges", "+0x19..+0x1b +0x58..+0x63 +0x8d..+0x8f +0xa8..+0xab +0xd4..+0xff ", untouched);
        const size_t tail = 16;
        for (int pass = 0; pass < 2; ++pass)
        {
            alignas(Lod) unsigned char storage[sizeof(Lod) + tail];
            std::memset(storage, kFills[pass], sizeof storage);
            Lod* lod = new (storage) Lod;
            check.integer("+0x00 faces empty", 1, lod->faces.empty() ? 1 : 0);
            check.integer("+0x00 faces capacity", 0, static_cast<long long>(lod->faces.capacity()));
            check.integer("+0x0C vertices empty", 1, lod->vertices.empty() ? 1 : 0);
            check.integer("+0x0C vertices capacity", 0, static_cast<long long>(lod->vertices.capacity()));
            check.integer("+0xBC materials capacity", 0, static_cast<long long>(lod->materials.capacity()));
            check.integer("+0xC8 edgeIndices capacity", 0, static_cast<long long>(lod->edgeIndices.capacity()));
            {
                // Native counterpart of +0x8D..+0x8F: the bytes after the dirty flag up to the next member.
                const dice::hfe::LocalBoundingBox& box = lod->boundingBox;
                const unsigned char* dirty = reinterpret_cast<const unsigned char*>(&box.m_derivedDataDirty);
                const unsigned char* members[] = { reinterpret_cast<const unsigned char*>(&box.m_min), reinterpret_cast<const unsigned char*>(&box.m_max),
                    reinterpret_cast<const unsigned char*>(&box.m_radiusFromOrigin), reinterpret_cast<const unsigned char*>(&box.m_radiusFromCentre),
                    reinterpret_cast<const unsigned char*>(&box.m_size), reinterpret_cast<const unsigned char*>(&box.m_centre),
                    reinterpret_cast<const unsigned char*>(&box) + sizeof box };
                const unsigned char* next = 0;
                for (size_t k = 0; k < sizeof members / sizeof members[0]; ++k)
                    if (members[k] > dirty && (!next || members[k] < next)) next = members[k];
                for (const unsigned char* q = dirty + 1; q < next; ++q) check.integer("padding after the dirty byte untouched", kFills[pass], *q);
            }
            for (size_t k = 0; k < tail; ++k) check.integer("bytes past the object untouched", kFills[pass], storage[sizeof(Lod) + k]);
            const dice::hfe::LocalBoundingBox& b = lod->boundingBox;
            const float zeros[] = { b.m_min.x, b.m_min.y, b.m_min.z, b.m_max.x, b.m_max.y, b.m_max.z, b.m_radiusFromOrigin,
                                    b.m_radiusFromCentre, b.m_size.x, b.m_size.y, b.m_size.z, b.m_centre.x, b.m_centre.y, b.m_centre.z };
            for (size_t k = 0; k < sizeof zeros / sizeof zeros[0]; ++k) check.integer("+0x6C box value", 0, bitsOf(zeros[k]));
            check.integer("+0x8C box dirty byte", out["byte_0x8c"].number, b.m_derivedDataDirty ? 1 : 0);
            // +0xA8 (maxBoundingRadius) is in retail's untouched list.
            unsigned int radiusBits = 0;
            std::memcpy(&radiusBits, &lod->maxBoundingRadius, 4);
            const unsigned int fill = kFills[pass] * 0x01010101u;
            check.integer("+0xA8 maxBoundingRadius untouched", fill, radiusBits);
            check.integer("+0xAC debugMesh", 0, reinterpret_cast<long long>(lod->debugMesh));
            check.integer("+0xB0", 0, reinterpret_cast<long long>(lod->dwordB0));
            check.integer("+0xB4", 0, reinterpret_cast<long long>(lod->dwordB4));
            check.integer("+0xB8 faceAdjacency", 0, reinterpret_cast<long long>(lod->faceAdjacency));
            check.integer("+0xBC materials empty", 1, lod->materials.empty() ? 1 : 0);
            check.integer("+0xC8 edgeIndices empty", 1, lod->edgeIndices.empty() ? 1 : 0);
            // The Bsp member (+0x18..+0x6B) is the Bsp constructor's, outside this batch: not compared.
            lod->~Lod();
        }
        return;
    }
    if (idStarts(id, "FullRoutingDataSet/"))
    {
        if (!need(check, in, "source", in["source"].kind == Json::Null ? Json::Null : Json::String) ||
            !need(check, out, "bytes", Json::String))
            return;
        std::vector<unsigned char> source;
        if (in["source"].kind == Json::String && (!needHex(check, in, "source", source) || source.size() < 0x104)) return;
        for (int pass = 0; pass < 2; ++pass)
        {
            alignas(BF2VoipPacketData::FullRoutingDataSet) unsigned char storage[sizeof(BF2VoipPacketData::FullRoutingDataSet)];
            std::memset(storage, kFills[pass], sizeof storage);
            new (storage) BF2VoipPacketData::FullRoutingDataSet(source.empty() ? 0 : reinterpret_cast<const char*>(&source[0]));
            check.bytes("0x104 bytes", out["bytes"].text, storage, 0x104);
        }
        return;
    }
    check.integer("unknown constructor case", 0, 1);
}

// ---- open2.dtors -------------------------------------------------------------------------------

// Retail's D0/D1/D2 of the two abstract bases are only reached through derived objects. The
// deriving test classes count operator delete; destroying one runs the base destructor body
// (D2), the deleting form also frees the object. vptr (+0x00..+0x03) is x86 layout: not compared.
int g_deletes = 0;
struct DeletingAuthenticator : dice::hfe::Authenticator
{
    void setStatusCallback(dice::hfe::AuthStatusCallback, void*) {}
    const char* getChallengeString() { return ""; }
    unsigned int connectPlayer(int, int, unsigned int, const char*, const char*) { return 0; }
    void disconnectPlayer(int, int) {}
    void update() {}
    static void operator delete(void* p) { ++g_deletes; ::operator delete(p); }
};
struct DeletingClassManager : dice::hfe::ClassManager
{
    static void operator delete(void* p) { ++g_deletes; ::operator delete(p); }
};

template<class Derived, class Base>
int destroyCounting(bool deleting)
{
    g_deletes = 0;
    if (deleting)
    {
        Base* object = new Derived;
        delete object;                      // virtual: the deleting destructor
    }
    else
    {
        alignas(Derived) unsigned char storage[sizeof(Derived)];
        Derived* object = new (storage) Derived;
        object->~Derived();                 // complete-object destructor, no deallocation
    }
    return g_deletes;
}

void runDtors(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS
    if (needInOut(check, record) && runSeamDtor(record, check)) return;
#endif
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "variant", Json::String) || !need(check, out, "deletes", Json::Array) ||
        !needAll(check, out["deletes"], "deletes", 's'))
        return;
    const std::string& id = record["id"].text;
    const std::string& variant = in["variant"].text;
    if (variant != "D0" && variant != "D1" && variant != "D2") { check.integer("known destructor variant", 1, 0); return; }
    if (id.find("MessageEW") != std::string::npos)
    {
        check.pending("the four EventWrapper classes are in GameServer.cpp's anonymous namespace; they are only "
                      "created and destroyed inside GameServer's event handlers");
        return;
    }
    for (size_t i = 0; i < out["deletes"].items.size(); ++i)
        if (out["deletes"][i].text != "this") { check.text("deleted pointer", out["deletes"][i].text, "this"); return; }
    int deletes = -1;
    if (id.find("13AuthenticatorD") != std::string::npos)
        deletes = destroyCounting<DeletingAuthenticator, dice::hfe::Authenticator>(variant == "D0");
    else if (id.find("13IClassManagerD") != std::string::npos)
        deletes = destroyCounting<DeletingClassManager, dice::hfe::IClassManager>(variant == "D0");
    else { check.integer("unknown destructor case", 0, 1); return; }
    check.integer("operator delete calls on the object", static_cast<long long>(out["deletes"].items.size()), deletes);
}

// ---- open2.getAsString --------------------------------------------------------------------------

// A real MemStream whose size and pointer answer as the record's stream did (they may disagree:
// retail sizes with strlen, then writes at index getSize()).
struct RecordedMemStream : dice::hfe::io::MemStream
{
    std::vector<unsigned char> buffer;
    int size;
    std::vector<std::string> calls;
    int getSize() { calls.push_back("0x38"); return size; }
    void* getPtr() { calls.push_back("0x3c"); return buffer.empty() ? 0 : &buffer[0]; }
};

void runGetAsString(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "size", Json::Number) || !need(check, out, "length", Json::Number) ||
        !need(check, out, "bytes", Json::String) || !need(check, out, "stream_calls", Json::Array) ||
        !needAll(check, out["stream_calls"], "stream calls", 's'))
        return;
    RecordedMemStream* stream = new RecordedMemStream;
    if (!needHex(check, in, "buffer", stream->buffer)) return;
    stream->buffer.resize(stream->buffer.size() + 64, 0);
    stream->size = static_cast<int>(in["size"].number);
    const std::vector<unsigned char> input = stream->buffer;    // snapshot before the call
    const std::string result = dice::hfe::tool::getAsString(stream);
    // Retail never writes the stream's bytes; neither may ours.
    check.integer("stream bytes unchanged by the call", 1, stream->buffer == input ? 1 : 0);
    std::string retailCalls, ourCalls;
    for (size_t i = 0; i < out["stream_calls"].items.size(); ++i) retailCalls += out["stream_calls"][i].text + " ";
    for (size_t i = 0; i < stream->calls.size(); ++i) ourCalls += stream->calls[i] + " ";
    std::vector<unsigned char> retailBytes;
    if (!needHex(check, out, "bytes", retailBytes)) return;
    const bool sameAsRetail = static_cast<long long>(result.size()) == out["length"].number &&
                              std::string(retailBytes.begin(), retailBytes.end()) == result && retailCalls == ourCalls;
    if (!sameAsRetail)
    {
        // Documented retail fix (docs/retail-fixes.md, "tool::getAsString no longer writes past its
        // string"): the body copies getSize() bytes after one getSize() and one getPtr() call. A
        // difference is accepted only when ours is exactly that documented behaviour.
        const size_t size = static_cast<size_t>(in["size"].number);
        const std::string fixed = size ? std::string(reinterpret_cast<const char*>(&input[0]), size) : std::string();
        const std::string fixedCalls = size ? "0x38 0x3c " : "0x38 ";
        if (result == fixed && ourCalls == fixedCalls)
        {
            check.documented("tool::getAsString retail fix: copies getSize() bytes, one getSize() call");
            if (g_verbose)
                std::printf("      documented: retail length %lld calls %s / ours length %d calls %s\n", out["length"].number,
                            retailCalls.c_str(), static_cast<int>(result.size()), ourCalls.c_str());
            return;
        }
    }
    check.integer("length", out["length"].number, static_cast<long long>(result.size()));
    check.bytes("bytes", out["bytes"].text, reinterpret_cast<const unsigned char*>(result.data()), result.size());
    check.text("stream slot calls (0x38 getSize, 0x3c getPtr)", retailCalls, ourCalls);
    // popped and leak_hard_calls are x86 ABI / library facts: not compared.
}

// ---- open2.consoleHelpers ------------------------------------------------------------------------

// One ordered trace for every recorder object of a case; names are serialised as <length>:<bytes>.
std::vector<std::string> g_trace;
std::string sized(const std::string& text) { char n[16]; std::snprintf(n, sizeof n, "%u:", static_cast<unsigned>(text.size())); return n + text; }

struct RecordingClassManager : dice::hfe::ClassManager
{
    std::map<std::string, unsigned int> known;
    bool getClassID(const std::string& name, unsigned int& id)
    {
        g_trace.push_back("classManager 0x2c " + sized(name));
        std::map<std::string, unsigned int>::const_iterator it = known.find(name);
        if (it == known.end()) return false;
        id = it->second;
        return true;
    }
    void registerSingleton(const dice::hfe::SingletonRegInfo& info)
    {
        char text[96];
        std::snprintf(text, sizeof text, " target %d iid %d cid %08x mode %d", info.instance == &dice::hfe::world::heightmapCluster ? 1 : 0,
                      info.iid == dice::hfe::world::IID_IHeightmapCluster ? 1 : 0, info.classId, info.flags);
        g_trace.push_back("classManager 0x44 " + sized(info.name) + text);
    }
};

struct RecordingCollisionManager : dice::hfe::world::CollisionManager
{
    dice::hfe::world::CollisionMeshTemplate* existing;
    dice::hfe::world::CollisionMeshTemplate* getCollisionMeshTemplate(const std::string& name)
    { g_trace.push_back("collisionManager 0x28 " + sized(name)); return existing; }
    void create(const std::string& name) { g_trace.push_back("collisionManager 0x24 " + sized(name)); }
};

struct DirectoryConsole : dice::hfe::io::OldConsole
{
    std::string directory;
    const std::string& getWorkingPath() const { g_trace.push_back("mainConsole 0x88"); return directory; }
};

std::string traceText()
{
    std::string out;
    for (size_t i = 0; i < g_trace.size(); ++i) out += g_trace[i] + "\n";
    return out;
}

void runConsoleHelpers(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "name", Json::String) || !need(check, out, "calls", Json::Array)) return;
    const std::string& id = record["id"].text;
    const std::string name = in["name"].text;
    for (size_t i = 0; i < out["calls"].items.size(); ++i) if (!needShape(check, out["calls"][i], "call", "ss")) return;
    std::string expected;
    if (idStarts(id, "heightmapCluster_create/"))
    {
        if (!need(check, in, "known_classes", Json::Array) || !needAll(check, in["known_classes"], "known classes", 's') ||
            !need(check, out, "lookups", Json::Array) || !needAll(check, out["lookups"], "lookups", 's') ||
            !need(check, out, "creates", Json::Array))
            return;
        // Retail's trace: the slot calls in order, the looked-up names in order, one descriptor per
        // registration. Rebuild it in the recorder's format.
        size_t lookup = 0, create = 0;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            const Json& c = out["calls"][i];
            if (c[0].text != "classManager") { check.text("recorded object", "classManager", c[0].text); return; }
            if (c[1].text == "0x2c")
            {
                if (lookup >= out["lookups"].items.size()) { check.integer("one name per lookup", 1, 0); return; }
                expected += "classManager 0x2c " + sized(out["lookups"][lookup++].text) + "\n";
            }
            else if (c[1].text == "0x44")
            {
                if (create >= out["creates"].items.size()) { check.integer("one descriptor per registration", 1, 0); return; }
                const Json& d = out["creates"][create++];
                if (!need(check, d, "class_name", Json::String) || !need(check, d, "target_is_heightmapCluster", Json::Bool) ||
                    !need(check, d, "iid_is_IHeightmapCluster", Json::Bool) || !need(check, d, "class_id", Json::String) ||
                    !need(check, d, "mode", Json::Number))
                    return;
                char text[96];
                std::snprintf(text, sizeof text, " target %d iid %d cid %08x mode %lld", d["target_is_heightmapCluster"].boolean ? 1 : 0,
                              d["iid_is_IHeightmapCluster"].boolean ? 1 : 0, word(d["class_id"]), d["mode"].number);
                expected += "classManager 0x44 " + sized(d["class_name"].text) + text + "\n";
            }
            else { check.text("recorded slot", "0x2c or 0x44", c[1].text); return; }
        }
        if (lookup != out["lookups"].items.size() || create != out["creates"].items.size())
        { check.integer("every recorded name and descriptor belongs to a call", 1, 0); return; }
        std::vector<std::string> known;
        for (size_t i = 0; i < in["known_classes"].items.size(); ++i) known.push_back(in["known_classes"][i].text);
        std::string report;
        if (!childText(check, [name, known]() {
                g_trace.clear();
                RecordingClassManager* manager = new RecordingClassManager;
                for (size_t i = 0; i < known.size(); ++i) manager->known[known[i]] = 0x1234;
                dice::hfe::classManager = manager;
                dice::hfe::world::heightmapCluster_create(name);
                childReport(traceText());
            }, report))
            return;
        check.text("ordered trace (slots, full names, descriptor)", expected, report);
        return;
    }
    if (idStarts(id, "collisionManager_createTemplate/"))
    {
        if (!need(check, in, "template_exists", Json::Bool) || !need(check, in, "console_directory", Json::String) ||
            !need(check, out, "finds", Json::Array) || !needAll(check, out["finds"], "finds", 's') ||
            !need(check, out, "creates", Json::Array) || !needAll(check, out["creates"], "creates", 's') ||
            !need(check, out, "template_0x20_after", Json::String))
            return;
        size_t find = 0, create = 0;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            const Json& c = out["calls"][i];
            const std::string call = c[0].text + " " + c[1].text;
            if (call == "collisionManager 0x28")
            {
                if (find >= out["finds"].items.size()) { check.integer("one name per lookup", 1, 0); return; }
                expected += call + " " + sized(out["finds"][find++].text) + "\n";
            }
            else if (call == "collisionManager 0x24")
            {
                if (create >= out["creates"].items.size()) { check.integer("one name per creation", 1, 0); return; }
                expected += call + " " + sized(out["creates"][create++].text) + "\n";
            }
            else if (call == "mainConsole 0x88") expected += call + "\n";
            else { check.text("recorded call", "a collision manager or console slot", call); return; }
        }
        if (find != out["finds"].items.size() || create != out["creates"].items.size())
        { check.integer("every recorded name belongs to a call", 1, 0); return; }
        expected += "directory " + sized(out["template_0x20_after"].text) + "\n";
        const bool exists = in["template_exists"].boolean;
        const std::string directory = in["console_directory"].text;
        std::string report;
        if (!childText(check, [name, exists, directory]() {
                dice::hfe::eventManager = new dice::hfe::EventManager;
                RecordingCollisionManager* manager = new RecordingCollisionManager;
                dice::hfe::world::CollisionMeshTemplate* tmpl = new dice::hfe::world::CollisionMeshTemplate;
                tmpl->m_directory = "old/";
                manager->existing = exists ? tmpl : 0;
                DirectoryConsole* console = new DirectoryConsole;
                console->directory = directory;
                dice::hfe::world::collisionManager = manager;
                dice::hfe::io::mainConsole = console;
                g_trace.clear();
                dice::hfe::world::collisionManager_createTemplate(name);
                childReport(traceText() + "directory " + sized(tmpl->m_directory) + "\n");
            }, report))
            return;
        check.text("ordered trace (slots, full names) and the template directory", expected, report);
        return;
    }
    check.integer("unknown console helper case", 0, 1);
}

// ---- open2.python: the real functions over the real (linked) Python runtime, in a child ----------

// The retail records came from stubbed Python API functions; only the fields that do not depend on
// the stubs' answers are compared (results, error state and its message, out bytes for exact ints,
// the release of the attribute reference). Records whose outcome is a stub answer are pending.
std::string pyErrorText()
{
    if (!PyErr_Occurred()) return "none";
    PyObject *type = 0, *value = 0, *trace = 0;
    PyErr_Fetch(&type, &value, &trace);
    std::string text = value && PyString_Check(value) ? PyString_AsString(value) : "set";
    PyErr_Restore(type, value, trace);
    return text;
}

void runPython(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS
    if (needInOut(check, record) && runSeamExtractField(record, check)) return;
#endif
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (id == "pythonHost")
    {
        if (!need(check, out, "same_object_every_call", Json::Bool) || !need(check, out, "object_symbol", Json::Array)) return;
        check.integer("same object every call", out["same_object_every_call"].boolean ? 1 : 0,
                      dice::hfe::pythonHost() == dice::hfe::pythonHost() ? 1 : 0);
        // object_symbol names the x86 image's static; not comparable by name.
        return;
    }
    if (idStarts(id, "py_argot/"))
    {
        if (!need(check, in, "error_pending", Json::Bool) || !need(check, in, "args", Json::Bool) || !need(check, in, "item", Json::Bool) ||
            !need(check, out, "eax", Json::Number) || !need(check, out, "error_after", Json::Bool) || !need(check, out, "calls", Json::Array) ||
            !need(check, out, "token_written", Json::Bool))
            return;
        const std::string name = idSuffix(id);
        // The fixture's tuple index is 2; the recorded PyTuple_GetItem call must carry it.
        const int kIndex = 2;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            const Json& c = out["calls"][i];
            if (c.kind == Json::Array && !c.items.empty() && c[0].text == "PyTuple_GetItem")
            {
                if (!needShape(check, c, "PyTuple_GetItem call", "ssn")) return;
                check.integer("recorded tuple index", kIndex, c[2].number);
            }
        }
        const bool pending = in["error_pending"].boolean, args = in["args"].boolean, item = in["item"].boolean;
        const bool parseFails = name == "parse-fails";
        // Real tuples of objects carrying real PyCObject tokens (distinct pointers per index), so the
        // token written identifies which index was forwarded; without an item at index 2 the tuple has
        // two entries. A parse failure is an item without a token attribute.
        std::string report;
        if (!childText(check, [pending, args, item, parseFails, kIndex]() {
                Py_Initialize();
                PyRun_SimpleString("class RRToken:\n    pass\n");
                PyObject* main = PyImport_AddModule("__main__");
                PyObject* cls = PyObject_GetAttrString(main, "RRToken");
                const int size = item ? 4 : kIndex;
                PyObject* tuple = args ? PyTuple_New(size) : 0;
                for (int i = 0; tuple && i < size; ++i)
                {
                    PyObject* o = PyInstance_New(cls, 0, 0);
                    if (!(parseFails && i == kIndex))
                        PyObject_SetAttrString(o, "token", PyCObject_FromVoidPtr(g_identity + 10 + i, 0));
                    PyTuple_SetItem(tuple, i, o);
                }
                if (pending) PyErr_SetString(PyExc_RuntimeError, "pending");
                dice::hfe::python::ObjectToken* token = reinterpret_cast<dice::hfe::python::ObjectToken*>(g_identity + 3);
                const int result = dice::hfe::python::py_argot(tuple, kIndex, token);
                const int written = token == reinterpret_cast<dice::hfe::python::ObjectToken*>(g_identity + 3) ? -1
                                    : static_cast<int>(reinterpret_cast<char*>(token) - (g_identity + 10));
                char line[200];
                std::snprintf(line, sizeof line, "%d %d %s\n", result, written, pyErrorText().c_str());
                childReport(line);
            }, report))
            return;
        int result = -1, written = -2;
        char error[160] = { 0 };
        if (std::sscanf(report.c_str(), "%d %d %159[^\n]", &result, &written, error) != 3) { check.integer("child report", 1, 0); return; }
        if (name == "parsed")
        {
            // Retail's parse_arg was a stub answering 0 and writing a token; ours parses a real token:
            // success and the token of the forwarded index.
            check.integer("result", out["eax"].number, result);
            check.integer("token written", out["token_written"].boolean ? 1 : 0, written >= 0 ? 1 : 0);
            check.integer("token taken from the recorded index", kIndex, written);
            check.integer("no error after a successful parse", out["error_after"].boolean ? 1 : 0, std::string(error) != "none" ? 1 : 0);
            return;
        }
        check.integer("result", out["eax"].number, result);
        if (parseFails)
        {
            // The stub wrote a token and set no error even when answering 1: those two fields are the
            // stub's; ours fails before writing and sets the parser's error.
            check.integer("token not written by a failed parse", 0, written >= 0 ? 1 : 0);
            check.integer("error set by the failed parse", 1, std::string(error) != "none" ? 1 : 0);
            return;
        }
        check.integer("error pending after", out["error_after"].boolean ? 1 : 0, std::string(error) != "none" ? 1 : 0);
        check.integer("token written", out["token_written"].boolean ? 1 : 0, written >= 0 ? 1 : 0);
        if (name == "no-args")
        {
            const Json& calls = out["calls"];
            if (calls.items.size() < 2 || !needShape(check, calls[1], "SetString call", "ss")) { check.integer("SetString recorded", 1, 0); return; }
            check.text("error message", calls[1][1].text, error);
        }
        return;
    }
    if (idStarts(id, "extractField_"))
    {
        check.pending("extractField<double>/<int> are now implicit template instantiations local to PythonHost.cpp (the "
                      "ELF's weak placement) and are inlined into updateTimers, so no symbol exists for a check to call; "
                      "the open2 scenario's timers cover them through updateTimers");
        return;
    }
    check.integer("unknown python case", 0, 1);
}

std::string joinText(const std::vector<std::string>& items)
{
    std::string out;
    for (size_t i = 0; i < items.size(); ++i) out += (i ? "|" : "") + items[i];
    return out;
}

#include "server_open2_doubles.inc"

// ---- open2.objects ---------------------------------------------------------------------------------

struct RecordingSaveable : dice::hfe::io::IConsoleSaveable
{
    std::vector<std::string>* calls;
    bool answer;
    void addRef() {}
    int getRef() { return 1; }
    int release() { return 1; }
    void* queryInterface(unsigned int) const { return 0; }
    bool makeScript(dice::hfe::io::IStream* stream)
    {
        calls->push_back(stream == reinterpret_cast<dice::hfe::io::IStream*>(g_identity + 5) ? "saveable 0x10 stream" : "saveable 0x10 other");
        return answer;
    }
};
struct RecordingBase : dice::hfe::IBase
{
    std::vector<std::string>* calls;
    dice::hfe::io::IConsoleSaveable* saveable;
    void addRef() {}
    int getRef() { return 1; }
    int release() { return 1; }
    void* queryInterface(unsigned int iid) const
    {
        char line[48];
        std::snprintf(line, sizeof line, "base 0xc %08x", iid);
        calls->push_back(line);
        return saveable;
    }
};

void runObjects(const Json& record, CaseCheck& check)
{
#if BF2_RR_SEAMS
    if (needInOut(check, record) && runSeamNametag(record, check)) return;
#endif
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (idStarts(id, "PCOPredicator.getFlags/"))
    {
        if (!need(check, in, "field_0x04", Json::String) || !need(check, out, "eax", Json::String)) return;
        dice::hfe::world::PCOPredicator predicator;
        predicator.m_flags = word(in["field_0x04"]);
        check.integer("flags", word(out["eax"]), predicator.getFlags());
        return;
    }
    if (id == "PCOPredicator.performCulling")
    {
        if (!need(check, out, "eax", Json::Number)) return;
        dice::hfe::world::PCOPredicator predicator;
        check.integer("result", out["eax"].number, predicator.performCulling(0) ? 1 : 0);
        return;
    }
    if (idStarts(id, "makeConsoleScript/"))
    {
        if (!need(check, in, "base", Json::Bool) || !need(check, in, "stream", Json::Bool) || !need(check, in, "saveable", Json::Bool) ||
            !need(check, in, "save_returns", Json::Number) || !need(check, out, "result", Json::Number) || !need(check, out, "calls", Json::Array))
            return;
        const long long answer = in["save_returns"].number;
        if (answer != 0 && answer != 1)
        {
            check.pending("the saveable answers a word whose low byte is zero; a C++ bool return cannot carry that");
            return;
        }
        std::vector<std::string> calls;
        RecordingSaveable saveable;
        saveable.calls = &calls;
        saveable.answer = answer != 0;
        RecordingBase base;
        base.calls = &calls;
        base.saveable = in["saveable"].boolean ? &saveable : 0;
        const bool result = dice::hfe::tool::makeConsoleScript(in["base"].boolean ? &base : 0,
            in["stream"].boolean ? reinterpret_cast<dice::hfe::io::IStream*>(g_identity + 5) : 0);
        check.integer("result", out["result"].number, result ? 1 : 0);
        std::string retail;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            const Json& c = out["calls"][i];
            if (!needShape(check, c, "call", "sss")) return;
            retail += (i ? "|" : "") + c[0].text + " " + c[1].text + " " + c[2].text;
        }
        check.text("calls", retail, joinText(calls));
        return;
    }
    if (idStarts(id, "NullNametagManager."))
    {
        check.pending("addTouchItem(TargetObject*), getNametagRenderer, getOrderMarkertagRenderer and testAngleToCrosshair are "
                      "declared only on SingletonServer.cpp's anonymous NullNametagManager, not on INametagManager, so no caller "
                      "outside that file reaches them");
        return;
    }
#if BF2_RR_SEAMS
    if (idStarts(id, "NoMobilePredicate.predicate/")) { rr_doubles::runNoMobilePredicate(record, check); return; }
#endif
    if (idStarts(id, "NoMobilePredicate."))
    {
        check.pending("NoMobilePredicate is in ModuleWorldObjTemplGame.cpp's anonymous namespace: replayed through the "
                      "object_predicate seam only when the check is built with BF2_RR_SEAMS");
        return;
    }
#if BF2_RR_SEAMS
    if (idStarts(id, "findHelicopterMainEngineObject/")) { rr_doubles::runHelicopter(record, check); return; }
    if (idStarts(id, "getIsAttached/")) { rr_doubles::runGetIsAttached(record, check); return; }
    if (id == "uf_childrenHelper" || id == "uf_recurseHelper") { rr_doubles::runUfHelper(record, check); return; }
#endif
    if (idStarts(id, "findHelicopterMainEngineObject/") || idStarts(id, "getIsAttached/") || id == "uf_childrenHelper" ||
        id == "uf_recurseHelper")
    {
        check.pending("replayed through the helicopter_engine / projectile_attachment / object_flags seams with the "
                      "strict doubles (server_open2_doubles.inc) only when the check is built with BF2_RR_SEAMS");
        return;
    }
    check.integer("unknown objects case", 0, 1);
}

// ---- open2.mapListRaw ------------------------------------------------------------------------------
//
// The readers/writers are file-local in MapList.cpp. Their own contract (destination, cursor
// advance, the 16-bit destination's tail, assignment over a non-empty string) needs the per-file
// test seam (Code/Tests/retail_seams, static library bf2_retail_seam_maplist): runMapListRawDirect
// below replays every record against it and only needs mapListSeam() to return the seam's four entry
// points. Until the seam is linked (BF2_RR_SEAM_MAPLIST), the records go through the caller
// MapList::updateFromDataBlock, which is caller coverage only.

void putShort(std::vector<unsigned char>& block, unsigned int v) { block.push_back(v & 0xFF); block.push_back((v >> 8) & 0xFF); }
void putText(std::vector<unsigned char>& block, const std::string& text)
{
    putShort(block, static_cast<unsigned int>(text.size()));
    block.insert(block.end(), text.begin(), text.end());
}

struct MapListSeam
{
    void (*readUShort)(const unsigned char*&, unsigned short*);
    void (*readShort)(const unsigned char*&, short*);
    void (*writeShort)(unsigned char*&, short);
    void (*readString)(const unsigned char*&, std::string*);
};

#if BF2_RR_SEAM_MAPLIST
const MapListSeam* mapListSeam();   // server_open2_seams.inc (retail_seam::readRaw / writeRaw)
#else
const MapListSeam* mapListSeam() { return 0; }
#endif

void runMapListRawDirect(const Json& record, CaseCheck& check, const MapListSeam& seam)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const std::string& id = record["id"].text;
    if (idStarts(id, "read_raw_ushort/") || idStarts(id, "read_raw_short/"))
    {
        if (!need(check, in, "bytes", Json::String) || !need(check, out, "value", Json::Number) ||
            !need(check, out, "untouched_after_value", Json::String) || !need(check, out, "advance", Json::Number))
            return;
        const unsigned int value = word(in["bytes"]);
        unsigned char buffer[8] = { static_cast<unsigned char>(value & 0xFF), static_cast<unsigned char>(value >> 8), 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE };
        const unsigned char* cursor = buffer;
        unsigned char destination[4] = { 0xA5, 0xA5, 0xA5, 0xA5 };
        long long got;
        if (idStarts(id, "read_raw_ushort/")) { seam.readUShort(cursor, reinterpret_cast<unsigned short*>(destination)); got = *reinterpret_cast<unsigned short*>(destination); }
        else { seam.readShort(cursor, reinterpret_cast<short*>(destination)); got = *reinterpret_cast<short*>(destination); }
        check.integer("value", out["value"].number, got);
        check.bytes("destination tail", out["untouched_after_value"].text, destination + 2, 2);
        check.integer("advance", out["advance"].number, cursor - buffer);
        return;
    }
    if (idStarts(id, "write_raw_short/"))
    {
        if (!need(check, in, "value", Json::Number) || !need(check, out, "bytes", Json::String) || !need(check, out, "advance", Json::Number)) return;
        unsigned char buffer[4] = { 0xA5, 0xA5, 0xA5, 0xA5 };
        unsigned char* cursor = buffer;
        seam.writeShort(cursor, static_cast<short>(in["value"].number));
        check.bytes("bytes", out["bytes"].text, buffer, 4);
        check.integer("advance", out["advance"].number, cursor - buffer);
        return;
    }
    if (id == "read_raw_string/sequence" || id == "read_raw_string/long-lengths")
    {
        if (!need(check, out, "reads", Json::Array)) return;
        std::vector<std::string> texts;
        if (id == "read_raw_string/sequence")
        {
            if (!need(check, in, "strings", Json::Array) || !needAll(check, in["strings"], "strings", 's')) return;
            for (size_t i = 0; i < in["strings"].items.size(); ++i) texts.push_back(in["strings"][i].text);
        }
        else
        {
            if (!need(check, in, "lengths", Json::Array) || !needAll(check, in["lengths"], "lengths", 'n', 3)) return;
            std::string a(static_cast<size_t>(in["lengths"][0].number), '\0'), b(static_cast<size_t>(in["lengths"][1].number), '\0');
            for (size_t i = 0; i < a.size(); ++i) a[i] = static_cast<char>((i * 7 + 1) & 0xFF);
            for (size_t i = 0; i < b.size(); ++i) b[i] = static_cast<char>((i * 13 + 5) & 0xFF);
            texts.push_back(a); texts.push_back(b); texts.push_back("tail");
        }
        if (out["reads"].items.size() != texts.size()) { check.integer("one read per string", static_cast<long long>(texts.size()), static_cast<long long>(out["reads"].items.size())); return; }
        std::vector<unsigned char> block;
        for (size_t i = 0; i < texts.size(); ++i) putText(block, texts[i]);
        block.insert(block.end(), 4, 0xEE);
        const unsigned char* cursor = &block[0];
        for (size_t i = 0; i < texts.size(); ++i)
        {
            std::string destination = "previous";          // retail's fixture destination
            seam.readString(cursor, &destination);
            const Json& r = out["reads"][i];
            if (id == "read_raw_string/sequence")
            {
                if (!needShape(check, r, "read", "sn")) return;
                check.text("string read", r[0].text, destination);
                check.integer("advance after the read", r[1].number, cursor - &block[0]);
            }
            else
            {
                if (!needShape(check, r, "read", "nsn")) return;
                check.integer("length read", r[0].number, static_cast<long long>(destination.size()));
                check.integer("bytes read unchanged", 1, destination == texts[i] ? 1 : 0);
                check.integer("advance after the read", r[2].number, cursor - &block[0]);
            }
        }
        return;
    }
    check.integer("unknown mapListRaw case", 0, 1);
}



void runMapListRaw(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    if (const MapListSeam* seam = mapListSeam())
    {
        runMapListRawDirect(record, check, *seam);
        // Caller coverage on top: retail's updateFromDataBlock reads mapSize with the unsigned reader.
        if (idStarts(record["id"].text, "read_raw_ushort/") && in["bytes"].kind == Json::String && out["value"].kind == Json::Number)
        {
            std::vector<unsigned char> block;
            putShort(block, 1); putShort(block, 0); putText(block, ""); putText(block, ""); putShort(block, word(in["bytes"]));
            dice::hfe::MapList list;
            list.updateFromDataBlock(&block[0], static_cast<unsigned int>(block.size()));
            check.integer("caller: entry mapSize read unsigned by updateFromDataBlock", out["value"].number,
                          list.getMapCount() == 1 ? list.getEntry(0)->mapSize : -999999);
        }
        return;
    }
    const std::string& id = record["id"].text;
    if (idStarts(id, "read_raw_short/") || idStarts(id, "write_raw_short/"))
    {
        check.pending("retail's signed 16-bit read_raw/write_raw have no caller (retail's MapList reads and writes "
                      "mapSize unsigned; see read_raw_ushort via the entry path); file-local here, no seam");
        return;
    }
    if (idStarts(id, "read_raw_ushort/"))
    {
        if (!need(check, in, "bytes", Json::String) || !need(check, out, "value", Json::Number)) return;
        const unsigned int value = word(in["bytes"]);
        // Header word (the current-map index) ...
        std::vector<unsigned char> block;
        putShort(block, 0);
        putShort(block, value);
        dice::hfe::MapList list;
        list.updateFromDataBlock(&block[0], static_cast<unsigned int>(block.size()));
        check.integer("via the current-map word", out["value"].number, list.getCurrentMap());
        // ... and the entry's mapSize, which retail's updateFromDataBlock reads with the same
        // unsigned reader.
        block.clear();
        putShort(block, 1);
        putShort(block, 0);
        putText(block, "");
        putText(block, "");
        putShort(block, value);
        list.updateFromDataBlock(&block[0], static_cast<unsigned int>(block.size()));
        check.integer("via an entry's mapSize (unsigned in retail's caller)", out["value"].number,
                      list.getMapCount() == 1 ? list.getEntry(0)->mapSize : -999999);
        // untouched_after_value / advance: the local's tail and the cursor are not observable here.
        return;
    }
    if (id == "read_raw_string/sequence")
    {
        if (!need(check, in, "strings", Json::Array) || !needAll(check, in["strings"], "strings", 's') ||
            !need(check, out, "reads", Json::Array))
            return;
        const Json& strings = in["strings"];
        const Json& reads = out["reads"];
        if (reads.items.size() != strings.items.size()) { check.integer("one read per string", 1, 0); return; }
        for (size_t i = 0; i < reads.items.size(); ++i) if (!needShape(check, reads[i], "read", "sn")) return;
        // Pairs become (name, gameMode) of consecutive entries; an odd last string is not reached.
        const size_t pairs = strings.items.size() / 2;
        std::vector<unsigned char> block;
        putShort(block, static_cast<unsigned int>(pairs));
        putShort(block, 0);
        for (size_t e = 0; e < pairs; ++e)
        {
            putText(block, strings[2 * e].text);
            putText(block, strings[2 * e + 1].text);
            putShort(block, 0);
        }
        dice::hfe::MapList list;
        list.updateFromDataBlock(&block[0], static_cast<unsigned int>(block.size()));
        check.integer("entries", static_cast<long long>(pairs), list.getMapCount());
        for (size_t e = 0; e < pairs && static_cast<int>(e) < list.getMapCount(); ++e)
        {
            check.text("name read", reads[2 * e][0].text, list.getEntry(static_cast<int>(e))->name);
            check.text("gameMode read", reads[2 * e + 1][0].text, list.getEntry(static_cast<int>(e))->gameMode);
        }
        return;
    }
    if (id == "read_raw_string/long-lengths")
    {
        if (!need(check, in, "lengths", Json::Array) || !needAll(check, in["lengths"], "lengths", 'n') ||
            !need(check, in, "sha256", Json::Array) || !need(check, out, "reads", Json::Array) ||
            out["reads"].items.size() != in["lengths"].items.size() || in["lengths"].items.size() < 2)
        { check.integer("long-lengths record shape", 1, 0); return; }
        // Retail read each string back unchanged (same length and digest as the input).
        for (size_t i = 0; i < out["reads"].items.size(); ++i)
        {
            if (!needShape(check, out["reads"][i], "read", "nsn")) return;
            check.integer("retail read the full length", in["lengths"][i].number, out["reads"][i][0].number);
            check.text("retail read the bytes unchanged", in["sha256"][i].text, out["reads"][i][1].text);
        }
        std::string first(static_cast<size_t>(in["lengths"][0].number), '\0'), second(static_cast<size_t>(in["lengths"][1].number), '\0');
        for (size_t i = 0; i < first.size(); ++i) first[i] = static_cast<char>((i * 7 + 1) & 0xFF);
        for (size_t i = 0; i < second.size(); ++i) second[i] = static_cast<char>((i * 13 + 5) & 0xFF);
        std::vector<unsigned char> block;
        putShort(block, 1);
        putShort(block, 0);
        putText(block, first);
        putText(block, second);
        putShort(block, 0);
        dice::hfe::MapList list;
        list.updateFromDataBlock(&block[0], static_cast<unsigned int>(block.size()));
        const bool one = list.getMapCount() == 1;
        check.integer("name length", in["lengths"][0].number, one ? static_cast<long long>(list.getEntry(0)->name.size()) : -1);
        check.integer("gameMode length", in["lengths"][1].number, one ? static_cast<long long>(list.getEntry(0)->gameMode.size()) : -1);
        check.integer("name bytes unchanged", 1, one && list.getEntry(0)->name == first ? 1 : 0);
        check.integer("gameMode bytes unchanged", 1, one && list.getEntry(0)->gameMode == second ? 1 : 0);
        return;
    }
    check.integer("unknown mapListRaw case", 0, 1);
}

// ---- open2.globals: only getActiveHeightmap has external linkage --------------------------------

void runGlobals(const Json& record, CaseCheck& check)
{
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (id == "getActiveHeightmap/no-cluster")
    {
        if (!needMember(check, out, "result", 'S') || !need(check, out, "calls", Json::Array)) return;
        dice::hfe::IBase* const saved = dice::hfe::world::heightmapCluster;
        dice::hfe::world::heightmapCluster = 0;
        const bool null = dice::hfe::world::getActiveHeightmap() == 0;
        dice::hfe::world::heightmapCluster = saved;
        check.integer("null without a cluster", out["result"].kind == Json::Null ? 1 : 0, null ? 1 : 0);
        check.integer("no calls", static_cast<long long>(out["calls"].items.size()), 0);
        return;
    }
    if (id == "getActiveHeightmap/cluster") { rr_doubles::runActiveHeightmapCluster(record, check); return; }
#if BF2_RR_SEAMS
    // With the seams every globals record has an adapter: an id none of them knows is a broken or
    // renamed record, never a pending one.
    if (rr_doubles::runGlobalsSeam(record, check)) return;
#else
    // Configurations without the seams cannot reach the file-local helpers: only their known ids
    // are pending.
    if (idStarts(id, "CAM_acc_active/") || idStarts(id, "activeAnimation/") || id == "getActiveControlMap/manager" ||
        idStarts(id, "inputDevice/") || idStarts(id, "getServerSquadManager/"))
    {
        check.pending("file-local console helper (CAM_acc_active, getActiveAnimation(Manager), getActiveControlMap, "
                      "getInputDevice, inputDevice_setInvertAxis / setAxisScale, getServerSquadManager): replayed only "
                      "through the Code/Tests/retail_seams libraries (BF2_RR_SEAMS), which this configuration does not link");
        return;
    }
#endif
    check.text("known open2.globals case id", "a case id with an adapter", id);
}

#include "server_open2_seams.inc"

// ---- dispatch -----------------------------------------------------------------------------------

typedef void (*Open2Runner)(const Json&, CaseCheck&);
Open2Runner open2RunnerFor(const std::string& suite)
{
    if (suite == "open2.md5") return runMd5;
    if (suite == "open2.tickManager") return runTickManager;
    if (suite == "open2.small") return runSmall;
    if (suite == "open2.constructors") return runConstructors;
    if (suite == "open2.dtors") return runDtors;
    if (suite == "open2.getAsString") return runGetAsString;
    if (suite == "open2.consoleHelpers") return runConsoleHelpers;
    if (suite == "open2.python") return runPython;
    if (suite == "open2.objects") return runObjects;
    if (suite == "open2.mapListRaw") return runMapListRaw;
    if (suite == "open2.globals") return runGlobals;
    if (suite == "open2.cone") return rr_doubles::runCone;
    if (suite == "arith.randomNormal") return rr_doubles::runRandomNormal;
    if (suite == "arith.effectSpeed") return rr_doubles::runEffectSpeed;
    if (suite == "open1.effectBundle") return rr_doubles::runEffectBundleMaterials;
    if (suite == "arith.gravityModifier") return rr_doubles::runGravityModifier;
    if (suite == "arith.fireStartDelay") return rr_doubles::runFireStartDelay;
    if (suite == "arith.ricochetRandom") return rr_doubles::runRicochetRandom;
    if (suite == "arith.penetrateRandom") return rr_doubles::runPenetrateRandom;
    if (suite == "arith.ricochetFull") return rr_doubles::runRicochetFull;
    if (suite == "arith.penetrateFull") return rr_doubles::runPenetrateFull;
    if (suite == "arith.trackedFriction") return rr_doubles::runTrackedFriction;
    if (suite == "arith.tickSetters") return rr_doubles::runTickSetter;
    if (suite == "arith.ammoMags") return rr_doubles::runAmmoMags;
    if (suite == "arith.soldierMaxDeviation") return rr_doubles::runSoldierMaxDeviation;
    if (suite == "arith.canTK") return rr_doubles::runCanTK;
    if (suite == "arith.reloadLeft") return rr_doubles::runReloadLeft;
    if (suite == "arith.refillPercent") return rr_doubles::runRefillPercent;
    if (suite == "arith.recoilTimers") return rr_doubles::runRecoilTimers;
    if (suite == "arith.updateDeviation") return rr_doubles::runUpdateDeviation;
    if (suite == "arith.doReload") return rr_doubles::runDoReload;
    if (suite == "arith.totalReload") return rr_doubles::runTotalReload;
    if (suite == "arith.coolWeapon") return rr_doubles::runCoolWeapon;
    if (suite == "arith.getDamage") return rr_doubles::runGetDamage;
    if (suite == "arith.thrownLaunch") return rr_doubles::runThrownLaunch;
    if (suite == "arith.detonationUpdate") return rr_doubles::runDetonationUpdate;
    if (suite == "arith.checkHeight") return rr_doubles::runCheckHeight;
    if (suite == "arith.followSegment") return rr_doubles::runFollowSegment;
    if (suite == "arith.positionalPhysics") return rr_doubles::runPositionalPhysics;
    if (suite == "arith.sleepHistory") return rr_doubles::runSleepHistory;
    if (suite == "arith.rotationalPhysics") return rr_doubles::runRotationalPhysics;
    if (suite == "arith.rotationTransform") return rr_doubles::runRotationTransform;
    if (suite == "arith.pointPositional") return rr_doubles::runPointPositional;
    if (suite == "arith.addPositionalSpeed") return rr_doubles::runAddPositionalSpeed;
    if (suite == "arith.dragModifier") return rr_doubles::runDragModifier;
    if (suite == "arith.rotMult" || suite == "arith.matMult" || suite == "arith.setInverse") return rr_doubles::runMatrix;
    if (suite == "arith.orthonormalBasis") return rr_doubles::runOrthonormalBasis;
    if (suite == "arith.timeToLive") return rr_doubles::runTimeToLive;
    if (suite == "arith.recoil") return rr_doubles::runRecoil;
    if (suite == "arith.deviationTable") return rr_doubles::runDeviationTable;
    if (suite == "arith.particleTtl") return rr_doubles::runParticleTtl;
#if BF2_RR_SEAMS
    if (suite == "open2.culler") return rr_doubles::runCuller;
    if (suite == "open2.lerp") return runLerp;
    if (suite == "open2.memory") return runMemorySeam;
#endif
    return 0;
}
