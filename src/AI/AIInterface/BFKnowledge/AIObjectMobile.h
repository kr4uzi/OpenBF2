/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectMobile.h"
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTMOBILE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTMOBILE_H

#include "IAIObjectPlugIn.h"

#include "../../../Scene/Object/WorldObjTemplPortal/PortalManager.h"    

namespace dice {
namespace hfe {

namespace world { class IPhysicsNode; }

namespace ai {

class AITemplateMobile;

class AIObjectMobile : public IAIObjectMobile
{
public:
     
     
    class PortalEventCallback : public world::IPortalEventCallback
    {
    public:
        explicit PortalEventCallback(AIObjectMobile* owner) : m_owner(owner) /* RECON: unverified */ {}
        virtual void handleEvent(world::PortalEvent* event);

    private:
          AIObjectMobile* m_owner;
    };

    AIObjectMobile(IAIObject* object, AITemplateMobile* aiTemplate);
    virtual ~AIObjectMobile();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual const Vec3& getSpeed();                              
    virtual const Vec3& getRotationalSpeed();                    
    virtual float getSpeedMagnitude();                           
    virtual int getVehicleNumber() const;                        
    virtual float getMaxSpeed() const;                           
    virtual float getTurnRadius() const;                         
    virtual float getDrag() const;                               
    virtual float getCoverSearchRadius() const;                  
    virtual float getLodHeight() const;                          
    virtual bool isTurnable() const;                             
    virtual float getSoundSphereRadius() const;                  
    virtual float getSoundSphereRadiusMin() const;               
    virtual float getSoundSphereRadiusMax() const;               
    virtual float getHearingProbabilityMax() const;              
    virtual float getHearingProbabilityMin() const;              
    virtual float getAvoidCollisionLookAhead() const;            
    virtual IAIObject* getSector() const;                        
    virtual int getLastPassedPortal() const;                     
    virtual void positionChanged();                              
    virtual float getSprintStamina() const;                      

private:
    friend class PortalEventCallback;

    struct Unknown08
    {
        Unknown08() : m_a(0.0f), m_b(0.0f), m_c(0.0f) /* RECON: unverified */ {}
        float m_a;
        float m_b;
        float m_c;
    };

      Unknown08 m_unknown08;                           
      AITemplateMobile* m_template;
      int m_lastPassedPortal;
      PortalEventCallback* m_portalCallback;
      world::IObject* m_worldObject;
      world::IPhysicsNode* m_physicsNode;
};

}  
}  
}  

#endif  
