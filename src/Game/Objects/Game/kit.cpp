/* RECON: partial 33:1332 */ #line 1 "Game/Objects/Game/kit.cpp"
#include <iostream>
#include "Kit.h"

#include <cstdio>
#include <cstdlib>

#include "KitTemplate.h"
#include "../IItemTemplate.h"
#include "../../../Core/Debug.h"                   
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"              
#include "../../../Math/Mat4.h"
#include "../../../Scene/Object/ObjectManager.h"   
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectUtil.h"      
#include "../../IGame.h"                           
#include "../IItemContainerObject.h"
#include "../IObjectTemplate.h"
#include "../IPlayer.h"
#include "../ItemContainerTemplate.h"
#include "../GeometryPartAccess.h"                 
#include "../ObjectLayoutAccess.h"                 
#include <cstdlib>                                 
#include <set>                                     
#if defined(_MSC_VER)
#include <intrin.h>                                
#endif

namespace dice {
namespace hfe {
namespace world {

Vec3 zeroVec(0.0f, 0.0f, 0.0f);

namespace {

 
 
void findTemplateChildsOfType(std::vector<BundleTemplate::TemplateInfo*>& children,
                             std::vector<IObjectTemplate*>& out,
                             unsigned int classId, unsigned int interfaceId)
/* RECON: unverified */ {
    for (std::vector<BundleTemplate::TemplateInfo*>::iterator it = children.begin();
         it != children.end(); ++it)
    {
        IObjectTemplate* const objectTemplate = objectTemplateManager->getTemplate((*it)->m_templateName);
        if (!objectTemplate)
        {
             
#if defined(_WIN32)
            __debugbreak();
            continue;
#else
            std::abort();
#endif
        }
        if ((!classId && !interfaceId) || objectTemplate->queryInterface(interfaceId) ||
            objectTemplate->getClassID() == classId)
            out.push_back(objectTemplate);
    }
}

 
 
#ifdef _MSC_VER
typedef int  (__thiscall *GeometryGetIntFn)(void*);
typedef void (__thiscall *GeometrySetIntFn)(void*, int);
typedef void (__thiscall *GeometrySetBoneTransformsFn)(void*, const Mat4*, unsigned int);
const unsigned int kGeometrySetGeomIndexSlot     = 0x6C;
const unsigned int kGeometryGetGeomIndexSlot     = 0x70;
const unsigned int kGeometryGetGeomCountSlot     = 0x74;
const unsigned int kGeometrySetBoneTransformsSlot = 0x54;
#endif
 

int geometryGetGeomCount(void* geometry)
/* RECON: unverified */ {
    if (!geometry)
        return 0;
#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    return ((GeometryGetIntFn)(
        vtable[kGeometryGetGeomCountSlot / 4]))(geometry);
#else
    return geometry_part::getSubgeomCount(geometry);
#endif
}

int geometryGetGeomIndex(void* geometry)
/* RECON: unverified */ {
    if (!geometry)
        return 0;
#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    return ((GeometryGetIntFn)(
        vtable[kGeometryGetGeomIndexSlot / 4]))(geometry);
#else
    return geometry_part::getSubgeom(geometry);
#endif
}

void geometrySetGeomIndex(void* geometry, int index)
/* RECON: unverified */ {
    if (!geometry)
        return;
#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    ((GeometrySetIntFn)(
        vtable[kGeometrySetGeomIndexSlot / 4]))(geometry, index);
#else
    geometry_part::setSubgeom(geometry, index);
#endif
}


 
 
void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, unsigned int boneCount)
/* RECON: unverified */ {
    if (!geometry)
        return;
#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    ((GeometrySetBoneTransformsFn)(
        vtable[kGeometrySetBoneTransformsSlot / 4]))(geometry, transforms, boneCount);
#else
    geometry_part::setBoneTransforms(geometry, transforms, static_cast<int>(boneCount));
#endif
}

 
 
 
 
void removeAllKitItems(IObject* object)
/* RECON: unverified */ {
    for (IObject* child = object->getChild(); child; )                      
    {
        IObject* const next = child->getSibling();                          
        if (child->getTemplate()->getClassID() == CID_ItemContainerTemplate)
            removeAllKitItems(child);
        else
            object->removeChild(child);                                     
        child = next;
    }
}

}  

 
int KitTemplate::getHighestUnlockLevel()
/* RECON: different 33:56022 */ {
    int highest = 0;
    std::vector<IObjectTemplate*> children;
    findTemplateChildsOfType(m_templateInfos, children, CID_ItemContainerTemplate, 0);
    for (std::vector<IObjectTemplate*>::iterator it = children.begin(); it != children.end(); ++it)
    {
        ItemContainerTemplate* const container = static_cast<ItemContainerTemplate*>(
            (*it)->queryImplementation(CID_ItemContainerTemplate));  
        if (container->m_unlockLevel > highest)
            highest = container->m_unlockLevel;
    }
    return highest;
}

