#line 1 "Core/ConsoleObjectBase.h"
 
 
 
 

#ifndef CORE_CONSOLEOBJECTBASE_H      
#define CORE_CONSOLEOBJECTBASE_H

#include <string>

#include "ConsoleObject.h"

namespace dice {
namespace hfe {

 
 
void registerConsoleReadAvailability(const ConsoleObject* binding,
                                     bool (*available)(const ConsoleObject*));

class ConsoleObjectBaseImpl : public ConsoleObject
{
public:
    virtual ~ConsoleObjectBaseImpl();                         

     
     
    virtual void*         getObject() const;                  
     
    virtual const char*   getObjectName() const;              
    virtual const char*   getFunctionName() const;            

     
     
     
     
    virtual int           getType() const;                    

    virtual int           getAccess() const;                  
    virtual unsigned char getCategory() const;                

     
    virtual const char*   getReturnType() const;              
     
    virtual const char*   getArgType(int index) const;        

    virtual int           getMinNoArgs() const;               
    virtual int           getMaxNoArgs() const;               

     
     
     
     
     
     
    virtual bool          isActive() const;                   
    virtual bool          hasRange() const;                   
     
    virtual std::pair<const void*, const void*> getRange() const;  
     
    virtual std::pair<std::string, std::string> getRangeAsString() const;   
     
    virtual std::string   getDeltaAsString() const;           

    virtual bool          hasReturnValue() const;             
 
    virtual bool          isDynamic() const;                  

     
    virtual bool          isSetGet() const;                   

 
    virtual bool          hasBundledType() const;             
     
    virtual std::string   getTypeDescription() const;         

     
     
    virtual std::string   execute(std::string* args, int argCount);    
     
    virtual bool        isObjectActive() const;                
    virtual void        executeObjectMethod();                 
    virtual std::string getReturnValueAsString() const;        
    virtual void        setArgFromString(int index,
                                         const std::string&);  
    virtual bool        objectHasRange() const;                
    virtual std::pair<const void*, const void*> getObjectRange() const;  
     
    virtual std::string getObjectDeltaAsString() const;        
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const;  
    virtual void        checkObjectRange(bool);                
    virtual bool        objectHasBundledType() const;          
     
    virtual std::string getObjectTypeDescription() const;      

protected:
     
       
      int           m_type;             
      const char*   m_objectName;
      const char*   m_functionName;
      int           m_access;           
      unsigned char m_category;
      int           m_minNoArgs;
      int           m_maxNoArgs;

     
     
      int           m_argCount;         
      std::string*  m_args[10];         

     
      const char*   m_returnType;       
      const char*   m_argTypes[10];     

     
     
     
     
      int           m_argNeedsConversion[10];
      bool          m_hasReturnValue;
      bool          m_isDynamic;
     
     
};

 
 
class SetConsoleClassDefaults
{
public:
    SetConsoleClassDefaults(const char* objectName, unsigned int access, unsigned char category);
};

}  
}  

#endif  
