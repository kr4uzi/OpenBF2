#line 1 "Game/Objects/Item.cpp"
 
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
{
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

 
Item::~Item()
{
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
{
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<Item*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<Item*>(this));
    if (iid == IID_IItemObject)
        return static_cast<IItemObject*>(const_cast<Item*>(this));
    return 0;
}

 
void Item::initNetworkableComp()
{
    const IObjectTemplate* const objectTemplate = getTemplate();       
    if (!objectTemplate)
        return;
    if (objectTemplate->getNetworkableInfo().compare("") != 0)         
        setNetworkableComp(this, CID_ItemNetworkable);
}

 
 
void Item::handlePickup(IPlayer* player, IObject* obj)
{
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

 
void Item::setOwnerId(int ownerId) { m_ownerId = ownerId; }
int  Item::getOwnerId()            { return m_ownerId; }
void Item::setItemType(int type)   { m_itemType = type; }
int  Item::getItemType() const     { return m_itemType; }
bool Item::isEnabled()             { return m_isEnabled; }
int  Item::getTeam()               { return m_team; }

 
 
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
{
    if (itemTemplate()->m_teamChange)
        m_team = team;
}

 
 
int Item::getItemIndex()   { return itemTemplate()->m_itemIndex; }
int Item::getRank() const  { return itemTemplate()->m_rank; }

 
bool Item::isReadyToUse() { return true; }

}  
}  
}  
