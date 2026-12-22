#line 1 "Animation/BoneAnimation/TriggerManager.h"

 


#ifndef ANIMATION_BONEANIMATION_TRIGGERMANAGER_H      
#define ANIMATION_BONEANIMATION_TRIGGERMANAGER_H

#include <map>
#include <string>
#include <sstream>
#include <vector>

#include "../../IO/File/IFileSystem.h"      
#include "Trigger.h"                        

namespace dice {

namespace hfe { namespace io { class IStream; } }

namespace anim {

class AnimationSystemTemplate;
class Bundle;


 

void setPriosForTrigger(Trigger* trigger, int& counter);

 
void saveTrigger(Trigger* trigger, hfe::io::IStream* stream);

class TriggerManager
{
public:
    explicit TriggerManager(AnimationSystemTemplate* owner);
    ~TriggerManager();

     
    void setPriosForTriggers();

     
    Trigger* createTrigger(const std::string& type,
                           const std::string& name);
    Trigger* getTriggerByName(const std::string& name, bool unused);
    const std::string& getName(const Trigger* trigger) const;
    void setActiveTrigger(const std::string& name, Trigger* t);
    const std::string& getActiveTrigger() const;
    Trigger* getActiveTriggerPtr(Trigger::TriggerType type);
    void deleteTrigger(Trigger* trigger);
    void deleteActiveTrigger();
    void removeBundleFromAllTriggers(Bundle* bundle);

    void makeScript(hfe::io::IStream* stream);
    static std::string listTriggerTypes();
    std::string listTriggers() const;
     
    void getTriggers(std::vector<std::string> names) const;

private:
    void listTriggers(Trigger* trigger, std::stringstream& output, int indent) const;
     
      std::map<std::string, Trigger*, hfe::NoCaseStringCompare> m_triggers;
      Trigger* m_activeTrigger;                          
      AnimationSystemTemplate* m_owner;                  
};

}  
}  

#endif  
