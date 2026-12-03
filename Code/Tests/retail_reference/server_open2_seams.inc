// [TEMP] Test scaffolding: batch-2 records replayed through the per-file test seams
// (Code/Tests/retail_seams, namespace retail_seam). Included by server_open2_replay.inc when
// BF2_RR_SEAMS is set. Same rules: the seam calls the production body; every expressible field.

#if BF2_RR_SEAMS

float floatOf(unsigned int bits) { float f; std::memcpy(&f, &bits, 4); return f; }

#if BF2_RR_SEAM_MAPLIST
const MapListSeam* mapListSeam()
{
    static const MapListSeam seam = {
        static_cast<void (*)(const unsigned char*&, unsigned short*)>(&retail_seam::readRaw),
        static_cast<void (*)(const unsigned char*&, short*)>(&retail_seam::readRaw),
        static_cast<void (*)(unsigned char*&, short)>(&retail_seam::writeRaw),
        static_cast<void (*)(const unsigned char*&, std::string*)>(&retail_seam::readRaw) };
    return &seam;
}
#endif

// lerp<float> / lerp<Vec3>: retail returns lerp<float> in st(0) at x87 extended precision; the
// caller stores it as binary32. Our float result is compared with that value rounded to binary32.
float ext80ToFloat(const std::string& hex)
{
    // hex is the 10-byte value written most significant byte first.
    std::vector<unsigned char> b;
    if (!hexBytes(hex, b) || b.size() != 10) return std::nanf("");
    unsigned long long mantissa = 0;
    for (int i = 2; i < 10; ++i) mantissa = (mantissa << 8) | b[i];
    const int expSign = (b[0] << 8) | b[1];
    const int exponent = expSign & 0x7FFF;
    const bool negative = (expSign & 0x8000) != 0;
    long double value;
    if (exponent == 0x7FFF) value = (mantissa << 1) ? std::nanl("") : INFINITY;
    else value = std::ldexp(static_cast<long double>(mantissa), exponent - 16383 - 63);
    return static_cast<float>(negative ? -value : value);
}

void runLerp(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "t", Json::String)) return;
    const std::string& id = record["id"].text;
    const float t = floatOf(word(in["t"]));
    if (idStarts(id, "float/"))
    {
        if (!need(check, in, "a", Json::String) || !need(check, in, "b", Json::String) || !need(check, out, "st0", Json::String)) return;
        const float result = retail_seam::lerpFloat(floatOf(word(in["a"])), floatOf(word(in["b"])), t);
        const float expected = ext80ToFloat(out["st0"].text);
        // NaN results compare as "a NaN" (the x87 default NaN and SSE's differ in sign).
        if (expected != expected) check.integer("NaN result", 1, result != result ? 1 : 0);
        else check.integer("result (retail st0 rounded to binary32)", bitsOf(expected), bitsOf(result));
        return;
    }
    if (idStarts(id, "vec3/"))
    {
        if (!need(check, in, "a", Json::Array) || !needAll(check, in["a"], "a", 's', 3) || !need(check, in, "b", Json::Array) ||
            !needAll(check, in["b"], "b", 's', 3) || !need(check, out, "result", Json::Array) || !needAll(check, out["result"], "result", 's', 3))
            return;
        dice::hfe::Vec3 a, b;
        a.x = floatOf(word(in["a"][0])); a.y = floatOf(word(in["a"][1])); a.z = floatOf(word(in["a"][2]));
        b.x = floatOf(word(in["b"][0])); b.y = floatOf(word(in["b"][1])); b.z = floatOf(word(in["b"][2]));
        const dice::hfe::Vec3 r = retail_seam::lerpVec3(a, b, t);
        const float got[3] = { r.x, r.y, r.z };
        for (int k = 0; k < 3; ++k)
        {
            const float expected = floatOf(word(out["result"][k]));
            if (expected != expected) check.integer("NaN component", 1, got[k] != got[k] ? 1 : 0);
            else check.integer("component", word(out["result"][k]), bitsOf(got[k]));
        }
        // popped: the x86 sret pop, ABI only.
        return;
    }
    check.integer("unknown lerp case", 0, 1);
}

