/* RECON: partial */ #line 1 "GeomMisc/Debug.h"
 
 
#ifndef GEOMMISC_DEBUG_H
#define GEOMMISC_DEBUG_H

#include "../Core/Debug.h"

namespace renddx9abi {

 
 
class Debug
{
public:
    Debug(dice::hfe::DebugType type, const std::string& file, int line,
          const std::string& expression);
    ~Debug();

    template <typename T> Debug& operator<<(const T& value)
    /* RECON: unverified */ {
        m_stream << value;
        return *this;
    }

private:
    dice::hfe::DebugType m_type;  
    std::string m_file;          
    std::string m_expression;    
    int m_line;                 
    std::ostringstream m_stream;  
};

}  
#endif
