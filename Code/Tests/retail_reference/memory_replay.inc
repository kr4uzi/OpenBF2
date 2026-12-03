// [TEMP] Test scaffolding: replay of the open2.memory records of server_open_batch2.jsonl against
// the recovered Memory.dll sources (bf2_memory_internal). Included by retail_reference_check.cpp
// when BF2_RR_MEMORY is set: Memory.dll is its own image, and its dice::hfe::memory symbols cannot
// be linked beside the engine archive's memory:: stubs, so this is a separate check binary.

// Shape helpers (same rules as server_open_replay.inc: a rejection records a failure).
bool need(CaseCheck& check, const Json& object, const char* key, Json::Kind kind)
{
    if (object.kind == Json::Object && object.has(key) && object[key].kind == kind) return true;
    check.integer((std::string("missing or mistyped member ") + key).c_str(), 1, 0);
    return false;
}
bool needMember(CaseCheck& check, const Json& object, const char* key, char kind)
{
    const bool ok = object.kind == Json::Object && object.has(key) &&
                    (kind == 'S' ? (object[key].kind == Json::String || object[key].kind == Json::Null) : false);
    if (!ok) check.integer((std::string("missing or mistyped member ") + key).c_str(), 1, 0);
    return ok;
}
bool needNumbers(CaseCheck& check, const Json& array, const char* what, size_t size)
{
    bool ok = array.kind == Json::Array && array.items.size() == size;
    for (size_t i = 0; ok && i < size; ++i) ok = array[i].kind == Json::Number;
    if (!ok) check.integer((std::string("shape of ") + what).c_str(), 1, 0);
    return ok;
}
bool needShape(CaseCheck& check, const Json& array, const char* what, const char* kinds)
{
    bool ok = array.kind == Json::Array && array.items.size() == std::strlen(kinds);
    for (size_t i = 0; ok && i < array.items.size(); ++i) ok = kinds[i] == 'n' && array[i].kind == Json::Number;
    if (!ok) check.integer((std::string("shape of ") + what).c_str(), 1, 0);
    return ok;
}

// Runs body in a child and returns the terminating signal (0 for a normal exit).
int childSignal(void (*body)(int, unsigned int), int a, unsigned int b)
{
    std::fflush(0);
    const pid_t child = fork();
    if (child == 0)
    {
        body(a, b);
        _exit(0);
    }
    int status = 0;
    if (child < 0 || waitpid(child, &status, 0) < 0) return -1;
    return WIFSIGNALED(status) ? WTERMSIG(status) : 0;
}

void addPoolInChild(int index, unsigned int chain)
{
    using namespace dice::hfe::memory;
    ChunkPools::init();
    MemoryPool* slab = new MemoryPool();
    ChunkPools::internalAddNewPool(static_cast<unsigned int>(index), static_cast<int>(chain), slab);
}

void memoryErrorInChild(int continuable, unsigned int)
{
    dice::hfe::memory::memoryError(continuable != 0, "x");
}

