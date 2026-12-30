/* RECON: partial 33:1202 */ #line 1 "Game/Objects/Game/AnimatedBundle.cpp"
 

#include "AnimatedBundle.h"
#include "../GeometryPartAccess.h"    

#include "../../../Animation/BoneAnimation/AnimationSystem.h"
#include "../../../Animation/BoneAnimation/Skeleton.h"

#include "../../../Core/Ids.h"
#include "../AnimatedBundleTemplate.h"

namespace dice {


namespace hfe {
namespace world {

class ISkinnedGeometry : public IBase
{
public:
    virtual void slot04() = 0;
    virtual void slot05() = 0;
    virtual void slot06() = 0;
    virtual void slot07() = 0;
    virtual void slot08() = 0;
    virtual void slot09() = 0;
    virtual void slot10() = 0;
    virtual void slot11() = 0;
    virtual void slot12() = 0;
    virtual void slot13() = 0;
    virtual void slot14() = 0;
    virtual void slot15() = 0;
    virtual void slot16() = 0;
    virtual void slot17() = 0;
    virtual void slot18() = 0;
    virtual void slot19() = 0;
    virtual void slot20() = 0;
    virtual void slot21() = 0;
    virtual void setBoneTransforms(const Mat4* transforms, int count) = 0;
};

namespace {

inline const Mat4* getBoneTransforms(const anim::Skeleton* skeleton)
/* RECON: unverified */ {
    return reinterpret_cast<const Mat4*>(skeleton->m_transforms);
}

inline int getBoneCount(const anim::Skeleton* skeleton)
/* RECON: unverified */ {
    return skeleton->m_boneCount;
}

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
    int left = m_refCount;
    --left;
        m_refCount = left;
    if (left == 0)
        delete this;                                              
    return left;
}

void* AnimatedBundle::queryInterface(unsigned int iid) const
/* RECON: different 33:34678 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<AnimatedBundle*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AnimatedBundle*>(this));    
    return (iid == IID_IAnimatedBundle) ?
        static_cast<IAnimatedBundle*>(const_cast<AnimatedBundle*>(this)) : 0;
        return static_cast<IAnimatedBundle*>(const_cast<AnimatedBundle*>(this));         
    return 0;
}

 
void AnimatedBundle::handleVisualUpdate(float deltaTime, float)
{
    if (!m_skeleton)
        return;
     
    ISkinnedGeometry* const geometry = static_cast<ISkinnedGeometry*>(m_geometry);
    if (!geometry)
        return;
    if (m_animationSystems[0])
    {
        m_animationSystems[0]->update(this, deltaTime);
        m_animationSystems[0]->applyOnSkeleton(m_skeleton, false);
    }
    m_skeleton->transform(0, -1);
     
    const Mat4* const transforms = getBoneTransforms(m_skeleton);
    const int boneCount = getBoneCount(m_skeleton);
    geometry->setBoneTransforms(transforms, boneCount);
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
/* RECON: missing 33:12207 _ZThn8_N4dice3hfe5world22AnimatedBundleTemplate7releaseEv */
/* RECON: missing 33:14058 _ZThn48_NK4dice3hfe5world22AnimatedBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:17878 dice::hfe::world::AnimatedBundleTemplate::addRef */
/* RECON: missing 33:20260 dice::hfe::world::AnimatedBundleTemplate::getClassID */
/* RECON: missing 33:22028 _ZThn8_N4dice3hfe5world22AnimatedBundleTemplate6getRefEv */
/* RECON: missing 33:26732 dice::hfe::world::AnimatedBundleTemplate::queryInterface */
/* RECON: missing 33:27098 _ZThn48_N4dice3hfe5world22AnimatedBundleTemplate6getRefEv */
/* RECON: missing 33:28655 dice::anim::Skeleton::operator= */
/* RECON: missing 33:31794 _ZThn356_NK4dice3hfe5world22AnimatedBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:32880 dice::hfe::world::AnimatedBundleTemplate::getRef */
/* RECON: missing 33:32950 dice::hfe::world::AnimatedBundleTemplate::queryImplementation */
/* RECON: missing 33:36071 std::vector::operator= */
/* RECON: missing 33:44336 _ZThn48_N4dice3hfe5world22AnimatedBundleTemplate7releaseEv */
/* RECON: missing 33:50614 _ZThn8_N4dice3hfe5world22AnimatedBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:51361 _ZThn356_N4dice3hfe5world22AnimatedBundleTemplate7releaseEv */
/* RECON: missing 33:52523 _ZThn8_NK4dice3hfe5world22AnimatedBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:53891 dice::hfe::world::AnimatedBundleTemplate::createObject */
/* RECON: missing 33:54840 _ZThn356_N4dice3hfe5world22AnimatedBundleTemplate6getRefEv */
/* RECON: missing 33:56481 _ZThn356_N4dice3hfe5world22AnimatedBundleTemplate6addRefEv */
/* RECON: missing 33:57021 _ZThn48_N4dice3hfe5world22AnimatedBundleTemplate6addRefEv */
/* RECON: missing 33:60099 dice::hfe::world::AnimatedBundleTemplate::release */
/* RECON: missing 33:66691 _ZThn8_N4dice3hfe5world22AnimatedBundleTemplate6addRefEv */
