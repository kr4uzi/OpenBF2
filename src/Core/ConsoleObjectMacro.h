/* RECON: partial */ #line 1 "Core/ConsoleObjectMacro.h"
 
 
 
#ifndef CORE_CONSOLEOBJECTMACRO_H
#define CORE_CONSOLEOBJECTMACRO_H

#include "ConsoleObjectBase.h"
#include "ConsoleObjects.h"
#include <string>
#include <sstream>
#include <type_traits>
#include <utility>
#include <list>

namespace dice {
namespace hfe {

namespace world { 
#ifndef ENUMFWD_VehicleCategory
#define ENUMFWD_VehicleCategory
enum VehicleCategory {};
#endif
 }

typedef std::list<ConsoleObject*> ConsoleObjectList;

 
 
 
 
ConsoleObjectList& consoleBindingList(const char* tag);

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
template<class ListOwner>
void appendConsoleBinding(ConsoleObject* object)
/* RECON: unverified */ {
    ListOwner::list().push_back(object);
}

 
const char*   consoleDefaultName();
unsigned int  consoleDefaultAccess();
unsigned char consoleDefaultCategory();

#if defined(BF2_IMAGE_RENDDX9)
 
 
 
const char*   consoleDefaultStaticName();
#endif

 
 
 
 
 
 
 
 
 
 
 
template<class T, bool IsScalar = std::is_scalar<T>::value &&
                                  !std::is_same<T, world::VehicleCategory>::value>
struct ConsoleArgumentSlot
{
    explicit ConsoleArgumentSlot(T& stored) : m_target(stored) /* RECON: unverified */ {}
    T&   target() /* RECON: unverified */ { return m_target; }
    void commit(bool) /* RECON: unverified */ {}

    T& m_target;
};

template<class T>
struct ConsoleArgumentSlot<T, true>
{
    explicit ConsoleArgumentSlot(T& stored) : m_stored(stored), m_value(stored) /* RECON: unverified */ {}
    T&   target() /* RECON: unverified */ { return m_value; }
    void commit(bool succeeded) /* RECON: unverified */ { if (succeeded) m_stored = m_value; }

    T& m_stored;
    T  m_value;
};

#if defined(_WIN32) && !DEDICATED && defined(_MSC_VER) && _MSC_VER > 1310
 
 
 
 
 
template<>
struct ConsoleArgumentSlot<float, true>
{
    explicit ConsoleArgumentSlot(float& stored) : m_stored(stored), m_value(stored) /* RECON: unverified */ {}
    double& target() /* RECON: unverified */ { return m_value; }
    void    commit(bool succeeded) /* RECON: unverified */ { if (succeeded) m_stored = static_cast<float>(m_value); }

