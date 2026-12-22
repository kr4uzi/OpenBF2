#line 1 "AI/AIInterface/BFKnowledge/AIObjectPhysical.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTPHYSICAL_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTPHYSICAL_H

#include "IAIObjectPlugIn.h"

namespace dice {
namespace hfe {

namespace world { class IPhysicsNode; }

namespace ai {

class AITemplatePhysical;

class AIObjectPhysical : public IAIObjectPhysical
{
public:
    AIObjectPhysical(IAIObject* object, AITemplatePhysical* aiTemplate);
    virtual ~AIObjectPhysical();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual float getHealth();                                   
    virtual float getMaxHealth() const;                          
    virtual float getMass() const;                               
    virtual float getVolume() const;                             
    virtual float getArmour(const Vec3& direction) const;        
    virtual float getBestArmour() const;                         
    virtual const LocalBoundingBox* getLocalBoundingBox() const;     
     
    virtual BoundingBox* getCurrentBoundingBox();                
    virtual BoundingBox* getBoundingBox(const Mat4& transformation);    
    virtual float getRadius() const;                             
    virtual Vec3 getSphereLocalOffset() const;                   
    virtual float getSmallestRadius() const;                     
    virtual float getSubSpheres2d(std::vector<Vec2>& out) const;     
    virtual int getStrType() const;                              
    virtual bool isTouchingTerrain(Vec3& out) const;             
    virtual bool isInAir() const;                                
    virtual bool isInWater() const;                              
    virtual int getMaterial() const;                             
    virtual float getManDownTimeLeft() const;                    
    virtual float getMaxManDownTime() const;                     
    virtual bool getManDown() const;                             
    virtual bool doesAffectPathfinding() const;                  
    virtual int getMapPosId() const;                             
    virtual bool enablePhysics(int side);                        
    virtual bool disablePhysics(int side);                       
    virtual bool hasPhysicsEnabled();                            

private:
      AITemplatePhysical* m_template;
      float m_maxHealth;
      world::IPhysicsNode* m_physicsNode;
      int m_mapPosId;
};

}  
}  
}  

#endif  
