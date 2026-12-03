// [TEMP] Test scaffolding: replay of server_open_batch1.jsonl and server_open_batch2.jsonl (the
// first two server work batches) against this tree's recovered functions. Included inside retail_reference_check.cpp's anonymous
// namespace when BF2_RR_SERVER_OPEN is set; the target links the dedicated engine archive
// (bf2_recovered) like the content-free engine checks, so every adapter calls the production body.
//
// Rules: values are compared exactly (no tolerance anywhere in this file). Facts that only exist in
// the x86 image's memory layout (written byte ranges, vtable names, allocation sizes, eax of
// functions that are void in the source) are not compared; each place says so. A suite whose
// function cannot be reached from a check is listed in kOpenPending with the reason.

// ---- shared helpers ----------------------------------------------------------------------------

// Required members: a missing key or a member of the wrong kind fails the case instead of being
// compared as false / empty.
bool need(CaseCheck& check, const Json& object, const char* key, Json::Kind kind)
{
    if (object.kind == Json::Object && object.has(key) && object[key].kind == kind) return true;
    check.integer((std::string("missing or mistyped member ") + key).c_str(), 1, 0);
    return false;
}

bool needInOut(CaseCheck& check, const Json& record)
{
    return need(check, record, "in", Json::Object) && need(check, record, "out", Json::Object);
}

// An array of exactly strlen(kinds) elements whose kinds are given per element: n number,
// s string, b bool, o object, a array, z null, S string or null. A mismatch records a failure.
bool kindMatches(const Json& value, char kind)
{
    switch (kind)
    {
    case 'n': return value.kind == Json::Number;
    case 's': return value.kind == Json::String;
    case 'b': return value.kind == Json::Bool;
    case 'o': return value.kind == Json::Object;
    case 'a': return value.kind == Json::Array;
    case 'z': return value.kind == Json::Null;
    case 'S': return value.kind == Json::String || value.kind == Json::Null;
    }
    return false;
}

bool needShape(CaseCheck& check, const Json& array, const char* what, const char* kinds)
{
    bool ok = array.kind == Json::Array && array.items.size() == std::strlen(kinds);
    for (size_t i = 0; ok && i < array.items.size(); ++i) ok = kindMatches(array[i], kinds[i]);
    if (!ok) check.integer((std::string("shape of ") + what).c_str(), 1, 0);
    return ok;
}

// An array whose every element has one kind (any length unless size is given).
bool needAll(CaseCheck& check, const Json& array, const char* what, char kind, long size = -1)
{
    bool ok = array.kind == Json::Array && (size < 0 || array.items.size() == static_cast<size_t>(size));
    for (size_t i = 0; ok && i < array.items.size(); ++i) ok = kindMatches(array[i], kind);
    if (!ok) check.integer((std::string("shape of ") + what).c_str(), 1, 0);
    return ok;
}

// A member that must exist with one of the given kinds (see kindMatches).
bool needMember(CaseCheck& check, const Json& object, const char* key, char kind)
{
    if (object.kind == Json::Object && object.has(key) && kindMatches(object[key], kind)) return true;
    check.integer((std::string("missing or mistyped member ") + key).c_str(), 1, 0);
    return false;
}

// Ids end in "/debug-on" or "/debug-off" when the retail path reached a type-6 Debug.
bool endsWith(const std::string& text, const char* tail)
{
    const size_t n = std::strlen(tail);
    return text.size() >= n && text.compare(text.size() - n, n, tail) == 0;
}

struct DebugSeen { int type; std::string file; int line; std::string func; std::string text; };

void recordDebug(dice::hfe::DebugType type, const std::string&, const std::string&, int line,
                 const std::string& func, const std::string& text, const std::string& fullFileName,
                 void* data)
{
    DebugSeen seen = { static_cast<int>(type), fullFileName, line, func, text };
    static_cast<std::vector<DebugSeen>*>(data)->push_back(seen);
}

bool debugEntryShaped(CaseCheck& check, const Json& entry)
{
    return need(check, entry, "type", Json::Number) && need(check, entry, "file", Json::String) &&
           need(check, entry, "line", Json::Number) && need(check, entry, "function", Json::String) &&
           need(check, entry, "message", Json::String) && need(check, entry, "emitted", Json::Bool);
}

void compareDebug(CaseCheck& check, const Json& expected, const DebugSeen& seen)
{
    check.integer("debug.type", expected["type"].number, seen.type);
    check.text("debug.file", expected["file"].text, seen.file);
    check.integer("debug.line", expected["line"].number, seen.line);
    check.text("debug.function", expected["function"].text, seen.func);
    check.text("debug.message", expected["message"].text, seen.text);
}

// Child processes (POSIX) for paths that terminate the process or need engine state that must
// not leak into the parent. The child reports each emitted type-6 Debug over one pipe and free
// text (childReport) over another; with catchFault, SIGSEGV/SIGBUS are caught with SA_SIGINFO and
// the faulting address is reported ("fault 0x...") before the child exits with kFaultExit. An
// alarm bounds the child at 20 s. Returns false when the child could not be run, exited with an
// unexpected status, or sent a malformed report; signal receives the terminating signal.
const int kFaultExit = 77;
int g_reportFd = -1;

#if !defined(_WIN32)
void writeAll(int fd, const char* data, size_t size)
{
    for (size_t done = 0; done < size;)
    {
        const ssize_t n = write(fd, data + done, size - done);
        if (n <= 0 && errno != EINTR) _exit(3);
        if (n > 0) done += static_cast<size_t>(n);
    }
}

void childReport(const std::string& text)
{
    if (g_reportFd >= 0) writeAll(g_reportFd, text.data(), text.size());
}

void onFault(int, siginfo_t* info, void*)
{
    // Async-signal-safe: hex digits by hand, write, _exit.
    char line[32] = "fault 0x";
    unsigned long long address = reinterpret_cast<unsigned long long>(info->si_addr);
    char digits[17];
    int n = 0;
    do { digits[n++] = "0123456789abcdef"[address & 15]; address >>= 4; } while (address && n < 16);
    int pos = 8;
    while (n) line[pos++] = digits[--n];
    line[pos++] = '\n';
    if (g_reportFd >= 0) { ssize_t ignored = write(g_reportFd, line, static_cast<size_t>(pos)); (void)ignored; }
    _exit(kFaultExit);
}
#endif

bool runChild(const std::function<void()>& body, bool debugOn, int& signal,
              std::vector<DebugSeen>& seen, std::string* report = 0, bool catchFault = false,
              bool* faulted = 0)
{
#if defined(_WIN32)
    (void)body; (void)debugOn; (void)signal; (void)seen; (void)report; (void)catchFault; (void)faulted;
    return false;
#else
    int fds[2], reportFds[2];
    if (pipe(fds) != 0) return false;
    if (pipe(reportFds) != 0) { close(fds[0]); close(fds[1]); return false; }
    std::fflush(0);
    const pid_t child = fork();
    if (child < 0) { close(fds[0]); close(fds[1]); close(reportFds[0]); close(reportFds[1]); return false; }
    if (child == 0)
    {
        close(fds[0]);
        close(reportFds[0]);
        g_reportFd = reportFds[1];
        alarm(20);
        std::freopen("/dev/null", "w", stdout);
        std::freopen("/dev/null", "w", stderr);
        if (catchFault)
        {
            struct sigaction action;
            std::memset(&action, 0, sizeof action);
            action.sa_sigaction = onFault;
            action.sa_flags = SA_SIGINFO;
            sigaction(SIGSEGV, &action, 0);
            sigaction(SIGBUS, &action, 0);
        }
        struct Writer
        {
            static void callback(dice::hfe::DebugType type, const std::string&, const std::string&,
                                 int line, const std::string& func, const std::string& text,
                                 const std::string& full, void* data)
            {
                // Length-prefixed fields: type, line, file, function, message.
                char header[64];
                std::snprintf(header, sizeof header, "%d %d %u %u %u\n", static_cast<int>(type), line,
                              static_cast<unsigned>(full.size()), static_cast<unsigned>(func.size()),
                              static_cast<unsigned>(text.size()));
                const std::string blob = header + full + func + text;
                writeAll(*static_cast<int*>(data), blob.data(), blob.size());
            }
        };
        if (debugOn) dice::hfe::turnOnAllDebug(dice::hfe::DebugTypeError);
        else dice::hfe::turnOffAllDebug(dice::hfe::DebugTypeError);
        dice::hfe::setDebugCallback(dice::hfe::DebugTypeError, Writer::callback, &fds[1]);
        body();
        _exit(0);
    }
    close(fds[1]);
    close(reportFds[1]);
    std::string blob, text;
    char buffer[256];
    for (int which = 0; which < 2; ++which)
    {
        const int fd = which ? reportFds[0] : fds[0];
        std::string& into = which ? text : blob;
        for (;;)
        {
            const ssize_t n = read(fd, buffer, sizeof buffer);
            if (n > 0) { into.append(buffer, static_cast<size_t>(n)); continue; }
            if (n < 0 && errno == EINTR) continue;
            break;
        }
        close(fd);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0)
        if (errno != EINTR) return false;
    signal = WIFSIGNALED(status) ? WTERMSIG(status) : 0;
    const bool faultExit = catchFault && WIFEXITED(status) && WEXITSTATUS(status) == kFaultExit;
    if (faulted) *faulted = faultExit;
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0 && !faultExit) return false;
    if (report) *report = text;
    for (size_t pos = 0; pos < blob.size();)
    {
        const size_t end = blob.find('\n', pos);
        if (end == std::string::npos) return false;
        int type = 0, line = 0;
        unsigned fileSize = 0, funcSize = 0, textSize = 0;
        if (std::sscanf(blob.c_str() + pos, "%d %d %u %u %u", &type, &line, &fileSize, &funcSize,
                        &textSize) != 5 || end + 1 + fileSize + funcSize + textSize > blob.size())
            return false;
        DebugSeen entry = { type, blob.substr(end + 1, fileSize), line,
                            blob.substr(end + 1 + fileSize, funcSize),
                            blob.substr(end + 1 + fileSize + funcSize, textSize) };
        seen.push_back(entry);
        pos = end + 1 + fileSize + funcSize + textSize;
    }
    return true;
