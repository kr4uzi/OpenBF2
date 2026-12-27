/* RECON: partial 33:1241 */ #line 1 "Game/Objects/Game/DestroyableObject.cpp"
 
#include <iostream>
#include "DestroyableObject.h"


#include "../../../AI/AIInterface/BFKnowledge/IAIObject.h"    
#include "../../../Core/Ids.h"
#include "../DestroyableObjectTemplate.h"
#include "../ObjectTemplate.h"                     
#include "../../../IO/Network/INetworkable.h"     
#include "../../../Scene/Object/ObjectUtil.h"     
#include "../../IGameLogic.h"                      
#include "../../../Physics/ICollisionMesh.h"       
#include "../GameLogicComp/IArmorGLComp.h"         
#include "../ObjectLayoutAccess.h"                 

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
DestroyableObject::DestroyableObject(const DestroyableObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: different 33:23110 33:52884 */ {
    m_refCount = 1;                                   
}

 
DestroyableObject::~DestroyableObject() {}

 
void DestroyableObject::addRef()  { ++m_refCount; }
int  DestroyableObject::getRef()  { return m_refCount; }
int  DestroyableObject::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
void* DestroyableObject::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<DestroyableObject*>(this);
    if (iid == IID_IObject) return const_cast<DestroyableObject*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<DestroyableObject*>(this));    
    return 0;
}

 
 
void DestroyableObject::disableCachedObject()
/* RECON: different 33:18825 */ {
    if (m_aiObject)
        setComponent(ai::IID_IAIObject, 0);
    SimpleObject::disableCachedObject();
}

 
void DestroyableObject::enableCachedObject()
/* RECON: different 33:54927 */ {
    aiObjectCreate();                                 
    hfe::ai::IAIObject* const aiObject =
        static_cast<hfe::ai::IAIObject*>(m_aiObject);  
    Bundle::enableCachedObject();
    if (aiObject)
        aiObject->init();                             
    enableObject(this, false);                        
}

 
 
void DestroyableObject::initNetworkableComp()
{
    const IObjectTemplate* const objectTemplate = getTemplate();
    if (objectTemplate && objectTemplate->getNetworkableInfo().compare("") != 0)
    {
        char debugText[352];
        ISimpleObjectTemplate* simple = static_cast<ISimpleObjectTemplate*>(
            objectTemplate->queryInterface(IID_ISimpleObjectTemplate));
        const unsigned int cid = (!simple || !simple->getHasMobilePhysics())
                                     ? CID_DestroyableObjectNetworkable
                                     : CID_SimpleObjectNetworkable;
        setNetworkableComp(this, cid);
    }
    io::INetworkable* networkable = getNetworkable();
    networkable->m_basePriority = -1.0f;
}

 
 
static inline IArmorGLComp* findArmor(IObject* object)
/* RECON: unverified */ {
    for (IObject* o = object; o; o = object_detail::LayoutAccess::parent(o))
    {
        if (IObjectComponent* comp = object_detail::LayoutAccess::armorComponent(o))
            return static_cast<IArmorGLComp*>(comp);
    }
    return 0;
}

bool DestroyableObject::handleCollision(IObject* other, const Vec3& position, const Vec3& normal,
                                        const Vec3& velocity, int material, int otherMaterial,
                                        CollisionFaceInfo* faceA, CollisionFaceInfo* faceB)
/* RECON: different 33:62112 */ {
    const bool r = Bundle::handleCollision(other, position, normal, velocity, material, otherMaterial,
                                           faceA, faceB);
    IArmorGLComp* const armor = findArmor(this);
    if (!armor)
        return r;
    ICollisionMesh* const mesh =
        static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(this));    
    if (!mesh)
        return r;
    if (gameLogic->isServer() || mesh->hasWreckGeom())                   
    {
        if (armor->isDestroyed() == true)                                
            return mesh ? mesh->hasWreckGeom() : false;
        return r;
    }
    return false;
}


}  
}  
}  

/* RECON: second source of this file record */ #include "Game/Objects/DestroyableObjectTemplate.cpp"
