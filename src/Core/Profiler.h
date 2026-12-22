#line 1 "Core/Profiler.h"
 
 
 
 
 
 

#ifndef CORE_PROFILER_H      
#define CORE_PROFILER_H

#include "IBase.h"
#include "IProfilerClient.h"

 
#include "DebugCounterManager.h"

#include <map>
#include <string>

namespace dice {
namespace hfe {

class ReportFormatter;
class XmlReportFormatter;
class PlainReportFormatter;

 
 
extern const char* globalTimerName;

class Profiler : public IProfilerClient
{
public:
     
    struct TimerInfo
    {
        TimerInfo();

        const char* name;                                
                                                         
                                                         
        bool        enabled : 1;                         
        bool        vtune   : 1;                         
                                                         
                                                         
                                                         
                                                         
    };

     
    struct Timer
    {
        Timer();
        Timer(unsigned int id, float guardTime);
        ~Timer();
        void clear();

         
         
         
         
        unsigned int m_field00;                          
        unsigned int m_field04;                          
        unsigned int m_field08;                          
        unsigned int m_field0C;                          
        int          m_field10;                          
        unsigned int m_field14;                          
        unsigned int m_field18;                          
        unsigned int m_field1C;                          
        unsigned int m_field20;                          
        unsigned int m_field24;                          
        unsigned int m_field28;                          
        unsigned int m_field2C;                          
        unsigned int m_id;                               
        float        m_guardTime;                        
        unsigned int m_field38;                          
        unsigned int m_field3C;                          
         
         
        unsigned int m_totalBytesSnapshot;               
        long long    m_accumulatedBytesSnapshot;         
        unsigned int m_totalCallsSnapshot;               
        unsigned int m_accumulatedCallsSnapshot;         
        unsigned int m_totalBytesDelta;                  
        unsigned int m_accumulatedBytesDelta;            
        unsigned int m_totalCallsDelta;                  
        unsigned int m_accumulatedCallsDelta;             
        unsigned int m_field64;                          
        float        m_field68;                          
        Timer*       m_children[512];                    
    };

     
     
     
    struct ThreadInfo
    {
        int m_id;                                       
        std::string m_name;                              
        char m_storage08[16];                            
        unsigned long long m_time18;                     
        unsigned long long m_time20;                     
        unsigned long long m_time28;                     
        unsigned long long m_time30;                     
        unsigned long long m_time38;                     
        unsigned long long m_time40;                     
    };

     
     
    static IBase* create(unsigned int iid, IBase* outer);

    explicit Profiler(bool enable);

     
    virtual void  addRef();                                      
    virtual int   getRef();                                      
    virtual int   release();                                     
    virtual void* queryInterface(unsigned int iid) const;        
    virtual void  startGlobalTimer();                            
    virtual void  stopGlobalTimer();                             
    virtual void  startTimer(unsigned int& id, const char* name, float guardTime);
                                                                 
    virtual void  stopTimer(unsigned int id);                    
    virtual void  getTimerIdByName(const char* name, unsigned int& id);
                                                                 
    virtual void  setEnable(bool enable);                        
    virtual bool  getEnable();                                   
    virtual void  pauseVTune(bool pause);                        
    virtual bool  getEnablePageFaults() const;                   
    virtual void  setEnablePageFaults(bool enable);              
    virtual bool  reportToFile(const std::string& fileName);     

     
    virtual ~Profiler();                                         

     
     
    unsigned int createNewTimerId(const char* name);             
    void         setEnableVTune(bool enable);                    
    bool         getEnableVTune();                               
    void         doCalibration();
    void         testCalibration(int iterations);

    void         getTimers(Timer* timer, std::map<unsigned long long, unsigned int>& out);
                                                                 
    unsigned long long internalReport(Timer* timer, float totalTime, std::string indent,
                                      bool showAll, unsigned int depth, bool leaf);
                                                                 
                                                                 
                                                                 
                                                                 
    std::string  reportGuards();                                 
    bool         reportFileGuards();
    bool         applyCalibrationOnTimers(Timer* timer);         
                                                                 
    void         reportSummary();
    void         reportProcessAndThreads();
    void         reportCounters(float totalTime, unsigned int depth, bool perFrame);
    void         internalReportPerTimer();
    std::string  generateReport(float totalTime, unsigned int depth, bool xml);
                                                                 
    bool         reportFile(float totalTime, unsigned int depth, bool showAll);
                                                                 
    bool         reportFile(const std::string& fileName, float totalTime, unsigned int depth,
                            bool showAll);                       
    void         clearTimers();                                  
    void         enableTimer(unsigned int id);                   
    void         disableTimer(unsigned int id);                  
    void         enableVTuneForTimer(unsigned int id);           
    void         disableVTuneForTimer(unsigned int id);          
    Timer*       findTimer(Timer* root, unsigned int id);        
    float        getGuardTimeForTimer(unsigned int id);          
    void         setGuardTimeForTimer(unsigned int id, float guardTime);
                                                                 
    void         enableGraphForTimer(unsigned int id, float a, float b, float c, float d);
                                                                 
    void         disableGraphForTimer(unsigned int id);          
    unsigned int getIdFromName(const std::string& name);         
    void         enableTimerFromName(const std::string& name);   
    void         disableTimerFromName(const std::string& name);  
    void         enableVTuneForTimerFromName(const std::string& name);
                                                                 
    void         disableVTuneForTimerFromName(const std::string& name);
                                                                 
    std::string  listTimers();                                   
    void         enableAllTimers();                              
    void         disableAllTimers();                             
    void         registerThread(unsigned int a, unsigned int b, const std::string& name);
                                                                 
    void         unregisterThread(unsigned int id);              
    void         sumTimer(Timer** children, Timer* sum, int id);
    std::string  reportPerTimer();                               
    void         drawGraph();                                    

private:
     
    bool               m_enable;                     
                                                     
    volatile int                m_refCount;                   
    Timer*             m_rootTimer;                  
    TimerInfo          m_timerInfo[512];             
    Timer*             m_currentTimer[32];           
    unsigned int       m_currentTimerId[32];         
                                                     
    unsigned int       m_currentThread;              
    unsigned int       m_field1114;                  
    unsigned int       m_field1118;                  
    unsigned int       m_field111C;                  
    bool               m_field1120;                  
    unsigned int       m_field1124;                  
    unsigned int       m_field1128;                  
    unsigned long long m_calibrationResult;          
                                                     
                                                     
    unsigned long long m_calibrationIterations;      
                                                     
                                                     
    bool               m_enableVTune;                
    unsigned int       m_numTimers;                  
                                                     
    unsigned int       m_field1144;                  
    unsigned int       m_field1148;                  
    bool               m_enablePageFaults;           
    bool               m_field114D;                  
    unsigned int       m_field1150;                  
    std::string        m_field1154;                  
                                                     
                                                     
    char               m_hole1158[16];               
     
     
    unsigned long long m_processTime1168;            
    unsigned long long m_processTime1170;            
    unsigned long long m_processTime1178;            
    unsigned long long m_processTime1180;            
    unsigned long long m_processTime1188;            
    unsigned long long m_processTime1190;            
    std::map<unsigned int, ThreadInfo> m_threads;    
                                                     
                                                     
    ReportFormatter*   m_reportFormatter;            
    XmlReportFormatter*   m_xmlFormatter;            
    PlainReportFormatter* m_plainFormatter;          

private:
     
    Profiler(const Profiler&);
    Profiler& operator=(const Profiler&);
};

}  
}  

#endif  
