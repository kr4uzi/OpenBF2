/* RECON: partial 33:1462 */ #line 1 "Game/Objects/Game/RemoteControlledObject.cpp"
 
#include <iostream>
#include <string>
#include "RemoteControlledObject.h"

#include "../../../Core/Ids.h"
#include "../../IGameLogic.h"                                 
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../IWeaponObject.h"
#include "../ObjectLayoutAccess.h"                           
#include "../RemoteControlledObjectTemplate.h"

namespace dice {
namespace hfe {

std::string defaultSquadNames[] =
{
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

namespace world {

 
 
 
 
 
RemoteControlledObject::RemoteControlledObject(const RemoteControlledObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_refCount(1)                                                                   
    , m_template(objectTemplate)                                                      
    , m_objectId(-1)                                                                  
    , m_owner(0)                                                                      
    , m_weapon(0)                                                                     
{
}

 
RemoteControlledObject::~RemoteControlledObject() {}                                  

 
void RemoteControlledObject::init()
{
    Bundle::init();
    m_objectId = static_cast<int>(getObjectId());                                     
    m_owner = m_parent;                                                               
    std::list<IObject*> weapons;
    findWeapons(m_owner, weapons);
    if (weapons.begin() != weapons.end())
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
{
    if (m_objectId != -1)
        gameLogic->addRemoteControlledObject(this);                                   
}

void RemoteControlledObject::removeFromGameLogic()
{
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
    int team = 0;
    if (pco)
        team = pco->getTeam();
    return team;
}

void RemoteControlledObject::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
{
    Bundle::handleMessage(message, player, flag);
}


void RemoteControlledObject::addRef()  { ++m_refCount; }

int  RemoteControlledObject::getRef()  { return m_refCount; }

int  RemoteControlledObject::release()
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0)
        delete this;                                                                  
    return left;
}

 
void* RemoteControlledObject::queryInterface(unsigned int iid) const
/* RECON: different 33:12839 */ {
    void* result = const_cast<RemoteControlledObject*>(this);
    if (iid != IID_IBase && iid != IID_IObject)
    {
        result = 0;
        if (iid == io::IID_IConsoleSaveable)
            result = static_cast<io::IConsoleSaveable*>(const_cast<RemoteControlledObject*>(this));
    }
    return result;
}

 
void RemoteControlledObject::initMission(Vec3&)      {}

 
int  RemoteControlledObject::updateMission(float)    { return 0; }
int  RemoteControlledObject::getStatus() const       { return 0; }
static int stub_18(int*) /* RECON: stub 33:18510 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; } void findWeapons(IObject* root, std::list<IObject*>& out)
{
    if (!root)
        return;
    if (object_detail::LayoutAccess::objectTemplate(root) && root->queryInterface(IID_IWeaponObject))
    {
        out.push_back(root);
        return;
    }
    std::list<IObject*> work;
    work.push_back(root);
    while (work.size())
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