const KitTemplate* Kit::kitTemplate() const /* RECON: unverified */ { return m_kitTemplate; }
 
 
std::vector<IObjectTemplate*>* KitTemplate::getUnlockItems(int level)
/* RECON: different 33:41409 */ {
    m_unlockItems.resize(0, static_cast<IObjectTemplate*>(0));
    if (!level) {
        std::vector<IObjectTemplate*> children;
        findTemplateChildsOfType(m_templateInfos, children, 0, IID_IItemTemplate);
        for (__typeof__(children.begin()) it = children.begin(); it != children.end(); ++it) {
            IItemTemplate* const item = static_cast<IItemTemplate*>(
                (*it)->queryInterface(IID_IItemTemplate));
            if (item && item->getItemIndex() >= 0)
                m_unlockItems.push_back(*it);
        }
    } else {
        std::vector<IObjectTemplate*> containers;
        findTemplateChildsOfType(m_templateInfos, containers, CID_ItemContainerTemplate, 0);
        ItemContainerTemplate* selected = 0;
        for (__typeof__(containers.begin()) it = containers.begin(); it != containers.end(); ++it) {
            ItemContainerTemplate* const container = static_cast<ItemContainerTemplate*>(*it);
            if (container->m_unlockLevel == level) {
                selected = container;
                break;
            }
        }
        if (selected) {
            std::vector<IObjectTemplate*> children;
            findTemplateChildsOfType(selected->m_templateInfos, children, 0, IID_IItemTemplate);
            if (!children.empty())
                for (__typeof__(children.begin()) it = children.begin(); it != children.end(); ++it)
                    m_unlockItems.push_back(*it);
        }
    }
    return &m_unlockItems;
}

Kit::~Kit() // [CHOSEN, not recovered] placed here only for register state
/* RECON: different 33:21450 33:28348 */ {
}



static int stub_9(int*) /* RECON: stub */ { int a[40]; stub_9(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_9(a); } return x+y+z; }  
Kit::Kit(const KitTemplate* objectTemplate)
    : Item(objectTemplate)
    , m_partOwners()
    , m_itemContainers()
    , m_recycleBin(0)
    , m_currentAbility(objectTemplate->m_abilityRestoreRate != -1.0f ? 1.0f : -1.0f)
    , m_chosenUnlockLevel(-1)
    , m_geomIndex(objectTemplate->m_defaultGeomIndex)
    , m_defaultGeomIndex(objectTemplate->m_defaultGeomIndex)
    , m_dropGeomIndex(objectTemplate->m_dropGeom)
    , m_kitTemplate(objectTemplate)
{
}