    float& m_stored;
    double m_value;
};
#endif

 
#define BF2_CC_CAT2(a, b)  a##b
#define BF2_CC_CAT(a, b)   BF2_CC_CAT2(a, b)
#define BF2_CC_NAME        BF2_CC_CAT(ConsoleClass, __LINE__)
#define BF2_CC_INSTANCE    BF2_CC_CAT(s_consoleClass, __LINE__)

 
#define BF2_CONSOLE_OBJECT(objectName, accessLevel, categoryId)                                    \
    static ::dice::hfe::SetConsoleClassDefaults                                                    \
        BF2_CC_CAT(s_consoleDefaults, __LINE__)((objectName), (accessLevel), (categoryId));

 
 
 
#define BF2_CC_CONVERT(T, oneBasedIndex)                                                           \
        if (index == (oneBasedIndex))                                                              \
        {                                                                                          \
            static T s;                                                                            \
            std::istringstream in(value);                                                          \
            ::dice::hfe::ConsoleArgumentSlot<T> slot(s);                                           \
            in >> slot.target();                                                                   \
            slot.commit(!in.fail());                                                               \
            m_args[(oneBasedIndex) - 1] = reinterpret_cast<std::string*>(&s);                      \
        }

 
 
 
 
 
 
 
 
 
#define BF2_CC_ARG(T, zeroBasedIndex)  (*reinterpret_cast<T*>(m_args[(zeroBasedIndex)]))

 
 

 
 
 
#define BF2_CC_HEAD(fnName, typeVal, minArgs, maxArgs, retTypeName, isDyn)                         \
    public:                                                                                        \
        BF2_CC_NAME()                                                                              \
        {                                                                                          \
            m_objectName     = ::dice::hfe::consoleDefaultName();                                  \
            m_access         = ::dice::hfe::consoleDefaultAccess();                                \
            m_category       = ::dice::hfe::consoleDefaultCategory();                              \
            m_functionName   = #fnName;                                                            \
            m_type           = (typeVal);                                                          \
            m_minNoArgs      = (minArgs);                                                          \
            m_maxNoArgs      = (maxArgs);                                                          \
            m_returnType     = (retTypeName);                                                      \
            m_hasReturnValue = false;                                                              \
            m_isDynamic      = (isDyn);

 
 
#define BF2_CC_HEAD_NAMED(fnNameLiteral, typeVal, minArgs, maxArgs, retTypeName, isDyn)             \
    public:                                                                                        \
        BF2_CC_NAME()                                                                              \
        {                                                                                          \
            m_objectName     = ::dice::hfe::consoleDefaultName();                                  \
            m_access         = ::dice::hfe::consoleDefaultAccess();                                \
            m_category       = ::dice::hfe::consoleDefaultCategory();                              \
            m_functionName   = (fnNameLiteral);                                                    \
            m_type           = (typeVal);                                                          \
            m_minNoArgs      = (minArgs);                                                          \
            m_maxNoArgs      = (maxArgs);                                                          \
            m_returnType     = (retTypeName);                                                      \
            m_hasReturnValue = false;                                                              \
            m_isDynamic      = (isDyn);

#define BF2_CC_TAIL(nArgs, listTag)                                                                \
            for (int i = 0; i < (nArgs); ++i)                                                      \
                m_argNeedsConversion[i] =                                                          \
                    (std::string(m_argTypes[i]) == "std::string") ? 0 : -1;                        \
            ::dice::hfe::consoleBindingList(listTag).push_back(this);                               \
        }

 
#define BF2_CC_COMMON_HOOKS                                                                        \
    virtual bool objectHasRange() const { return false; }                                          \
    virtual std::pair<const void*, const void*> getObjectRange() const                             \
        { return std::pair<const void*, const void*>(0, 0); }                                      \
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const                     \
        { return std::pair<std::string, std::string>(std::string(), std::string()); }              \
    virtual void checkObjectRange(bool) { }

 
 
#define BF2_CC_RANGED_HOOKS(T, minValue, maxValue)                                                 \
    virtual bool objectHasRange() const { return true; }                                           \
    virtual std::pair<const void*, const void*> getObjectRange() const                             \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        return std::pair<const void*, const void*>(&m_rangeMin, &m_rangeMax);                      \
    }                                                                                              \
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const                     \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        std::ostringstream minText;                                                                \
        std::ostringstream maxText;                                                                \
        minText << m_rangeMin;                                                                     \
        maxText << m_rangeMax;                                                                     \
        return std::pair<std::string, std::string>(minText.str(), maxText.str());                  \
    }                                                                                              \
    virtual void checkObjectRange(bool clamp)                                                     \
    {                                                                                              \
        if (m_argCount < 1)                                                                        \
            return;                                                                                \
        T& value = BF2_CC_ARG(T, 0);                                                               \
        const int numeric = static_cast<int>(value);                                               \
        if (clamp && numeric < (minValue))                                                         \
            value = static_cast<T>(minValue);                                                      \
        else if (clamp && numeric > (maxValue))                                                    \
            value = static_cast<T>(maxValue);                                                      \
    }

 
 
 
 
#define BF2_CC_RETURN_AS_STRING                                                                    \
    virtual std::string getReturnValueAsString() const                                             \
    {                                                                                              \
        if (m_hasReturnValue)                                                                      \
        {                                                                                          \
            std::ostringstream out;                                                                \
            out << m_returnValue;                                                                  \
            return out.str();                                                                      \
        }                                                                                          \
        return std::string();                                                                      \
    }

 
 
#define BF2_CC_NO_RETURN_AS_STRING                                                                 \
    virtual std::string getReturnValueAsString() const { return std::string(); }

 
 
 
 
 
 
 
#define BF2_CONSOLE_METHOD_1(fnName, target, A0, listTag)                                          \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 1, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return true; }                                           \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 1) return;                 \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0);                                                                        \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_2(fnName, target, A0, A1, listTag)                                      \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 2, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return true; }                                           \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 2) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1);                                              \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_0_ACTIVE(fnName, target, activeExpr, listTag)                            \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 0, 0, "void", false)                                                     \
    BF2_CC_TAIL(0, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 0) return;                                                               \
        m_hasReturnValue = false;                                                                  \
        target();                                                                                  \
    }                                                                                              \
    virtual void setArgFromString(int, const std::string&) { }                                     \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(fnName, target, activeExpr, listTag)                     \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 0, 0, "void", false)                                                    \
    BF2_CC_TAIL(0, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 0) return;                                                               \
        m_hasReturnValue = false;                                                                  \
        target();                                                                                  \
    }                                                                                              \
    virtual void setArgFromString(int, const std::string&) { }                                     \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_0_RET_ACTIVE(fnName, target, RET, activeExpr, listTag)                   \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 0, 0, #RET, true)                                                       \
    BF2_CC_TAIL(0, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 0) return;                                                               \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = target();                                                                  \
    }                                                                                              \
    virtual void setArgFromString(int, const std::string&) { }                                     \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(fnName, target, RET, activeExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 0, 0, #RET, false) \
    BF2_CC_TAIL(0, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 0) return; \
        m_hasReturnValue = true; m_returnValue = target(); \
    } \
    void setArgFromString(int, const std::string&) {} \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_2_ACTIVE(fnName, target, activeExpr, A0, A1, listTag)                    \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 2, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 2) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1);                                              \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_1_ACTIVE(fnName, target, activeExpr, A0, listTag)                        \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 1, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 1) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0);                                                                        \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(fnName, target, activeExpr, A0, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 1, 1, "void", false) \
        m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount != 1) return; \
        const A0 argument = BF2_CC_ARG(A0, 0); \
        m_hasReturnValue = false; \
        target(argument); \
    } \
    virtual void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_2_VALUE_ACTIVE(fnName, target, activeExpr, A0, A1, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 2, 2, "void", false) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; \
    BF2_CC_TAIL(2, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount != 2) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        m_hasReturnValue = false; \
        target(argument0, argument1); \
    } \
    virtual void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_1_VALUE_RET_ACTIVE(fnName, target, RET, activeExpr, A0, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 1, 1, #RET, true) \
        m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        if (m_argCount != 1) return; \
        const A0 argument = BF2_CC_ARG(A0, 0); \
        m_hasReturnValue = true; \
        m_returnValue = target(argument); \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CC_METHOD_2_VALUE_RET(fnName, target, RET, activeExpr, dynamicFlag, A0, A1, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 2, 2, #RET, dynamicFlag) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; \
    BF2_CC_TAIL(2, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        if (m_argCount != 2) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        m_hasReturnValue = true; \
        m_returnValue = target(argument0, argument1); \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

#define BF2_CONSOLE_METHOD_2_VALUE_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, listTag) \
    BF2_CC_METHOD_2_VALUE_RET(fnName, target, RET, activeExpr, true, A0, A1, listTag)

#define BF2_CONSOLE_METHOD_2_VALUE_RET(fnName, target, RET, A0, A1, listTag) \
    BF2_CC_METHOD_2_VALUE_RET(fnName, target, RET, true, false, A0, A1, listTag)

 
#define BF2_CONSOLE_METHOD_3_VALUE_ACTIVE(fnName, target, activeExpr, A0, A1, A2, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 3, 3, "void", false) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; m_argTypes[2] = #A2; \
    BF2_CC_TAIL(3, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        if (m_argCount != 3) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        const A2 argument2 = BF2_CC_ARG(A2, 2); \
        m_hasReturnValue = false; \
        target(argument0, argument1, argument2); \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) BF2_CC_CONVERT(A2, 3) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_4_VALUE_ACTIVE(fnName, target, activeExpr, A0, A1, A2, A3, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 4, 4, "void", false) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; m_argTypes[2] = #A2; m_argTypes[3] = #A3; \
    BF2_CC_TAIL(4, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        if (m_argCount != 4) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        const A2 argument2 = BF2_CC_ARG(A2, 2); \
        const A3 argument3 = BF2_CC_ARG(A3, 3); \
        m_hasReturnValue = false; \
        target(argument0, argument1, argument2, argument3); \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) BF2_CC_CONVERT(A2, 3) BF2_CC_CONVERT(A3, 4) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_2_3_VALUE_ACTIVE(fnName, target, activeExpr, A0, A1, A2, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 2, 3, "void", false) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; m_argTypes[2] = #A2; \
    BF2_CC_TAIL(3, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        const int argumentCount = m_argCount; \
        if (argumentCount != 2 && argumentCount != 3) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        if (argumentCount == 2) \
        { \
            m_hasReturnValue = false; \
            target(argument0, argument1); \
        } \
        else \
        { \
            const A2 argument2 = BF2_CC_ARG(A2, 2); \
            m_hasReturnValue = false; \
            target(argument0, argument1, argument2); \
        } \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) BF2_CC_CONVERT(A2, 3) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_5_VALUE_ACTIVE(fnName, target, activeExpr, A0, A1, A2, A3, A4, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 5, 5, "void", false) \
        m_argTypes[0] = #A0; m_argTypes[1] = #A1; m_argTypes[2] = #A2; \
        m_argTypes[3] = #A3; m_argTypes[4] = #A4; \
    BF2_CC_TAIL(5, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount != 5) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        const A2 argument2 = BF2_CC_ARG(A2, 2); \
        const A3 argument3 = BF2_CC_ARG(A3, 3); \
        const A4 argument4 = BF2_CC_ARG(A4, 4); \
        m_hasReturnValue = false; \
        target(argument0, argument1, argument2, argument3, argument4); \
    } \
    virtual void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) BF2_CC_CONVERT(A2, 3) \
      BF2_CC_CONVERT(A3, 4) BF2_CC_CONVERT(A4, 5) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(fnName, target, activeExpr, A0, listTag)                 \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 1, "void", false)                                                    \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 1) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0);                                                                        \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(fnName, target, activeExpr, A0, A1, listTag)             \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 2, "void", false)                                                    \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 2) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1);                                              \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_3_STATIC_ACTIVE(fnName, target, activeExpr, A0, A1, A2, listTag)         \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 3, 3, "void", false)                                                    \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
    BF2_CC_TAIL(3, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 3) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1, argument2);                           \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_4_STATIC_ACTIVE(fnName, target, activeExpr, A0, A1, A2, A3, listTag)     \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 4, 4, "void", false)                                                    \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
            m_argTypes[3] = #A3;                                                                   \
    BF2_CC_TAIL(4, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 4) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        const A3 argument3 = BF2_CC_ARG(A3, 3);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1, argument2, argument3);        \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
        BF2_CC_CONVERT(A3, 4)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_1_2_STATIC_ACTIVE(fnName, target, activeExpr, A0, A1, listTag)           \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 2, "void", false)                                                    \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0);                                                                    \
        }                                                                                          \
        else if (m_argCount == 2)                                                                  \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1);                                                         \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_1_2_ACTIVE(fnName, target, activeExpr, A0, A1, listTag)                  \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 2, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            m_hasReturnValue = false;                                                              \
            target(argument0);                                                                    \
        }                                                                                          \
        else if (m_argCount == 2)                                                                  \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1);                                          \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_1_2_DISCARD_ACTIVE(fnName, target, RET, activeExpr, A0, A1, listTag)                  \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 2, #RET, false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            m_hasReturnValue = false;                                                              \
            target(argument0);                                                                    \
        }                                                                                          \
        else if (m_argCount == 2)                                                                  \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1);                                          \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_2_3(fnName, target, A0, A1, A2, listTag)                                \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 3, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
    BF2_CC_TAIL(3, listTag)                                                                        \
    virtual bool isObjectActive() const { return true; }                                           \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 2)                   \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1);                                                         \
        }                                                                                          \
        else if (m_argCount == 3)                        \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            const A2 argument2 = BF2_CC_ARG(A2, 2);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2);                                              \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_2_3_ACTIVE(fnName, target, activeExpr, A0, A1, A2, listTag)              \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 3, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
    BF2_CC_TAIL(3, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 2)                                                                       \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1);                                          \
        }                                                                                          \
        else if (m_argCount == 3)                                                                  \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            const A2 argument2 = BF2_CC_ARG(A2, 2);        \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2);                       \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
 
