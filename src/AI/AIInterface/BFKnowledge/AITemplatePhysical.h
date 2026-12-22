#line 1 "AI/AIInterface/BFKnowledge/AITemplatePhysical.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPHYSICAL_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPHYSICAL_H

#include "AITemplatePlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplatePhysical : public AITemplatePlugIn
{
public:
    AITemplatePhysical();
    AITemplatePhysical(float maxHealth, float mass, float volume, float bestArmour, int strType);
    virtual ~AITemplatePhysical();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId();                                 

     
    void initFromObject(IAIObject* object);

     
     
      float m_maxHealth;                       
      float m_mass;                            
      float m_volume;                          
      float m_bestArmour;                      
      float m_radius;                          
                                                         
      int   m_strType;                         
      bool  m_initialized;                     
      bool  m_affectsPathfinding;              
};

}  
}  
}  

#endif  
