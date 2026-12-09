// [TEMP] [CHOSEN, not recovered] OldConsole script forms; no files or devices.
// Production source: IO/Console/Console.cpp
#include "../BF2/IO/Console/Console.h"
#include "../BF2/Core/ConsoleObjectBase.h"
#include "../BF2/Core/ConsoleObjects.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using dice::hfe::io::OldConsole;
namespace {
int checks, failures;
#define CHECK(value) do { ++checks; if (!(value)) { ++failures; \
    std::fprintf(stderr, "FAIL %d: %s\n", __LINE__, #value); } } while (0)
int command(OldConsole& console, const char* text)
{
    std::string result;
    return console.handleCommand(text, result, static_cast<dice::hfe::AccessType>(7));
}
bool variable(OldConsole& console, const char* name, const char* value)
{
    std::string actual;
    return console.exchangeVariable(name, actual) && actual == value;
}
struct Binding : dice::hfe::ConsoleObjectBaseImpl
{
    int calls = 0;
    Binding()
    {
        m_objectName = "probe"; m_functionName = "value";
        m_type = 0; m_access = 2; m_category = 3;
        m_minNoArgs = 1; m_maxNoArgs = 2; m_returnType = "string";
        m_argTypes[0] = m_argTypes[1] = "string";
        m_hasReturnValue = true; m_isDynamic = false;
    }
    bool isObjectActive() const override { return true; }
    void* getObject() const override { return nullptr; }
    std::string execute(std::string* args, int count) override
    { ++calls; return args[0] + (count == 2 ? args[1] : ""); }
};
// Observe the actual virtual script boundary without opening files or starting a game.
struct Scripts : OldConsole
{
    int runs = 0, includes = 0;
    bool succeeds = true;
    std::string slots[9];
    bool record(const std::string& file, const std::string& a1, const std::string& a2,
        const std::string& a3, const std::string& a4, const std::string& a5,
        const std::string& a6, const std::string& a7, const std::string& a8, std::string& out)
    {
        const std::string inputs[] = {file, a1, a2, a3, a4, a5, a6, a7, a8};
        for (int i = 0; i < 9; ++i) slots[i] = inputs[i];
        out = "script-return"; // models run/include's v_result readback, ELF 844E2D8/844F517
        return succeeds;
    }
    bool run(const std::string& file, const std::string& a1, const std::string& a2,
        const std::string& a3, const std::string& a4, const std::string& a5,
        const std::string& a6, const std::string& a7, const std::string& a8, std::string& out) override
    { ++runs; return record(file, a1, a2, a3, a4, a5, a6, a7, a8, out); }
    bool include(const std::string& file, const std::string& a1, const std::string& a2,
        const std::string& a3, const std::string& a4, const std::string& a5,
        const std::string& a6, const std::string& a7, const std::string& a8, std::string& out) override
    { ++includes; return record(file, a1, a2, a3, a4, a5, a6, a7, a8, out); }
};
}
extern "C" int bf2ClientCheckMain(int, char**)
{
    Scripts console;
    // BF2.exe 69F396..69F428: optional initializer, mandatory v_ prefix, virtual addVariable.
    CHECK(command(console, "var v_empty") == 1 && variable(console, "v_empty", ""));
    CHECK(command(console, "var v_compact=value") == 1 && variable(console, "v_compact=value", ""));
    CHECK(command(console, "VaR V_text = \"two words\"") == 1 && variable(console, "v_TEXT", "two words"));
    CHECK(command(console, "var v_copy = V_text") == 1 && variable(console, "v_copy", "two words"));
    CHECK(command(console, "var v_text = replaced") == 2 && variable(console, "v_text", "replaced"));
    CHECK(command(console, "var wrong = value") == 2);
    CHECK(command(console, "var v_bad value") == 2);
    CHECK(command(console, "var \"v_bad\" = value") == 2);
    CHECK(command(console, "var v_bad = v_missing") == 2);
    CHECK(command(console, "const c_value = 42") == 1);
    std::string value;
    CHECK(console.exchangeConstant("C_VALUE", value) && value == "42");
    CHECK(command(console, "const c_value = changed") == 2);
    CHECK(console.exchangeConstant("c_value", value) && value == "42");
    CHECK(command(console, "const c_missing") == 2);
    CHECK(command(console, "const wrong = value") == 2);
    CHECK(command(console, "var v_literal = \"v_copy\"") == 1 &&
        variable(console, "v_literal", "two words")); // quoted values are expanded too
    CHECK(command(console, "return") == 2); // PE 69F27B rejects global scope
    CHECK(console.incDepth());
    CHECK(command(console, "var v_text = inner") == 1 && variable(console, "v_text", "inner"));
    // PE 69F28D writes only the scope's returning byte, ignoring all arguments.
    CHECK(command(console, "return \"unterminated") == 1);
    CHECK(command(console, "var v_after = unreachable") == 1);
    CHECK(!console.exchangeVariable("v_after", value));
    CHECK(console.decDepth() && variable(console, "v_text", "replaced"));
    CHECK(console.incDepth());
    CHECK(command(console, "var v_after = reached") == 1 && variable(console, "v_after", "reached"));
    CHECK(console.decDepth());
    // ELF 844173A..8441796 / PE 6A0B8E..6A0C67: echo joins tokens without spaces.
    std::string output;
    const auto line = [&](const char* text) {
        return console.handleCommand(text, output, static_cast<dice::hfe::AccessType>(7));
    };
    CHECK(line("echo one \"two words\"") == 3 && output == "onetwo words");
    CHECK(command(console, "var v_result") == 1);
    CHECK(line("echo first second -> V_result") == 0 && output == "firstsecond" &&
        variable(console, "v_result", "firstsecond"));
    // ELF 8444C4D..8444CCB accepts one trailing token; two are an error.
    CHECK(line("echo next -> v_result ignored") == 0 && variable(console, "v_result", "next"));
    CHECK(line("echo rejected -> v_result ignored extra") == 2 && variable(console, "v_result", "next"));
    CHECK(line("echo quoted \"->\" \"v_result\"") == 0 && variable(console, "v_result", "quoted"));
    CHECK(line("echo rejected -> v_result v_undeclared") == 2 && variable(console, "v_result", "quoted"));
    CHECK(line("echo rejected -> c_value") == 2);
    CHECK(line("echo rejected -> v_undeclared") == 2);
    dice::hfe::ConsoleObjects registry;
    dice::hfe::mainConsoleObjects = &registry;
    Binding binding;
    std::list<dice::hfe::ConsoleObject*> bindings{&binding};
    registry.registerConsoleObjects(bindings);
    CHECK(line("probe.value first second -> v_result") == 0 && output == "firstsecond" &&
        variable(console, "v_result", "firstsecond") && binding.calls == 1);
    CHECK(line("probe.value changed -> v_result ignored") == 0 &&
        variable(console, "v_result", "changed") && binding.calls == 2);
    CHECK(line("probe.value rejected -> c_value") == 2 && binding.calls == 2);
    CHECK(line("probe.value rejected -> v_undeclared") == 2 && binding.calls == 2);
    CHECK(line("probe.value rejected ->") == 2 && binding.calls == 2);
    CHECK(console.incDepth());
    CHECK(command(console, "var v_result = inner") == 1);
    CHECK(line("echo local -> v_result") == 0 && variable(console, "v_result", "local"));
    CHECK(console.decDepth() && variable(console, "v_result", "changed"));
    // BF2.exe 6A0070..6A0B86 / ELF 844132D..8442993: every arity switch arm.
    // Before the eighth argument, result is a script input (at least slot 5),
    // and the real script return goes to Console::ignoredString_. Capture still
    // stores the line result. All eight arguments put result in the output slot.
    for (const char* form : {"run", "include"}) {
        std::string text = std::string(form) + " file";
        for (int supplied = 0; supplied <= 8; ++supplied) {
            output = "seed";
            CHECK(line((text + " -> v_result").c_str()) == 0);
            CHECK(variable(console, "v_result", supplied == 8 ? "script-return" : "seed"));
            CHECK(console.slots[0] == "file");
            for (int i = 1; i <= 8; ++i) {
                const int inserted = supplied < 4 ? 5 : supplied + 1;
                const std::string expected = i <= supplied ? std::to_string(i)
                    : i == inserted ? "seed" : "";
                CHECK(console.slots[i] == expected);
            }
            text += " " + std::to_string(supplied + 1);
        }
    }
    CHECK(console.runs == 9 && console.includes == 9);
    CHECK(console.handleCommand("run file", output, static_cast<dice::hfe::AccessType>(1)) == 1 && console.runs == 9);
    CHECK(line("run file 1 2 3 4 5 6 7 8 9") == 2);
    CHECK(line("include") == 2);
    CHECK(line("run v_missing") == 2 && console.runs == 9);
    CHECK(line("include \"unterminated") == 2 && console.includes == 9);
    console.succeeds = false;
    CHECK(line("run file") == 2 && console.runs == 10);
    CHECK(line("include file") == 2 && console.includes == 10);
    console.succeeds = true;

    // Distinct listing failure branches, using our own diagnostic wording.
    CHECK(line("var wrong value") == 2);
    const std::string varSyntax = output;
    CHECK(line("var wrong") == 2 && output != varSyntax);
    CHECK(line("var v_text") == 2 && output.find("v_text") != std::string::npos);
    CHECK(line("const wrong") == 2);
    const std::string constSyntax = output;
    CHECK(line("const wrong = value") == 2 && output != constSyntax);
    CHECK(line("const c_value = value") == 2 && output.find("c_value") != std::string::npos);
    CHECK(line("echo value ->") == 2);
    const std::string missingDestination = output;
    CHECK(line("echo value -> v_result one two") == 2 && output != missingDestination);
    const std::string excessiveCapture = output;
    CHECK(line("echo value -> wrong") == 2 && output != missingDestination && output != excessiveCapture);
    CHECK(line("absent.method ->") == 2); // capture validation precedes binding lookup

    // ELF 8440CA9 precedes 84469AD: expansion, including operator slots and quoted
    // operands, must succeed before a condition changes branch state.
    CHECK(console.incDepth());
    CHECK(line("if v_missing = value") == 2);
    CHECK(line("if value c_missing value") == 2);
    CHECK(line("if one = one extra") == 2);
    CHECK(line("if \"two words\" = \"two words\"") == 1);
    CHECK(line("var v_in_branch = yes") == 1 && variable(console, "v_in_branch", "yes"));
    CHECK(line("elseIf v_missing") == 2);
    CHECK(line("endIf") == 1);

    // ELF 843FB0C/844003D count only; 8440F3B and 8441197 gate execution.
    CHECK(line("beginNoExecution") == 1);
    CHECK(line("beginNoExecution") == 1);
    CHECK(line("var v_counted = yes") == 1 && variable(console, "v_counted", "yes"));
    CHECK(line("const c_counted = yes") == 1 && console.exchangeConstant("c_counted", value) && value == "yes");
    CHECK(line("echo blocked -> v_result") == 1);
    CHECK(line("echo blocked ->") == 2); // syntax still checked
    CHECK(line("probe.value blocked") == 1 && binding.calls == 2);
    CHECK(line("run file") == 1 && console.runs == 10);
    CHECK(line("include file") == 1 && console.includes == 10);
    CHECK(line("include v_missing") == 2 && console.includes == 10);
    CHECK(line("endNoExecution") == 1);
    CHECK(line("echo still-blocked") == 1);
    CHECK(line("endNoExecution") == 1);
    CHECK(line("echo reached") == 3 && output == "reached");
    CHECK(line("beginNoExecution") == 1);
    CHECK(line("return") == 1); // return takes effect even while execution is gated
    CHECK(line("var v_after_return = unreachable") == 1 && !console.exchangeVariable("v_after_return", value));
    CHECK(console.decDepth()); // also resets the per-level no-execution counter
    CHECK(console.incDepth());
    CHECK(line("echo reset") == 3 && output == "reset");
    CHECK(console.decDepth());
    std::printf("console script: %d checks, %d failures\n", checks, failures);
    std::fflush(nullptr);
    std::_Exit(failures ? 1 : 0);
}
