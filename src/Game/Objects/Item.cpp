/* RECON: partial 33:1319 */ #line 1 "Game/Objects/Item.cpp"
#include <iostream>
#include "Item.h"

#include "../../Core/Ids.h"                  
#include "../../IO/Console/IConsoleSaveable.h"
#include "IItemContainerObject.h"            
#include "IObjectTemplate.h"                 
#include "IPlayer.h"                         
#include "ItemTemplate.h"
#include "../../Scene/Object/ObjectUtil.h"   

namespace dice {
namespace hfe {
namespace world {

const ItemTemplate* Item::itemTemplate() const
/* RECON: unverified */ {
    return static_cast<const ItemTemplate*>(getTemplate());           
}

 
 
Item::Item(const ItemTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_itemRefCount(1)
    , m_ownerId(-1)
    , m_itemType(objectTemplate->m_itemType)
    , m_isEnabled(true)
    , m_team(objectTemplate->m_team)
{
}

 
void Item::handlePickup(IPlayer* player, IObject* obj)
/* RECON: different 33:29912 */ {
    const ItemTemplate* const objectTemplate = itemTemplate();
    setOwnerId(player->getId());                                       
    IItemContainerObject* container = 0;
    if (obj)
        container = static_cast<IItemContainerObject*>(
            obj->queryInterface(IID_IItemContainerObject));
    container->addItem(this, objectTemplate->m_itemIndex);             
}

 
void Item::handleDrop(IPlayer*  , IObject* obj)
{
    setOwnerId(-1);
    const int index = static_cast<int>(getObjectId());                 
    IItemContainerObject* container = 0;
    if (obj)
        container = static_cast<IItemContainerObject*>(
            obj->queryInterface(IID_IItemContainerObject));
    container->removeItem(index);                                      
}
bool Item::enableItem()
{
    if (m_isEnabled)
        return false;
    m_isEnabled = true;
    updateFlags(0, 1);                                                           
    setUpdateFrequencyType(static_cast<UpdateFreqencyType>(0));                   
    return true;
}

 
 
 
void Item::disableItem()
{
    if (!m_isEnabled)
        return;
    m_isEnabled = false;
    updateFlags(1, 0);                                                           
}

 
 
void Item::setTeam(int team)
/* RECON: different 33:44359 */ {
    if (itemTemplate()->m_teamChange)
        m_team = team;
}

 
void Item::initNetworkableComp()
/* RECON: different 33:49585 */ {
    const IObjectTemplate* const objectTemplate = getTemplate();       
    if (!objectTemplate)
        return;
    if (objectTemplate->getNetworkableInfo().compare("") != 0)         
        setNetworkableComp(this, CID_ItemNetworkable);
}

 
 
int Item::getItemIndex()   /* RECON: different 33:67820 */ { return itemTemplate()->m_itemIndex; }

 
 
int Item::getRank() const  /* RECON: different 33:20201 */ { return itemTemplate()->m_rank; }

static int stub_10(int*) /* RECON: stub 33:37996 */ { int a[40]; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
Item::~Item()
/* RECON: unverified */ {
}
void Item::addRef()  { ++m_itemRefCount; }
int  Item::getRef()  { return m_itemRefCount; }
int Item::release()
{
    int refs = m_itemRefCount; --refs; m_itemRefCount = refs;
    if (refs == 0)
        delete this;
    return refs;
}
void* Item::queryInterface(unsigned int iid) const
/* RECON: different 33:60376 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<Item*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<Item*>(this));
    if (iid == IID_IItemObject)
        return static_cast<IItemObject*>(const_cast<Item*>(this));
    return 0;
}
void Item::setOwnerId(int ownerId) { m_ownerId = ownerId; }

 
 
int  Item::getOwnerId()            { return m_ownerId; }

 
 
void Item::setItemType(int type)   { m_itemType = type; }

 
 
int  Item::getItemType() const     { return m_itemType; }

 
 
bool Item::isEnabled()             { return m_isEnabled; }
int  Item::getTeam()               { return m_team; }

 
bool Item::isReadyToUse() { return true; }

}  
}  
}  
/* RECON: missing 33:12021 dice::hfe::world::ItemTemplate::queryInterface */
/* RECON: missing 33:12267 _ZThn380_N4dice3hfe5world12ItemTemplate11setItemTypeEi */
/* RECON: missing 33:15726 dice::hfe::world::ItemTemplate::queryImplementation */
/* RECON: missing 33:15851 _ZThn380_N4dice3hfe5world12ItemTemplate6addRefEv */
/* RECON: missing 33:15911 _ZThn48_N4dice3hfe5world12ItemTemplate6addRefEv */
/* RECON: missing 33:17055 _ZThn380_N4dice3hfe5world12ItemTemplate12setItemIndexEi */
/* RECON: missing 33:18205 dice::hfe::world::ItemTemplate::addRef */
/* RECON: missing 33:18264 dice::hfe::world::ItemTemplate::getItemIndex */
/* RECON: missing 33:18944 dice::hfe::world::ItemTemplate::getClassID */
/* RECON: missing 33:23848 dice::hfe::world::ItemTemplate::setItemType */
/* RECON: missing 33:27147 _ZThn380_NK4dice3hfe5world12ItemTemplate12getItemIndexEv */
/* RECON: missing 33:30450 _ZThn48_NK4dice3hfe5world12ItemTemplate14queryInterfaceEj */
/* RECON: missing 33:33704 dice::hfe::world::ItemTemplate::~ItemTemplate */
/* RECON: missing 33:36657 _ZThn356_NK4dice3hfe5world12ItemTemplate14queryInterfaceEj */
/* RECON: missing 33:40672 _ZThn8_NK4dice3hfe5world12ItemTemplate14queryInterfaceEj */
/* RECON: missing 33:41950 dice::hfe::world::ItemTemplate::getRef */
/* RECON: missing 33:42567 _ZThn356_N4dice3hfe5world12ItemTemplate6addRefEv */
/* RECON: missing 33:42778 dice::hfe::world::ItemTemplate::getTeam */
/* RECON: missing 33:42904 _ZThn48_N4dice3hfe5world12ItemTemplate6getRefEv */
/* RECON: missing 33:43271 dice::hfe::world::ItemTemplate::getTeamChange */
/* RECON: missing 33:43485 _ZThn8_N4dice3hfe5world12ItemTemplate7releaseEv */
/* RECON: missing 33:44645 _ZThn380_N4dice3hfe5world12ItemTemplate7releaseEv */
/* RECON: missing 33:47749 dice::hfe::world::ItemTemplate::setTeamChange */
/* RECON: missing 33:47797 _ZThn356_N4dice3hfe5world12ItemTemplate6getRefEv */
/* RECON: missing 33:48746 _ZThn8_N4dice3hfe5world12ItemTemplate6getRefEv */
/* RECON: missing 33:49233 dice::hfe::world::ItemTemplate::release */
/* RECON: missing 33:52512 _ZThn48_N4dice3hfe5world12ItemTemplate7releaseEv */
/* RECON: missing 33:53244 dice::hfe::world::ItemTemplate::setTeam */
/* RECON: missing 33:53474 dice::hfe::world::ItemTemplate::createObject */
/* RECON: missing 33:56235 _ZThn356_N4dice3hfe5world12ItemTemplate7releaseEv */
/* RECON: missing 33:56805 _ZThn380_N4dice3hfe5world12ItemTemplate6getRefEv */
/* RECON: missing 33:59241 _ZThn8_N4dice3hfe5world12ItemTemplate6addRefEv */
/* RECON: missing 33:60710 dice::hfe::world::ItemTemplate::~ItemTemplate */
/* RECON: missing 33:61123 _ZThn380_NK4dice3hfe5world12ItemTemplate14queryInterfaceEj */
/* RECON: missing 33:64035 _ZThn380_NK4dice3hfe5world12ItemTemplate11getItemTypeEv */
/* RECON: missing 33:64674 dice::hfe::world::ItemTemplate::getItemType */
/* RECON: missing 33:66921 dice::hfe::world::ItemTemplate::setItemIndex */
