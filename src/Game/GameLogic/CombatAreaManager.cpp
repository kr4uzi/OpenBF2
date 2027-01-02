/* RECON: partial 33:958 */ #line 1 "Game/GameLogic/CombatAreaManager.cpp"
#include <iostream>
#include "CombatAreaManager.h"
#include "CombatArea.h"
#include "../Objects/IPlayer.h"
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"                  
#include "../Objects/IPlayerControlObjectTemplate.h"     
#include "../Objects/ObjectLayoutAccess.h"               
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"           
#include "../../Physics/HeightmapCluster.h"    
#include "../../Physics/Heightmap.h"           
#include "../../Core/Debug.h" // [CHOSEN, not recovered] declaration for guessed diagnostic
namespace dice {
namespace hfe {

namespace world { extern IBase* heightmapCluster; }    

CombatAreaManager* CombatAreaManager::m_instance = 0;    

 
 
 
CombatAreaManager::CombatAreaManager()
    : m_activeArea(0)
    , m_areas()
    , m_useCombatAreas(false)           
    , m_defaultTimeAllowedOutside(10.0f)
    , m_defaultDamage(20.0f)
    , m_vehicleDamage()
    , m_vehicleTimers()
/* RECON: different 33:41655 33:51614 */ {
    m_vehicleTimers.insert(std::make_pair(static_cast<world::VehicleCategory>(0), 10.0f));
    m_vehicleTimers.insert(std::make_pair(static_cast<world::VehicleCategory>(2), 10.0f));

    if (!m_instance)                    
        m_instance = this;
}

static int stub_1(int*) /* RECON: stub 33:41655 */ { int a[40]; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
CombatAreaManager::~CombatAreaManager()
{
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        CombatArea* area = m_areas[i];
        if (area)
            delete area;
    }
    m_areas.erase(m_areas.begin(), m_areas.end());

    if (m_instance == this)                                    
        m_instance = 0;
}

 
 
 
void CombatAreaManager::reset()
{
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        CombatArea* area = m_areas[i];
        if (area)
            delete area;
    }
    m_areas.erase(m_areas.begin(), m_areas.end());

    m_vehicleDamage.clear();                                           
    m_vehicleTimers.clear();                                           
    m_vehicleTimers.insert(std::make_pair(static_cast<world::VehicleCategory>(0), 10.0f));
    m_vehicleTimers.insert(std::make_pair(static_cast<world::VehicleCategory>(2), 10.0f));

    m_activeArea         = 0;
    m_useCombatAreas = false;                                          
    m_defaultTimeAllowedOutside         = 10.0f;
    m_defaultDamage         = 20.0f;
}

 
 
 
CombatArea* CombatAreaManager::createCombatArea(const std::string& name)
/* RECON: different 33:44223 */ {
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        if (compareIgnoreCase(name, std::string(m_areas[i]->m_name)) == 0)
        {
            m_activeArea = m_areas[i];                  
            return m_activeArea;
        }
    }

    CombatArea* newArea = new CombatArea();                
    newArea->m_isPolygon        = false;
    newArea->m_minX             = 0.0f;
    newArea->m_minZ             = 0.0f;
    newArea->m_maxX             = 0.0f;
    newArea->m_maxZ             = 0.0f;
    newArea->m_vehicleCategory  = 4;                       
    newArea->m_team             = 0;
    newArea->m_isExclusion      = false;
    newArea->m_usedByPathFinding = false;
    newArea->m_layer            = 1;                       

    CombatArea* area = newArea;
    newArea->m_name             = name;

    m_areas.push_back(area);
    m_activeArea = area;
    return area;
}

 
 
 
void CombatAreaManager::deleteActiveCombatArea()
{
    if (!m_activeArea)
        return;

    for (std::vector<CombatArea*>::iterator it = m_areas.begin(); it != m_areas.end(); ++it)
    {
        if (*it == m_activeArea)
        {
            m_areas.erase(it);
            delete m_activeArea;                        
            m_activeArea = 0;
            return;
        }
    }
     
}

 
 
CombatArea* CombatAreaManager::setActiveCombatArea(const std::string& name)
{
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        if (compareIgnoreCase(name, std::string(m_areas[i]->m_name)) == 0)
        {
            m_activeArea = m_areas[i];
            return m_activeArea;
        }
    }

    m_activeArea = 0;                                   
}

 
 
std::string CombatAreaManager::getActiveCombatAreaName()
{
    if (m_activeArea)
        return m_activeArea->m_name;
    return std::string("");
}

 
 
