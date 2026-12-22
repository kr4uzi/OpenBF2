#line 1 "Game/Objects/Weapons/DeviationComponents/SoldierDeviationComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_SOLDIERDEVIATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_SOLDIERDEVIATIONCOMP_H

#include "DeviationComp.h"
#include "../../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

class SoldierDeviationComp : public DeviationComp
{
public:
    explicit SoldierDeviationComp(SoldierDeviationCompTemplate* objectTemplate);
    virtual ~SoldierDeviationComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void updateDeviation(io::PlayerInput input, bool movementState, bool firing);
    virtual void setZoom(int zoom);
    virtual void disable();
    virtual void reset();
    virtual float getMinDeviation() const;
    virtual float getMaxDeviation() const;
#if DEDICATED && !defined(_MSC_VER)
     
    float getMaxDeviationExtended() const;
#endif
    virtual void setAIDeviation(float deviation);

private:
      volatile int m_soldierRefCount;
      float m_turnDeviation;
      float m_speedDeviation;
      float m_miscDeviation;
      float m_poseModifier;
      float m_zoomModifier;
      bool m_zoomed;
      unsigned char m_padding45[3];
      Random m_soldierRandom;  
      float m_aiDeviation;
      SoldierDeviationCompTemplate* m_soldierTemplate;
};

#if defined(_M_IX86) || defined(__i386__)


#endif

}  
}  
}  

#endif  
