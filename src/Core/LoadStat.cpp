#line 1 "Core/LoadStat.cpp"
 
 

#include "LoadStat.h"
#include "System.h"      
#include "SystemInfo.h"  
#include <cstring>      
#include <sstream>

namespace dice {
namespace hfe {

 
 
LoadStat::LoadStat()
    : m_loadCallback(0)          
    , m_atIncCallback(0)         
    , m_unknown08(false)         
    , m_unknown09(false)         
    , m_inCallback(false)        
    , m_unknown1C(-1.0f)         
    , m_unknown34(false)         
{
     

    resetLoadStats();
}

 
void LoadStat::resetLoadStats()
{
    m_string10.clear();           
    m_string0C.clear();           

    m_unknown0B     = false;      
    m_unknown14     = 0;
    m_unknown24     = 0;
    m_loadCounter   = 0;          
    m_unknown28     = 0;
    m_existsCounter = 0;          

     
     

    m_unknown18     = 0;
    m_unknown30     = 0;
    m_unknown38     = 0;
    m_unknown3C     = 0;

}

 
void LoadStat::registerAtIncLoadCallback(void (*callback)())
{
    m_atIncCallback = callback;
}

 
 
void LoadStat::incLoadCounter(int n)
{
    m_loadCounter += n;

     
     
    if (m_loadCallback)
        executeLoadCallback();
}

 
 
namespace {

 
 
double s_nextCallbackTime = 0.0;

 
double secondsBetweenUpdate = 0.5;

}  

void LoadStat::executeLoadCallback()
{
    if (m_inCallback)                        
        return;

    if (!g_system)
        return;

    if (!m_loadCallback)                     
        return;

    if (m_unknown08)                         
        return;

     
    if (m_atIncCallback)
        m_atIncCallback();

     
    if (s_nextCallbackTime <= g_system->getWallClockTime())
    {
        m_inCallback = true;
        s_nextCallbackTime = g_system->getWallClockTime() + secondsBetweenUpdate;
        m_loadCallback();
        m_inCallback = false;
    }
}

 
void LoadStat::setSecondsBetweenCallbacks(double seconds)
{
    secondsBetweenUpdate = seconds;
}

 
double LoadStat::getSecondsBetweenCallbacks() const
{
    return secondsBetweenUpdate;
}

 
std::string LoadStat::report()
{
    std::ostringstream out;
    out << "LoadStat report" << std::endl;
    out << "NumberOfNonLinearJumps:" << m_unknown30;
    return out.str();
}

 
void LoadStat::registerLoadCallback(void (*fn)())
{
    if (!m_loadCallback)
        m_unknown1C = static_cast<float>(g_system->getWallClockTime());
    m_loadCallback = fn;
}


 

 
 
void LoadStat::setCurrentFile(const std::string& file)
{
#if !DEDICATED
     
     
     
     
     
     
    (void) file;
    m_string0C = m_string10;
#else
     
    m_string0C = file;
#endif
}


 
LoadStat* loadStat = new LoadStat();       

 
 
 
void LoadStat::setNextLoadPart(NextLoadPart* part)
{
    systemInfo()->getMemoryUsage();           

    if (!part || !part->steps)
        return;

    m_loadCounter = 0;                        
    m_unknown24   = part->steps;              

    m_unknown38   = m_unknown3C;              
    m_unknown3C   = m_unknown3C + 0.15000001f * part->weight;    

    if (part->name)
    {
        m_string10.assign(part->name, strlen(part->name));       
        m_string0C.assign(m_string10);                           
    }
    else
    {
        m_string0C.clear();
        m_string10.clear();
    }

    if (m_unknown3C > 1.0f)
        m_unknown3C = 1.0f;
}


 
 
void LoadStat::unregisterLoadCallback()
{
    m_unknown0B = true;                       
    executeLoadCallback();                    

    g_system->sleep(100);                     

    m_loadCallback = 0;                       
    if (m_unknown1C > 0.0f)
        m_unknown1C = -1.0f;                  

    resetLoadStats();
}

}  
}  