bool CombatAreaManager::isPlayerInside(world::IPlayer* player)
{
    if (!player) // [CHOSEN, not recovered] separate guard for null player
        return false;

    if (!player->getVehicle()) // [CHOSEN, not recovered] separate guard for missing vehicle
        return false;
    if (!player->getVehicle()->queryInterface(world::IID_IPlayerControlObject)) // [CHOSEN, not recovered] test query result directly
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Vehicle has no player control interface for player " << player; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return false;
    }

    const Vec3 position = player->getVehicle()->getAbsolutePosition(); // [CHOSEN, not recovered] copy initialization of local position
    bool inside = false; // [CHOSEN, not recovered] local name for result flag
    bool anyApplies = false; // [CHOSEN, not recovered] local name for inclusion flag
    for (size_t i = 0; i < m_areas.size(); ++i) // [CHOSEN, not recovered] unsigned index type and preincrement
    {
        CombatArea* area = m_areas[i]; // [CHOSEN, not recovered] name for indexed area pointer
        if (!area->m_isExclusion) // [CHOSEN, not recovered] nested tests preserve separate reloads
        {
            if (area->checkIfActiveToPlayer(player)) // [CHOSEN, not recovered] nested activity test form
                anyApplies = true;
        }
    }

    if (!m_useCombatAreas || !anyApplies) // [CHOSEN, not recovered] combined heightmap fallback condition
    {
        world::IHeightmap* heightmap = // [CHOSEN, not recovered] local for primary heightmap
            static_cast<world::IHeightmapCluster*>(world::heightmapCluster)->getPrimaryHeightmap(); // [CHOSEN, not recovered] cluster cast follows AI sibling
        int dimX, dimZ; // [CHOSEN, not recovered] names for heightmap dimensions
        heightmap->getSize(dimX, dimZ);

        if (position.x < -dimX || position.z < -dimZ || // [CHOSEN, not recovered] combined bounds test form
            position.x > dimX || position.z > dimZ) // [CHOSEN, not recovered] upper bounds share same return
            return false;
        return true;
    }

    for (unsigned int i = 0; i < m_areas.size(); ++i) // [CHOSEN, not recovered] unsigned index type and preincrement
    {
        CombatArea* area = m_areas[i]; // [CHOSEN, not recovered] name for indexed area pointer
        if (!area->m_isExclusion) // [CHOSEN, not recovered] nested tests preserve separate reloads
        {
            if (area->checkIfActiveToPlayer(player)) // [CHOSEN, not recovered] nested activity test form
            {
                const Vec3& pos = position; // [CHOSEN, not recovered] share position address before shape test
                const int hit = static_cast<unsigned char>(area->m_isPolygon) // [CHOSEN, not recovered] byte cast follows AI sibling
                    ? area->checkPositionPolygon(pos) : area->checkPositionRect(pos); // [CHOSEN, not recovered] conditional expression follows AI sibling
                if (static_cast<unsigned char>(hit)) // [CHOSEN, not recovered] byte test follows AI sibling
                    inside = true;
            }
        }
    }

    for (unsigned int i = 0; i < m_areas.size(); ++i) // [CHOSEN, not recovered] unsigned index type and preincrement
    {
        CombatArea* area = m_areas[i]; // [CHOSEN, not recovered] name for indexed area pointer
        if (area->m_isExclusion) // [CHOSEN, not recovered] nested tests preserve separate reloads
        {
            if (area->checkIfActiveToPlayer(player)) // [CHOSEN, not recovered] nested activity test form
            {
                const Vec3& pos = position; // [CHOSEN, not recovered] share position address before shape test
                const int hit = static_cast<unsigned char>(area->m_isPolygon) // [CHOSEN, not recovered] byte cast follows AI sibling
                    ? area->checkPositionPolygon(pos) : area->checkPositionRect(pos); // [CHOSEN, not recovered] conditional expression follows AI sibling
                if (static_cast<unsigned char>(hit)) // [CHOSEN, not recovered] byte test follows AI sibling
                    inside = false;
            }
        }
    }
    return inside;
}

 
 
void CombatAreaManager::addVehicleTimer(world::VehicleCategory vehicleCategory, float seconds)
{
    std::map<world::VehicleCategory, float>::iterator entry = m_vehicleTimers.find(vehicleCategory);  
    if (entry == m_vehicleTimers.end())
        m_vehicleTimers.insert(std::make_pair(vehicleCategory, seconds));
    else
        entry->second = seconds;
}

 
 
