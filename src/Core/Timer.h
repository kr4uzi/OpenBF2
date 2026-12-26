#line 1 "Core/Timer.h"
 
 
 
 
 
 
 
 

#ifndef CORE_TIMER_H    
#define CORE_TIMER_H

namespace dice {
namespace hfe {

 
class PerformanceCounter
{
public:
    PerformanceCounter();

     
    long long getFrequency();

     
 
    long long getCount();

private:
    int m_reserved;
};

 
class Timer : public PerformanceCounter
{
public:
    Timer();

     
 
    void reset(double seconds);

     
 
    void update();

     
    double getDeltaTime() const;

     
 
    double getTime() const;

private:
    long long m_lastCount;           
    long long m_accumCount;          
    double m_deltaTime;              
    double m_time;                   
    double m_secondsPerCount;        
};

}  
}  

#endif  
