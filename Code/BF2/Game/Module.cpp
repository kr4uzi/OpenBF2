// Console bindings from the attested Game/Module.cpp TU (ELF anonymous namespace key).
#include "../Core/ConsoleObjectMacro.h"
#include "IGame.h"
#include "Python/PythonHost.h"
#include <string>

namespace dice { namespace hfe {
namespace { const char* const kModuleGameConsoleTag = "hfe.moduleGame"; }

// BF2.exe defaults 0x84376F; constructors 0x428884/0x428A0F/0x428B84,
// parsers 0x428962/0x428AA8/0x428C0F, executors 0x428915/0x428B2F/0x428C5C.
// Dedicated PE defaults 0x761000; constructors 0x4CCDE0/0x4CD040/0x4CD270,
// parsers 0x4CCF80/0x4CD170/0x4CD360, executors 0x4CCF10/0x4CD210/0x4CD3C0.
// Both images dispatch directly through game; their shared gate tests only that pointer.
BF2_CONSOLE_OBJECT("squadManager", 2, 0)
// ELF ConsoleClass590..593 executors 0x087B5310 / 0x087B5690 / 0x087B5850 /
// 0x087B5BC0; BF2.exe 0x42862C / 0x42870E / 0x428784 / 0x428860.
// Static, void commands; the shared gate tests only the global game pointer.
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(joinSquad, ::dice::hfe::game->joinSquad,
                                   ::dice::hfe::game != 0, int, kModuleGameConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(leaveSquad, ::dice::hfe::game->leaveSquad,
                                   ::dice::hfe::game != 0, int, kModuleGameConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(makeMeCommander, ::dice::hfe::game->makeMeCommander,
                                   ::dice::hfe::game != 0, kModuleGameConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(popNextCommanderApplicant, ::dice::hfe::game->popNextCommanderApplicant,
                                   ::dice::hfe::game != 0, int, kModuleGameConsoleTag)
namespace {
// The executor copies the name before passing it by reference to the game.
void squadChangeSquadName(std::string name, bool flag)
{
    ::dice::hfe::game->changeSquadName(name, flag);
}
} // namespace
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(changeSquadName, squadChangeSquadName,
                                   ::dice::hfe::game != 0, std::string, bool, kModuleGameConsoleTag)
BF2_CONSOLE_METHOD_2_RET_ACTIVE(listSquadMembers, ::dice::hfe::game->listSquadMembers,
                                std::string, ::dice::hfe::game != 0, int, int, kModuleGameConsoleTag)
BF2_CONSOLE_METHOD_1_RET_ACTIVE(listSquads, ::dice::hfe::game->listSquads,
                                std::string, ::dice::hfe::game != 0, int, kModuleGameConsoleTag)

// BF2.exe defaults 0x84385D, constructor 0x428EA2, executor 0x429004 and
// converter 0x429A14; dedicated PE 0x4CD740/0x4CD9E0/0x4CE520.
// Every accepted arity passes nine strings by value, padding omitted arguments empty.
BF2_CONSOLE_OBJECT("pythonHost", 2, 0)
// ELF ConsoleClass624 executor 0x087B7A20; BF2.exe 0x428E79.
BF2_CONSOLE_METHOD_0_RET_ACTIVE(reinitialize, python::pythonHost()->reinitialize, bool,
                                python::pythonHost() != 0, kModuleGameConsoleTag)
namespace {
class PythonSendCommandConsole : public ConsoleObjectBaseImpl
{
public:
    PythonSendCommandConsole()
    {
        m_objectName = consoleDefaultName();
        m_functionName = "sendCommand";
        m_access = consoleDefaultAccess();
        m_category = consoleDefaultCategory();
        m_type = 0;
        m_minNoArgs = 1;
        m_maxNoArgs = 9;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        for (int i = 0; i < 9; ++i)
        {
            m_argTypes[i] = "std::string";
            m_argNeedsConversion[i] = 0;
        }
        consoleBindingList(kModuleGameConsoleTag).push_back(this);
    }
    bool isObjectActive() const { return python::pythonHost() != 0; }
    void executeObjectMethod()
    {
        if (m_argCount < 1 || m_argCount > 9)
            return;
        std::string args[9];
        for (int i = 0; i < m_argCount; ++i)
            args[i] = BF2_CC_ARG(std::string, i);
        m_hasReturnValue = true;
        m_returnValue = python::pythonHost()->consoleSendCommand(
            args[0], args[1], args[2], args[3], args[4], args[5], args[6], args[7], args[8]);
    }
    void setArgFromString(int index, const std::string& value)
    {
        BF2_CC_CONVERT(std::string, 1)
        BF2_CC_CONVERT(std::string, 2)
        BF2_CC_CONVERT(std::string, 3)
        BF2_CC_CONVERT(std::string, 4)
        BF2_CC_CONVERT(std::string, 5)
        BF2_CC_CONVERT(std::string, 6)
        BF2_CC_CONVERT(std::string, 7)
        BF2_CC_CONVERT(std::string, 8)
        BF2_CC_CONVERT(std::string, 9)
    }
    BF2_CC_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
private:
    bool m_returnValue;
};
PythonSendCommandConsole s_pythonSendCommandConsole;
} // namespace

// ModuleGame owns these bindings in both images (BF2.exe list 0x98913C).
ConsoleObjectList& moduleGameConsoleObjects()
{
    return consoleBindingList(kModuleGameConsoleTag);
}

// ELF 0x087ACBB7: final defaults of the original Game/Module.cpp TU.
BF2_CONSOLE_OBJECT("maplist", 1, 0)
} }
