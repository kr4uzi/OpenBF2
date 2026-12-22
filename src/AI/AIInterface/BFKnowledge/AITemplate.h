#line 1 "AI/AIInterface/BFKnowledge/AITemplate.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATE_H

#include <string>

#include "AIAdapterTypes.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplatePlugIn;

class AITemplate
{
public:
     
    explicit AITemplate(const std::string& name);
     
    AITemplate(int types, float degeneration, float allowedTimeDiff, float basicTemp,
               bool commonKnowledge, const std::string& name);
    ~AITemplate();

    void initFromObject(world::IObject* object);
     
     
    IAIObject* createObject(int side, world::IObject* object);
    void addPlugIn(AITemplatePlugIn* plugIn);
    bool isArmament() const;                               
    bool isCover() const;                                  
    bool isPhysical() const;                               
    bool isMobile() const;                                 
    bool isUnit() const;                                   
    bool createWreckTemplate();

      AITemplatePlugIn** m_plugIns;
      int   m_plugInMask;
      int   m_types;
      float m_degeneration;
      float m_allowedTimeDiff;
      float m_basicTemp;
      bool  m_commonKnowledge;
      bool  m_secondary;
      bool  m_initialized;
      std::string m_name;
      AITemplate* m_wreckTemplate;
};

}  
}  
}  

#endif  