void CombatAreaManager::addVehicleDamage(world::VehicleCategory vehicleCategory, float damage)
{
    std::map<world::VehicleCategory, float>::iterator entry = m_vehicleDamage.find(vehicleCategory);  
    if (entry == m_vehicleDamage.end())
        m_vehicleDamage.insert(std::make_pair(vehicleCategory, damage));
    else
        entry->second = damage;
}

 
 
float CombatAreaManager::getTimeAllowedOutside(world::IObject* object)
/* RECON: different 33:14484 */ {
    if (!object)
        return m_defaultTimeAllowedOutside;

    const world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<const world::IPlayerControlObjectTemplate*>(
            world::object_detail::LayoutAccess::objectTemplate(object)->queryInterface(
                world::IID_IPlayerControlObjectTemplate));
    world::VehicleCategory category;
    if (!pcoTemplate)
        category = static_cast<world::VehicleCategory>(4);
    else
        category = static_cast<world::VehicleCategory>(pcoTemplate->getVehicleCategory());

    std::map<world::VehicleCategory, float>::iterator entry = m_vehicleTimers.find(category);

    if (world::object_detail::LayoutAccess::objectTemplate(object)->getClassID()
        == world::CID_LadderContainerTemplate)
        return m_defaultTimeAllowedOutside;

    if (entry == m_vehicleTimers.end())
        return m_defaultTimeAllowedOutside;
    return entry->second;
}

 
 
float CombatAreaManager::getDamage(world::IObject* object)
/* RECON: different 33:54486 */ {
    if (!object)
        return m_defaultDamage;

    const world::IObjectTemplate* objectTemplate =
        world::object_detail::LayoutAccess::objectTemplate(object);           

     
    const world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<const world::IPlayerControlObjectTemplate*>(
            objectTemplate->queryInterface(world::IID_IPlayerControlObjectTemplate));    
    world::VehicleCategory category = static_cast<world::VehicleCategory>(4);
    if (pcoTemplate)
        category = static_cast<world::VehicleCategory>(pcoTemplate->getVehicleCategory());

    std::map<world::VehicleCategory, float>::iterator entry = m_vehicleDamage.find(category);
    if (entry == m_vehicleDamage.end())
        return m_defaultDamage;
    return entry->second;
}

 
 
bool CombatAreaManager::isAiPositionInside(const Vec3& position,
                                         const std::vector<CombatArea*>& areas) const
{
    bool inside = false;
    bool anyInclusion = false;
    for (unsigned int i = 0; i < areas.size(); ++i)
        if (!areas[i]->m_isExclusion)
            anyInclusion = true;

    if (!anyInclusion)
    {
        world::IHeightmap* heightmap =
            static_cast<world::IHeightmapCluster*>(world::heightmapCluster)->getPrimaryHeightmap();
        int sizeX, sizeZ;
        heightmap->getSize(sizeX, sizeZ);
         
        inside = true;
    }

    for (unsigned int i = 0; i < areas.size(); ++i)
    {
        CombatArea* area = areas[i];
        if (!area->m_isExclusion)
        {
            const int hit = static_cast<unsigned char>(area->m_isPolygon)
                ? area->checkPositionPolygon(position) : area->checkPositionRect(position);
            if (static_cast<unsigned char>(hit))
                inside = true;
        }
    }
    for (unsigned int i = 0; i < areas.size(); ++i)
    {
        CombatArea* area = areas[i];
        if (area->m_isExclusion)
        {
            const int hit = static_cast<unsigned char>(area->m_isPolygon)
                ? area->checkPositionPolygon(position) : area->checkPositionRect(position);
            if (static_cast<unsigned char>(hit))
                inside = false;
        }
    }
    return inside;
}

 
bool CombatAreaManager::getAiCombatAreas(std::vector<CombatArea*>& areas) const
/* RECON: different 33:60671 */ {
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        CombatArea* area = m_areas[i];
        if (area->m_usedByPathFinding)
            areas.push_back(area);
    }
    if (areas.empty())
        return false;
    return areas.size() == 1;
}

 
float CombatAreaManager::calculateCircumferenceSqrs(CombatArea* area) const
/* RECON: different 33:67287 */ {
    float sum = 0.0f;
    if (area->m_points.empty())
        return -1.0f;
    std::vector<Vec2>::iterator end = area->m_points.end();
    std::vector<Vec2>::iterator next = area->m_points.begin() + 1;
    for (std::vector<Vec2>::iterator point = area->m_points.begin(); next != end; ++point, ++next)
    {
        const Vec2 diff(point->x - next->x, point->y - next->y);
        sum += diff.x * diff.x + diff.y * diff.y;
    }
    return sum;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:964 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
