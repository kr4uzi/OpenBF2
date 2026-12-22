/* RECON: partial 33:3142 */ #line 1 "Animation/BoneAnimation/AnimationManager.cpp"
 

#include "AnimationManager.h"
#include <sstream>

#include "BoneAnimation.h"

namespace dice {
namespace anim {

AnimationManager* animationManager = 0;
 

AnimationManager::AnimationManager()
    : m_activeAnimation(0)
    , m_deferLoading(true)
{
}

 
void  AnimationManager::addRef()                          /* RECON: different 33:33655 */ { }
int   AnimationManager::getRef()                          { return 1; }
int   AnimationManager::release()                         { return 0; }
void* AnimationManager::queryInterface(unsigned int) const { return 0; }


 

AnimationManager::~AnimationManager()
/* RECON: different 33:19252 33:39118 33:66203 */ {
    hfe::io::fileChangeManager->removeListener(this);

    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        if (it->second.animation)
            delete it->second.animation;
    }
    m_animations.clear();
}


 

BoneAnimation* AnimationManager::getAnimation(const std::string& name)
/* RECON: different 33:37268 */ {
    AnimationMap::iterator it = m_animations.find(name);
    if (it != m_animations.end())
    {
        it->second.wanted = true;                   
        m_activeAnimation = it->second.animation;
        return m_activeAnimation;
    }

    BoneAnimation* animation = new BoneAnimation();           
    if (!m_deferLoading)
        animation->load(name);                      

    m_animations.insert(std::make_pair(name, AnimationHolder(true, animation)));
    m_activeAnimation = animation;
    return animation;
}


 

int AnimationManager::getNumAnimationsToLoad()
/* RECON: different 33:61105 */ {
    if (!m_deferLoading)
        return 0;

    int count = 0;
    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        if (it->second.wanted)
            ++count;
    }
    return count;
}


 

void AnimationManager::postLoad()
/* RECON: different 33:62547 */ {
    if (!m_deferLoading)
        return;


     
    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); )
    {
        if (it->second.wanted)
        {
            ++it;
            continue;
        }
        if (it->second.animation)
            delete it->second.animation;
        m_animations.erase(it++);                   
    }

     
    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        it->second.animation->load(it->first);      
        it->second.wanted = false;
    }
}


 

int AnimationManager::release(BoneAnimation*  )
{
    return 0;
}

 
 
void AnimationManager::onFileChange(const std::string&  , unsigned int  ) { }

 
 
void AnimationManager::setActiveAnimationFile(const std::string& name)
{
    AnimationMap::iterator it = m_animations.find(name);
    if (it != m_animations.end())
        m_activeAnimation = it->second.animation;
}


 

const std::string& AnimationManager::getActiveAnimationFile()
/* RECON: unverified */ {
    static const std::string s_none("no active animation");

    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        if (it->second.animation == m_activeAnimation)
            return it->first;
    }
    return s_none;
}

const std::string& AnimationManager::getName(BoneAnimation* animation)
/* RECON: different 33:12268 */ {
    static const std::string notFound("no animation");

    for (AnimationMap::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        if (it->second.animation == animation)
            return it->first;
    }
    return notFound;
}

 
std::string AnimationManager::getShortName(BoneAnimation* animation)
/* RECON: different 33:19361 */ {
    std::string name = getName(animation);
    name = name.substr(name.rfind("/") + 1);
    name = name.substr(0, name.find(".baf"));
    return name;
}


 
std::string AnimationManager::listAnimations() const
/* RECON: different 33:27072 */ {
    std::stringstream output;
    for (AnimationMap::const_iterator it = m_animations.begin(); it != m_animations.end(); ++it)
        output << it->first << "\n";
    return output.str();
}

 
void AnimationManager::getAnimations(std::vector<std::string> names) const
/* RECON: different 33:41736 */ {
    for (AnimationMap::const_iterator it = m_animations.begin(); it != m_animations.end(); ++it)
        names.push_back(it->first);
}

}  
}  
