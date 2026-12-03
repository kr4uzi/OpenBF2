// [TEMP] Test scaffolding: open1.pbHook replayed against the PunkBuster hook seam
// (Code/Tests/punkbuster_hook_seam.cpp: BF2Engine.cpp's file-local HandleCommandHookPB behind
// bf2TestHandleCommandHookPB). Included by retail_reference_check.cpp when BF2_RR_PBHOOK is set;
// the seam is its own image (BF2Engine.cpp with its own stand-ins), so this is a separate binary.

bool need(CaseCheck& check, const Json& object, const char* key, Json::Kind kind)
{
    if (object.kind == Json::Object && object.has(key) && object[key].kind == kind) return true;
    check.integer((std::string("missing or mistyped member ") + key).c_str(), 1, 0);
    return false;
}

void runPbHook(const Json& record, CaseCheck& check)
{
    const Json& in = record["in"];
    const Json& out = record["out"];
    if (!need(check, record, "in", Json::Object) || !need(check, record, "out", Json::Object) ||
        !need(check, in, "command", Json::String) || !need(check, in, "length", Json::Number) ||
        !need(check, out, "result", Json::Bool) || !need(check, out, "server_traps", Json::Array))
        return;
    std::string expected;
    for (size_t i = 0; i < out["server_traps"].items.size(); ++i)
    {
        const Json& t = out["server_traps"][i];
        if (!need(check, t, "text", Json::String) || !need(check, t, "length", Json::Number)) return;
        char line[32];
        std::snprintf(line, sizeof line, " %lld\n", t["length"].number);
        expected += std::to_string(t["text"].text.size()) + ":" + t["text"].text + line;
    }
    // The command buffer is the record's text (NUL-terminated); length is passed as recorded.
    std::string buffer = in["command"].text;
    g_pbTraps.clear();
    const bool result = bf2TestHandleCommandHookPB(buffer.c_str(), static_cast<int>(in["length"].number));
    check.integer("result", out["result"].boolean ? 1 : 0, result ? 1 : 0);
    check.text("server traps in order (text, length)", expected, g_pbTraps);
}
