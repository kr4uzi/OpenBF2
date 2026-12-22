#line 1 "AI/AIInterface/BFKnowledge/AITemplateArmament.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEARMAMENT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEARMAMENT_H

#include "AITemplatePlugIn.h"

namespace dice {
namespace hfe {
namespace world { class IObject; }
namespace ai {

class AITemplateArmament : public AITemplatePlugIn
{
public:
    AITemplateArmament();
    virtual ~AITemplateArmament();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId();                                 

     
    void initFromObject(world::IObject* object);
    void traverseObjects(world::IObject* object);

      bool m_initialized;                      
      int  m_isAntiAircraft;                   
};

}  
}  
}  

#endif  
