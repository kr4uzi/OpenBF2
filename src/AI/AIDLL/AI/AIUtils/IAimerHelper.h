#line 1 "AI/AIDLL/AI/AIUtils/IAimerHelper.h"
 

#ifndef AI_AIDLL_AI_AIUTILS_IAIMERHELPER_H
#define AI_AIDLL_AI_AIUTILS_IAIMERHELPER_H

#include "../../../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace ai {

class IAimerHelper
{
public:
    IAimerHelper();
    virtual ~IAimerHelper();

     
     
     
     
     
     
     
     
     
    virtual unsigned char unimplementedAimerSlot2(const float*, const float*, const float*,
        const Vec3*, const Vec3*, Vec3*, Vec3*, Vec3*) = 0;
};

}  
}  
}  

#endif