#endif
}

// The retail Debug contract for a function that reaches one type-6 Debug: debug-on terminates
// (abort, checked in a child), debug-off returns (checked in-process by returned()), and the
// suppressed message's content equals what the function emits with the type on (child).
// Returns true when the caller should compare the return value (debug-off).
bool checkDebugContract(CaseCheck& check, const Json& record, const std::function<void()>& call)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, out, "debug", Json::Array)) return false;
    const Json& debug = out["debug"];
    for (size_t i = 0; i < debug.items.size(); ++i)
        if (!debugEntryShaped(check, debug[i])) return false;
    const bool reaches = !debug.items.empty();
    if (reaches != in.has("debugOn6")) { check.integer("debugOn6 present iff a Debug is reached", 1, 0); return false; }
    if (!reaches)
    {
        if (out.has("terminates")) { check.integer("no Debug, so no termination", 1, 0); return false; }
        return true;
    }
    if (!need(check, in, "debugOn6", Json::Bool)) return false;
    const bool debugOn = in["debugOn6"].boolean;
    const std::string& id = record["id"].text;
    if (debug.items.size() != 1) { check.integer("one Debug per call", 1, 0); return false; }
    if (debug[0]["emitted"].boolean != debugOn) { check.integer("emitted == debugOn6", 1, 0); return false; }
    if (endsWith(id, debugOn ? "/debug-on" : "/debug-off") == false) { check.integer("id names the Debug mode", 1, 0); return false; }
    if (debugOn ? (!need(check, out, "terminates", Json::String) || out.has("result") || out.has("eax") || out.has("float"))
                : out.has("terminates"))
    {
        check.integer("return xor terminates", 1, 0);
        return false;
    }
#if defined(_WIN32)
    check.pending("the Debug contract needs a child process (POSIX fork)");
    return false;
#else
    int signal = 0;
    std::vector<DebugSeen> seen;
    if (!runChild(call, true, signal, seen) || seen.size() != 1)
    {
        check.integer("child run with Debug type 6 on", 1, 0);
        return false;
    }
    compareDebug(check, debug[0], seen[0]);
    if (debugOn)
    {
        check.text("terminates", out["terminates"].text, signal == SIGABRT ? "abort" : "returned");
        return false;
    }
    return true;
#endif
}

// Distinct addresses that stand for objects whose identity is all a function compares.
char g_identity[128];
template<class T> T* identity(long long n) { return n ? reinterpret_cast<T*>(g_identity + n) : 0; }

// ---- open1.ticketCopy -------------------------------------------------------------------------

void runTicketCopy(const Json& record, CaseCheck& check)
{
    typedef dice::hfe::TicketHistory::Ticket Ticket;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) ||
        !need(check, in, "source", Json::Array) || !need(check, out, "string0", Json::String) ||
        !need(check, out, "string4", Json::String) || !need(check, out, "dword8", Json::Number) ||
        !need(check, out, "dwordC", Json::Number) || !need(check, out, "dword10", Json::Number) ||
        !need(check, out, "pairs", Json::Array))
        return;
    const Json& source = in["source"];
    const Json& pairs = out["pairs"];
    static const Json::Kind kinds[9] = { Json::String, Json::String, Json::Number, Json::Number,
                                         Json::Number, Json::String, Json::Number, Json::String,
                                         Json::Number };
    bool shaped = source.items.size() == 9 && pairs.items.size() == 2;
    for (size_t i = 0; shaped && i < 9; ++i) shaped = source[i].kind == kinds[i];
    for (size_t i = 0; shaped && i < 2; ++i)
        shaped = pairs[i].kind == Json::Array && pairs[i].items.size() == 2 &&
                 pairs[i][0].kind == Json::String && pairs[i][1].kind == Json::Number;
    if (!shaped) { check.integer("ticket record shape", 1, 0); return; }
    Ticket original;
    original.string0 = source[0].text;
    original.string4 = source[1].text;
    original.dword8 = static_cast<int>(source[2].number);
    original.dwordC = static_cast<int>(source[3].number);
    original.dword10 = static_cast<int>(source[4].number);
    original.pair[0].text = source[5].text;
    original.pair[0].value = static_cast<int>(source[6].number);
    original.pair[1].text = source[7].text;
    original.pair[1].value = static_cast<int>(source[8].number);
    const Ticket copy(original);
    check.text("string0", out["string0"].text, copy.string0);
    check.text("string4", out["string4"].text, copy.string4);
    check.integer("dword8", out["dword8"].number, copy.dword8);
    check.integer("dwordC", out["dwordC"].number, copy.dwordC);
    check.integer("dword10", out["dword10"].number, copy.dword10);
    for (int i = 0; i < 2; ++i)
    {
        check.text("pair.text", pairs[i][0].text, copy.pair[i].text);
        check.integer("pair.value", pairs[i][1].number, copy.pair[i].value);
    }
}

// ---- open1.weaponIndex ------------------------------------------------------------------------

void runWeaponIndex(const Json& record, CaseCheck& check)
{
    using dice::hfe::world::IObject;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "weapons", Json::Array) ||
        !need(check, in, "query", Json::Number))
        return;
    const Json& list = in["weapons"];
    for (size_t i = 0; i < list.items.size(); ++i)
        if (list[i].kind != Json::Number || list[i].number < 0 || list[i].number > 62)
        {
            check.integer("weapons element kind/range", 1, 0);
            return;
        }
    const long long query = in["query"].number;
    if (query < -1 || query > 62) { check.integer("query range", 1, 0); return; }
    std::vector<IObject*> weapons;
    for (size_t i = 0; i < list.items.size(); ++i) weapons.push_back(identity<IObject>(list[i].number));
    IObject* wanted = query >= 0 ? identity<IObject>(query) : identity<IObject>(63);
    if (!checkDebugContract(check, record, [&]() { dice::hfe::getWeaponIndex(weapons, wanted); }))
        return;
    if (!need(check, out, "result", Json::Number)) return;
    const bool reaches = !out["debug"].items.empty();
    if (reaches) dice::hfe::turnOffAllDebug(dice::hfe::DebugTypeError);
    std::vector<DebugSeen> seen;
    dice::hfe::setDebugCallback(dice::hfe::DebugTypeError, recordDebug, &seen);
    const int result = dice::hfe::getWeaponIndex(weapons, wanted);
    dice::hfe::setDebugCallback(dice::hfe::DebugTypeError, 0, 0);
    dice::hfe::turnOnAllDebug(dice::hfe::DebugTypeError);
    check.integer("result", out["result"].number, result);
    check.integer("emitted debug messages", 0, static_cast<long long>(seen.size()));
}

// ---- open1.aiTemplate -------------------------------------------------------------------------
// Each constructor runs by placement new on storage filled with 0xA5; fields are compared by
// member name. Retail's untouched words are checked where the source names them (AITemplate's
// wreck pointer, AITemplateMobile's drag). vptr names and byte ranges are layout facts (skipped).

unsigned int bitsAt(const float& value) { return bitsOf(value); }

bool untouched(const void* field, size_t size)
{
    const unsigned char* p = static_cast<const unsigned char*>(field);
    for (size_t i = 0; i < size; ++i) if (p[i] != 0xA5) return false;
    return true;
}

