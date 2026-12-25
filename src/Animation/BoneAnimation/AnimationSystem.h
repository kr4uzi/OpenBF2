/* RECON: partial */ #line 1 "Animation/BoneAnimation/AnimationSystem.h"

 


#ifndef ANIMATION_BONEANIMATION_ANIMATIONSYSTEM_H      
#define ANIMATION_BONEANIMATION_ANIMATIONSYSTEM_H

#include <list>
#include <map>
#include <string>

 
#include "../../IO/File/IFileSystem.h"      
#include "../../Game/IEventListener.h"     
#include "../../Math/Vec3.h"               

namespace dice {

namespace hfe { namespace world { class IObject; } }

namespace anim {

void smoothSet(float& value, float target, float step);

 
 
 
class TriggerManager;           
class BundleManager;            
class BundlePlayer;
class Skeleton;
class Trigger;
class CameraSpring;             
 
 
 
class AnimationSystem;
class Bundle;                   


 

class IAnimationSystemTemplate
{
public:
    virtual ~IAnimationSystemTemplate();
    virtual void addRef() = 0;                                     
    virtual int  release() = 0;                                    
    virtual bool loadScript(const std::string& path) = 0;          
    virtual AnimationSystem* makeInstance() = 0;                   
    virtual const std::string& getPath() const = 0;                
    virtual CameraSpring* getCameraSpring() const = 0;             
};


 

class AnimationSystemTemplate : public IAnimationSystemTemplate
{
public:
    AnimationSystemTemplate();
    virtual ~AnimationSystemTemplate();

    virtual void addRef();
    virtual int  release();
     
     
    virtual bool loadScript(const std::string& path);
    virtual AnimationSystem* makeInstance();
     
     
    virtual const std::string& getPath() const;
    virtual CameraSpring* getCameraSpring() const;

     
     
     
     
    BundleManager*  getBundleManager() const  /* RECON: unverified */ { return m_bundleManager; }
    TriggerManager* getTriggerManager() const /* RECON: unverified */ { return m_triggerManager; }

    void setUseCameraSpring(bool use);
    bool getUseCameraSpring() const;
    void saveActive();
    void save(const std::string& path);
     
    void reloadScript();

     
    static float globalTimeModifier;

private:
     
    friend class AnimationSystemTemplateManager;

      TriggerManager* m_triggerManager;    
      BundleManager*  m_bundleManager;     
                                                     
      CameraSpring*   m_cameraSpring;      
     
     
     
     
      int             m_refCount;          
      int             m_dword14;           
};


 

class IAnimationSystemTemplateManager
{
public:
    IAnimationSystemTemplateManager();
    virtual ~IAnimationSystemTemplateManager() {}                               
    virtual void create(const std::string& path) = 0;                           
    virtual AnimationSystemTemplate* load(const std::string& name) = 0;         
    virtual int  release(IAnimationSystemTemplate* templ) = 0;                  
    virtual void setActiveSystem(const std::string& name) = 0;                  
    virtual const std::string& getActiveSystem() const = 0;                     
    virtual const std::string& getPath(const IAnimationSystemTemplate*) const = 0;    
     
     
    virtual void setActive(AnimationSystemTemplate* templ) = 0;                 
    virtual AnimationSystemTemplate* getActive() const = 0;                     
    virtual void hide() = 0;                                                    
    virtual std::string list() = 0;                                            
    virtual void setPlaybackModifier(float modifier) = 0;                       
    virtual float getPlaybackModifier() const = 0;                              
};


 
 

class AnimationSystemTemplateManager : public IAnimationSystemTemplateManager,
                                       public hfe::IEventListener
{
public:
    AnimationSystemTemplateManager();
     
     
    virtual ~AnimationSystemTemplateManager();

    virtual void create(const std::string& path);
    virtual AnimationSystemTemplate* load(const std::string& name);
    virtual int  release(IAnimationSystemTemplate* templ);
    virtual void setActiveSystem(const std::string& name);
    virtual const std::string& getActiveSystem() const;
    virtual const std::string& getPath(const IAnimationSystemTemplate*) const;
    virtual void setActive(AnimationSystemTemplate* templ);
    virtual AnimationSystemTemplate* getActive() const;
    virtual void hide();
    virtual std::string list();
    virtual void setPlaybackModifier(float modifier);
    virtual float getPlaybackModifier() const;

     
    virtual void handleEvent(hfe::EventCategory category, unsigned int id,
                             hfe::EventNode* node, void* data);

private:
     
     
     
     
      bool m_deferLoading;
      std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare> m_templates;
      AnimationSystemTemplate* m_active;                 
      float m_playbackModifier;                          
};


 

class IAnimationSystem
{
public:
    virtual ~IAnimationSystem() {}                                             
    virtual AnimationSystemTemplate* getTemplate() = 0;                        
    virtual void reset() = 0;                                                  
    virtual void update(hfe::world::IObject* object, float dt) = 0;            
    virtual void applyOnSkeleton(Skeleton* skeleton, bool postTrigger) = 0;    
    virtual void disable(bool disable) = 0;                                    
    virtual bool playTrigger(const std::string& name, bool exclusive) = 0;     
    virtual bool playPostTrigger(const std::string& name, bool exclusive) = 0; 
    virtual void setActiveTrigger(const std::string& name, bool lock) = 0;     
    virtual void copyStateToSystem(IAnimationSystem* other, bool b) = 0;       
    virtual void setTriggerPose(unsigned int pose) = 0;                        
    virtual void setTriggerMessage(unsigned int mask) = 0;                     
    virtual void setTriggerOnceMessage(unsigned int mask) = 0;                 
    virtual void clearTriggerMessage(unsigned int mask) = 0;                   
    virtual void setTriggerMovement(float a, const hfe::Vec3& v,
                                    float b, const hfe::Vec3& w) = 0;          
    virtual void getPlayingAnimationLength(float& length, float& time,
                                          bool movementOnly) = 0;               
    virtual void syncMovementAnimations(const IAnimationSystem* other) = 0;    
    virtual void setForceTime(float t) = 0;                                    
    virtual float getForceTime() = 0;                                          
};


 

class AnimationSystem : public IAnimationSystem
{
public:
    explicit AnimationSystem(AnimationSystemTemplate& templ);
    virtual ~AnimationSystem();

     
     
     
     