#define BF2_CONSOLE_METHOD_2_3_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, A2, A2DEFAULT, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 2, 3, #RET, true) \
        m_argTypes[0] = #A0; \
        m_argTypes[1] = #A1; \
        m_argTypes[2] = #A2; \
    BF2_CC_TAIL(3, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 2 && m_argCount != 3) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        if (m_argCount == 3) { \
            const A2 argument2 = BF2_CC_ARG(A2, 2); \
            m_hasReturnValue = true; \
            m_returnValue = target(argument0, argument1, argument2); \
        } else { \
            m_hasReturnValue = true; \
            m_returnValue = target(argument0, argument1, (A2DEFAULT)); \
        } \
    } \
    void setArgFromString(int index, const std::string& value) { \
        BF2_CC_CONVERT(A0, 1) \
        BF2_CC_CONVERT(A1, 2) \
        BF2_CC_CONVERT(A2, 3) \
    } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_3(fnName, target, activeExpr, A0, A1, A2, listTag)                      \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 3, 3, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
    BF2_CC_TAIL(3, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 3) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        m_hasReturnValue = false;                                                                  \
        target(argument0, argument1, argument2);                           \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
 
#define BF2_CONSOLE_METHOD_3_4_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, A2, A3, A3DEFAULT, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 3, 4, #RET, true) \
        m_argTypes[0] = #A0; \
        m_argTypes[1] = #A1; \
        m_argTypes[2] = #A2; \
        m_argTypes[3] = #A3; \
    BF2_CC_TAIL(4, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 3 && m_argCount != 4) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        const A2 argument2 = BF2_CC_ARG(A2, 2); \
        if (m_argCount == 4) { \
            const A3 argument3 = BF2_CC_ARG(A3, 3); \
            m_hasReturnValue = true; \
            m_returnValue = target(argument0, argument1, argument2, argument3); \
        } else { \
            m_hasReturnValue = true; \
            m_returnValue = target(argument0, argument1, argument2, (A3DEFAULT)); \
        } \
    } \
    void setArgFromString(int index, const std::string& value) { \
        BF2_CC_CONVERT(A0, 1) \
        BF2_CC_CONVERT(A1, 2) \
        BF2_CC_CONVERT(A2, 3) \
        BF2_CC_CONVERT(A3, 4) \
    } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_METHOD_4(fnName, target, activeExpr, A0, A1, A2, A3, listTag)            \