void Kit::init()
{
    Bundle::init();
    setGeomIndex(-1);

    IObject* child = getChild();
    if (!child)
    {
        std::abort();
        Debug(DEBUGTYPE_6, __FILE__, __LINE__) << "Kit has no parts!"; // [CHOSEN, not recovered] guessed unreachable message after abort
    }
    for (; child; child = child->getSibling()) // [CHOSEN, not recovered] loop form with empty init chosen
    {
        if (child->getTemplate()->getClassID() != CID_MaskObjectTemplate)
            child->updateFlags(1, 0);
        if (child)
        {
            IItemObject* const item =
                static_cast<IItemObject*>(child->queryInterface(IID_IItemObject));
            if (item && checkIfPartExists(child, item->getItemIndex()))
            {
                std::abort();
                Debug(DEBUGTYPE_6, __FILE__, __LINE__) << "Kit part already exists!"; // [CHOSEN, not recovered] guessed unreachable message after abort
            }
        }
        child->updateFlags(0, 256);
        ::dice::hfe::world::updateFlagsRecursive(child, 0, 0x100u);
        if (child->getTemplate()->getClassID() == CID_ItemContainerTemplate)
        {
            std::vector<IObject*> parts;
            m_itemContainers.insert(std::make_pair(child, parts));
            for (IObject* part = child->getChild();
                 part && part->queryInterface(IID_IKitPart);
                 part = part->getSibling())
            {
                part->updateFlags(1, 0);
                part->updateFlags(0, 256);
                ::dice::hfe::world::updateFlagsRecursive(part, 0, 0x100u);
                m_partOwners.insert(std::make_pair(part, child));
            }
            continue; // [CHOSEN, not recovered] redundant jump, only changes register choice
        }
        else
        {
            m_partOwners.insert(std::make_pair(child, static_cast<IObject*>(0)));
        }
    }

    for (std::map<IObject*, std::vector<IObject*> >::iterator container = m_itemContainers.begin();
         container != m_itemContainers.end(); container++)
    {
        const std::list<std::string>& items =
            static_cast<const ItemContainerTemplate*>(container->first->getTemplate())->m_items;
        for (std::list<std::string>::const_iterator name = items.begin(); name != items.end(); name++)
        {
            const std::string& itemName = *name;
            for (std::map<IObject*, IObject*>::iterator part = m_partOwners.begin();
                 part != m_partOwners.end(); part++)
            {
                IObject* object = part->first;
                if (!compareIgnoreCase(object->getTemplate()->getName(), itemName))
                    container->second.push_back(object);
            }
        }
    }
    IObjectTemplate* recycleBinTemplate =
        objectTemplateManager->getTemplate(std::string("recycle bin"),       
                                           CID_ItemContainerTemplate);
    if (!recycleBinTemplate)
        recycleBinTemplate = objectTemplateManager->createTemplate(          
            CID_ItemContainerTemplate, std::string("recycle bin"));
    m_recycleBin = recycleBinTemplate->createObject();                       
    addChild(m_recycleBin);                                                  
    m_recycleBin->updateFlags(1, 0);

    updateUnlockStatus();
    updateGeometry(false);
}

 
 
 
void Kit::updateUnlockStatus()
/* RECON: different 33:35719 */ {
    removeAllKitItems(this);

    std::set<IObject*> unlockedContainers;
    std::set<IObject*> unlockedParts;

    for (std::map<IObject*, std::vector<IObject*> >::iterator it = m_itemContainers.begin();
         it != m_itemContainers.end(); ++it)
    {
        IObject* const container = it->first;
        if (container->getTemplate()->getClassID() != CID_ItemContainerTemplate)
            std::abort();                                                    
        const ItemContainerTemplate* const containerTemplate =
            static_cast<const ItemContainerTemplate*>(container->getTemplate());
        if (m_chosenUnlockLevel >= containerTemplate->m_unlockLevel)
        {
            unlockedContainers.insert(container);
            unlockedParts.insert(it->second.begin(), it->second.end());
        }
    }

    std::map<int, IObject*> placedByItemIndex;

    for (std::map<IObject*, IObject*>::iterator it = m_partOwners.begin();
         it != m_partOwners.end(); ++it)
    {
        IObject* const part  = it->first;
        IObject* const owner = it->second;

        bool use = true;
        if (unlockedParts.find(part) != unlockedParts.end()
            || (owner && unlockedContainers.find(owner) == unlockedContainers.end()))
            use = false;

        IItemObject* itemFace = 0;
        if (part)
            itemFace = static_cast<IItemObject*>(part->queryInterface(IID_IItemObject));

        if (use && itemFace && part->queryInterface(IID_IKitPart))
        {
            const std::map<int, IObject*>::iterator placed =
                placedByItemIndex.find(itemFace->getItemIndex());
            if (placed != placedByItemIndex.end())
            {
                IObject* const existing =
                    placedByItemIndex.find(itemFace->getItemIndex())->second;    
                if (m_partOwners.find(existing)->second)                         
                {
                    use = false;                                                 
                }
                else
                {
                    removeChild(existing);                                       
                    m_recycleBin->addChild(existing);
                }
            }
        }

        if (part->getParent())                                                   
            std::abort();                                                        

        if (use)
        {
            addChild(part);
            if (itemFace && part->queryInterface(IID_IKitPart))
                placedByItemIndex[itemFace->getItemIndex()] = part;
        }
        else
        {
            m_recycleBin->addChild(part);
        }
    }
}

 
 
 
 
 
 
