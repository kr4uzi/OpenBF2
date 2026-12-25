/* RECON: partial 33:3900 */ #line 1 "Core/LoadStat.cpp"
 
 

#include "LoadStat.h"
#include "System.h"      
#include "SystemInfo.h"  
#include <cstring>      
#include <sstream>

namespace dice {
namespace hfe {

LoadStat* loadStat = new LoadStat();

float internalDummyCount = 0;

LoadStat::LoadStat()
    : m_loadCallback(0)          
    , m_atIncCallback(0)         
    , m_unknown08(false)         
    , m_unknown09(false)         
    , m_inCallback(false)        
    , m_unknown1C(-1.0f)         
    , m_unknown34(false)         
/* RECON: different 33:33180 33:54464 */ {
     

    resetLoadStats();
}

 
void LoadStat::resetLoadStats()
/* RECON: different 33:51940 */ {
    m_string10.clear();           
    m_string0C.clear();           

    m_unknown0B     = false;      
    m_unknown14     = 0;
    m_unknown24     = 0;
    m_loadCounter   = 0;          
    m_unknown28     = 0;
    m_existsCounter = 0;          

    internalDummyCount = 0;
    m_unknown18     = 0;
    m_unknown30     = 0;
    m_unknown38     = 0;
    m_unknown3C     = 0;

}

 
void LoadStat::incLoadCounter(int n)
{
    m_loadCounter += n;

     
     
    if (m_loadCallback)
        executeLoadCallback();
}

 
 
void LoadStat::registerAtIncLoadCallback(void (*callback)())
{
    m_atIncCallback = callback;
}

 
 
namespace {

 
 
double nextCallTime = 0.0;

 
double secondsBetweenUpdate = 0.5;

}  

void LoadStat::setSecondsBetweenCallbacks(double seconds)
/* RECON: different 33:19124 */ {
    secondsBetweenUpdate = seconds;
}

 
double LoadStat::getSecondsBetweenCallbacks() const
/* RECON: different 33:37930 */ {
    return secondsBetweenUpdate;
}

 
void LoadStat::executeLoadCallback()
/* RECON: different 33:45831 */ {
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

     
    if (g_system->getWallClockTime() < nextCallTime)
        return;

    m_inCallback = true;
    nextCallTime = g_system->getWallClockTime() + secondsBetweenUpdate;
    m_loadCallback();
    m_inCallback = false;
}

 
void LoadStat::registerLoadCallback(void (*fn)())
/* RECON: unverified 33:46716 */ {
    if (!m_loadCallback)
        m_unknown1C = static_cast<float>(g_system->getWallClockTime());
    m_loadCallback = fn;
}

static int stub_8(int*) /* RECON: stub 33:42692 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_8(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_8(a); } return x+y+z; }  
std::string LoadStat::report()
{
    std::ostringstream out;
    out << "LoadStat report" << std::endl;
    out << "NumberOfNonLinearJumps:" << m_unknown30;
    return out.str();
}


 

 
 
void LoadStat::setCurrentFile(const std::string& file)
/* RECON: different 33:47982 */ {
#if !DEDICATED
     
     
     
     
     
     
    (void) file;
    m_string0C = m_string10;
#else
     
    m_string0C = file;
#endif
}



 
 
 
void LoadStat::setNextLoadPart(NextLoadPart* part)
/* RECON: different 33:21327 */ {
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
/* RECON: unverified 33:42692 */ {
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