namespace {                                                                                  \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                \
{                                                                                            \
    BF2_CC_HEAD(fnName, 0, 4, 4, "void", false)                                               \
            m_argTypes[0] = #A0;                                                             \
            m_argTypes[1] = #A1;                                                             \
            m_argTypes[2] = #A2;                                                             \
            m_argTypes[3] = #A3;                                                             \
    BF2_CC_TAIL(4, listTag)                                                                  \
    virtual bool isObjectActive() const { return (activeExpr); }                             \
    virtual void executeObjectMethod()                                                       \
    {                                                                                        \
        if (m_argCount != 4) return;                                                         \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        const A3 argument3 = BF2_CC_ARG(A3, 3);                                                   \
        m_hasReturnValue = false;                                                            \
        target(argument0, argument1, argument2, argument3);  \
    }                                                                                        \
    virtual void setArgFromString(int index, const std::string& value)                       \
    {                                                                                        \
        BF2_CC_CONVERT(A0, 1)                                                                \
        BF2_CC_CONVERT(A1, 2)                                                                \
        BF2_CC_CONVERT(A2, 3)                                                                \
        BF2_CC_CONVERT(A3, 4)                                                                \
    }                                                                                        \
    BF2_CC_NO_RETURN_AS_STRING                                                               \
    BF2_CC_COMMON_HOOKS                                                                      \
};                                                                                           \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                          \
}

 
#define BF2_CONSOLE_METHOD_5(fnName, target, activeExpr, A0, A1, A2, A3, A4, listTag)        \
namespace {                                                                                  \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                \
{                                                                                            \
    BF2_CC_HEAD(fnName, 0, 5, 5, "void", false)                                               \
            m_argTypes[0] = #A0;                                                             \
            m_argTypes[1] = #A1;                                                             \
            m_argTypes[2] = #A2;                                                             \
            m_argTypes[3] = #A3;                                                             \
            m_argTypes[4] = #A4;                                                             \
    BF2_CC_TAIL(5, listTag)                                                                  \
    virtual bool isObjectActive() const { return (activeExpr); }                             \
    virtual void executeObjectMethod()                                                       \
    {                                                                                        \
        if (m_argCount != 5) return;                                                         \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        const A3 argument3 = BF2_CC_ARG(A3, 3);                                                   \
        const A4 argument4 = BF2_CC_ARG(A4, 4);                                                   \
        m_hasReturnValue = false;                                                            \
        target(argument0, argument1, argument2, argument3,   \
               argument4);                                                                        \
    }                                                                                        \
    virtual void setArgFromString(int index, const std::string& value)                       \
    {                                                                                        \
        BF2_CC_CONVERT(A0, 1)                                                                \
        BF2_CC_CONVERT(A1, 2)                                                                \
        BF2_CC_CONVERT(A2, 3)                                                                \
        BF2_CC_CONVERT(A3, 4)                                                                \
        BF2_CC_CONVERT(A4, 5)                                                                \
    }                                                                                        \
    BF2_CC_NO_RETURN_AS_STRING                                                               \
    BF2_CC_COMMON_HOOKS                                                                      \
};                                                                                           \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                          \
}

 
 
