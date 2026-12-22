#line 1 "AI/AIInterface/BFKnowledge/AITemplatePlugIn.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPLUGIN_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPLUGIN_H

#include "AIAdapterTypes.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplate;
class IAIObjectPlugIn;

class AITemplatePlugIn
{
public:
    virtual ~AITemplatePlugIn();

     
    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate) = 0;

     
    virtual int getId() = 0;

    virtual int getTemplateKind();                   
};

}  
}  
}  

#endif  
