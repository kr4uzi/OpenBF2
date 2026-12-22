/* RECON: partial */ #line 1 "IO/Console/Wrapper.h"
 
#ifndef IO_CONSOLE_WRAPPER_H
#define IO_CONSOLE_WRAPPER_H
#include "../../Core/ConsoleObject.h"
#include "Object.h"
namespace dice { namespace hfe { namespace console {
 
 
class Wrapper : public ConsoleObject
{
public:
    explicit Wrapper(Object* object) : m_object(object) /* RECON: unverified */ {}
    ~Wrapper() ;
    void* getObject() const ;
    const char* getObjectName() const ;
    const char* getFunctionName() const ;
    int getType() const ;
    int getAccess() const ;
    unsigned char getCategory() const ;
    const char* getReturnType() const ;
    const char* getArgType(int) const ;
    int getMinNoArgs() const ;
    int getMaxNoArgs() const ;
    bool isActive() const ;
    bool hasRange() const ;
    std::pair<const void*, const void*> getRange() const ;
    std::pair<std::string, std::string> getRangeAsString() const ;
    std::string getDeltaAsString() const ;
    bool hasReturnValue() const ;
    bool isDynamic() const ;
    bool isSetGet() const ;
    bool hasBundledType() const ;
    std::string getTypeDescription() const ;
    std::string execute(std::string*, int) ;
    void* getActiveObject() const;
private:
    Object* m_object;  
};
} } }
#endif
