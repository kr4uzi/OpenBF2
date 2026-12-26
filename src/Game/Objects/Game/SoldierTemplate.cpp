/* RECON: partial 33:1623 */ #line 1 "Game/Objects/Game/SoldierTemplate.cpp"
 
 
 
#include <iostream>
#include "SoldierTemplate.h"

#include "../../../Animation/BoneAnimation/Skeleton.h"
#include "../../../Sound/SoldierSound.h"
#include "../../../Core/ContentError.h"
#include "../../../Core/Ids.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"

namespace dice {
namespace hfe {
namespace world {

 
bool SoldierTemplate::m_drawSkeleton;
bool SoldierTemplate::m_drawCollision;
int SoldierTemplate::m_debugCharacterMode;

Vec3 zeroVec(0.0f, 0.0f, 0.0f);

 
 
 
 
SoldierTemplate::~SoldierTemplate()
/* RECON: different 33:39401 33:49962 33:55710 */ {
    releaseAnimation();
}

 
 
 
void SoldierTemplate::addRef()
{
    ++m_refCount3;
}

int SoldierTemplate::getRef()
{
    return m_refCount3;
}

int SoldierTemplate::release()
{
    int remaining = m_refCount3; --remaining; m_refCount3 = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
 
 
void SoldierTemplate::resolveTemplateCache() const
/* RECON: unverified */ {
    if (!m_unresolved208)
        m_unresolved208 = objectTemplateManager->getTemplate(m_unresolved204);
}

 
void SoldierTemplate::templateInitialize()
{
    SoldierSound::initTemplates(this);
}

 
 
void* SoldierTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:45472 */ {
    if (iid == IID_ISoldierTemplate)
        return static_cast<ISoldierTemplate*>(const_cast<SoldierTemplate*>(this));
    return BundleTemplate::queryInterface(iid);
}

 
void SoldierTemplate::setNameTagOffset(Vec3 value)
/* RECON: different 33:30437 */ {
    m_nameTagOffset = value;
}

 
void SoldierTemplate::setRidingWithOffset(Vec3 value)
/* RECON: different 33:50209 */ {
    m_ridingWithOffset = value;
}

 
 
bool SoldierTemplate::makeScript(io::IStream*)
/* RECON: different 33:53110 */ {
     
     
     
    reportContentError("Game/Objects/Game/SoldierTemplate.cpp", 74,
        "SoldierTemplate doesn't have makeScript implemented. Save failed...", getName());
    return false;
}

 
 
 
void SoldierTemplate::setSkeletonCollisionBone(const std::string& name, int material,
                                                const Vec3& offset, float radius, float length)
/* RECON: different 33:37114 */ {
    if (m_skeleton3P)
        m_skeleton3P->setSkeletonCollisionBone(name, material, offset, radius, length);
}

}  
}  
}  
/* RECON: missing 33:53745 dice::hfe::world::SoldierTemplate::queryImplementation */
/* RECON: missing 33:54897 dice::hfe::world::SoldierTemplate::getClassID */
