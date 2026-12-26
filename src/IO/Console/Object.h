/* RECON: partial */ #line 1 "IO/Console/Object.h"
 
#ifndef IO_CONSOLE_OBJECT_H
#define IO_CONSOLE_OBJECT_H
#include <string>
namespace dice { namespace hfe { namespace console {

 
 
class Object
{
public:
    Object() /* RECON: unverified */ {}
    Object(const char* name, const char* type) : m_name(name), m_type(type) /* RECON: unverified */ {}
    virtual ~Object();
    virtual int executeBinary(unsigned char*, int, std::string*, void*) const;
    virtual int compile(std::string*, int, unsigned char*) const;
    virtual std::string execute(std::string*, int, void*) const;
    virtual int getMaxNumArgs() const = 0;
    virtual int getMinNumArgs() const = 0;
    virtual unsigned int getFlags() const = 0;
    virtual const char* getArgTypeName(int) const = 0;
    virtual void* applyConverter(void*) const;
    virtual void* getReturnObjectPtr(void*) const;
    virtual const char* getReturnObjectName() const;

     
    const char* m_name;  
    const char* m_type;  
    unsigned int m_id;  
};
} } }
#endif
