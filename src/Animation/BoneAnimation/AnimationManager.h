/* RECON: partial */ #line 1 "Animation/BoneAnimation/AnimationManager.h"
 

 


#ifndef ANIMATION_BONEANIMATION_ANIMATIONMANAGER_H      
#define ANIMATION_BONEANIMATION_ANIMATIONMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "../../IO/File/IFileSystem.h"      
#include "../../IO/File/FileChangeManager.h"

namespace dice {
namespace anim {

class BoneAnimation;

 
class AnimationManager : public hfe::io::IFileChangeListener
{
public:
     
    virtual void  addRef();                                        
    virtual int   getRef();                                        
    virtual int   release();                                       
    virtual void* queryInterface(unsigned int) const;              

     
     
     
    struct AnimationHolder
    {
        AnimationHolder() : wanted(false), animation(0) /* RECON: unverified */ { }
        AnimationHolder(bool w, BoneAnimation* a) : wanted(w), animation(a) /* RECON: unverified */ { }

          bool wanted;                
          BoneAnimation* animation;
    };
    typedef std::map<std::string, AnimationHolder, hfe::NoCaseStringCompare> AnimationMap;

    AnimationManager();
    virtual ~AnimationManager();                                   

     
    BoneAnimation* getAnimation(const std::string& name);

    int  getNumAnimationsToLoad();
    void postLoad();

     
    int  release(BoneAnimation* animation);
     
     
    virtual void onFileChange(const std::string& path, unsigned int what);  

     
     
    void setActiveAnimation(BoneAnimation* a) /* RECON: unverified */ { m_activeAnimation = a; }
    BoneAnimation* getActiveAnimation() const /* RECON: unverified */ { return m_activeAnimation; }

    void setActiveAnimationFile(const std::string& name);
    const std::string& getActiveAnimationFile() const;
    const std::string& getName(BoneAnimation* animation);

     
    std::string getShortName(BoneAnimation* animation);
    std::string listAnimations() const;
     
    void getAnimations(std::vector<std::string> names) const;

private:
     
       
      AnimationMap m_animations;      
      BoneAnimation* m_activeAnimation;    
      bool m_deferLoading;            
};

 
extern AnimationManager* animationManager;

}  
}  

#endif  