void runAiTemplate(const Json& record, CaseCheck& check)
{
    using namespace dice::hfe::ai;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "ctor", Json::String) ||
        !need(check, in, "args", Json::Array) || !need(check, out, "fields", Json::Object))
        return;
    const std::string& ctor = in["ctor"].text;
    const Json& args = in["args"];
    const Json& f = out["fields"];
    struct Field { const char* key; Json::Kind kind; };
    alignas(16) static unsigned char storage[512];
    std::memset(storage, 0xA5, sizeof storage);
    if (ctor.compare(0, 11, "AITemplate(") == 0)
    {
        static const Field keys[] = { {"+0x00", Json::Number}, {"+0x04", Json::Number}, {"+0x08", Json::Number},
            {"+0x0c", Json::String}, {"+0x10", Json::String}, {"+0x14", Json::String}, {"+0x18", Json::Number},
            {"+0x19", Json::Number}, {"+0x1a", Json::Number}, {"+0x1c", Json::String} };
        for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) if (!need(check, f, keys[i].key, keys[i].kind)) return;
        if (!needShape(check, args, "AITemplate arguments", "nsssbs")) return;
        AITemplate* t = new (storage) AITemplate(static_cast<int>(args[0].number), asFloat(word(args[1])),
                                                 asFloat(word(args[2])), asFloat(word(args[3])),
                                                 args[4].boolean, args[5].text);
        check.integer("m_plugIns", f["+0x00"].number, reinterpret_cast<long long>(t->m_plugIns));
        check.integer("m_plugInMask", f["+0x04"].number, t->m_plugInMask);
        check.integer("m_types", f["+0x08"].number, t->m_types);
        check.integer("m_degeneration", word(f["+0x0c"]), bitsAt(t->m_degeneration));
        check.integer("m_allowedTimeDiff", word(f["+0x10"]), bitsAt(t->m_allowedTimeDiff));
        check.integer("m_basicTemp", word(f["+0x14"]), bitsAt(t->m_basicTemp));
        check.integer("m_commonKnowledge", f["+0x18"].number, t->m_commonKnowledge ? 1 : 0);
        check.integer("m_secondary", f["+0x19"].number, t->m_secondary ? 1 : 0);
        check.integer("m_initialized", f["+0x1a"].number, t->m_initialized ? 1 : 0);
        check.text("m_name", f["+0x1c"].text, t->m_name);
        check.integer("m_wreckTemplate untouched", 1, untouched(&t->m_wreckTemplate, sizeof t->m_wreckTemplate));
        t->m_name.~basic_string();               // the destructor would follow the garbage wreck pointer
    }
    else if (ctor.compare(0, 17, "AITemplateMobile(") == 0)
    {
        static const Field keys[] = { {"+0x04", Json::Number}, {"+0x08", Json::String}, {"+0x0c", Json::String},
            {"+0x14", Json::String}, {"+0x18", Json::String}, {"+0x1c", Json::String}, {"+0x20", Json::String},
            {"+0x24", Json::String}, {"+0x28", Json::String}, {"+0x2c", Json::String}, {"+0x30", Json::Number} };
        for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) if (!need(check, f, keys[i].key, keys[i].kind)) return;
        if (!needShape(check, args, "AITemplateMobile arguments", "nsss")) return;
        AITemplateMobile* t = new (storage) AITemplateMobile(static_cast<int>(args[0].number),
            asFloat(word(args[1])), asFloat(word(args[2])), asFloat(word(args[3])));
        check.integer("m_vehicleNumber", f["+0x04"].number, t->m_vehicleNumber);
        check.integer("m_maxSpeed", word(f["+0x08"]), bitsAt(t->m_maxSpeed));
        check.integer("m_turnRadius", word(f["+0x0c"]), bitsAt(t->m_turnRadius));
        check.integer("m_coverSearchRadius", word(f["+0x14"]), bitsAt(t->m_coverSearchRadius));
        check.integer("m_lodHeight", word(f["+0x18"]), bitsAt(t->m_lodHeight));
        check.integer("m_soundSphereRadius2", word(f["+0x1c"]), bitsAt(t->m_soundSphereRadius2));
        check.integer("m_soundSphereRadius1", word(f["+0x20"]), bitsAt(t->m_soundSphereRadius1));
        check.integer("m_hearingProbability2", word(f["+0x24"]), bitsAt(t->m_hearingProbability2));
        check.integer("m_hearingProbability1", word(f["+0x28"]), bitsAt(t->m_hearingProbability1));
        check.integer("m_avoidCollisionLookAhead", word(f["+0x2c"]), bitsAt(t->m_avoidCollisionLookAhead));
        check.integer("m_isTurnable", f["+0x30"].number, t->m_isTurnable ? 1 : 0);
        check.integer("m_drag untouched", 1, untouched(&t->m_drag, sizeof t->m_drag));
        t->~AITemplateMobile();
    }
    else if (ctor.compare(0, 19, "AITemplatePhysical(") == 0)
    {
        static const Field keys[] = { {"+0x04", Json::String}, {"+0x08", Json::String}, {"+0x0c", Json::String},
            {"+0x10", Json::String}, {"+0x14", Json::String}, {"+0x18", Json::Number}, {"+0x1c", Json::Number},
            {"+0x1d", Json::Number} };
        for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) if (!need(check, f, keys[i].key, keys[i].kind)) return;
        if (!needShape(check, args, "AITemplatePhysical arguments", "ssssn")) return;
        AITemplatePhysical* t = new (storage) AITemplatePhysical(asFloat(word(args[0])), asFloat(word(args[1])),
            asFloat(word(args[2])), asFloat(word(args[3])), static_cast<int>(args[4].number));
        check.integer("m_maxHealth", word(f["+0x04"]), bitsAt(t->m_maxHealth));
        check.integer("m_mass", word(f["+0x08"]), bitsAt(t->m_mass));
        check.integer("m_volume", word(f["+0x0c"]), bitsAt(t->m_volume));
        check.integer("m_bestArmour", word(f["+0x10"]), bitsAt(t->m_bestArmour));
        check.integer("m_radius", word(f["+0x14"]), bitsAt(t->m_radius));
        check.integer("m_strType", f["+0x18"].number, t->m_strType);
        check.integer("m_initialized", f["+0x1c"].number, t->m_initialized ? 1 : 0);
        check.integer("m_affectsPathfinding", f["+0x1d"].number, t->m_affectsPathfinding ? 1 : 0);
        t->~AITemplatePhysical();
    }
    else if (ctor.compare(0, 15, "AITemplateUnit(") == 0)
    {
        static const Field keys[] = { {"+0x04", Json::Number}, {"+0x10", Json::Number}, {"+0x14", Json::Number},
            {"+0x15", Json::Number}, {"+0x16", Json::Number}, {"+0x17", Json::Number}, {"+0x18", Json::String},
            {"+0x1c", Json::String}, {"+0x20", Json::Number} };
        for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) if (!need(check, f, keys[i].key, keys[i].kind)) return;
        if (!needShape(check, args, "AITemplateUnit arguments", "nSSn") || !needMember(check, f, "+0x08", 'S') ||
            !needMember(check, f, "+0x0c", 'S'))
            return;
        // "pointer" arguments are distinct addresses; the constructor stores, never reads them.
        int* battle = args[1].kind == Json::String ? identity<int>(8) : 0;
        int* strategic = args[2].kind == Json::String ? identity<int>(16) : 0;
        AITemplateUnit* t = new (storage) AITemplateUnit(static_cast<int>(args[0].number), battle, strategic,
                                                         static_cast<int>(args[3].number));
        check.integer("m_maxAmmo", f["+0x04"].number, t->m_maxAmmo);
        check.text("m_battleStrengths", f["+0x08"].kind == Json::Null ? "null" : f["+0x08"].text,
                   t->m_battleStrengths == 0 ? "null" : t->m_battleStrengths == battle ? "argument" : "other");
        check.text("m_strategicStrengths", f["+0x0c"].kind == Json::Null ? "null" : f["+0x0c"].text,
                   t->m_strategicStrengths == 0 ? "null" : t->m_strategicStrengths == strategic ? "argument" : "other");
        check.integer("m_equipmentType", f["+0x10"].number, t->m_equipmentType);
        check.integer("m_initialized", f["+0x14"].number, t->m_initialized ? 1 : 0);
        check.integer("m_useNoPathfindingToGetToObject", f["+0x15"].number, t->m_useNoPathfindingToGetToObject ? 1 : 0);
        check.integer("m_hasExposedSoldier", f["+0x16"].number, t->m_hasExposedSoldier ? 1 : 0);
        check.integer("m_alwaysTargetSoldier", f["+0x17"].number, t->m_alwaysTargetSoldier ? 1 : 0);
        check.integer("m_cullDistance", word(f["+0x18"]), bitsAt(t->m_cullDistance));
        check.integer("m_cullDistanceSquared", word(f["+0x1c"]), bitsAt(t->m_cullDistanceSquared));
        check.integer("m_selectKey", f["+0x20"].number, static_cast<int>(t->m_selectKey));
        // Not destroyed: the destructor frees the strength arrays, which are identity stand-ins here.
    }
    else
        check.integer(("unknown constructor " + ctor).c_str(), 0, 1);
}

// ---- open1.projectile and open1.weakPtr -------------------------------------------------------
// A concrete projectile whose pure virtuals do nothing; the tested defaults are the base class's
// own bodies, called with qualification so no override can stand in for them.

