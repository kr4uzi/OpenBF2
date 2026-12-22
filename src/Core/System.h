/* RECON: partial */ #line 1 "Core/System.h"
 
 
 

#ifndef CORE_SYSTEM_H                
#define CORE_SYSTEM_H

#if DEDICATED && !defined(_MSC_VER)
#include "../Platform/X87Compat.h"
#endif

#if defined(_WIN32)
#include <string>
struct _EXCEPTION_POINTERS;
#endif

namespace dice {
namespace hfe {

#if defined(_WIN32)
 
 
const wchar_t* crashDumpTargetName(const wchar_t* baseFileName);
void writeCrashDump(_EXCEPTION_POINTERS* exception, const wchar_t* fileName);
 
 
void addCrashDumpAssertInfo(const std::string& entry);
#endif

 
namespace WorldPref
{
    void setWorldMapSizeX(float size);
    void setWorldMapSizeZ(float size);
    float getWorldMapSizeX();
    float getWorldMapSizeZ();
    int getWorldMapIntSizeX();
    int getWorldMapIntSizeZ();
    double getFrameTime();
     
    void advanceTime(double time);
    double getWorldTime();                           

     
    void incTickCount(unsigned int count);

     
     
     
     
    int getTickCount();                              

     
    extern unsigned int mTickCount;                  

     
    double getTickTime();                            
    extern double mTickTime;                         

     
    void resetWorldTime(double time);                
    void resetTickCount(unsigned int count);         

     
    void advanceTickCount(unsigned int delta);
}

class System
{
public:
    System();                                        
                                                     
    virtual void  addRef();                          
    virtual int   getRef();                          
    virtual int   release();                         
    virtual void* queryInterface(unsigned int) const;   

    virtual ~System();                               

     
    virtual double getExactTime();                   
     
    virtual double getWallClockTime();               
    virtual void   sleep(int milliseconds);          
 
    virtual int    getSimulationRate();              
    virtual float  getSimulationRatio();             
    virtual void   storeAndTurnOffFPUExceptions();   
    virtual void   restoreFPUExceptions();           

     
    void setUseFpuExceptions(bool enabled) /* RECON: unverified */ { m_useFpuExceptions = enabled; }

     
#if DEDICATED && !defined(_MSC_VER)
     
     
    bf2x87::BF2_X87_LIBRARY_RESULT getWallClockTimeExtended();
#endif
    void resetExactTime();
    void advanceExactTime();                         
    void advanceExactTime(unsigned int);             
                                                     
    void setSimulationRate(int);

    void increaseFpuErrorCount();
 
    int  getFpuErrorCount();
 
    void resetFpuErrorCount();

     
     
    void setUseSeh(bool);                            

private:
     
    friend class Profiler;
     
    volatile int                m_refCount;            
    int                m_simulationRate;      
    double             m_exactTime;           
    unsigned long long m_cpuTicksPerSecond;   
                                              
                                              
                                              
                                              
    bool               m_useFpuExceptions;    
                                              
    int                m_fpuErrorCount;       
    int                m_unknown24;           
};

 
extern System* g_system;

}  
}  

#endif  
