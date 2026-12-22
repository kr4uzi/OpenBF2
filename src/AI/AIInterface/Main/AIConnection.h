#line 1 "AI/AIInterface/Main/AIConnection.h"
 
 
 
 

#ifndef AI_AIINTERFACE_MAIN_AICONNECTION_H      
#define AI_AIINTERFACE_MAIN_AICONNECTION_H

#include <string>

#include "../../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace ai {

 
class IAIConnection : public IBase
{
public:
    virtual ~IAIConnection();                           

     
    virtual bool  init(std::string& libraryName) = 0;   
    virtual bool  clear()                        = 0;   
     
     
     
    virtual void* getAI()                        = 0;   
};

 
 
 
struct AIConnectionData;

 
class AIConnection : public IAIConnection
{
public:
    AIConnection();
    virtual ~AIConnection();

    virtual void  addRef();                                       
    virtual int   getRef();                                       
    virtual int   release();                                      
    virtual void* queryInterface(unsigned int iid) const;         

    virtual bool  init(std::string& libraryName);                 
    virtual bool  clear();                                        
    virtual void* getAI();                                        

private:
    volatile int                m_refCount;                                
    AIConnectionData*  m_data;                                    
};

}  
}  
}  

#endif  