#define BF2_CONSOLE_METHOD_2_RET(fnName, target, RET, A0, A1, listTag)                             \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 2, #RET, false)                                                       \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return true; }                                           \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 2) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = target(argument0, argument1);                              \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_METHOD_1_RET_ACTIVE(fnName, target, RET, activeExpr, A0, listTag)              \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 1, #RET, true)                                                       \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 1) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = target(argument0);                                                        \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
 
 
 
 
#define BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(fnName, target, RET, activeExpr, A0, argZeroExpr, listTag) \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 0, 1, #RET, false)                                                      \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 0)                                                                       \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argZeroExpr);                                                   \
        }                                                                                          \
        else if (m_argCount == 1)                                                                  \
        {                                                                                          \
            __typeof__(BF2_CC_ARG(A0, 0).ptr) argument0 = BF2_CC_ARG(A0, 0).ptr;                                              \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0);                                                    \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_0_DISCARD_STATIC_ACTIVE(fnName, target, RET, activeExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 0, 0, #RET, false) \
    BF2_CC_TAIL(0, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 0) return; \
        m_hasReturnValue = false; target(); \
    } \
    void setArgFromString(int, const std::string&) {} \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

#define BF2_CONSOLE_METHOD_2_DISCARD_STATIC_ACTIVE(fnName, target, RET, activeExpr, A0, A1, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 2, 2, #RET, false) \
            m_argTypes[0] = #A0; m_argTypes[1] = #A1; \
    BF2_CC_TAIL(2, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 2) return; \
        const A0 argument0 = BF2_CC_ARG(A0, 0); \
        const A1 argument1 = BF2_CC_ARG(A1, 1); \
        m_hasReturnValue = false; target(argument0, argument1); \
    } \
    void setArgFromString(int index, const std::string& value) { \
        BF2_CC_CONVERT(A0, 1) BF2_CC_CONVERT(A1, 2) \
    } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(fnName, target, RET, activeExpr, A0, argZeroExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 0, 1, #RET, false) \
            m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount == 0) { m_hasReturnValue = false; target(argZeroExpr); } \
        else if (m_argCount == 1) { \
            __typeof__(BF2_CC_ARG(A0, 0).ptr) argument0 = BF2_CC_ARG(A0, 0).ptr; \
            m_hasReturnValue = false; target(argument0); \
        } \
    } \
    void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(fnName, target, activeExpr, A0, defaultExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 0, 1, "void", false) \
            m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount == 0) { m_hasReturnValue = false; target(defaultExpr); } \
        else if (m_argCount == 1) { \
            const A0 argument = BF2_CC_ARG(A0, 0); \
            m_hasReturnValue = false; target(argument); \
        } \
    } \
    void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_NO_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_1_RET_STATIC_ACTIVE(fnName, target, RET, activeExpr, A0, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl { \
    BF2_CC_HEAD(fnName, 0, 1, 1, #RET, false) \
            m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() { \
        if (m_argCount != 1) return; \
        const A0 argument = BF2_CC_ARG(A0, 0); \
        m_hasReturnValue = true; m_returnValue = target(argument); \
    } \
    void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_0_1_RET_ACTIVE(fnName, target, RET, activeExpr, A0, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 0, 1, #RET, true) \
            m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount == 0) \
        { \
            m_hasReturnValue = true; \
            m_returnValue = target(); \
        } \
        else if (m_argCount == 1) \
        { \
            const A0 argument = BF2_CC_ARG(A0, 0); \
            m_hasReturnValue = true; \
            m_returnValue = target(argument); \
        } \
    } \
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_PROPERTY_STATIC(fnName, T, getExpr, setCall, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, false) \
            m_argTypes[0] = #T; \
    BF2_CC_TAIL(1, listTag) \
    virtual bool isObjectActive() const { return true; } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount == 1) \
        { \
            const T argument = BF2_CC_ARG(T, 0); \
            m_hasReturnValue = false; \
            setCall(argument); \
        } \
        else if (m_argCount == 0) \
        { \
            m_hasReturnValue = true; \
            m_returnValue = (getExpr); \
        } \
    } \
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(T, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    T m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_METHOD_1_2_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, listTag)         \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 2, #RET, true)                                                       \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0);                                                    \
        }                                                                                          \
        else if (m_argCount == 2)                                                                  \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0, argument1);                          \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_2_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, listTag)          \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 2, 2, #RET, true)                                                       \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
    BF2_CC_TAIL(2, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 2) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = target(argument0, argument1);                              \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_3_5_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, A2, A3, A4, A3DEFAULT, A4DEFAULT, listTag) \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 3, 5, #RET, true)                                                       \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
            m_argTypes[3] = #A3;                                                                   \
            m_argTypes[4] = #A4;                                                                   \
    BF2_CC_TAIL(5, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 3)                      \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            const A2 argument2 = BF2_CC_ARG(A2, 2);        \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0, argument1, argument2,        \
                                   (A3DEFAULT), (A4DEFAULT));                                      \
        }                                                                                          \
        else if (m_argCount == 4)                                          \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            const A2 argument2 = BF2_CC_ARG(A2, 2);        \
            const A3 argument3 = BF2_CC_ARG(A3, 3);        \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0, argument1, argument2,        \
                                   argument3, (A4DEFAULT));                                       \
        }                                                                                          \
        else if (m_argCount == 5)                                            \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);        \
            const A1 argument1 = BF2_CC_ARG(A1, 1);        \
            const A2 argument2 = BF2_CC_ARG(A2, 2);        \
            const A3 argument3 = BF2_CC_ARG(A3, 3);        \
            const A4 argument4 = BF2_CC_ARG(A4, 4);        \
            m_hasReturnValue = true;                                                               \
            m_returnValue = target(argument0, argument1, argument2,        \
                                   argument3, argument4);                          \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
        BF2_CC_CONVERT(A3, 4)                                                                      \
        BF2_CC_CONVERT(A4, 5)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(fnName, target, RET, activeExpr, A0, defaultExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 0, 0, 1, #RET, false) \
            m_argTypes[0] = #A0; \
    BF2_CC_TAIL(1, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount == 0) \
        { \
            m_hasReturnValue = true; \
            m_returnValue = target(defaultExpr); \
        } \
        else if (m_argCount == 1) \
        { \
            const A0 argument = BF2_CC_ARG(A0, 0); \
            m_hasReturnValue = true; \
            m_returnValue = target(argument); \
        } \
    } \
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(A0, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    RET m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_PROPERTY_READONLY(fnName, T, activeExpr, getExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 2, 0, 0, #T, true) \
    BF2_CC_TAIL(0, listTag) \
    virtual bool isObjectActive() const { return (activeExpr); } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount != 0) return; \
        m_hasReturnValue = true; \
        m_returnValue = (getExpr); \
    } \
    virtual void setArgFromString(int, const std::string&) {} \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    T m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_PROPERTY_RANGE_INFO(fnName, T, objExpr, setFn, getFn, minExpr, maxExpr, deltaExpr, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true) \
            m_argTypes[0] = #T; \
    BF2_CC_TAIL(1, listTag) \
    virtual bool isObjectActive() const { return (objExpr) != 0; } \
    virtual void executeObjectMethod() \
    { \
        if (m_argCount == 0) \
        { \
            m_hasReturnValue = true; \
            m_returnValue = (objExpr)->getFn(); \
        } \
        else if (m_argCount == 1) \
        { \
            const T argument = BF2_CC_ARG(T, 0); \
            m_hasReturnValue = false; \
            (objExpr)->setFn(argument); \
        } \
    } \
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(T, 1) } \
    BF2_CC_RETURN_AS_STRING \
    virtual bool objectHasRange() const { return true; } \
    virtual std::pair<const void*, const void*> getObjectRange() const \
    { \
        m_rangeMin = (minExpr); m_rangeMax = (maxExpr); \
        return std::pair<const void*, const void*>(&m_rangeMin, &m_rangeMax); \
    } \
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const \
    { \
        m_rangeMin = (minExpr); m_rangeMax = (maxExpr); \
        std::ostringstream lo, hi; lo << m_rangeMin; hi << m_rangeMax; \
        return std::make_pair(lo.str(), hi.str()); \
    } \
    virtual std::string getObjectDeltaAsString() const \
    { std::ostringstream text; text << (deltaExpr); return text.str(); } \
    virtual void checkObjectRange(bool) {} \
