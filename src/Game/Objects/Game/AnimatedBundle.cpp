#line 1 "Game/Objects/Game/AnimatedBundle.cpp"
 

#include "AnimatedBundle.h"
#include "../GeometryPartAccess.h"    

#include "../../../Animation/BoneAnimation/AnimationSystem.h"
#include "../../../Animation/BoneAnimation/Skeleton.h"

#include "../../../Core/Ids.h"
#include "../AnimatedBundleTemplate.h"

namespace dice {


namespace hfe {
namespace world {

namespace {
 
 
 
#if defined(_MSC_VER)
#  define BF2_AB_VCALL __thiscall
const unsigned int kGeometryPoseSlot = 0x54;
 
typedef void  (BF2_AB_VCALL* GeometryPoseFn)(void*, void*, int);
inline void* rawSlot(void* object, unsigned int byteOffset)
{
    return (*reinterpret_cast<void***>(object))[byteOffset / 4];
}
#endif
}  

AnimatedBundle::AnimatedBundle(const AnimatedBundleTemplate* objectTemplate)
    : Bundle(objectTemplate)
{
     
    m_refCount = 1;                                               
    m_activeAnimationSystemIndex = 0;                             
    m_skeleton = 0;                                               
    m_animationSystems[1] = 0;                                    
    m_animationSystems[0] = 0;                                    
    if (objectTemplate->m_skeleton)                               
    {
        m_skeleton = new anim::Skeleton();                        
        *m_skeleton = *objectTemplate->m_skeleton;                
        if (m_geometry)                                           
            updateFlags(0x1000u, 0);
    }
    if (objectTemplate->m_animationSystem1P)                      
        m_animationSystems[0] = objectTemplate->m_animationSystem1P->makeInstance();
    if (objectTemplate->m_animationSystem3P)                      
        m_animationSystems[1] = objectTemplate->m_animationSystem3P->makeInstance();
}

AnimatedBundle::~AnimatedBundle()
{
    if (m_skeleton)
        delete m_skeleton;                                        
    delete m_animationSystems[0];
    delete m_animationSystems[1];
     
}

 
void AnimatedBundle::addRef()  { ++m_refCount; }
int  AnimatedBundle::getRef()  { return m_refCount; }
int  AnimatedBundle::release()
{
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                              
    return left;
}

void* AnimatedBundle::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<AnimatedBundle*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AnimatedBundle*>(this));    
    if (iid == IID_IAnimatedBundle)
        return static_cast<IAnimatedBundle*>(const_cast<AnimatedBundle*>(this));         
    return 0;
}

 
void AnimatedBundle::handleVisualUpdate(float deltaTime, float)
{
    if (!m_skeleton)
        return;
     
    void* const geometry = m_geometry;
    if (!geometry)
        return;
    if (m_animationSystems[0])
    {
        m_animationSystems[0]->update(this, deltaTime);
        m_animationSystems[0]->applyOnSkeleton(m_skeleton, false);
    }
    m_skeleton->transform(0, -1);
     
#if defined(_MSC_VER)
    ((GeometryPoseFn)(rawSlot(geometry, kGeometryPoseSlot)))(
        geometry, m_skeleton->m_transforms, m_skeleton->m_boneCount);
#else
    geometry_part::setBoneTransforms(geometry, reinterpret_cast<const Mat4*>(m_skeleton->m_transforms),
                                     m_skeleton->m_boneCount);                    
#endif
}

 
void AnimatedBundle::setTriggerMessage(int message)
{
    for (int i = 0; i < 2; ++i)
        if (m_animationSystems[i])
            m_animationSystems[i]->setTriggerMessage(static_cast<unsigned int>(message));
}

void AnimatedBundle::clearTriggerMessage(int message)
{
    for (int i = 0; i < 2; ++i)
        if (m_animationSystems[i])
            m_animationSystems[i]->clearTriggerMessage(static_cast<unsigned int>(message));
}


void  AnimatedBundle::setActiveAnimationSystem(int index) { m_activeAnimationSystemIndex = index; }
void* AnimatedBundle::getActiveAnimationSystem()          { return m_animationSystems[m_activeAnimationSystemIndex]; }

}  
}  
}  
