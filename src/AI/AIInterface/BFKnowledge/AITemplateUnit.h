#line 1 "AI/AIInterface/BFKnowledge/AITemplateUnit.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEUNIT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEUNIT_H

#include <string>

#include "AITemplatePlugIn.h"

#include "../../../IO/Input/Input.h"             

namespace dice {
namespace hfe {
namespace ai {

class AITemplateUnit : public AITemplatePlugIn
{
public:
    AITemplateUnit();
     
    AITemplateUnit(int maxAmmo, int* battleStrengths, int* strategicStrengths, int equipmentType);
    virtual ~AITemplateUnit();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId();                                 

     
     
    const std::string& getEquipmentTypeName();
    void setEquipmentTypeName(const std::string& name);

     
    void initFromObject(world::IObject* object);
    void traverseObjects(world::IObject* object);

      int  m_maxAmmo;
      int* m_battleStrengths;
      int* m_strategicStrengths;
      int  m_equipmentType;
      bool m_initialized;
      bool m_useNoPathfindingToGetToObject;
      bool m_hasExposedSoldier;
      bool m_alwaysTargetSoldier;
      float m_cullDistance;
      float m_cullDistanceSquared;
      io::PlayerInputMap m_selectKey;
};

}  
}  
}  

#endif  