private: \
    T m_returnValue; \
    mutable T m_rangeMin, m_rangeMax; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
 
#define BF2_CONSOLE_PROPERTY(fnName, T, objExpr, setFn, getFn, listTag)                            \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (objExpr) != 0; }                                 \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                               \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            (objExpr)->setFn(argument0);                                                          \
        }                                                                                          \
        else if (m_argCount == 0)                                                          \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (objExpr)->getFn();                                                    \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_PROPERTY_FN(fnName, T, activeExpr, getExpr, setCall, listTag)                  \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                               \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
        else if (m_argCount == 0)                                                          \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (getExpr);                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_PROPERTY_FN_VALUE(fnName, T, activeExpr, getExpr, setCall, listTag)           \
namespace {                                                                                     \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                     \
{                                                                                               \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                      \
            m_argTypes[0] = #T;                                                                 \
    BF2_CC_TAIL(1, listTag)                                                                     \
    virtual bool isObjectActive() const { return (activeExpr); }                                \
    virtual void executeObjectMethod()                                                          \
    {                                                                                           \
        if (m_argCount == 1)                                                                    \
        {                                                                                       \
            const T argument = BF2_CC_ARG(T, 0);                                                \
            m_hasReturnValue = false;                                                           \
            setCall(argument);                                                                  \
        }                                                                                       \
        else if (m_argCount == 0)                                                               \
        {                                                                                       \
            m_hasReturnValue = true;                                                            \
            m_returnValue = (getExpr);                                                          \
        }                                                                                       \
    }                                                                                           \
    virtual void setArgFromString(int index, const std::string& value)                          \
    { BF2_CC_CONVERT(T, 1) }                                                                    \
    BF2_CC_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                         \
private:                                                                                        \
    T m_returnValue;                                                                            \
};                                                                                              \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                             \
}

 
 
#define BF2_CONSOLE_PROPERTY_FN_NAMED(fnNameLiteral, T, activeExpr, getExpr, setCall, listTag)     \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD_NAMED(fnNameLiteral, 1, 0, 1, #T, true)                                            \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
        else if (m_argCount == 0)                                                                  \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (getExpr);                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                       \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_PROPERTY_FN_RANGED(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, listTag) \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
        else if (m_argCount == 0)                                                                  \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (getExpr);                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                       \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_RANGED_HOOKS(T, minValue, maxValue)                                                     \