void Kit::handleDrop(IPlayer*  , IObject* obj)
/* RECON: different 33:14793 */ {
    updateFlags(0, 1);
    if (getParent())
    {
        obj->removeChild(this);
        if (getParent())
            std::abort();                                                     
    }
     
     
     
    setGeometry(this, const_cast<KitTemplate*>(
                          static_cast<const KitTemplate*>(getTemplate()))->getGeometry());
    m_defaultGeomIndex = kitTemplate()->m_defaultGeomIndex;
    m_geomIndex        = m_defaultGeomIndex;
    updateGeometry(false);
    enableItem();
    setOwnerId(-1);
}

 
static int stub_15(int*) /* RECON: stub 33:23256 */ { int a[40]; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
bool Kit::enableItem()
{
    if (getParent())
    {
        std::abort();
        Debug(DEBUGTYPE_6, "Game/Objects/Game/kit.cpp", 470) << "Kit already has a parent!";
    }
    if (isEnabled())                                                          
        return false;

    Item::enableItem();
    setGeomIndex(-1);
    const KitTemplate* const objectTemplate =
        static_cast<const KitTemplate*>(getTemplate());                       
    if (game->queryInterface(IID_IGameServer))
        objectManager->postMessage(this, static_cast<TemplateMessage>(29),    
                                   objectTemplate->m_timeToLiveAfterDeath);
    return true;
}

void Kit::disableItem()
{
    Item::disableItem();
    if (game->queryInterface(IID_IGameServer))
        objectManager->removeAllMessagesTo(this);                             
}

 
 
void Kit::handleMessage(TemplateMessage message, IPlayer*  , bool  )
{
    if (message != static_cast<TemplateMessage>(24) && message != static_cast<TemplateMessage>(29))
        return;
    if (!getChild())
        return;
    if (!game->queryInterface(IID_IGameServer))
        return;
    game->destroyObject(this);                                                
}

 
 
 
void Kit::handlePickup(IPlayer* player, IObject* obj)
{
    if (getParent())
    {
        std::abort();
        Debug(DEBUGTYPE_6, __FILE__, __LINE__) << "Kit already has a parent!";
    }
    if (obj->getTemplate()->getClassID() != CID_SoldierTemplate)
        return;

    if (m_chosenUnlockLevel == -1 && player)
    {
        m_chosenUnlockLevel = player->getChosenUnlockLevel(player->getKit(), player->getTeam());
        updateUnlockStatus();
    }

    giveSoldierKitItems(obj, player);

    {
        const std::string& soldierName = obj->getTemplate()->getName();
        const std::string& kitName = getTemplate()->getName();

        const std::string& geometryName =
            soldierName.substr(0, soldierName.find('_') + 1) + "Kits";
        const std::string& replacementName =
            soldierName.substr(0, soldierName.find('_') + 1)
            + kitName.substr(kitName.find('_') + 1);

        setGeometry(this, geometryName);
        if (const IObjectTemplate* const replacement =
                objectTemplateManager->getTemplate(replacementName))
        {
            const int geom = static_cast<const KitTemplate*>(replacement)->m_defaultGeomIndex;
            m_defaultGeomIndex = geom;
            m_geomIndex        = geom;
        }
    }

    if (player)
        setOwnerId(player->getId());

    updateGeometry(true);

    if (getParent() == obj)
        std::abort();
    if (getParent())
    {
        std::abort();
        Debug(DEBUGTYPE_6, __FILE__, __LINE__) << "Kit already has a parent!";
    }
    obj->addChild(this);
    setRelativeTransformation(Mat4::getIdentity());
    disableItem();
}

static int stub_18(int*) /* RECON: stub 33:35719 */ { int a[40]; a[0] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }  
void Kit::giveSoldierKitItems(IObject* soldier, IPlayer* player)
{
    for (IObject* child = getChild(); child; )
    {
        IObject* const next = child->getSibling();
        const unsigned int classId = child->getTemplate()->getClassID();
        if (classId != CID_ItemContainerTemplate && classId != CID_MaskObjectTemplate)
            addObjectToSoldier(soldier, player, child);
        child = next;
    }
}

void Kit::addObjectToSoldier(IObject* soldier, IPlayer* player, IObject* obj)
{
    if (obj && obj->queryInterface(IID_IItemObject))
    {
        if (soldier)
            soldier->queryInterface(IID_IItemContainerObject);

        obj->getParent()->removeChild(obj);
        IItemObject* const item =
            static_cast<IItemObject*>(obj->queryInterface(IID_IItemObject));
        item->handlePickup(player, soldier);
    }
    else
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/kit.cpp", 529) << "Unknown part in kit!";
    }
}

 
 
 
 
 
void Kit::initNetworkableComp()
{
    const IObjectTemplate* const objectTemplate = getTemplate();              
    if (!objectTemplate)
        return;
    if (objectTemplate->getNetworkableInfo().empty())
    {
        std::abort();
        Debug(DEBUGTYPE_6, __FILE__, __LINE__) << "Kit has no networkable info"; // [CHOSEN, not recovered] invented unreachable message after abort
    }
    if (!objectTemplate->getNetworkableInfo().empty()
        && !setNetworkableComp(this, CID_KitNetworkable))
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/kit.cpp", 544).getStream()
            << formatString("Failed to create KitNetworkable");
    }
}

 
 
 
 
 
void Kit::disableCachedObject()
{
    m_chosenUnlockLevel = -1;
    const KitTemplate* const objectTemplate = m_kitTemplate;                  
    m_currentAbility = (objectTemplate->m_abilityRestoreRate != -1.0f) ? 1.0f : -1.0f;
    m_geomIndex = objectTemplate->m_defaultGeomIndex;
    updateUnlockStatus();
    SimpleObject::disableCachedObject();
}

 
 