using dice::hfe::Vec3;
using dice::hfe::WeakPtr;
using dice::hfe::world::IObject;
using dice::hfe::world::IPlayer;
using dice::hfe::world::IProjectileObject;

class TestProjectile : public IProjectileObject
{
public:
    void addRef() {}
    int getRef() { return 0; }
    int release() { return 0; }
    void* queryInterface(unsigned int) const { return 0; }
    void detonate(bool) {}
    void resetProjectile(bool) {}
    void activate() {}
    void initOnLaunch() {}
    void postInit() {}
    bool getIsActive() const { return false; }
    void useProjectileCamera() {}
    bool isInProjectileCamera() { return false; }
    void disableProjectileCamera() {}
    bool isCreatedByLocalPlayer() const { return false; }
    void setLauncherVehicle(IObject*) {}
    IObject* getLauncherVehicle() const { return 0; }
    void setPlayer(IPlayer*) {}
    IPlayer* getPlayer() const { return 0; }
    void setAssistPlayers(std::list<WeakPtr<IPlayer> >) {}
    std::list<WeakPtr<IPlayer> >* getAssistPlayers() { return 0; }
    void setTeam(int) {}
    int getTeam() { return 0; }
    void setStartPos(Vec3) {}
    Vec3 getStartPos() { Vec3 v = { 0.0f, 0.0f, 0.0f }; return v; }
    bool canTK() { return false; }
    bool hasCollisionEffect() const { return false; }
    float getHealEffect(Vec3&) const { return 0.0f; }
    bool getPlayMaterialEffectAtSurface() const { return false; }
    bool hasExplosion() const { return false; }
    int getExplosionMaterial() const { return 0; }
    float getExplosionRadius() const { return 0.0f; }
    float getExplosionInnerConeRadius() const { return 0.0f; }
    float getFlashbangRadiusWithNightVision() const { return 0.0f; }
    float getExplosionSoldierLineOfSight() const { return 0.0f; }
    float getExplosionSoldierLineOfSightTimer() const { return 0.0f; }
    float getExplosionSoldierLineOfSightHealRate() const { return 0.0f; }
    float getExplosionLineOfSightMinimumDamage() const { return 0.0f; }
    float getExplosionConeAngle() const { return 0.0f; }
    float getExplosionYMod() const { return 0.0f; }
    float getExplosionForce() const { return 0.0f; }
    float getExplosionDamage() const { return 0.0f; }
    int getExplosionType() const { return 0; }
    float getTimeToLive() { return 0.0f; }
    float getDamage(Vec3) { return 0.0f; }
    bool getDamageMandownSoldiers() const { return false; }
    void setTargetObject(IObject*) {}
    IObject* getTargetObject() { return 0; }
    int getTracerInterval() const { return 0; }
    bool hasTracer() const { return false; }
    void turnIntoTracer(bool) {}
    int getDefaultCollisionType(int) const { return 0; }
    bool ricochet(const Vec3&, const Vec3&, const Vec3&, float) { return false; }
    float getMinDetonationSpeed() const { return 0.0f; }
    bool penetrate(IObject*, const Vec3&, int, int, float) { return false; }
    float getUnderWater() { return 0.0f; }
    void setLastCountedHitAtTick(unsigned int) {}
    unsigned int getLastCountedHitAtTick() { return 0; }
    void setCountHit(bool) {}
    bool getCountHit() { return false; }
    void setLocalPredict(bool) {}
    bool getLocalPredict() const { return false; }
    void setLocalPredictedProjectile(IObject*) {}
    IObject* getLocalPredictedProjectile() const { return 0; }
    void setUnderWater(float) {}
    float getWaterVelocityDecreaseMod() const { return 0.0f; }
    float getFlashbangBillboardMinAlpha() const { return 0.0f; }
    float getFlashbangBillboardMaxAlpha() const { return 0.0f; }
    float getFlashbangBillboardMaxRampTime() const { return 0.0f; }
    float getFlashbangBillboardMinHoldTime() const { return 0.0f; }
    float getFlashbangBillboardMaxHoldTime() const { return 0.0f; }
    float getFlashbangBillboardMinHealTime() const { return 0.0f; }
    float getFlashbangBillboardMaxHealTime() const { return 0.0f; }
    float getFlashbangAdditiveGlowMinAlpha() const { return 0.0f; }
    float getFlashbangAdditiveGlowMaxAlpha() const { return 0.0f; }
    float getFlashbangAdditiveGlowMaxRampTime() const { return 0.0f; }
    float getFlashbangAdditiveGlowMinHoldTime() const { return 0.0f; }
    float getFlashbangAdditiveGlowMaxHoldTime() const { return 0.0f; }
    float getFlashbangAdditiveGlowMinHealTime() const { return 0.0f; }
    float getFlashbangAdditiveGlowMaxHealTime() const { return 0.0f; }
    float getFlashbangMotionBlurMinAlpha() const { return 0.0f; }
    float getFlashbangMotionBlurMaxAlpha() const { return 0.0f; }
    float getFlashbangMotionBlurMaxRampTime() const { return 0.0f; }
    float getFlashbangMotionBlurMinHoldTime() const { return 0.0f; }
    float getFlashbangMotionBlurMaxHoldTime() const { return 0.0f; }
    float getFlashbangMotionBlurMinHealTime() const { return 0.0f; }
    float getFlashbangMotionBlurMaxHealTime() const { return 0.0f; }
};

void runProjectile(const Json& record, CaseCheck& check)
{
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, out, "debug", Json::Array) || !need(check, record["in"], "args", Json::Array))
        return;
    const std::string& id = record["id"].text;
    TestProjectile projectile;
    IProjectileObject* p = &projectile;
    TestProjectile target;
    const std::string name = id.substr(0, id.find('/'));
    const bool plain = name == "getDecalSizeModifier" || name == "getPlayedImpactEffectAtTick" ||
                       name == "setPlayedImpactEffectAtTick";
    if (plain && (!out["debug"].items.empty() || out.has("terminates") || record["in"].has("debugOn6")))
    {
        check.integer("no Debug on this path", 1, 0);
        return;
    }
    if (name == "getDecalSizeModifier")
    {
        if (!need(check, out, "float", Json::String)) return;
        check.integer("float", word(out["float"]), bitsOf(p->IProjectileObject::getDecalSizeModifier()));
    }
    else if (name == "getPlayedImpactEffectAtTick")
    {
        if (!need(check, out, "eax", Json::Number)) return;
        check.integer("eax", out["eax"].number, p->IProjectileObject::getPlayedImpactEffectAtTick());
    }
    else if (name == "setPlayedImpactEffectAtTick")
    {
        // No observable effect in retail ("written": []) and none in the empty body: the call returns.
        if (!need(check, record["in"], "args", Json::Array) || !needShape(check, record["in"]["args"], "arguments", "n") ||
            !need(check, out, "written", Json::Array))
            return;
        if (!out["written"].items.empty())
        {
            check.integer("bytes written by setPlayedImpactEffectAtTick (retail writes none)", 0,
                          static_cast<long long>(out["written"].items.size()));
            return;
        }
        p->IProjectileObject::setPlayedImpactEffectAtTick(static_cast<unsigned int>(record["in"]["args"][0].number));
        check.integer("getPlayedImpactEffectAtTick after the set", 0, p->IProjectileObject::getPlayedImpactEffectAtTick());
    }
    else
    {
        std::function<void()> call;
        float floatResult = 0.0f;
        IObject* pointerResult = reinterpret_cast<IObject*>(g_identity + 1);
        if (name == "getLauncherWeapon") call = [&]() { pointerResult = p->IProjectileObject::getLauncherWeapon(); };
        else if (name == "setLauncherWeapon") call = [&]() { p->IProjectileObject::setLauncherWeapon(identity<IObject>(2)); };
        else if (name == "setAssociatedTracer") call = [&]() { p->IProjectileObject::setAssociatedTracer(&target); };
        else if (name == "getMaxTargetDistance") call = [&]() { floatResult = p->IProjectileObject::getMaxTargetDistance(); };
        else if (name == "getMaxTargetAngle") call = [&]() { floatResult = p->IProjectileObject::getMaxTargetAngle(); };
        else { check.integer(("unknown projectile case " + name).c_str(), 0, 1); return; }
        if (!checkDebugContract(check, record, call)) return;
        dice::hfe::turnOffAllDebug(dice::hfe::DebugTypeError);
        call();
        dice::hfe::turnOnAllDebug(dice::hfe::DebugTypeError);
        if (name == "getLauncherWeapon")
        {
            if (!need(check, out, "eax", Json::Number)) return;
            check.integer("eax", out["eax"].number, reinterpret_cast<long long>(pointerResult));
        }
        else if (name == "getMaxTargetDistance" || name == "getMaxTargetAngle")
        {
            if (!need(check, out, "float", Json::String)) return;
            check.integer("float", word(out["float"]), bitsOf(floatResult));
        }
    }
}