private:                                                                                           \
    T m_returnValue;                                                                               \
    mutable int m_rangeMin;                                                                        \
    mutable int m_rangeMax;                                                                        \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CC_FLOAT_RANGED_HOOKS(T, minValue, maxValue)                                                 \
    virtual bool objectHasRange() const { return true; }                                           \
    virtual std::pair<const void*, const void*> getObjectRange() const                             \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        return std::pair<const void*, const void*>(&m_rangeMin, &m_rangeMax);                      \
    }                                                                                              \
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const                     \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        std::ostringstream minText;                                                                \
        std::ostringstream maxText;                                                                \
        minText << m_rangeMin;                                                                     \
        maxText << m_rangeMax;                                                                     \
        return std::pair<std::string, std::string>(minText.str(), maxText.str());                  \
    }                                                                                              \
    virtual void checkObjectRange(bool clamp)                                                     \
    {                                                                                              \
        if (m_argCount < 1)                                                                        \
            return;                                                                                \
        T& value = BF2_CC_ARG(T, 0);                                                               \
        const float numeric = value;                                               \
        if (clamp && numeric < (minValue))                                                         \
            value = static_cast<T>(minValue);                                                      \
        else if (clamp && numeric > (maxValue))                                                    \
            value = static_cast<T>(maxValue);                                                      \
    }

#define BF2_CONSOLE_PROPERTY_FN_RANGED_FLOAT(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, listTag) \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
        else if (m_argCount == 0)                                                                  \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (getExpr);                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                       \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_FLOAT_RANGED_HOOKS(T, minValue, maxValue)                                                     \
private:                                                                                           \
    T m_returnValue;                                                                               \
    mutable float m_rangeMin;                                                                        \
    mutable float m_rangeMax;                                                                        \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_PROPERTY_RANGED(fnName, T, objExpr, setFn, getFn, minValue, maxValue, listTag) \
    BF2_CONSOLE_PROPERTY_FN_RANGED(fnName, T, (objExpr) != 0, (objExpr)->getFn(), (objExpr)->setFn, minValue, maxValue, listTag)

#define BF2_CONSOLE_FIELD_RANGED(fnName, T, objExpr, member, minValue, maxValue, listTag) \
    BF2_CONSOLE_PROPERTY_FN_RANGED(fnName, T, (objExpr) != 0, (objExpr)->member, (objExpr)->member =, minValue, maxValue, listTag)

 
 
#define BF2_CC_RANGED_HOOKS_IMPL_T(T, minValue, maxValue, deltaValue, preserveUnordered)             \
    virtual bool objectHasRange() const { return true; }                                           \
    virtual std::pair<const void*, const void*> getObjectRange() const                             \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        return std::pair<const void*, const void*>(&m_rangeMin, &m_rangeMax);                      \
    }                                                                                              \
    virtual std::string getObjectDeltaAsString() const                                            \
    {                                                                                              \
        std::ostringstream text;                                                                  \
        text << static_cast<T>(deltaValue);                                                       \
        return text.str();                                                                        \
    }                                                                                              \
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const                     \
    {                                                                                              \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        std::ostringstream minText;                                                                \
        std::ostringstream maxText;                                                                \
        minText << m_rangeMin;                                                                     \
        maxText << m_rangeMax;                                                                     \
        return std::pair<std::string, std::string>(minText.str(), maxText.str());                  \
    }                                                                                              \
    virtual void checkObjectRange(bool clamp)                                                     \
    {                                                                                              \
        if (m_argCount < 1)                                                                        \
            return;                                                                                \
        m_rangeMin = (minValue);                                                                   \
        m_rangeMax = (maxValue);                                                                   \
        T& value = BF2_CC_ARG(T, 0);                                                               \
        if (value >= m_rangeMin)                                                                   \
        {                                                                                          \
            if (value > m_rangeMax && clamp)                                                       \
                value = m_rangeMax;                                                                \
        }                                                                                          \
        else if (clamp && (!(preserveUnordered) || value < m_rangeMin))                             \
            value = m_rangeMin;                                                                    \
    }

#define BF2_CC_RANGED_HOOKS_T(T, minValue, maxValue, deltaValue) \
    BF2_CC_RANGED_HOOKS_IMPL_T(T, minValue, maxValue, deltaValue, false)

 
#define BF2_CC_RANGED_HOOKS_ORDERED_T(T, minValue, maxValue, deltaValue) \
    BF2_CC_RANGED_HOOKS_IMPL_T(T, minValue, maxValue, deltaValue, true)

#define BF2_CONSOLE_PROPERTY_FN_RANGED_T(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, deltaValue, listTag) \
    BF2_CC_PROPERTY_FN_RANGED_IMPL_T(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, deltaValue, listTag, BF2_CC_RANGED_HOOKS_T)

#define BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, deltaValue, listTag) \
    BF2_CC_PROPERTY_FN_RANGED_IMPL_T(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, deltaValue, listTag, BF2_CC_RANGED_HOOKS_ORDERED_T)

#define BF2_CC_PROPERTY_FN_RANGED_IMPL_T(fnName, T, activeExpr, getExpr, setCall, minValue, maxValue, deltaValue, listTag, rangeHooks) \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
        else if (m_argCount == 0)                                                                  \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (getExpr);                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                       \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    rangeHooks(T, minValue, maxValue, deltaValue)                                                  \
private:                                                                                           \
    T m_returnValue;                                                                               \
    mutable T m_rangeMin;                                                                          \
    mutable T m_rangeMax;                                                                          \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_PROPERTY_SETONLY(fnName, T, activeExpr, setCall, listTag)                      \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                    \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_PROPERTY_SETONLY_REQUIRED(fnName, T, activeExpr, setCall, listTag)             \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 3, 1, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                                                       \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            setCall(argument0);                                                                   \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
