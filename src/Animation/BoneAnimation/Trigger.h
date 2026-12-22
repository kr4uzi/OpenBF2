/* RECON: partial */ #line 1 "Animation/BoneAnimation/Trigger.h"
 
 
 
 

#ifndef ANIMATION_BONEANIMATION_TRIGGER_H      
#define ANIMATION_BONEANIMATION_TRIGGER_H

#include <string>
#include <vector>

#include "../../Math/Vec3.h"        

namespace dice {

namespace hfe { namespace io { class IStream; } }

namespace anim {

class AnimationSystem;
class Bundle;
class ValueHolder;

class Trigger
{
public:
     
     
     
    
#ifndef ENUMDEF_TriggerType
#define ENUMDEF_TriggerType
enum TriggerType
    {
        TRIGGERTYPE_BASE     = 0,    
        TRIGGERTYPE_POSE     = 1,    
        TRIGGERTYPE_IDLE     = 2,    
        TRIGGERTYPE_RANDOM   = 3,    
        TRIGGERTYPE_MESSAGE  = 4,    
        TRIGGERTYPE_MOVEMENT = 5     
    };
#endif

     

    Trigger();
    virtual ~Trigger();
     

    virtual void makeScript(hfe::io::IStream* stream);             
    virtual bool getAlreadySaved() const;                          
    virtual void setAlreadySaved(bool saved);                      
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
     
     
    virtual void readBinary(hfe::io::IStream* stream);             
    virtual void writeBinary(hfe::io::IStream* stream);            
     
     
     
    virtual void activate();                                       
    virtual std::string listBundles() const;                       

    virtual void addChild(Trigger* child);                         
    virtual void addChild(const std::string& name);                
    virtual void removeChild(const std::string& name);             
    virtual void removeChildByPtr(Trigger* child);                 
    virtual void addBundle(Bundle* bundle);                        
    virtual void addBundle(const std::string& name);               
    virtual void removeBundle(const std::string& name);            
    virtual void removeBundleByPtr(Bundle* bundle);                

     
     
    virtual bool update(AnimationSystem& system);                  
    virtual void applyAnimations(AnimationSystem& system);         

     
     
     
    bool isRoot() const                              /* RECON: unverified */ { return !m_isChild; }
    void setPrio(int prio)                           /* RECON: unverified */ { m_prio = prio; }
    const std::vector<Trigger*>& getChildren() const /* RECON: unverified */ { return m_children; }

     
     
      std::vector<Bundle*>  m_bundles;      
      std::vector<Trigger*> m_children;     
      int m_prio;                           
     
     
      float fadeInTime;                     
     
     
     
     
      bool m_isChild;                       
     
     
     
      bool m_underIdle;                     
      bool m_alreadySaved;                  
};


 

class PoseTrigger : public Trigger
{
public:
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
    virtual bool update(AnimationSystem& system);
};

class RandomTrigger : public Trigger
{
public:
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
    virtual void applyAnimations(AnimationSystem& system);
};


 
 

class IdleTrigger : public Trigger
{
public:
    IdleTrigger();
#if !DEDICATED
     
    void setIdleTime(const hfe::Vec2& value);
#endif

    virtual void makeScript(hfe::io::IStream* stream);
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
    virtual bool update(AnimationSystem& system);

      float m_idleTimeMin;     
      float m_idleTimeMax;     
      float m_nextIdleTime;    
};


 

class MessageTrigger : public Trigger
{
public:
    MessageTrigger();

    virtual void makeScript(hfe::io::IStream* stream);
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
    virtual void addBundle(Bundle* bundle);                        
    virtual bool update(AnimationSystem& system);

      int m_message;           
};

class SwitchMessageTrigger : public MessageTrigger
{
public:
    virtual std::string getTypeName() const;                       
    virtual bool update(AnimationSystem& system);
     
};


 
 
 

class MovementTrigger : public Trigger
{
public:
    MovementTrigger();

    virtual void makeScript(hfe::io::IStream* stream);
    virtual TriggerType getType() const;                           
    virtual std::string getTypeName() const;                       
    virtual void activate();
    virtual bool update(AnimationSystem& system);
    virtual void applyAnimations(AnimationSystem& system);

    virtual void setValueHolder(const std::string& name);          
    virtual const std::string& getValueHolder() const;             
    virtual void setTriggerOnAcceleration(bool on);                
    virtual bool getTriggerOnAcceleration() const;                 
    virtual void setUseDirection(bool on);                         
    virtual bool getUseDirection() const;                          
    virtual void clearValueHolder();                               
    virtual bool isWithinRange(float value) const;                 

      ValueHolder* m_valueHolder;       
      bool m_triggerOnAcceleration;     
      bool m_useDirection;              
};

 
 
 
class ForwardTrigger : public MovementTrigger
{ public: virtual std::string getTypeName() const;
          virtual bool update(AnimationSystem&);
          virtual void applyAnimations(AnimationSystem&); };
class SideTrigger : public MovementTrigger
{ public: virtual std::string getTypeName() const;
          virtual bool update(AnimationSystem&);
          virtual void applyAnimations(AnimationSystem&); };
class UpTrigger : public MovementTrigger
{ public: virtual std::string getTypeName() const;
          virtual bool update(AnimationSystem&);
          virtual void applyAnimations(AnimationSystem&); };
class TurnTrigger : public MovementTrigger
{ public: virtual std::string getTypeName() const;
          virtual bool update(AnimationSystem&);
          virtual void applyAnimations(AnimationSystem&); };
class LookAroundTrigger : public MovementTrigger
{ public: virtual std::string getTypeName() const;
          virtual bool update(AnimationSystem&);
          virtual void applyAnimations(AnimationSystem&); };

}  
}  

#endif  
