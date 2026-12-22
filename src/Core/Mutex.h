#line 1 "Core/Mutex.h"
 
 
 

#ifndef CORE_MUTEX_H                 
#define CORE_MUTEX_H

namespace dice {
namespace hfe {

 
class Mutex
{
public:
    Mutex();
    ~Mutex();

    void lock();
    void unlock();

private:
    void* m_mutex;       

     
     
    Mutex(const Mutex&);
    Mutex& operator=(const Mutex&);
};

}  
}  

#endif