#define BF2_CONSOLE_PROPERTY_SETONLY_REQUIRED_VALUE(fnName, T, activeExpr, setCall, listTag) \
namespace { \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl \
{ \
    BF2_CC_HEAD(fnName, 3, 1, 1, #T, true) \
        m_argTypes[0] = #T; \
    BF2_CC_TAIL(1, listTag) \
    bool isObjectActive() const { return (activeExpr); } \
    void executeObjectMethod() \
    { \
        if (m_argCount != 1) return; \
        const T argument = BF2_CC_ARG(T, 0); \
        m_hasReturnValue = false; \
        setCall(argument); \
    } \
    void setArgFromString(int index, const std::string& value) \
    { BF2_CC_CONVERT(T, 1) } \
    BF2_CC_RETURN_AS_STRING \
    BF2_CC_COMMON_HOOKS \
private: \
    T m_returnValue; \
}; \
static BF2_CC_NAME BF2_CC_INSTANCE; \
}

 
#define BF2_CONSOLE_FIELD(fnName, T, objExpr, member, listTag)                                     \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 1, 0, 1, #T, true)                                                         \
            m_argTypes[0] = #T;                                                                    \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (objExpr) != 0; }                                 \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                                     \
        {                                                                                          \
            const T argument0 = BF2_CC_ARG(T, 0);                                                 \
            m_hasReturnValue = false;                                                              \
            (objExpr)->member = argument0;                                                        \
        }                                                                                          \
        else if (m_argCount == 0)                                 \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            m_returnValue = (objExpr)->member;                                                     \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(T, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
 
#define BF2_CONSOLE_GETSET_1(fnName, A0, activeExpr, getExpr, setCall, listTag)                    \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 0, 1, "std::string", true)                                              \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 1)                              \
        {                                                                                          \
            const A0 argument = BF2_CC_ARG(A0, 0);                                            \
            m_hasReturnValue = true;                                                               \
            m_returnValue = setCall(argument);                                            \
        }                                                                                          \
        else if (m_argCount == 0)                             \
        {                                                                                          \
            m_hasReturnValue = true;                                                               \
            std::ostringstream out;                                                                \
            out << (getExpr);                                                                      \
            m_returnValue = out.str();                                                             \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    std::string m_returnValue;                                                                     \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

}  
}  


 
#define BF2_CONSOLE_METHOD_3_RET_ACTIVE(fnName, target, RET, activeExpr, A0, A1, A2, listTag)      \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 3, 3, #RET, false)                                                       \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
    BF2_CC_TAIL(3, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 3) return;                                                               \
        const A0 argument0 = BF2_CC_ARG(A0, 0);                                                   \
        const A1 argument1 = BF2_CC_ARG(A1, 1);                                                   \
        const A2 argument2 = BF2_CC_ARG(A2, 2);                                                   \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = target(argument0, argument1, argument2);           \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
    }                                                                                              \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    RET m_returnValue;                                                                             \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

 
 
#define BF2_CONSOLE_METHOD_4_5_ACTIVE(fnName, target, activeExpr, A0, A1, A2, A3, A4, A4DEFAULT, listTag)\
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 4, 5, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
            m_argTypes[3] = #A3;                                                                   \
            m_argTypes[4] = #A4;                                                                   \
    BF2_CC_TAIL(5, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 4)                               \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            const A2 argument2 = BF2_CC_ARG(A2, 2);                                               \
            const A3 argument3 = BF2_CC_ARG(A3, 3);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2, argument3,                                    \
                   (A4DEFAULT));                                                                   \
        }                                                                                          \
        else if (m_argCount == 5)                                \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            const A2 argument2 = BF2_CC_ARG(A2, 2);                                               \
            const A3 argument3 = BF2_CC_ARG(A3, 3);                                               \
            const A4 argument4 = BF2_CC_ARG(A4, 4);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2, argument3,                                    \
                   argument4);                                                                    \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
        BF2_CC_CONVERT(A3, 4)                                                                      \
        BF2_CC_CONVERT(A4, 5)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#define BF2_CONSOLE_METHOD_5_6_ACTIVE(fnName, target, activeExpr, A0, A1, A2, A3, A4, A5, A5DEFAULT, listTag)\
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 5, 6, "void", false)                                                     \
            m_argTypes[0] = #A0;                                                                   \
            m_argTypes[1] = #A1;                                                                   \
            m_argTypes[2] = #A2;                                                                   \
            m_argTypes[3] = #A3;                                                                   \
            m_argTypes[4] = #A4;                                                                   \
            m_argTypes[5] = #A5;                                                                   \
    BF2_CC_TAIL(6, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 5)                               \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            const A2 argument2 = BF2_CC_ARG(A2, 2);                                               \
            const A3 argument3 = BF2_CC_ARG(A3, 3);                                               \
            const A4 argument4 = BF2_CC_ARG(A4, 4);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2, argument3,                                    \
                   argument4, (A5DEFAULT));                                                       \
        }                                                                                          \
        else if (m_argCount == 6)                                \
        {                                                                                          \
            const A0 argument0 = BF2_CC_ARG(A0, 0);                                               \
            const A1 argument1 = BF2_CC_ARG(A1, 1);                                               \
            const A2 argument2 = BF2_CC_ARG(A2, 2);                                               \
            const A3 argument3 = BF2_CC_ARG(A3, 3);                                               \
            const A4 argument4 = BF2_CC_ARG(A4, 4);                                               \
            const A5 argument5 = BF2_CC_ARG(A5, 5);                                               \
            m_hasReturnValue = false;                                                              \
            target(argument0, argument1, argument2, argument3,                                    \
                   argument4, argument5);                                                         \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
        BF2_CC_CONVERT(A1, 2)                                                                      \
        BF2_CC_CONVERT(A2, 3)                                                                      \
        BF2_CC_CONVERT(A3, 4)                                                                      \
        BF2_CC_CONVERT(A4, 5)                                                                      \
        BF2_CC_CONVERT(A5, 6)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

#endif  