void runMemory(const Json& record, CaseCheck& check)
{
    using namespace dice::hfe::memory;
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, record, "in", Json::Object) || !need(check, record, "out", Json::Object)) return;
    const std::string& id = record["id"].text;
    if (id.compare(0, 22, "get_current_thread_id/") == 0)
    {
        check.pending("replayed by bf2_retail_reference_server_open_check through the memory_* thread-id seams");
        return;
    }
    if (id.compare(0, 17, "getLoadedModules/") == 0)
    {
        if (!need(check, in, "buffer", Json::Bool) || !need(check, in, "count", Json::Number) ||
            !need(check, out, "eax", Json::Number) || !need(check, out, "buffer_written", Json::Bool))
            return;
        unsigned char buffer[0x100];
        std::memset(buffer, 0xA5, sizeof buffer);
        const int result = CallStack::getLoadedModules(in["buffer"].boolean ? reinterpret_cast<ModuleInfo*>(buffer) : 0,
                                                       static_cast<int>(in["count"].number));
        bool written = false;
        for (size_t i = 0; i < sizeof buffer; ++i) written = written || buffer[i] != 0xA5;
        check.integer("result", out["eax"].number, result);
        check.integer("buffer written", out["buffer_written"].boolean ? 1 : 0, written ? 1 : 0);
        return;
    }
    if (id == "internal_memoryDebugCallback")
    {
        if (!need(check, in, "flag", Json::Bool) || !need(check, out, "terminates", Json::String)) return;
#if !defined(__linux__)
        check.pending("ELF behaviour (abort) is the Linux build's; this platform builds the PE error callback");
        return;
#endif
        // The callback is file-local; memoryError hands every report to it (s_errorCallback).
        const int signal = childSignal(memoryErrorInChild, in["flag"].boolean ? 1 : 0, 0);
        check.text("termination", out["terminates"].text, signal == SIGABRT ? "abort" : signal ? "other signal" : "returned");
        return;
    }
    if (id.compare(0, 16, "getNextFreePool/") == 0)
    {
        if (!need(check, in, "pools", Json::Array) || !needMember(check, out, "result", 'S') || !needMember(check, out, "head_after", 'S') ||
            !need(check, out, "flags_after", Json::Array) || !need(check, out, "used_after", Json::Array))
            return;
        const Json& pools = in["pools"];
        if (!needNumbers(check, out["flags_after"], "flags_after (one per pool)", pools.items.size()) ||
            !needNumbers(check, out["used_after"], "used_after (one per pool)", pools.items.size()))
            return;
        std::vector<MemoryPool> nodes(pools.items.size());
        for (size_t i = 0; i < nodes.size(); ++i)
        {
            if (!needShape(check, pools[i], "pool", "nnn")) return;
            nodes[i].m_numUsed = static_cast<int>(pools[i][0].number);
            nodes[i].m_capacity = static_cast<int>(pools[i][1].number);
            nodes[i].m_inFreeList = pools[i][2].number != 0;
            nodes[i].m_nextFree = i + 1 < nodes.size() ? &nodes[i + 1] : 0;
        }
        ChunkPool holder;
        holder.m_freeHead = nodes.empty() ? 0 : &nodes[0];
        MemoryPool* const result = holder.getNextFreePool();
        struct Label
        {
            static std::string of(const std::vector<MemoryPool>& n, const MemoryPool* p)
            {
                if (!p) return "null";
                for (size_t i = 0; i < n.size(); ++i) if (&n[i] == p) { char t[16]; std::snprintf(t, sizeof t, "pool%d", static_cast<int>(i)); return t; }
                return "other";
            }
        };
        check.text("result", out["result"].kind == Json::Null ? "null" : out["result"].text, Label::of(nodes, result));
        check.text("free head after", out["head_after"].kind == Json::Null ? "null" : out["head_after"].text, Label::of(nodes, holder.m_freeHead));
        for (size_t i = 0; i < nodes.size() && i < out["flags_after"].items.size(); ++i)
        {
            check.integer("in-list flag after", out["flags_after"][i].number, nodes[i].m_inFreeList ? 1 : 0);
            check.integer("used after", out["used_after"][i].number, nodes[i].m_numUsed);
        }
        return;
    }
    if (id.compare(0, 19, "internalAddNewPool/") == 0)
    {
        if (!need(check, in, "size", Json::Number) || !need(check, in, "pool_in_list", Json::Bool) ||
            !need(check, in, "existing_head", Json::Bool) || !needMember(check, out, "terminates", 'S') ||
            !need(check, out, "pool_in_list_after", Json::Number))
            return;
        // The record's "size" is the chain position (retail's second argument, unsigned <= 511);
        // the holder is size class 1 after ChunkPools::init.
        const long long chain = in["size"].number;
        if (out["terminates"].kind == Json::String)
        {
#if !defined(__linux__)
            check.pending("ELF behaviour (memoryError -> abort) is the Linux build's; this platform builds the PE error "
                          "callback (report, then fault)");
            return;
#endif
            const int signal = childSignal(addPoolInChild, 1, static_cast<unsigned int>(chain));
            check.text("termination", out["terminates"].text, signal == SIGABRT ? "abort" : signal ? "other signal" : "returned");
            // useNormalAllocations_after is set by memoryError before the callback aborts; the flag is
            // file-local in this tree and the child is gone: not compared.
            return;
        }
        if (!need(check, out, "al", Json::Number)) return;
        if (in["existing_head"].boolean)
        {
            check.pending("replayed by bf2_retail_reference_server_open_check through the memory_pools seam (preset free-list head)");
            return;
        }
        ChunkPools::init();
        MemoryPool* slab = new MemoryPool();
        slab->m_inFreeList = in["pool_in_list"].boolean;
        ChunkPools::internalAddNewPool(1, static_cast<int>(chain), slab);
        // al: retail's eax after a void function (1 left over); not compared.
        check.integer("pool in-list flag after", out["pool_in_list_after"].number, slab->m_inFreeList ? 1 : 0);
        // slot / free_head / pool_next live in the file-local ChunkPool of the size class: not observable.
        return;
    }
    check.integer("unknown memory case", 0, 1);
}
