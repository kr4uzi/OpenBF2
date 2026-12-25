#line 1 "AI/AIInterface/Main/AIEventListener.h"
 

#ifndef AI_AIINTERFACE_MAIN_AIEVENTLISTENER_H
#define AI_AIINTERFACE_MAIN_AIEVENTLISTENER_H

#include "../../../Game/IEventListener.h"

namespace dice {
namespace hfe {
namespace ai {

 
class AIEventListener : public IEventListener
{
public:
    AIEventListener();
    virtual ~AIEventListener();

     
    virtual void handleEvent(EventCategory category,
                             unsigned int  id,
                             EventNode*    node,
                             void*         userData);

    void init();                         
    void registerEvents();        

private:
       
     
      bool m_initialised;
     
     
      bool m_unknown05;
};

}  
}  
}  

#endif  