void Kit::updateGeometry(bool pickedUp)
/* RECON: different 33:22461 */ {
    void* const geometry = object_detail::LayoutAccess::geometry(this);       
    if (!geometry)
        return;

    int wanted;
    if (pickedUp)
    {
        if (geometryGetGeomCount(geometry) <= m_geomIndex)
        {
            m_geomIndex = m_kitTemplate->m_defaultGeomIndex;
            return;
        }
        wanted = m_geomIndex;
    }
    else
    {
         
         
        geometrySetBoneTransforms(geometry, 0, 0u);
        if (geometryGetGeomCount(geometry) <= m_dropGeomIndex)
            return;
        wanted = m_dropGeomIndex;
    }
    if (geometryGetGeomIndex(geometry) != wanted)
        geometrySetGeomIndex(geometry, wanted);
}

 
 
void Kit::setGeomIndex(int index)
{
    const int previous = m_geomIndex;
    if (index == -1)
        m_geomIndex = m_defaultGeomIndex;
    else
        m_geomIndex = index;
    if (previous != m_geomIndex)
        updateGeometry(getParent() != 0);
}

 
 
bool Kit::checkIfPartExists(IObject* skip, int itemIndex) const
/* RECON: different 33:13952 */ {
    for (IObject* child = getChild(); child; child = child->getSibling())
    {
        if (child == skip)
            continue;
        if (IItemObject* const item =
                static_cast<IItemObject*>(child->queryInterface(IID_IItemObject)))
        {
            if (item->getItemIndex() == itemIndex)
                return true;
        }
    }
    return false;
}

 
void Kit::updateAbility()
{
    const KitTemplate* const objectTemplate =
        static_cast<const KitTemplate*>(getTemplate());
    if (objectTemplate->m_abilityRestoreRate != -1.0f)
    {
        float ability = m_currentAbility + objectTemplate->m_abilityUpdate;
        if (ability > 1.0f)
            ability = 1.0f;
        m_currentAbility = ability;
    }
}

float Kit::getAbilityUpdate() const
{
    return static_cast<const KitTemplate*>(getTemplate())->m_abilityUpdate;
}

float Kit::getCurrentAbility() const     { return m_currentAbility; }
void  Kit::setCurrentAbility(float a)    { m_currentAbility = a; }

 
bool Kit::taxAbility(float cost)
{
    if (m_currentAbility >= cost)
    {
        m_currentAbility -= cost;
        return true;
    }
    return false;
}

 
unsigned int Kit::getCreationIndex() const
{
    return static_cast<unsigned int>(m_kitTemplate->m_creationIndex);
}

 
std::vector<std::pair<std::string, VehicleMod> >* Kit::getKitVehicleMods()
{
    return &const_cast<KitTemplate*>(
        static_cast<const KitTemplate*>(getTemplate()))->m_kitVehicleMods;
}

 
int Kit::getType() const
{
    return static_cast<const KitTemplate*>(getTemplate())->getKitType();
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:1339 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:14388 dice::hfe::world::KitTemplate::~KitTemplate */
/* RECON: missing 33:21102 dice::hfe::world::KitTemplate::getClassID */
/* RECON: missing 33:38039 _ZThn8_N4dice3hfe5world11KitTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:41971 std::__uninitialized_copy_aux */
/* RECON: missing 33:45477 dice::hfe::world::KitTemplate::~KitTemplate */
/* RECON: missing 33:51528 dice::hfe::world::KitTemplate::queryImplementation */
/* RECON: missing 33:53170 _ZThn356_N4dice3hfe5world11KitTemplate11addTemplateERKSs */
/* RECON: missing 33:63533 std::vector::_M_insert_aux */
