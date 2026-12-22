#line 1 "AI/AIInterface/BFKnowledge/AITemplateMobile.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEMOBILE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEMOBILE_H

#include <string>

#include "AITemplatePlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplateMobile : public AITemplatePlugIn
{
public:
    AITemplateMobile();
    AITemplateMobile(int vehicleNumber, float maxSpeed, float turnRadius, float coverSearchRadius);
    virtual ~AITemplateMobile();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId();                                 

    void setCoverSearchRadius(float radius);
    void setSoundSphereRadius(float first, float second);
    void setHearingProbability(float first, float second);
    void setPathfindingMap(const std::string& name);

      int   m_vehicleNumber;                   
      float m_maxSpeed;                        
      float m_turnRadius;                      
      float m_drag;                            
                                                         
                                                         
      float m_coverSearchRadius;               
      float m_lodHeight;                       
      float m_soundSphereRadius2;              
      float m_soundSphereRadius1;              
      float m_hearingProbability2;             
      float m_hearingProbability1;             
      float m_avoidCollisionLookAhead;         
      bool  m_isTurnable;                      
};

}  
}  
}  

#endif  