void runWeakPtr(const Json& record, CaseCheck& check)
{
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, out, "counts", Json::Array) || !needAll(check, out["counts"], "counts", 'n') ||
        !need(check, out, "same_block", Json::Bool) || !need(check, out, "block_at_0x04", Json::Bool) ||
        !need(check, out, "block_object_is_this", Json::Bool))
        return;
    // allocations ([8]) is the x86 control-block size; the block's size is not compared.
    TestProjectile projectile;
    std::vector<WeakPtr<IProjectileObject> > handles;
    std::vector<long long> counts;
    for (size_t i = 0; i < out["counts"].items.size(); ++i)
    {
        handles.push_back(projectile.getWeakPtr());
        counts.push_back(handles.back().m_ctrl->refCount);
    }
    for (size_t i = 0; i < counts.size(); ++i)
        check.integer("count", out["counts"][i].number, counts[i]);
    bool same = true;
    for (size_t i = 1; i < handles.size(); ++i) same = same && handles[i].m_ctrl == handles[0].m_ctrl;
    check.integer("same_block", out["same_block"].boolean ? 1 : 0, same ? 1 : 0);
    check.integer("block held by the object", out["block_at_0x04"].boolean ? 1 : 0,
                  !handles.empty() && projectile.m_weakControl == handles[0].m_ctrl ? 1 : 0);
    check.integer("block_object_is_this", out["block_object_is_this"].boolean ? 1 : 0,
                  !handles.empty() && handles[0].m_ctrl->target == &projectile ? 1 : 0);
}

// ---- open1.bf2Window, open1.engineSoundSerialize -----------------------------

void runBf2Window(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "method", Json::String) || !need(check, in, "args", Json::Array))
        return;
    dice::hfe::BF2Window window;
    const Json& a = in["args"];
    if (in["method"].text == "open")
    {
        if (!need(check, out, "result", Json::Bool) || !needShape(check, a, "open arguments", "snnbbn")) return;
        const bool result = window.open(a[0].text, static_cast<int>(a[1].number), static_cast<int>(a[2].number),
                                        a[3].boolean, a[4].boolean, static_cast<int>(a[5].number));
        check.integer("result", out["result"].boolean ? 1 : 0, result ? 1 : 0);
    }
    else if (in["method"].text == "resize")
    {
        if (!needShape(check, a, "resize arguments", "nn")) return;
        if (!need(check, out, "written", Json::Array) || !out["written"].items.empty())
        { check.integer("retail resize writes nothing", 1, 0); return; }
        // Retail writes no byte of the object: compare the object's bytes around the call.
        unsigned char before[sizeof window];
        std::memcpy(before, static_cast<const void*>(&window), sizeof window);
        window.resize(static_cast<int>(a[0].number), static_cast<int>(a[1].number));
        check.integer("bytes of the window changed by resize", 0,
                      std::memcmp(before, static_cast<const void*>(&window), sizeof window) != 0 ? 1 : 0);
    }
    else
        check.integer("unknown method", 0, 1);
}

// Counts the flushes a stream asks its buffer for (std::endl ends with one pubsync).
struct FlushCountingBuffer : std::stringbuf
{
    int flushes = 0;
    int sync() { ++flushes; return std::stringbuf::sync(); }
};

void runEngineSoundSerialize(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "byte0", Json::Number) || !need(check, in, "byte1", Json::Number) ||
        !need(check, out, "text", Json::String) || !need(check, out, "flushes", Json::Number))
        return;
    dice::hfe::EngineSoundTemplate sound;
    sound.m_byte00 = static_cast<unsigned char>(in["byte0"].number);
    sound.m_byte01 = static_cast<unsigned char>(in["byte1"].number);
    FlushCountingBuffer buffer;
    std::ostream stream(&buffer);
    sound.serialize(stream);
    check.text("text", out["text"].text, buffer.str());
    check.integer("flushes", out["flushes"].number, buffer.flushes);
}

// ---- open1.kitForward and open1.targetTypes ---------------------------------------------------

struct TemplateInfosTag
{
    typedef std::vector<dice::hfe::world::BundleTemplate::TemplateInfo*> dice::hfe::world::BundleTemplate::*type;
    friend type memberOf(TemplateInfosTag);
};
template struct MemberAccess<TemplateInfosTag, &dice::hfe::world::BundleTemplate::m_templateInfos>;
struct WatchTag
{
    typedef std::set<int> dice::hfe::world::PlayerControlObjectTemplate::*type;
    friend type memberOf(WatchTag);
};
template struct MemberAccess<WatchTag, &dice::hfe::world::PlayerControlObjectTemplate::m_targetObjectTypesToWatch>;

// Records the callee's virtual hook: BundleTemplate::addTemplate's append path calls
// createTemplateInfo(name) on its own object (ours as retail, ELF 0x081D96BB), so the recorder
// sees the forwarded object and the forwarded string's identity.
struct ActiveMemberTag { typedef int* type; friend type memberOf(ActiveMemberTag); };
template struct MemberAccess<ActiveMemberTag, &dice::hfe::world::BundleTemplate::mActiveMemberId>;

class RecordingKit : public dice::hfe::world::KitTemplate
{
public:
    struct Call { const void* self; const std::string* name; };
    std::vector<Call> calls;
    TemplateInfo* createTemplateInfo(const std::string& name)
    {
        Call call = { this, &name };
        calls.push_back(call);
        return dice::hfe::world::BundleTemplate::createTemplateInfo(name);
    }
};

void runKitForward(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "name", Json::String) || !need(check, out, "forwarded", Json::Array) ||
        !need(check, out, "written", Json::Array))
        return;
    const Json& forwarded = out["forwarded"];
    for (size_t i = 0; i < forwarded.items.size(); ++i)
        if (!need(check, forwarded[i], "same_this", Json::Bool) || !need(check, forwarded[i], "same_string", Json::Bool))
            return;
    RecordingKit kit;
    const std::string name = in["name"].text;
    int& active = *memberOf(ActiveMemberTag());
    active = 12345;                                      // sentinel: the call must write it
    kit.addTemplate(name);
    const int activeAfter = active;
    // Retail: exactly the recorded forwards, each with the same object and the same string.
    check.integer("forwards", static_cast<long long>(forwarded.items.size()), static_cast<long long>(kit.calls.size()));
    for (size_t i = 0; i < kit.calls.size() && i < forwarded.items.size(); ++i)
    {
        check.integer("same_this", forwarded[i]["same_this"].boolean ? 1 : 0, kit.calls[i].self == &kit ? 1 : 0);
        check.integer("same_string", forwarded[i]["same_string"].boolean ? 1 : 0, kit.calls[i].name == &name ? 1 : 0);
    }
    // The callee's effect on a fresh kit, as retail BundleTemplate::addTemplate does it (ELF
    // 0x081D96BB..0x081D96F5): the name appended, the active index set to the new last member.
    const std::vector<dice::hfe::world::BundleTemplate::TemplateInfo*>& members = kit.*memberOf(TemplateInfosTag());
    check.integer("members", 1, static_cast<long long>(members.size()));
    if (!members.empty()) check.text("member name", name, members[0]->m_templateName);
    check.integer("active member index", 0, activeAfter);
}

void runTargetTypes(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "inserts", Json::Array) ||
        !need(check, out, "contents", Json::Array) || !need(check, out, "count", Json::Number) ||
        !needAll(check, in["inserts"], "inserts", 'n') || !needAll(check, out["contents"], "contents", 'n'))
        return;
    // node_allocations counts the pool allocator's calls in the x86 image: not compared.
    dice::hfe::world::PlayerControlObjectTemplate tmpl;
    for (size_t i = 0; i < in["inserts"].items.size(); ++i)
        tmpl.addTargetObjectTypeToWatch(static_cast<int>(in["inserts"][i].number));
    const std::set<int>& set = tmpl.*memberOf(WatchTag());
    check.integer("count", out["count"].number, static_cast<long long>(set.size()));
    std::vector<int> contents(set.begin(), set.end());
    check.integer("contents size", static_cast<long long>(out["contents"].items.size()),
                  static_cast<long long>(contents.size()));
    for (size_t i = 0; i < contents.size() && i < out["contents"].items.size(); ++i)
        check.integer("contents", out["contents"][i].number, contents[i]);
}

// ---- console bindings: the generated classes, reached through their registration lists --------

struct ArgCountTag { typedef int dice::hfe::ConsoleObjectBaseImpl::*type; friend type memberOf(ArgCountTag); };
template struct MemberAccess<ArgCountTag, &dice::hfe::ConsoleObjectBaseImpl::m_argCount>;
struct ArgsTag { typedef std::string* (dice::hfe::ConsoleObjectBaseImpl::*type)[10]; friend type memberOf(ArgsTag); };
template struct MemberAccess<ArgsTag, &dice::hfe::ConsoleObjectBaseImpl::m_args>;
struct HeldTag { typedef bool dice::hfe::ConsoleObjectBaseImpl::*type; friend type memberOf(HeldTag); };
template struct MemberAccess<HeldTag, &dice::hfe::ConsoleObjectBaseImpl::m_hasReturnValue>;
struct ManagerTag { typedef dice::hfe::CombatAreaManager** type; friend type memberOf(ManagerTag); };
template struct MemberAccess<ManagerTag, &dice::hfe::CombatAreaManager::m_instance>;