// Records of open2.small / objects / dtors / python handled through a seam; false = not a seam case.
bool runSeamSmall(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const std::string& id = record["id"].text;
    if (idStarts(id, "qualityToString/"))
    {
        if (need(check, in, "quality", Json::Number) && need(check, out, "text", Json::String))
            check.text("text", out["text"].text,
                       retail_seam::qualityToString(static_cast<dice::hfe::SoundQuality>(in["quality"].number)));
        return true;
    }
    if (idStarts(id, "edgesSize/"))
    {
        if (need(check, in, "a", Json::Number) && need(check, in, "b", Json::Number) && need(check, out, "result", Json::Number))
            check.integer("result", out["result"].number,
                          retail_seam::edgesSize(static_cast<int>(in["a"].number), static_cast<int>(in["b"].number)));
        return true;
    }
    if (idStarts(id, "isUint/"))
    {
        if (need(check, in, "text", Json::String) && need(check, out, "result", Json::Number))
            check.integer("result", out["result"].number, retail_seam::isUint(in["text"].text) ? 1 : 0);
        return true;
    }
    if (idStarts(id, "insert_in_triple/"))
    {
        if (!need(check, in, "triple", Json::Array) || !needAll(check, in["triple"], "triple", 'n', 3) ||
            !need(check, in, "index", Json::Number) || !need(check, in, "value", Json::Number) ||
            !need(check, out, "triple", Json::Array) || !needAll(check, out["triple"], "triple after", 'n', 3))
            return true;
        dice::hfe::ai::triple<int, int, int> t = { static_cast<int>(in["triple"][0].number), static_cast<int>(in["triple"][1].number),
                                                   static_cast<int>(in["triple"][2].number) };
        const int value = static_cast<int>(in["value"].number);
        retail_seam::insertInTriple(t, static_cast<int>(in["index"].number), value);
        check.integer("first", out["triple"][0].number, t.first);
        check.integer("second", out["triple"][1].number, t.second);
        check.integer("third", out["triple"][2].number, t.third);
        return true;
    }
    if (idStarts(id, "buildFileInfo/"))
    {
        if (!need(check, in, "st_mode", Json::String) || !need(check, in, "st_size", Json::Number) || !need(check, out, "isDirectory", Json::Number) ||
            !need(check, out, "size", Json::Number) || !need(check, out, "zeroed", Json::Array) || !needAll(check, out["zeroed"], "zeroed", 's', 6))
            return true;
        struct stat status;
        std::memset(&status, 0, sizeof status);
        status.st_mode = static_cast<mode_t>(std::strtoul(in["st_mode"].text.c_str(), 0, 8));
        status.st_size = static_cast<off_t>(in["st_size"].number);
        for (int pass = 0; pass < 2; ++pass)
        {
            dice::hfe::io::FileInfo info;
            info.name = "rr";
            unsigned char* raw = reinterpret_cast<unsigned char*>(&info.isDirectory);
            std::memset(raw, kFills[pass], reinterpret_cast<unsigned char*>(&info.lastWriteTimeHigh) + 4 - raw);
            retail_seam::buildFileInfo(&info, &status);
            check.integer("isDirectory", out["isDirectory"].number, info.isDirectory ? 1 : 0);
            check.integer("size", out["size"].number, info.size);
            const unsigned int times[6] = { info.creationTimeLow, info.creationTimeHigh, info.lastAccessTimeLow,
                                            info.lastAccessTimeHigh, info.lastWriteTimeLow, info.lastWriteTimeHigh };
            for (int k = 0; k < 6; ++k) check.integer("time word zeroed", word(out["zeroed"][k]), times[k]);
            check.text("name untouched (the caller supplies it)", "rr", info.name);
        }
        return true;
    }
    return false;
}