    void init();

    virtual AnimationSystemTemplate* getTemplate();
    virtual void reset();
     
    virtual void applyOnSkeleton(Skeleton* skeleton, bool postTrigger);
    virtual void disable(bool disable);
    virtual bool playTrigger(const std::string& name, bool exclusive);
    virtual bool playPostTrigger(const std::string& name, bool exclusive);
    virtual void setActiveTrigger(const std::string& name, bool lock);
    virtual void setTriggerMessage(unsigned int mask);
    virtual void setTriggerOnceMessage(unsigned int mask);
    virtual void clearTriggerMessage(unsigned int mask);
    virtual void setForceTime(float t);
    virtual float getForceTime();

    BundlePlayer* createBundlePlayer(Bundle* bundle, Trigger* trigger);
    void releaseBundlePlayer(BundlePlayer* player);
    void stopAllPlaying();
    void setFadeInTime(Trigger* trigger);
    float getIdleTime();

     
     
    virtual void getPlayingAnimationLength(float& length, float& time,
                                           bool movementOnly);

     
     
     
     
    virtual void update(hfe::world::IObject* object, float dt);
     
     
    virtual void copyStateToSystem(IAnimationSystem* other, bool copyPose);
     
     
    virtual void setTriggerPose(unsigned int pose);
     
     
     
    virtual void setTriggerMovement(float dt, const hfe::Vec3& direction,
                                    float speed, const hfe::Vec3& look);
     
     
    virtual void syncMovementAnimations(const IAnimationSystem* other);
     
     
     
    BundlePlayer* playBundle(Trigger* trigger, Bundle* bundle, int prio,
                             float parameter, float speed);

private:
     
     
     
     
    friend class Trigger;
    friend class PoseTrigger;
    friend class MessageTrigger;
    friend class SwitchMessageTrigger;
    friend class MovementTrigger;
    friend class ForwardTrigger;
    friend class SideTrigger;
    friend class UpTrigger;
    friend class TurnTrigger;
    friend class LookAroundTrigger;

     
     
      unsigned int m_triggerPose;     
     
     
     
      unsigned int m_triggerMessages;
     
     
     
      unsigned int m_lastTriggerMessages;    
      unsigned int m_triggerOnceMessages;
     
     
      hfe::Vec3 m_movement;           
      float     m_movementSpeed;      
      hfe::Vec3 m_movementRate;       
      hfe::Vec3 m_look;               
      float m_idleTime;               
      float m_postIdleTime;           
     
     
     
     
      float m_movementPhase;          
      AnimationSystemTemplate* m_template;       
      AnimationSystemTemplate* m_templateAgain;  
      Trigger* m_activeTrigger;       
                                                
      Trigger* m_postRootTrigger;     
      bool m_inPostTrigger;           
     
     
     
      bool m_startupPending;          
      bool m_locked;                  
      bool m_playing;                 
                                                
      std::list<BundlePlayer*> m_players;    
      int   m_dword60;                
      float m_fadeInTime;             
                                                
      float m_weight;                 
                                                
      Trigger* m_fadeInFrom;          
     
     
      bool m_needsInit;               
      float m_forceTime;              
      bool m_forceTimeSet;            
     
      double m_reenableTime;          
};


 
extern AnimationSystemTemplateManager* animationSystemTemplateManager;

}  
}  

#endif  
