/* RECON: partial */ #line 1 "Core/Debug.h"
 
 
 
 

#ifndef CORE_DEBUG_H      
#define CORE_DEBUG_H

#include <sstream>
#include <string>

namespace dice {
namespace hfe {

 
 
 

#ifndef ENUMDEF_DebugType
#define ENUMDEF_DebugType
enum DebugType
{
    DebugTypeDebug    = 0,    
    DebugTypeInfo     = 1,    
    DebugTypeWarning  = 2,    
    DebugTypeAssert   = 3,    
                              
    DebugTypeAssert2  = 4,    
    DebugTypeDxAssert = 5,    
    DebugTypeError    = 6,    
    DebugTypeError2   = 7,    
    DebugTypeLog      = 8,    
    DebugTypeCount    = 9,    
                              
    DEBUGTYPE_1 = DebugTypeInfo,      
    DEBUGTYPE_6 = DebugTypeError,     
    DEBUGTYPE_7 = DebugTypeError2,    
    DEBUGTYPE_8 = DebugTypeLog        
};
#endif


 
 
typedef void (*DebugCallback)(DebugType type, const std::string& module,
                              const std::string& file, int line, const std::string& func,
                              const std::string& text, const std::string& fullFileName,
                              void* data);    

class Debug
{
public:
     
     
    Debug(DebugType type, const std::string& file, int line, const std::string& func = "");

     
     
     
     
     
    ~Debug();

     
    std::ostream& getStream() /* RECON: unverified */ { return m_stream; }

    std::ostream& operator<<(const char* s) /* RECON: unverified */ { return m_stream << s; }

    template <typename T>
    std::ostream& operator<<(const T& v) /* RECON: unverified */ { return m_stream << v; }

private:
     
     
    DebugType          m_type;     
    std::string        m_file;     
    std::string        m_func;     
    int                m_line;     
    std::ostringstream m_stream;   
};

 

void setDebugCallback(DebugType type, DebugCallback callback, void* data);

 
 
 
 
 
void internal_debugCallback(DebugType type, const std::string& module,
                            const std::string& file, int line, const std::string& func,
                            const std::string& text, const std::string& fullFileName,
                            void* data);

 
 
void turnOnAllDebug(int type);
void turnOffAllDebug(int type);
void turnOnDebug(int type, const std::string& module);
void turnOffDebug(int type, const std::string& module);

 

template <typename K, typename V, typename HashFunc> class Hash;    
struct StringHashFunc;                                              

extern bool*          debugOn;                 
extern DebugCallback* bfGlobal_callback;       
extern void**         bfGlobal_callbackData;   
extern Hash<std::string, std::string, StringHashFunc>* debugModules;
                                               

}  
}  


namespace dice {
namespace hfe {
// Release assertions are type checked but never evaluated.
static const bool assertionsEnabled = false;
}
}

#define BF_ASSERT(condition) \
    do { \
        if (::dice::hfe::assertionsEnabled && !(condition)) \
            ::dice::hfe::Debug(::dice::hfe::DebugTypeAssert, __FILE__, __LINE__, #condition); \
    } while (false)

#endif  
