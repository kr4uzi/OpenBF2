#line 1 "IO/Console/ObjectWrapper.h"
 
#ifndef IO_CONSOLE_OBJECTWRAPPER_H
#define IO_CONSOLE_OBJECTWRAPPER_H
#include "Object.h"
#include "../../Core/ConsoleObject.h"
namespace dice { namespace hfe { namespace console {
 
 
class ObjectWrapper : public Object
{
public:
    explicit ObjectWrapper(ConsoleObject*);
    ~ObjectWrapper() ;
    int executeBinary(unsigned char*, int, std::string*, void*) const ;
    int compile(std::string*, int, unsigned char*) const ;
    int getMaxNumArgs() const ;
    int getMinNumArgs() const ;
    unsigned int getFlags() const ;
    const char* getArgTypeName(int) const ;
private:
    ConsoleObject* m_binding;  
};
} } }
#endif
