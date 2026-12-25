/* RECON: partial */ #line 1 "Core/LoadStat.h"
 
 

#ifndef CORE_LOADSTAT_H      
#define CORE_LOADSTAT_H

#include <string>

namespace dice {
namespace hfe {

 
 
struct NextLoadPart
{
    int         steps;       
    float       weight;      
    const char* name;        
};

class LoadStat
{
public:
    LoadStat();

    void resetLoadStats();
     
    void setNextLoadPart(NextLoadPart*);
    void setCurrentFile(const std::string&);

     
     
    void incLoadCounter(int n);

     
    void incExistsCounter() /* RECON: unverified */ { ++m_existsCounter; }

    void   setSecondsBetweenCallbacks(double);
    double getSecondsBetweenCallbacks() const;
    void   executeLoadCallback();

    void registerAtIncLoadCallback(void (*fn)());
    void registerLoadCallback(void (*fn)());
    void unregisterLoadCallback();
    std::string report();

private:
     
     
     
     
     
public:
    void (*m_loadCallback)();        
    void (*m_atIncCallback)();       
     
    bool  m_unknown08;               
    bool  m_unknown09;               
    bool  m_inCallback;              
    bool  m_unknown0B;               
     
    std::string m_string0C;          
    std::string m_string10;          
    int   m_unknown14;               
    float m_unknown18;               
    float m_unknown1C;               
    int   m_loadCounter;             
    int   m_unknown24;               
    int   m_unknown28;               
    int   m_existsCounter;           
    int   m_unknown30;               
    bool  m_unknown34;               
     
    float m_unknown38;               
    float m_unknown3C;               
};

extern LoadStat* loadStat;

}  
}  

#endif  
