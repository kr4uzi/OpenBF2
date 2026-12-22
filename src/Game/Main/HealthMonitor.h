/* RECON: partial */ #line 1 "Game/Main/HealthMonitor.h"
 
#ifndef GAME_MAIN_HEALTHMONITOR_H
#define GAME_MAIN_HEALTHMONITOR_H

#include <iosfwd>
#include <string>
#include <vector>
#include "../../IO/File/File.h"

namespace dice { namespace hfe {

 
 
 
template<class T> struct running_average
{
    running_average(const std::string& name, unsigned int capacity)
        : name(name), capacity(capacity), next(0), count(0), samples(capacity, T()) /* RECON: unverified */ {}

    void sample(T value)
    /* RECON: unverified */ {
        samples[next] = value;
        if (++next >= capacity)
            next = 0;
        if (count < capacity)
            ++count;
    }

    void clear()
    /* RECON: unverified */ {
        samples.resize(0);
        samples.resize(capacity, T());
        next = 0;
        count = 0;
    }

    std::string name;                 
    unsigned int capacity;            
    unsigned int next;                
    unsigned int count;               
    std::vector<T> samples;           
};

 
 
template<class T> std::ostream& operator<<(std::ostream&, const running_average<T>&);
template<> std::ostream& operator<<(std::ostream&, const running_average<float>&);
template<> std::ostream& operator<<(std::ostream&, const running_average<int>&);

class HealthMonitor
{
public:
    HealthMonitor();
    ~HealthMonitor();

     
     
    void sampleFrame();
     
    void flushAndClear();

private:
    friend struct HealthMonitorTestAccess;
     
    io::File m_log;                   
    int m_frames;                     
    int m_droppedFrames;              
    int m_overshotFrames;             
    running_average<float> m_fps;     
    running_average<int> m_players;   
    running_average<int> m_ghosts;    
    running_average<int> m_soldiers;  
    running_average<int> m_alive;     
    running_average<int> m_objects;   
    running_average<int> m_netwobj;   
    running_average<int> m_dframe;    
    running_average<int> m_oframe;    
};
} }
#endif
