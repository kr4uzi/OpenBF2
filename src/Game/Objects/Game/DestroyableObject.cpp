/* RECON: partial 33:1241 */ #line 1 "Game/Objects/Game/DestroyableObject.cpp"
 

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
/* RECON: different 33:63515 */ {
    if (m_template && m_template->getNetworkableInfo().compare("") != 0)
    {
        ISimpleObjectTemplate* simple = static_cast<ISimpleObjectTemplate*>(
            m_template->queryInterface(IID_ISimpleObjectTemplate));
        const unsigned int cid = (simple && simple->getHasMobilePhysics())
                                     ? CID_SimpleObjectNetworkable
                                     : CID_DestroyableObjectNetworkable;
        setNetworkableComp(this, cid);
    }
    io::INetworkable* networkable = getNetworkable();
    networkable->m_basePriority = -1.0f;
}

 
 
bool DestroyableObject::handleCollision(IObject* other, const Vec3& position, const Vec3& normal,
                                        const Vec3& velocity, int material, int otherMaterial,
                                        CollisionFaceInfo* faceA, CollisionFaceInfo* faceB)
/* RECON: different 33:62112 */ {
    const bool r = Bundle::handleCollision(other, position, normal, velocity, material, otherMaterial,
                                           faceA, faceB);
    IArmorGLComp* armor = 0;
    for (IObject* o = this; o; o = object_detail::LayoutAccess::parent(o))
    {
        if (IObjectComponent* comp = object_detail::LayoutAccess::armorComponent(o))    
        {
            armor = static_cast<IArmorGLComp*>(comp);
            break;
        }
    }
    if (!armor)
        return r;
    ICollisionMesh* const mesh =
        static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(this));    
    if (!mesh)
        return r;
    if (gameLogic->isServer() || mesh->hasWreckGeom())                   
    {
        if (armor->isDestroyed() == true)                                
            return mesh->hasWreckGeom();
        return r;
    }
    return false;
}


}  
}  
}  
/* RECON: missing 33:14958 _ZThn8_N4dice3hfe5world25DestroyableObjectTemplate6addRefEv */
/* RECON: missing 33:14995 dice::hfe::world::DestroyableObjectTemplate::getRef */
/* RECON: missing 33:16068 _ZThn356_N4dice3hfe5world25DestroyableObjectTemplate6addRefEv */
/* RECON: missing 33:25206 dice::hfe::world::DestroyableObjectTemplate::getClassID */
/* RECON: missing 33:27635 _ZThn356_NK4dice3hfe5world25DestroyableObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:33702 _ZThn48_N4dice3hfe5world25DestroyableObjectTemplate6getRefEv */
/* RECON: missing 33:34793 _ZThn48_N4dice3hfe5world25DestroyableObjectTemplate6addRefEv */
/* RECON: missing 33:39059 _ZThn8_N4dice3hfe5world25DestroyableObjectTemplate6getRefEv */
/* RECON: missing 33:39931 _ZThn8_N4dice3hfe5world25DestroyableObjectTemplate7releaseEv */
/* RECON: missing 33:40351 dice::hfe::world::DestroyableObjectTemplate::~DestroyableObjectTemplate */
/* RECON: missing 33:41263 dice::hfe::world::DestroyableObjectTemplate::addRef */
/* RECON: missing 33:44158 _ZThn48_N4dice3hfe5world25DestroyableObjectTemplate7releaseEv */
/* RECON: missing 33:44941 dice::hfe::world::DestroyableObjectTemplate::queryInterface */
/* RECON: missing 33:47133 _ZThn356_N4dice3hfe5world25DestroyableObjectTemplate7releaseEv */
/* RECON: missing 33:48659 _ZThn8_N4dice3hfe5world25DestroyableObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:50914 dice::hfe::world::DestroyableObjectTemplate::createObject */
/* RECON: missing 33:53251 _ZThn356_N4dice3hfe5world25DestroyableObjectTemplate6getRefEv */
/* RECON: missing 33:53480 dice::hfe::world::DestroyableObjectTemplate::~DestroyableObjectTemplate */
/* RECON: missing 33:54303 dice::hfe::world::DestroyableObjectTemplate::release */
/* RECON: missing 33:54462 _ZThn8_NK4dice3hfe5world25DestroyableObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:55530 dice::hfe::world::DestroyableObjectTemplate::queryImplementation */
/* RECON: missing 33:65077 _ZThn48_NK4dice3hfe5world25DestroyableObjectTemplate14queryInterfaceEj */
