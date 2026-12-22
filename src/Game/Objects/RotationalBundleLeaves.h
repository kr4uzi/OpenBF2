#line 1 "Game/Objects/RotationalBundleLeaves.h"
 
 

#ifndef GAME_OBJECTS_ROTATIONALBUNDLELEAVES_H      
#define GAME_OBJECTS_ROTATIONALBUNDLELEAVES_H

#include "RotationalBundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
class WingTemplate : public RotationalBundleTemplate
{
public:
    WingTemplate();
    virtual unsigned int getClassID() const;
    virtual ~WingTemplate();
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;               
    virtual void setPhysicsNodeComponent(IObject*) const;    
    virtual bool makeScript(io::IStream*);               

    void setRegulateToLift(float);
    void setWingToRegulatorRatio(float);
#if !DEDICATED
    void setPositionOffset(Vec3 value);
    Vec3 getPositionOffset() const;
#endif

    float         m_wingLift;              
    float         m_flapLift;              
    float         m_pitchOffset;           
    Vec3          m_positionOffset;        
    unsigned char m_liftRegulated;         
    float         m_regulateToLift;        
    float         m_wingToRegulatorRatio;  
    float         m_startDelay;            
};

 
 
class FloatingBundleTemplate : public RotationalBundleTemplate
{
public:
    FloatingBundleTemplate();
    virtual unsigned int getClassID() const;
    virtual ~FloatingBundleTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;               
    virtual void setPhysicsNodeComponent(IObject*) const;    
    virtual bool makeScript(io::IStream*);               

    float m_waterHeight;                   
    float m_hullHeight;                    
    float m_floatMaxLift;                  
    float m_floatMinLift;                  
    float m_dragModifier;                  
    float m_sinkingSpeedMod;               
};

}  
}  
}  

#endif
