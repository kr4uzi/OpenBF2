#ifndef CORE_DEBUG_H
#define CORE_DEBUG_H

#include <sstream>
#include <string>

namespace dice {
namespace hfe {

// Release assertions are type checked but never evaluated.
static const bool assertionsEnabled = false;

enum DebugType { DebugTypeAssert = 3, DebugTypeError = 6, DEBUGTYPE_6 = DebugTypeError, DEBUGTYPE_7 = 7 };

class Debug
{
public:
    Debug(DebugType type, const std::string& file, int line, const std::string& func = "");

    ~Debug();

    template <typename T>
    Debug& operator<<(const T& value) { m_stream << value; return *this; }

private:
    DebugType          m_type;
    std::string        m_file;
    std::string        m_func;
    int                m_line;
    std::ostringstream m_stream;
};

} // namespace hfe
} // namespace dice

#define BF_ASSERT(condition) \
    do { \
        if (::dice::hfe::assertionsEnabled && !(condition)) \
            ::dice::hfe::Debug(::dice::hfe::DebugTypeAssert, __FILE__, __LINE__, #condition); \
    } while (false)

#endif