bool runSeamDtor(const Json& record, CaseCheck& check)
{
    const std::string& id = record["id"].text;
    if (id.find("MessageEW") == std::string::npos) return false;
    const Json& out = record["out"];
    if (!need(check, record["in"], "variant", Json::String) || !need(check, out, "deletes", Json::Array) ||
        !needAll(check, out["deletes"], "deletes", 's'))
        return true;
    const std::string variant = record["in"]["variant"].text;
    if (variant != "D0" && variant != "D1") { check.integer("known destructor variant", 1, 0); return true; }
    using namespace retail_seam;
    EventWrapper* (*make)(void*) = 0;
    void (*destruct)(EventWrapper*) = 0;
    void (*destroy)(EventWrapper*) = 0;
    static dice::hfe::RadioMessageReceivedEvent* const radio = reinterpret_cast<dice::hfe::RadioMessageReceivedEvent*>(g_identity + 20);
    static dice::hfe::StringReceivedEvent* const text = reinterpret_cast<dice::hfe::StringReceivedEvent*>(g_identity + 21);
    EventWrapper* wrapper = 0;
    if (id.find("20ServerRadioMessageEWD") != std::string::npos) { wrapper = makeServerRadioMessageEW(radio); destruct = destructServerRadioMessageEW; destroy = destroyServerRadioMessageEW; }
    else if (id.find("14RadioMessageEWD") != std::string::npos) { wrapper = makeRadioMessageEW(radio); destruct = destructRadioMessageEW; destroy = destroyRadioMessageEW; }
    else if (id.find("21ServerStringMessageEWD") != std::string::npos) { wrapper = makeServerStringMessageEW(text); destruct = destructServerStringMessageEW; destroy = destroyServerStringMessageEW; }
    else if (id.find("15StringMessageEWD") != std::string::npos) { wrapper = makeStringMessageEW(text); destruct = destructStringMessageEW; destroy = destroyStringMessageEW; }
    (void)make;
    if (!wrapper) { check.integer("known event wrapper", 1, 0); return true; }
    // Each recorded deletion must be of the wrapper itself; the observer counts only that pointer.
    for (size_t i = 0; i < out["deletes"].items.size(); ++i)
        if (out["deletes"][i].text != "this") { check.text("deleted pointer", out["deletes"][i].text, "this"); destroy(wrapper); return true; }
    g_rrWatchedDelete = wrapper;
    g_rrWatchedDeletes = 0;
    if (variant == "D0") destroy(wrapper); else destruct(wrapper);
    const int deletes = g_rrWatchedDeletes;
    g_rrWatchedDelete = 0;
    // D1 leaves the storage to the caller: the seam's destruct runs the destructor in place.
    check.integer("operator delete calls on the wrapper", static_cast<long long>(out["deletes"].items.size()), deletes);
    return true;
}

bool runSeamNametag(const Json& record, CaseCheck& check)
{
    const std::string& id = record["id"].text;
    if (id == "NoMobilePredicate.getFlags" || id == "NoMobilePredicate.performCulling")
    {
        if (!need(check, record["out"], "eax", Json::Number)) return true;
        const long long got = id == "NoMobilePredicate.getFlags" ? retail_seam::noMobileFlags()
            : (retail_seam::noMobilePerformCulling(reinterpret_cast<dice::hfe::world::IObject*>(g_identity + 25)) ? 1 : 0);
        check.integer("result", record["out"]["eax"].number, got);
        return true;
    }
    if (!idStarts(id, "NullNametagManager.")) return false;
    if (!need(check, record["out"], "eax", Json::Number)) return true;
    dice::hfe::INametagManager* manager = retail_seam::makeNullNametagManager();
    long long result = -1;
    if (id == "NullNametagManager.addTouchItem(TargetObject*)")
        result = retail_seam::nullNametagAddTarget(manager, reinterpret_cast<dice::hfe::world::TargetObject*>(g_identity + 22)) ? 1 : 0;
    else if (id == "NullNametagManager.getNametagRenderer") result = reinterpret_cast<long long>(retail_seam::nullNametagRenderer(manager));
    else if (id == "NullNametagManager.getOrderMarkertagRenderer") result = reinterpret_cast<long long>(retail_seam::nullOrderMarkertagRenderer(manager));
    else if (id == "NullNametagManager.testAngleToCrosshair")
        result = retail_seam::nullNametagTestAngle(manager, reinterpret_cast<dice::hfe::world::IObject*>(g_identity + 23), 1.0f) ? 1 : 0;
    else { check.integer("known nametag member", 1, 0); retail_seam::destroyNullNametagManager(manager); return true; }
    check.integer("result", record["out"]["eax"].number, result);
    retail_seam::destroyNullNametagManager(manager);
    return true;
}

