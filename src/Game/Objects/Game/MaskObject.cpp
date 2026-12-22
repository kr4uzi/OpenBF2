/* RECON: partial 33:1384 */ #line 1 "Game/Objects/Game/MaskObject.cpp"
 
#include "MaskObject.h"
#include "../GeometryPartAccess.h"    
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../../Geom/NativeGeometrySlots.h"
#endif
#include "Soldier.h"
#include "../IPlayer.h"
#include "../../../Animation/BoneAnimation/Skeleton.h"
#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace world {

 
MaskObject::MaskObject(const MaskObjectTemplate* objectTemplate)
    : AnimatedBundle(objectTemplate), m_maskTemplate(objectTemplate), m_geometryPositionInitialized(false)
{
}

 
MaskObject::~MaskObject()
/* RECON: unverified */ {
}

 
void MaskObject::init()
{
    Bundle::init();
    updateFlags(0x1800, 2);
}


MaskObjectType MaskObject::getType() const
{
    return m_maskTemplate->getMaskType();
}

 
 
void MaskObject::handleUpdate(float, unsigned int)
{
    Soldier* soldier = getSoldier();
    if (!m_geometryPositionInitialized && soldier)
    {
        m_geometryPositionInitialized = true;
        updateGeometryPosition(soldier);
    }
    if (!soldier || !soldier->getOccupingPlayer())
    {
        updateFlags(0, 2);
        return;
    }
    if ((soldier->getOccupingPlayer()->getIsGasMaskOn() && getType() == MOTGasMask)
        || (soldier->getOccupingPlayer()->getNightVision() && getType() == MOTNightVisionGoggles))
    {
        updateFlags(2, 0);
        updateGeometryPosition(soldier);
    }
    else
        updateFlags(0, 2);
}

 
void MaskObject::handleVisualUpdate(float deltaTime, float interpolation)
{
    AnimatedBundle::handleVisualUpdate(deltaTime, interpolation);
}

 
void MaskObject::updateGeometryPosition(Soldier* soldier)
/* RECON: different 33:44638 */ {
    if (m_geometry)
    {
        anim::Skeleton* skeleton = soldier->getCollisionSkeleton(soldier->getPose());
         
         
#if defined(_MSC_VER)
        typedef void (__thiscall* GeometryPoseFn)(void*, void*, int);
        const unsigned int slot = 0x54 / 4;
        ((GeometryPoseFn)((*reinterpret_cast<void***>(m_geometry))[slot]))(
            m_geometry, skeleton->m_transforms, skeleton->m_boneCount);
#else
        geometry_part::setBoneTransforms(m_geometry, skeleton->m_transforms, skeleton->m_boneCount);    
#endif
    }
}

 
Soldier* MaskObject::getSoldier() const
/* RECON: different 33:47993 */ {
    if (m_parent)
    {
        if (m_parent->getTemplate()->getClassID() == CID_SoldierTemplate)
            return static_cast<Soldier*>(m_parent);
        if (m_parent->getParent()
            && m_parent->getParent()->getTemplate()->getClassID() == CID_SoldierTemplate)
            return static_cast<Soldier*>(m_parent->getParent());
    }
    return 0;
}

}  
}  
}  
/* RECON: missing 33:12168 dice::hfe::world::MaskObjectTemplate::~MaskObjectTemplate */
/* RECON: missing 33:24699 _ZThn8_N4dice3hfe5world18MaskObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:31399 dice::hfe::world::MaskObjectTemplate::queryImplementation */
/* RECON: missing 33:32739 dice::hfe::world::MaskObjectTemplate::~MaskObjectTemplate */
/* RECON: missing 33:67690 dice::hfe::world::MaskObjectTemplate::getClassID */
