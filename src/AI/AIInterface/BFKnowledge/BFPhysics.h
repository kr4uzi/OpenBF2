#line 1 "AI/AIInterface/BFKnowledge/BFPhysics.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_BFPHYSICS_H
#define AI_AIINTERFACE_BFKNOWLEDGE_BFPHYSICS_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "AIAdapterTypes.h"

namespace dice {
namespace hfe {

class IBase;

namespace ai {

class IAIPhysics
{
public:
    IAIPhysics();
    virtual ~IAIPhysics();

    virtual float getGravity() const = 0;
};

class BFPhysics : public IAIPhysics
{
public:
    BFPhysics();
    virtual ~BFPhysics();

    virtual float getGravity() const;
};

}  
}  
}  

#endif  