// extractField<double>/<int> through the python_fields seam, real runtime in a child. Fields that
// only reflect the old stubs' answers are not compared (see runPython).
bool runSeamExtractField(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const std::string& id = record["id"].text;
    if (!idStarts(id, "extractField_")) return false;
    const bool isInt = idStarts(id, "extractField_int/");
    const std::string name = idSuffix(id);
    if (!need(check, in, "error_pending", Json::Bool) || !need(check, in, "object", Json::Bool) || !need(check, in, "attribute", Json::Bool) ||
        !need(check, in, "field_type", Json::String) || !need(check, in, "refcount", Json::Number) ||
        !need(check, out, "al", Json::Number) || !need(check, out, "out", Json::String) || !need(check, out, "calls", Json::Array))
        return true;
    if (!out.has("field_refcount_after") || (out["field_refcount_after"].kind != Json::Number && out["field_refcount_after"].kind != Json::Null))
    { check.integer("missing or mistyped member field_refcount_after", 1, 0); return true; }
    if (name == "parse-reports-2" || name == "conversion-error")
    {
        check.pending("the outcome is a stub answer (parse_arg returning 2 / PyInt_AsLong failing on an int) that the real runtime "
                      "does not produce");
        return true;
    }
    const bool pending = in["error_pending"].boolean, object = in["object"].boolean, attribute = in["attribute"].boolean;
    const std::string type = in["field_type"].text;
    long value = 5;
    if (isInt && in["int_value"].kind == Json::Number) value = static_cast<long>(in["int_value"].number);
    if (type == "subtype" && in["int_value"].kind != Json::Number) { check.integer("subtype record carries int_value", 1, 0); return true; }
    const bool parseFails = !isInt && in["parse_arg_result"].kind == Json::Number && in["parse_arg_result"].number == 1;
    std::string report;
    if (!childText(check, [=]() {
            Py_Initialize();
            PyRun_SimpleString("class RRObject:\n    pass\nrr_object = RRObject()\nclass RRInt(int):\n    pass\n");
            PyObject* main = PyImport_AddModule("__main__");
            PyObject* holder = PyObject_GetAttrString(main, "rr_object");
            // subtype: an instance of a real int subclass carrying the recorded value.
            PyObject* subtype = type == "subtype" ? PyObject_GetAttrString(main, "RRInt") : 0;
            PyObject* field = (type == "other" || parseFails) ? PyString_FromString("x")
                            : subtype ? PyObject_CallFunction(subtype, const_cast<char*>("l"), value) : PyInt_FromLong(value);
            if (!field || (subtype && (field->ob_type == &PyInt_Type || !PyInt_Check(field)))) { childReport("bad fixture\n"); return; }
            if (attribute) PyObject_SetAttrString(holder, "rr_field", field);
            if (pending) PyErr_SetString(PyExc_RuntimeError, "pending");
            const long before = field->ob_refcnt;
            unsigned char buffer[8];
            std::memset(buffer, 0xA5, sizeof buffer);
            const bool ok = isInt ? retail_seam::extractIntField(object ? holder : 0, "rr_field", *reinterpret_cast<int*>(buffer))
                                  : retail_seam::extractDoubleField(object ? holder : 0, "rr_field", *reinterpret_cast<double*>(buffer));
            const long after = field->ob_refcnt;
            char line[200];
            std::snprintf(line, sizeof line, "%d %ld %02x%02x%02x%02x%02x%02x%02x%02x %s\n", ok ? 1 : 0, after - before,
                          buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5], buffer[6], buffer[7], pyErrorText().c_str());
            childReport(line);
        }, report))
        return true;
    int ok = -1;
    long delta = 99;
    char bytes[17] = { 0 }, error[160] = { 0 };
    if (std::sscanf(report.c_str(), "%d %ld %16s %159[^\n]", &ok, &delta, bytes, error) != 4) { check.integer("child report", 1, 0); return true; }
    check.integer("result", out["al"].number, ok);
    const bool parseReached = !pending && object && attribute;
    // Complete output buffer (converted bytes and untouched tail). Not for double records that reach
    // parse_arg: retail's parse_arg<double> was a stub there (its written value is the stub's).
    if (isInt || !parseReached) check.text("out bytes", out["out"].text, bytes);
    if (attribute && object && !pending)
    {
        if (out["field_refcount_after"].kind != Json::Number) { check.integer("refcount after recorded", 1, 0); return true; }
        // Retail released the attribute reference once (stub refcount r -> r-1); with the real
        // runtime that release balances GetAttr's new reference.
        check.integer("attribute reference released once", in["refcount"].number - out["field_refcount_after"].number, 1 - delta);
    }
    std::string retailError = "none";
    for (size_t i = 0; i < out["calls"].items.size(); ++i)
    {
        const Json& c = out["calls"][i];
        if (c.kind == Json::Array && c.items.size() == 2 && c[0].text == "PyErr_SetString") retailError = c[1].text;
    }
    // Error state after the call: the recorded PyErr_SetString text, the error pending before the
    // call, or none. Not compared where the retail stub and the real runtime differ by design: a
    // missing attribute (the stub GetAttr returned null without raising; CPython raises its own
    // AttributeError) and double records whose stub parse_arg reported failure (1; the real parse_arg
    // raises its own error).
    if (pending && retailError == "none") retailError = "pending";
    const bool stubMissingAttribute = !pending && object && !attribute;
    const bool stubParseFailure = parseReached && !isInt && in["parse_arg_result"].kind == Json::Number && in["parse_arg_result"].number == 1;
    if (!stubMissingAttribute && !stubParseFailure)
        check.text("Python error state after the call", retailError, error);
    return true;
}

