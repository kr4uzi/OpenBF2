#line 1 "Animation/BoneAnimation/Bundle.h"
 

 


#ifndef ANIMATION_BONEANIMATION_BUNDLE_H      
#define ANIMATION_BONEANIMATION_BUNDLE_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../IO/File/IFileSystem.h"      

namespace dice {

namespace hfe { namespace io { class IStream; } }

namespace anim {

class AnimationSystemTemplate;
class BoneAnimation;
class BundleManager;

class Bundle
{
public:

     

    class BundleEvent
    {
    public:
        explicit BundleEvent(const std::string& name);

          std::string m_name;     
          int m_id;               
          int m_type;             
    };

    typedef std::list<std::pair<float, BoneAnimation*> > AnimationList;
    typedef std::list<std::pair<float, BundleEvent> >    EventList;

    explicit Bundle(BundleManager* manager);
    ~Bundle();

     
     
    void init();
    void adjustLength();

    const std::string& getName() const;

    BoneAnimation* getAnimation(int index) const;
    AnimationList::iterator getAnimation(const std::string& name);

    void  addAnimation(const std::string& name);
    void  removeAnimation(const std::string& name);
    void  setAnimationStartTime(const std::string& name, float t);
    float getAnimationStartTime(const std::string& name);
    void  setAnimationLength(const std::string& name, float len);
    float getAnimationLength(const std::string& name);

    void addEvent(const std::string& name);

    void makeScript(hfe::io::IStream* stream);
    void readBinary(hfe::io::IStream* stream);
    void writeBinary(hfe::io::IStream* stream) const;
    std::string listAnimations() const;
    std::string listEvents() const;
    void getAnimations(std::map<std::string, BoneAnimation*,
                                hfe::NoCaseStringCompare>& out) const;

     
    void  removeEvent(const std::string& name);
    void  setEventStartTime(const std::string& name, float t);
    float getEventStartTime(const std::string& name);
     
    EventList::iterator findEvent(const std::string& name);

     
     
      AnimationList m_animations;    
      EventList     m_events;
      BundleManager* m_manager;
      float length;                  
      float fadeInTime;              
      float fadeOutTime;             
      bool jumpToLastAnimationAtStop;    
      bool useSpeedAsTime;               
      bool abruptPlayback;               
      bool isLooping;                    
      bool playBackward;                 
      bool playForever;                  
     
     
     
      bool m_hasLoopingAnimation;        
};


 
 
 

class BundleManager
{
public:
    explicit BundleManager(AnimationSystemTemplate* owner);
    ~BundleManager();

    void postLoad();

    Bundle* createBundle(const std::string& name);
    void deleteBundle(Bundle* bundle);
    void deleteActiveBundle();
    void setActiveBundle(const std::string& name);
    Bundle* getActiveBundlePtr() const;
    const std::string& getActiveBundle() const;
    Bundle* getBundleByName(const std::string& name);
    const std::string& getBundleName(const Bundle* bundle) const;

    void makeScript(hfe::io::IStream* stream);
    std::string listBundles() const;
     
    void getBundles(std::vector<std::string> names) const;

private:
     
      std::map<std::string, Bundle*, hfe::NoCaseStringCompare> m_bundles;
      Bundle* m_activeBundle;                            
      AnimationSystemTemplate* m_owner;                  
};

}  
}  

#endif  
