#line 1 "Animation/BoneAnimation/BoneManager.h"
 

 


#ifndef ANIMATION_BONEANIMATION_BONEMANAGER_H      
#define ANIMATION_BONEANIMATION_BONEMANAGER_H

#include <string>
#include <vector>

namespace dice {
namespace anim {

class BoneManager
{
public:
     
    static BoneManager& getInstance();


     

    int addBoneName(const std::string& name);

     
    int getBoneNameIndex(const std::string& name) const;


     

    const std::string& getBoneName(short index);
    const std::string& getBoneName(short index) const;

     
     
    void debugInfo() const;

private:
    BoneManager();

      std::vector<std::string> m_names;       
      std::string m_invalidName;              
};

}  
}  

#endif  