bool sameNoCase(const char* a, const std::string& b)
{
    if (!a || std::strlen(a) != b.size()) return false;
    for (size_t i = 0; i < b.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    return true;
}

// The generated binding for "object.function", from its translation unit's registration list.
dice::hfe::ConsoleObjectBaseImpl* binding(const std::string& command)
{
    // one list per retail registration list (CombatAreaConsole joined GameLogicConsole's
    // "hfe.gameLogic"; the renderer bindings joined Game/Module.cpp's "menu.swiffHost").
    static const char* const tags[] = { "hfe.gameLogic", "world.objTemplVehicle",
                                        "world.objTemplGame", "menu.swiffHost" };
    // Every split point: function names may hold dots ("animation.loopingFire").
    for (size_t dot = command.find('.'); dot != std::string::npos; dot = command.find('.', dot + 1))
    {
        const std::string object = command.substr(0, dot), function = command.substr(dot + 1);
        for (size_t t = 0; t < sizeof tags / sizeof tags[0]; ++t)
        {
            dice::hfe::ConsoleObjectList& list = dice::hfe::consoleBindingList(tags[t]);
            for (dice::hfe::ConsoleObjectList::iterator it = list.begin(); it != list.end(); ++it)
            {
                dice::hfe::ConsoleObjectBaseImpl* b = dynamic_cast<dice::hfe::ConsoleObjectBaseImpl*>(*it);
                if (b && sameNoCase(b->getObjectName(), object) && sameNoCase(b->getFunctionName(), function))
                    return b;
            }
        }
    }
    return 0;
}

void runConsole(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "command", Json::String) || !need(check, in, "method", Json::String))
        return;
    const std::string& method = in["method"].text;
    if (method == "D1")
    {
        check.exclude("complete-object destructor: only the vptr store, a layout record of the x86 image");
        return;
    }
    if (method == "D0")
    {
        // The deallocation (deletes: ["this"]) is observable natively, but the generated classes
        // are anonymous-namespace statics: no check can construct and delete an instance.
        check.pending("deleting destructor of a generated console class (needs a construction seam)");
        return;
    }
    dice::hfe::ConsoleObjectBaseImpl* b = binding(in["command"].text);
    if (!b) { check.integer(("no registered binding for " + in["command"].text).c_str(), 1, 0); return; }
    int& argCount = b->*memberOf(ArgCountTag());
    std::string* (&args)[10] = b->*memberOf(ArgsTag());
    bool& held = b->*memberOf(HeldTag());
    const int savedCount = argCount;
    std::string* savedArgs[10];
    std::memcpy(savedArgs, args, sizeof savedArgs);
    const bool savedHeld = held;
    if (method == "objectHasRange")
    {
        if (!need(check, out, "result", Json::Bool)) return;
        check.integer("result", out["result"].boolean ? 1 : 0, b->objectHasRange() ? 1 : 0);
    }
    else if (method == "isObjectActive")
    {
        if (!need(check, out, "result", Json::Bool)) return;
        dice::hfe::CombatAreaManager*& instance = *memberOf(ManagerTag());
        dice::hfe::CombatAreaManager* const saved = instance;
        if (in.has("manager"))
        {
            if (!needMember(check, in, "manager", 's')) return;
            alignas(16) static unsigned char manager[sizeof(dice::hfe::CombatAreaManager)];
            instance = in["manager"].text == "set" ? reinterpret_cast<dice::hfe::CombatAreaManager*>(manager) : 0;
        }
        check.integer("result", out["result"].boolean ? 1 : 0, b->isObjectActive() ? 1 : 0);
        instance = saved;
    }
    else if (method == "getObjectRange")
    {
        const std::pair<const void*, const void*> range = b->getObjectRange();
        const void* ends[2] = { range.first, range.second };
        const char* keys[2] = { "min", "max" };
        for (int i = 0; i < 2; ++i)
            if (!out.has(keys[i]) || (out[keys[i]].kind != Json::Null &&
                                      (out[keys[i]].kind != Json::Object || !out[keys[i]].has("value") ||
                                       out[keys[i]]["value"].kind != Json::Number)))
            {
                check.integer("range shape", 1, 0);
                return;
            }
        for (int i = 0; i < 2; ++i)
        {
            const Json& e = out[keys[i]];
            if (e.kind == Json::Null) { check.integer(keys[i], 0, ends[i] ? 1 : 0); continue; }
            if (!ends[i]) { check.integer(keys[i], 1, 0); continue; }
            check.integer(keys[i], e["value"].number, *static_cast<const int*>(ends[i]));
            // "field" names the x86 offset inside the binding: layout, not compared.
        }
    }
    else if (method == "getObjectRangeAsString")
    {
        if (!need(check, out, "strings", Json::Array) || !needShape(check, out["strings"], "range strings", "ss")) return;
        const std::pair<std::string, std::string> range = b->getObjectRangeAsString();
        check.text("min", out["strings"][0].text, range.first);
        check.text("max", out["strings"][1].text, range.second);
    }
    else if (method == "getReturnValueAsString")
    {
        if (!need(check, in, "held", Json::Number) || !need(check, out, "string", Json::String)) return;
        // The held-value branch formats through the C++ library and is recorded in retail only where
        // the formatted value is the empty constant (bindings without a value); see held_value.
        held = in["held"].number != 0;
        check.text("string", out["string"].text, b->getReturnValueAsString());
    }
    else if (method == "checkObjectRange")
    {
        if (!need(check, in, "argc", Json::Number) || !need(check, in, "arg", Json::Number) ||
            !need(check, in, "clamp", Json::Number) || !need(check, out, "arg_after", Json::Number))
            return;
        int value = static_cast<int>(in["arg"].number);
        argCount = static_cast<int>(in["argc"].number);
        args[0] = reinterpret_cast<std::string*>(&value);
        b->checkObjectRange(in["clamp"].number != 0);
        check.integer("arg_after", out["arg_after"].number, value);
        // result: retail's eax is 0 for a function that is void in the source (not compared).
    }
    else if (method == "setArgFromString")
    {
        if (!need(check, in, "index", Json::Number) || !need(check, in, "text", Json::String)) return;
        // Retail: indices outside the binding's argument list return at once ("written": []);
        // the parsing indices stop at the C++ library and were recorded as skipped.
        std::string* before[10];
        std::memcpy(before, args, sizeof before);
        b->setArgFromString(static_cast<int>(in["index"].number), in["text"].text);
        check.integer("argument slots unchanged", 1, std::memcmp(before, args, sizeof before) == 0 ? 1 : 0);
    }
    else
        check.integer(("unknown console method " + method).c_str(), 0, 1);
    argCount = savedCount;
    std::memcpy(args, savedArgs, sizeof savedArgs);
    held = savedHeld;
}

// ---- open1.combatArea: the two executors into a laid-out CombatAreaManager --------------------

void runCombatArea(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, in, "command", Json::String) || !need(check, in, "argc", Json::Number) ||
        !need(check, in, "calls", Json::Array) || !need(check, out, "calls", Json::Array) ||
        !need(check, out, "damage", Json::Array) || !need(check, out, "timer", Json::Array))
        return;
    dice::hfe::ConsoleObjectBaseImpl* b = binding(in["command"].text);
    if (!b) { check.integer(("no registered binding for " + in["command"].text).c_str(), 1, 0); return; }
    // The retail case starts from two empty maps; the constructor seeds two timer entries, which
    // are cleared to give the same input state.
    dice::hfe::CombatAreaManager*& instance = *memberOf(ManagerTag());
    dice::hfe::CombatAreaManager* const saved = instance;
    dice::hfe::CombatAreaManager manager;
    manager.m_vehicleDamage.clear();
    manager.m_vehicleTimers.clear();
    instance = &manager;
    int& argCount = b->*memberOf(ArgCountTag());
    std::string* (&args)[10] = b->*memberOf(ArgsTag());
    bool& held = b->*memberOf(HeldTag());
    const Json& calls = in["calls"];
    bool shaped = calls.items.size() == out["calls"].items.size();
    for (size_t i = 0; shaped && i < calls.items.size(); ++i)
        shaped = needShape(check, calls[i], "call", "ns") && needMember(check, out["calls"][i], "held_flag", 'n') &&
                 needMember(check, out["calls"][i], "eax", 'n');
    const char* mapNames[2] = { "damage", "timer" };
    for (int m = 0; shaped && m < 2; ++m)
        for (size_t i = 0; shaped && i < out[mapNames[m]].items.size(); ++i)
            shaped = needShape(check, out[mapNames[m]][i], "map entry", "ns");
    if (!shaped || !need(check, out, "damage_count", Json::Number) || !need(check, out, "timer_count", Json::Number))
    {
        check.integer("combat record shape", 1, 0);
        instance = saved;
        return;
    }
    for (size_t i = 0; i < calls.items.size(); ++i)
    {
        const Json& c = calls[i];
        dice::hfe::world::VehicleCategory category =
            static_cast<dice::hfe::world::VehicleCategory>(static_cast<int>(c[0].number));
        float value = asFloat(word(c[1]));
        argCount = static_cast<int>(in["argc"].number);
        args[0] = reinterpret_cast<std::string*>(&category);
        args[1] = reinterpret_cast<std::string*>(&value);
        held = true;
        b->executeObjectMethod();
        check.integer("held_flag", out["calls"][i]["held_flag"].number, held ? 1 : 0);
        // eax: retail returns 0 from a function that is void in the source (not compared).
    }
    instance = saved;
    const char* names[2] = { "damage", "timer" };
    const std::map<dice::hfe::world::VehicleCategory, float>* maps[2] = { &manager.m_vehicleDamage, &manager.m_vehicleTimers };
    for (int m = 0; m < 2; ++m)
    {
        const Json& expected = out[names[m]];
        check.integer(names[m], static_cast<long long>(expected.items.size()), static_cast<long long>(maps[m]->size()));
        check.integer(m ? "timer_count" : "damage_count", out[m ? "timer_count" : "damage_count"].number,
                      static_cast<long long>(maps[m]->size()));
        size_t i = 0;
        for (std::map<dice::hfe::world::VehicleCategory, float>::const_iterator it = maps[m]->begin();
             it != maps[m]->end() && i < expected.items.size(); ++it, ++i)
        {
            check.integer("key", expected[i][0].number, static_cast<int>(it->first));
            check.integer("value", word(expected[i][1]), bitsOf(it->second));
        }
    }
}

