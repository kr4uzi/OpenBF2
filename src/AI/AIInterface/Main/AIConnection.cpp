/* RECON: partial 33:4143 */ #line 1 "AI/AIInterface/Main/AIConnection.cpp"
 

#include "AIConnection.h"
#include "../AIInstance.h"                          
#include "../../../Core/PluginDll.h"

#include <cstdlib>                                   

#include "../../../Core/ClassManager.h"              
#include "../../../Core/Ids.h"                       

namespace dice {
namespace hfe {

 
 
 
extern ClassManager* classManager;

namespace ai {

 
struct AIConnectionData
{
    AIConnectionData() : m_lib(0), m_ai(0) /* RECON: unverified */ {}

    void* m_lib;       
    void* m_ai;        
};

 
AIConnection::AIConnection()
    : m_refCount(1)
    , m_data(new AIConnectionData)
/* RECON: different 33:17708 33:22419 */ {
    m_data->m_lib = 0;
}

 
AIConnection::~AIConnection()
/* RECON: different 33:32306 33:37011 33:48402 */ {
    clear();                                     
    delete m_data;
}

 
void AIConnection::addRef()
{
    ++m_refCount;
}

int AIConnection::getRef()
{
    return m_refCount;
}

 
int AIConnection::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;
    if (refs == 0)
        delete this;                             
    return refs;
}

 
 
 
void* AIConnection::queryInterface(unsigned int iid) const
{
    if (iid == ::dice::hfe::IID_IBase)
        return const_cast<AIConnection*>(this);
    if (iid == IID_IAIConnection)
        return const_cast<AIConnection*>(this);
    return 0;
}

 
 
bool AIConnection::init(std::string& libraryName)
/* RECON: different 33:42550 */ {
    m_data->m_lib = LoadLibraryBf(libraryName.c_str());

    if (m_data->m_lib)
    {
         
         
         
        m_data->m_ai = classManager->getSimpleSingleton(std::string("AI"));
    }
    else if (libraryName.compare("") != 0)
    {
        abort();                                 
    }

    return m_data->m_lib != 0 && m_data->m_ai != 0;
}

 
 
 
 
 
 
bool AIConnection::clear()
/* RECON: different 33:19525 */ {
    if (m_data->m_ai)
        static_cast<IAIInstance*>(m_data->m_ai)->clear();
    m_data->m_ai = 0;

    if (m_data->m_lib)
         
        FreeLibraryBf(m_data->m_lib, "AI");
    m_data->m_lib = 0;

    return true;
}

 
void* AIConnection::getAI()
{
    return m_data->m_ai;
}

 
 
 
 
IAIConnection::~IAIConnection()
/* RECON: different 33:38568 33:42724 33:48004 */ {
}

 
 
#if defined(_WIN64) || defined(__LP64__)
 
 


#else
typedef char AIConnection_is_twelve_bytes[(sizeof(AIConnection) == 12) ? 1 : -1];
#endif

}  
}  
}  
