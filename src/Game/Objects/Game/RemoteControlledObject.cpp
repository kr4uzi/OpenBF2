/* RECON: partial 33:1462 */ #line 1 "Game/Objects/Game/RemoteControlledObject.cpp"
 

#include "RemoteControlledObject.h"

#include "../../../Core/Ids.h"
#include "../../IGameLogic.h"                                 
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../IWeaponObject.h"
#include "../ObjectLayoutAccess.h"                           
#include "../RemoteControlledObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
void findWeapons(IObject* root, std::list<IObject*>& out)
/* RECON: different 33:53799 */ {
    if (!root)
        return;
    if (object_detail::LayoutAccess::objectTemplate(root) && root->queryInterface(IID_IWeaponObject))
    {
        out.push_back(root);
        return;
    }
    std::list<IObject*> work;
    work.push_back(root);
    while (!work.empty())
    {
        IObject* node = work.front();
        IObject* child = node->getChild();                                            
        work.pop_front();
        for (; child; child = object_detail::LayoutAccess::sibling(child))            
        {
            if (object_detail::LayoutAccess::objectTemplate(child) && child->queryInterface(IID_IWeaponObject))
            {
                out.push_back(child);
                continue;
            }
            if (!child->queryInterface(IID_IPlayerControlObject))
                work.push_back(child);
        }
    }
}

 
RemoteControlledObject::RemoteControlledObject(const RemoteControlledObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_refCount(1)                                                                   
    , m_template(objectTemplate)                                                      
    , m_objectId(-1)                                                                  
    , m_owner(0)                                                                      
    , m_weapon(0)                                                                     
/* RECON: different 33:43479 33:57550 */ {
}

 
RemoteControlledObject::~RemoteControlledObject() /* RECON: different 33:11062 33:37926 33:61720 */ {}                                  

 
void RemoteControlledObject::addRef()  { ++m_refCount; }
int  RemoteControlledObject::getRef()  { return m_refCount; }
int  RemoteControlledObject::release()
/* RECON: different 33:65259 */ {
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                                                  
    return left;
}

void* RemoteControlledObject::queryInterface(unsigned int iid) const
/* RECON: different 33:12839 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<RemoteControlledObject*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<RemoteControlledObject*>(this));    
    return 0;
}

void RemoteControlledObject::init()
/* RECON: different 33:42003 */ {
    Bundle::init();
    m_objectId = static_cast<int>(getObjectId());                                     
    m_owner = m_parent;                                                               
    std::list<IObject*> weapons;
    findWeapons(m_owner, weapons);
    if (!weapons.empty())
        m_weapon = static_cast<IWeaponObject*>(weapons.front()->queryInterface(IID_IWeaponObject));  
    addToGameLogic();
}


void RemoteControlledObject::destroy(bool force)
{
    removeFromGameLogic();
    SimpleObject::destroy(force);                                                     
}

void RemoteControlledObject::enableCachedObject()
{
    addToGameLogic();
    Bundle::enableCachedObject();
}

void RemoteControlledObject::disableCachedObject()
{
    removeFromGameLogic();
    SimpleObject::disableCachedObject();                                              
}


void RemoteControlledObject::addToGameLogic()
/* RECON: unverified 33:68257 */ {
    if (m_objectId != -1)
        gameLogic->addRemoteControlledObject(this);                                   
}

void RemoteControlledObject::removeFromGameLogic()
/* RECON: unverified 33:28399 */ {
    gameLogic->removeRemoteControlledObject(this);                                    
}

void RemoteControlledObject::setTeam(int)
{
    addToGameLogic();
}

 
int RemoteControlledObject::getTeam() const
/* RECON: different 33:22693 */ {
    IObject* root = getRootParent(this);
    IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(root->queryInterface(IID_IPlayerControlObject));
    return pco ? pco->getTeam() : 0;                                                  
}

 
void RemoteControlledObject::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
{
    Bundle::handleMessage(message, player, flag);
}

 
void RemoteControlledObject::initMission(Vec3&)      {}
int  RemoteControlledObject::updateMission(float)    { return 0; }
int  RemoteControlledObject::getStatus() const       { return 0; }

}  
}  
}  
/* RECON: missing 33:13527 _ZThn8_N4dice3hfe5world30RemoteControlledObjectTemplate6addRefEv */
/* RECON: missing 33:14725 dice::hfe::world::RemoteControlledObjectTemplate::queryInterface */
/* RECON: missing 33:18510 _ZThn8_NK4dice3hfe5world30RemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:20346 _ZThn356_N4dice3hfe5world30RemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:20470 dice::hfe::world::RemoteControlledObjectTemplate::release */
/* RECON: missing 33:21338 dice::hfe::world::RemoteControlledObjectTemplate::addRef */
/* RECON: missing 33:27532 _ZThn8_N4dice3hfe5world30RemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:31847 _ZThn48_N4dice3hfe5world30RemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:36600 _ZThn356_N4dice3hfe5world30RemoteControlledObjectTemplate6addRefEv */
/* RECON: missing 33:37117 _ZThn8_N4dice3hfe5world30RemoteControlledObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:38396 _ZThn356_NK4dice3hfe5world30RemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:39237 dice::hfe::world::RemoteControlledObjectTemplate::getRef */
/* RECON: missing 33:39342 _ZThn356_N4dice3hfe5world30RemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:39570 _ZThn48_NK4dice3hfe5world30RemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:49412 _ZThn8_N4dice3hfe5world30RemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:52162 _ZThn48_N4dice3hfe5world30RemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:68048 _ZThn48_N4dice3hfe5world30RemoteControlledObjectTemplate6addRefEv */
