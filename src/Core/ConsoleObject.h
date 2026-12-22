#line 1 "Core/ConsoleObject.h"
 
 

#ifndef CORE_CONSOLEOBJECT_H      
#define CORE_CONSOLEOBJECT_H

#include <string>
#include <utility>

namespace dice {
namespace hfe {

class ConsoleObject
{
public:
    virtual ~ConsoleObject();                                  

     
     
     
    virtual void*         getObject() const = 0;               
    virtual const char*   getObjectName() const = 0;           
    virtual const char*   getFunctionName() const = 0;         

     
     
     
     
     
    virtual int           getType() const = 0;                 
    virtual int           getAccess() const = 0;               
    virtual unsigned char getCategory() const = 0;             

     
    virtual const char*   getReturnType() const = 0;           
    virtual const char*   getArgType(int index) const = 0;     

    virtual int           getMinNoArgs() const = 0;            
    virtual int           getMaxNoArgs() const = 0;            

     
     
     
     
    virtual bool          isActive() const = 0;                

    virtual bool          hasRange() const = 0;                

     
     
    virtual std::pair<const void*, const void*> getRange() const = 0;          
    virtual std::pair<std::string, std::string> getRangeAsString() const = 0;  
    virtual std::string   getDeltaAsString() const = 0;        
    virtual bool          hasReturnValue() const = 0;          
    virtual bool          isDynamic() const = 0;               
    virtual bool          isSetGet() const = 0;                
    virtual bool          hasBundledType() const = 0;          
    virtual std::string   getTypeDescription() const = 0;      

     
     
     
    virtual std::string   execute(std::string* args, int argCount) = 0;    
};

}  
}  

#endif  