// ---- open1.pythonArgs: the uninitialised-host branches ----------------------------------------

void runPythonArgs(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    const std::string& id = record["id"].text;
    if (id.compare(0, 10, "to_py_map/") == 0)
    {
        // to_py(map) needs an initialised host (it builds tuples through the real Python runtime).
        if (!needInOut(check, record) || !need(check, in, "entries", Json::Array) || !need(check, out, "calls", Json::Array) ||
            !needMember(check, out, "result", 's'))
            return;
        check.pending("to_py(map) with an initialised Python host");
        return;
    }
    if (!needInOut(check, record) || !need(check, in, "host_initialised", Json::Bool) ||
        !need(check, out, "calls", Json::Array) || !needMember(check, out, "result", 'S'))
        return;
    if (in["host_initialised"].boolean)
    {
        // An initialised host calls the real Python runtime this check links (dice_py); a recording
        // Python API would need these bodies built against a stand-in library.
        check.pending("buildArgs / to_py with an initialised Python host");
        return;
    }
    if (dice::hfe::python::pythonHost()->isInitialized()) { check.integer("host uninitialised", 1, 0); return; }
    if (out["result"].kind != Json::Null || !out["calls"].items.empty()) { check.integer("retail returns null without calls", 1, 0); return; }
    // Distinct addresses: the uninitialised branch must not touch them (a dereference would fault).
    IPlayer* const player = identity<IPlayer>(4);
    IPlayer* const other = identity<IPlayer>(8);
    IObject* const object = identity<IObject>(12);
    IObject* const object2 = identity<IObject>(16);
    std::map<IPlayer*, int> assists;
    bool empty = false;
    if (id.compare(0, 11, "buildArgs5/") == 0)
        empty = !dice::hfe::python::buildArgs(player, other, object, assists, object2);
    else if (id.compare(0, 11, "buildArgs3/") == 0)
        empty = !dice::hfe::python::buildArgs(player, endsWith(id, "-null-old") ? static_cast<IObject*>(0) : object, object2);
    else { check.integer("unknown pythonArgs case", 0, 1); return; }
    check.integer("empty PyRef", 1, empty ? 1 : 0);
}

// ---- open1.debugMesh: the dedicated image's fault at the address-0 manager ---------------------

void runDebugMesh(const Json& record, CaseCheck& check)
{
    const Json& out = record["out"];
    if (!needInOut(check, record) || !need(check, out, "fault", Json::String) || !need(check, out, "calls", Json::Array))
        return;
    // calls lists the x86 image's library calls before the fault (a copy-on-write string copy):
    // library internals, not compared.
    unsigned long long retailAddress = 0;
    if (std::sscanf(out["fault"].text.c_str(), "invalid memory access at 0x%llx", &retailAddress) != 1)
    { check.integer("fault record shape", 1, 0); return; }
#if defined(_WIN32)
    check.pending("the fault needs a child process (POSIX fork)");
#else
    const std::string& id = record["id"].text;
    std::function<void()> call;
    if (id == "createDebugMesh")
        call = []() {
            dice::hfe::world::CollisionMeshTemplate tmpl;
            childReport("constructed\n");
            dice::hfe::geom::IGeometry* geometry = 0;
            unsigned char vertices[64] = { 0 };
            unsigned short indices[32] = { 0 };
            tmpl.createDebugMesh(&geometry, "rr_mesh", 3, 4, vertices, indices,
                                 std::vector<dice::hfe::geom::DebugXMeshFaceColorInfo>());
            childReport("returned\n");
        };
    else if (id == "extractAdjacencyFromDebugMesh")
        call = []() {
            dice::hfe::world::CollisionMeshTemplate tmpl;
            childReport("constructed\n");
            unsigned char vertices[64] = { 0 };
            unsigned short indices[32] = { 0 };
            unsigned short* adjacency = 0;
            tmpl.extractAdjacencyFromDebugMesh("rr_mesh", 3, 4, vertices, indices,
                                               std::vector<dice::hfe::geom::DebugXMeshFaceColorInfo>(),
                                               &adjacency);
            childReport("returned\n");
        };
    else { check.integer("unknown debugMesh case", 0, 1); return; }
    int signal = 0;
    bool faulted = false;
    std::vector<DebugSeen> seen;
    std::string report;
    if (!runChild(call, true, signal, seen, &report, true, &faulted))
    {
        check.integer("child ran and reported", 1, 0);
        return;
    }
    // Order: the template constructed, then the tested call faults (no return).
    unsigned long long address = 0;
    const bool constructed = report.compare(0, 12, "constructed\n") == 0;
    const bool parsed = constructed && std::sscanf(report.c_str() + 12, "fault 0x%llx", &address) == 1;
    check.integer("template constructed before the call", 1, constructed ? 1 : 0);
    check.integer("call faults (no return)", 1, faulted && parsed ? 1 : 0);
    if (faulted && parsed)
        check.integer("fault address", static_cast<long long>(retailAddress), static_cast<long long>(address));
    // The faulting instruction address (eip) is the x86 image's: not compared.
#endif
}

// ---- open1.gameLogic: the three production bodies on a constructed GameLogic -------------------

// GameLogic is abstract; this test subclass fills the pure slots with abort() (a replay that reaches
// one fails loudly). The constructor needs the event manager, so each case runs in a child process
// with a real EventManager; the child exits without GameLogic teardown (outside this check).
struct TestGameLogic : dice::hfe::GameLogic
{
#define RR_UNUSED_SLOT(result, name, args) result name args override { std::abort(); }
    RR_UNUSED_SLOT(void, addRef, ())
    RR_UNUSED_SLOT(int, getRef, ())
    RR_UNUSED_SLOT(int, release, ())
    RR_UNUSED_SLOT(void*, queryInterface, (unsigned) const)
    RR_UNUSED_SLOT(void, runNextLevel, ())
    RR_UNUSED_SLOT(void, setNextLevel, (int))
    RR_UNUSED_SLOT(bool, selectKitAndUnlockLevel, (dice::hfe::world::IPlayer*, int, int))
    RR_UNUSED_SLOT(void, setTicketState, (unsigned, int))
    RR_UNUSED_SLOT(int, getTicketState, (unsigned))
    RR_UNUSED_SLOT(void, setDefaultNumberOfTickets, (unsigned, unsigned))
    RR_UNUSED_SLOT(unsigned, getDefaultNumberOfTickets, (unsigned))
    RR_UNUSED_SLOT(void, setDefaultNumberOfTicketsEx, (unsigned, unsigned, unsigned))
    RR_UNUSED_SLOT(unsigned, getDefaultNumberOfTicketsEx, (unsigned, unsigned))
    RR_UNUSED_SLOT(void, setDefaultTimeToNextAIWave, (float))
    RR_UNUSED_SLOT(float, getDefaultTimeToNextAIWave, ())
    RR_UNUSED_SLOT(void, setTicketLossAtEndPerMin, (float))
    RR_UNUSED_SLOT(float, getTicketLossAtEndPerMin, ())
    RR_UNUSED_SLOT(void, setTicketLossPerMin, (unsigned, float))
    RR_UNUSED_SLOT(float, getTicketLossPerMin, (unsigned))
    RR_UNUSED_SLOT(bool, handleCollisionForProjectile, (IObject*, IObject*, const Vec3&, const Vec3&, const Vec3&, int, int,
                                                        dice::hfe::world::CollisionFaceInfo*, dice::hfe::world::CollisionFaceInfo*))
    RR_UNUSED_SLOT(bool, handleCollisionForReplenisher, (bool, IObject*, IObject*, const Vec3&, const Vec3&, const Vec3&, int, int))
    RR_UNUSED_SLOT(bool, handleCollisionForResurrecter, (IObject*, IObject*, float, float, const Vec3&, const Vec3&, const Vec3&, int, int))
    RR_UNUSED_SLOT(void, handleCollision, (IObject*, IObject*, const Vec3&, const Vec3&, const Vec3&, int, int,
                                           dice::hfe::world::CollisionFaceInfo*, dice::hfe::world::CollisionFaceInfo*))
    RR_UNUSED_SLOT(IObject*, spawnObject, (const std::string&, Vec3, Vec3, int))
    RR_UNUSED_SLOT(IObject*, spawnObject, (const dice::hfe::world::IObjectTemplate*, Vec3, Vec3, int))
    RR_UNUSED_SLOT(void, checkPlayerTriggers, (dice::hfe::world::IPlayer*, IObject*, dice::hfe::io::PlayerInput, bool))
    RR_UNUSED_SLOT(void, toggleLocalFreeCamera, ())
    RR_UNUSED_SLOT(dice::hfe::TicketHistory&, getTicketHistory, ())
    RR_UNUSED_SLOT(void, setTicketHistory, (const dice::hfe::TicketHistory&))
#undef RR_UNUSED_SLOT
};