// open2.memory records that need a seam (thread-id helpers, a preset free-list head); the others
// are replayed by bf2_retail_reference_memory_check.
void runMemorySeam(const Json& record, CaseCheck& check)
{
    using namespace retail_seam::memory_image;   // the seams' isolated copy of the Memory image
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    if (idStarts(id, "get_current_thread_id/"))
    {
        if (!need(check, out, "returns_pthread_self", Json::Bool) || !need(check, out, "pthread_self_calls", Json::Number)) return;
        ThreadId (*helper)() = 0;
        if (id == "get_current_thread_id/0x0804f5b0") helper = retail_seam::allocInfoThreadId;
        else if (id == "get_current_thread_id/0x08050710") helper = retail_seam::memoryThreadId;
        else if (id == "get_current_thread_id/0x08051210") helper = retail_seam::memoryTraceThreadId;
        else { check.integer("known thread-id helper", 1, 0); return; }
        // Retail forwards pthread_self (ELF); the PE build forwards the platform thread id. The
        // native counterpart: the helper returns the platform's current-thread id, twice equal.
        const ThreadId a = helper(), b = helper();
        check.integer("returns the current thread id", out["returns_pthread_self"].boolean ? 1 : 0, a == currentThreadId() && a == b ? 1 : 0);
        return;
    }
    if (idStarts(id, "internalAddNewPool/") && record["in"]["existing_head"].boolean && record["out"]["terminates"].kind == Json::Null)
    {
        if (!need(check, in, "size", Json::Number) || !need(check, in, "pool_in_list", Json::Bool) || !need(check, out, "free_head", Json::String) ||
            !needMember(check, out, "pool_next", 'S') || !need(check, out, "slot", Json::String) || !need(check, out, "pool_in_list_after", Json::Number))
            return;
        ChunkPools::init();
        MemoryPool* existing = new MemoryPool();
        existing->m_inFreeList = true;
        retail_seam::setChunkPoolFreeHead(1, existing);
        MemoryPool* slab = new MemoryPool();
        slab->m_inFreeList = in["pool_in_list"].boolean;
        slab->m_nextFree = reinterpret_cast<MemoryPool*>(g_identity + 24);   // a marker: untouched unless linked
        const int chain = static_cast<int>(in["size"].number);
        ChunkPools::internalAddNewPool(1, chain, slab);
        ChunkPool* pool = retail_seam::chunkPoolForSize(1);
        struct L { static std::string of(MemoryPool* p, MemoryPool* slab, MemoryPool* existing)
        { return !p ? "null" : p == slab ? "pool" : p == existing ? "existing" : p == reinterpret_cast<MemoryPool*>(g_identity + 24) ? "a5a5a5a5" : "other"; } };
        check.text("slot", out["slot"].text, L::of(pool->m_chains[chain], slab, existing));
        check.text("free head", out["free_head"].text, L::of(pool->m_freeHead, slab, existing));
        check.text("pool next (marker = untouched)", out["pool_next"].kind == Json::Null ? "null" : out["pool_next"].text,
                   L::of(slab->m_nextFree, slab, existing));
        check.integer("pool in-list flag after", out["pool_in_list_after"].number, slab->m_inFreeList ? 1 : 0);
        return;
    }
    check.pending("replayed by bf2_retail_reference_memory_check (Memory.dll records without a seam need)");
}

#endif