void runGameLogic(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!needInOut(check, record)) return;
    const std::string& id = record["id"].text;
    std::function<void()> call;
    if (id.compare(0, 21, "reportMapEntitlement/") == 0)
    {
        if (!need(check, in, "args", Json::Array) || !needShape(check, in["args"], "reportMapEntitlement arguments", "ssn") ||
            !need(check, out, "eax", Json::Number) || !need(check, out, "written", Json::Array))
            return;
        // written: bytes of the x86 object the retail call changed; layout, not compared.
        const std::string map = in["args"][0].text, mode = in["args"][1].text;
        const int number = static_cast<int>(in["args"][2].number);
        call = [map, mode, number]() {
            dice::hfe::eventManager = new dice::hfe::EventManager;
            TestGameLogic* logic = new TestGameLogic;
            char line[64];
            std::snprintf(line, sizeof line, "eax %d\n",
                          logic->dice::hfe::GameLogic::reportMapEntitlement(map.c_str(), mode.c_str(), number));
            childReport(line);
        };
    }
    else if (id == "spawnMultipleObjects")
    {
        if (!need(check, in, "calls", Json::Array) || !needAll(check, in["calls"], "calls", 'n') ||
            !need(check, out, "calls", Json::Array) || !need(check, out, "same_object_every_call", Json::Bool) ||
            out["calls"].items.size() != in["calls"].items.size())
        {
            if (out["calls"].kind == Json::Array && in["calls"].kind == Json::Array &&
                out["calls"].items.size() != in["calls"].items.size())
                check.integer("one result per call", static_cast<long long>(in["calls"].items.size()),
                              static_cast<long long>(out["calls"].items.size()));
            return;
        }
        std::vector<int> counts;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            const Json& c = out["calls"][i];
            if (!need(check, c, "count_arg", Json::Number) || !need(check, c, "vector", Json::Object) ||
                !need(check, c["vector"], "begin", Json::Number) || !need(check, c["vector"], "end", Json::Number) ||
                !need(check, c["vector"], "capacity", Json::Number))
                return;
            check.integer("count_arg matches the input", in["calls"][i].number, c["count_arg"].number);
            counts.push_back(static_cast<int>(c["count_arg"].number));
        }
        // atexit_registrations is the x86 image's function-local static guard; not compared.
        call = [counts]() {
            dice::hfe::eventManager = new dice::hfe::EventManager;
            TestGameLogic* logic = new TestGameLogic;
            const void* first = 0;
            for (size_t i = 0; i < counts.size(); ++i)
            {
                const std::vector<IObject*>& v = logic->dice::hfe::GameLogic::spawnMultipleObjects(0, counts[i]);
                if (!first) first = &v;
                char line[96];
                std::snprintf(line, sizeof line, "size %d capacity %d same %d\n", static_cast<int>(v.size()),
                              static_cast<int>(v.capacity()), &v == first ? 1 : 0);
                childReport(line);
            }
        };
    }
    else { check.integer("unknown gameLogic case", 0, 1); return; }
#if defined(_WIN32)
    check.pending("the GameLogic fixture needs a child process (POSIX fork)");
#else
    int signal = 0;
    bool faulted = false;
    std::vector<DebugSeen> seen;
    std::string report;
    if (!runChild(call, true, signal, seen, &report, true, &faulted) || faulted || !seen.empty())
    {
        check.integer("child constructed GameLogic, ran and reported", 1, 0);
        return;
    }
    if (id == "spawnMultipleObjects")
    {
        std::istringstream lines(report);
        bool same = true;
        for (size_t i = 0; i < out["calls"].items.size(); ++i)
        {
            int size = -1, capacity = -1, sameObject = 0;
            std::string line;
            if (!std::getline(lines, line) ||
                std::sscanf(line.c_str(), "size %d capacity %d same %d", &size, &capacity, &sameObject) != 3)
            {
                check.integer("child report line", 1, 0);
                return;
            }
            const Json& v = out["calls"][i]["vector"];
            // The retail vector is empty (begin == end == capacity end == 0): compare size and capacity.
            check.integer("size", static_cast<long long>((v["end"].number - v["begin"].number) / 4), size);
            check.integer("capacity", static_cast<long long>((v["capacity"].number - v["begin"].number) / 4), capacity);
            same = same && sameObject;
        }
        check.integer("same_object_every_call", out["same_object_every_call"].boolean ? 1 : 0, same ? 1 : 0);
    }
    else
    {
        int eax = 0;
        if (std::sscanf(report.c_str(), "eax %d", &eax) != 1) { check.integer("child report", 1, 0); return; }
        check.integer("eax", out["eax"].number, eax);
    }
#endif
}

#include "server_open2_replay.inc"

// ---- dispatch ---------------------------------------------------------------------------------

void runLayoutOnly(const Json&, CaseCheck& check)
{
    check.exclude("vptr-only copy constructor: layout record of the x86 image");
}

struct OpenPending { const char* suite; const char* reason; };
const OpenPending kOpenPending[] = {
    { "open1.pbHook", "replayed by bf2_retail_reference_pbhook_check against the PunkBuster hook seam (its own image: "
      "BF2Engine.cpp with the seam's stand-ins, no engine archive)" },
    // Second work batch: recorded from the retail image before the recovered code was merged. Each
    // entry retires when the named functions are in the dedicated archive and an adapter replays the
    // suite's records (inputs and fake objects as the record describes them, exact comparison);
    // functions in an anonymous namespace need a test seam or stay covered by their callers only.
    { "open2.culler", "CollisionTestCuller is a class in ResponsePhysicsManager.cpp's anonymous namespace: replayed "
      "through the collision_culler seam only when the check is built with BF2_RR_SEAMS" },
};

const OpenPending* openPending(const std::string& suite)
{
    for (size_t i = 0; i < sizeof kOpenPending / sizeof kOpenPending[0]; ++i)
        if (suite == kOpenPending[i].suite) return &kOpenPending[i];
    return 0;
}

void runOpenPending(const Json& record, CaseCheck& check)
{
    const std::string& suite = record["suite"].text;
    if (suite == "open1.pbHook") check.elsewhere(openPending(suite)->reason);   // its own check binary
    else check.pending(openPending(suite)->reason);
}

typedef void (*OpenRunner)(const Json&, CaseCheck&);
OpenRunner openRunnerFor(const std::string& suite)
{
    if (Open2Runner runner = open2RunnerFor(suite)) return runner;
    if (suite == "open1.ticketCopy") return runTicketCopy;
    if (suite == "open1.weaponIndex") return runWeaponIndex;
    if (suite == "open1.aiTemplate") return runAiTemplate;
    if (suite == "open1.projectile") return runProjectile;
    if (suite == "open1.weakPtr") return runWeakPtr;
    if (suite == "open1.bf2Window") return runBf2Window;
    if (suite == "open1.engineSoundSerialize") return runEngineSoundSerialize;
    if (suite == "open1.kitForward") return runKitForward;
    if (suite == "open1.targetTypes") return runTargetTypes;
    if (suite == "open1.console") return runConsole;
    if (suite == "open1.combatArea") return runCombatArea;
    if (suite == "open1.pythonArgs") return runPythonArgs;
    if (suite == "open1.debugMesh") return runDebugMesh;
    if (suite == "open1.explosionCopy") return runLayoutOnly;
    if (suite == "open1.gameLogic") return runGameLogic;
    if (openPending(suite)) return runOpenPending;
    return 0;
}
