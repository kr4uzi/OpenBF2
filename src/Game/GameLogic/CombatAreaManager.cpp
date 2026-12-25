/* RECON: partial 33:958 */ #line 1 "Game/GameLogic/CombatAreaManager.cpp"
 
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
        if (compareIgnoreCase(name, m_areas[i]->m_name) == 0)
        {
            m_activeArea = m_areas[i];                  
            return m_activeArea;
        }
    }

    CombatArea* area = new CombatArea();                
    area->m_isPolygon        = 0;
    area->m_minX             = 0.0f;
    area->m_minZ             = 0.0f;
    area->m_maxX             = 0.0f;
    area->m_maxZ             = 0.0f;
    area->m_vehicleCategory  = 4;                       
    area->m_team             = 0;
    area->m_isExclusion      = false;
    area->m_usedByPathFinding = false;
    area->m_layer            = 1;                       
    area->m_name             = name;

    m_areas.push_back(area);
    m_activeArea = area;
    return area;
}

 
 
 
void CombatAreaManager::deleteActiveCombatArea()
/* RECON: different 33:15036 */ {
    if (!m_activeArea)
        return;

    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        if (m_areas[i] == m_activeArea)
        {
            m_areas.erase(m_areas.begin() + i);
            delete m_activeArea;                        
            m_activeArea = 0;
            return;
        }
    }
     
}

 
 
CombatArea* CombatAreaManager::setActiveCombatArea(const std::string& name)
/* RECON: different 33:44698 */ {
    for (unsigned int i = 0; i < m_areas.size(); ++i)
    {
        if (compareIgnoreCase(name, m_areas[i]->m_name) == 0)
        {
            m_activeArea = m_areas[i];
            return m_activeArea;
        }
    }

    m_activeArea = 0;                                   
    return 0;
}

 
 
std::string CombatAreaManager::getActiveCombatAreaName()
{
    if (m_activeArea)
        return m_activeArea->m_name;
    return std::string("");
}

 
 
bool CombatAreaManager::isPlayerInside(world::IPlayer* player)
/* RECON: different 33:33559 */ {
    if (!player)
        return false;

    world::IObject* vehicle = player->getVehicle();                       
    if (!vehicle)
        return false;
    if (!vehicle->queryInterface(world::IID_IPlayerControlObject))        
        return false;

    const Vec3 position = player->getVehicle()->getAbsolutePosition();    

     
    bool anyApplies = false;
    for (size_t i = 0; i < m_areas.size(); ++i)
    {
        CombatArea* area = m_areas[i];
        if (!area->m_isExclusion && area->checkIfActiveToPlayer(player))
            anyApplies = true;
    }

    if (m_useCombatAreas && anyApplies)
    {
        bool inside = false;

         
        for (size_t i = 0; i < m_areas.size(); ++i)
        {
            CombatArea* area = m_areas[i];
            if (area->m_isExclusion || !area->checkIfActiveToPlayer(player))
                continue;
            const bool hit = area->m_isPolygon ? area->checkPositionPolygon(position)
                                               : area->checkPositionRect(position);
            if (hit)
                inside = true;
        }

         
        for (size_t i = 0; i < m_areas.size(); ++i)
        {
            CombatArea* area = m_areas[i];
            if (!area->m_isExclusion || !area->checkIfActiveToPlayer(player))
                continue;
            const bool hit = area->m_isPolygon ? area->checkPositionPolygon(position)
                                               : area->checkPositionRect(position);
            if (hit)
                inside = false;
        }
        return inside;
    }

     
    world::IHeightmapCluster* cluster =
        reinterpret_cast<world::IHeightmapCluster*>(world::heightmapCluster);
    world::IHeightmap* heightmap = cluster->getPrimaryHeightmap();        
    int dimX = 0, dimZ = 0;
    heightmap->getSize(dimX, dimZ);                                       

    const float limX = static_cast<float>(dimX);
    const float limZ = static_cast<float>(dimZ);
    if (-limX > position.x) return false;
    if (-limZ > position.z) return false;
    if (position.x > limX)  return false;
    if (position.z > limZ)  return false;
    return true;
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

    const world::IObjectTemplate* objectTemplate =
        world::object_detail::LayoutAccess::objectTemplate(object);           

     
    world::VehicleCategory category = static_cast<world::VehicleCategory>(4);
    const world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<const world::IPlayerControlObjectTemplate*>(
            objectTemplate->queryInterface(world::IID_IPlayerControlObjectTemplate));    
    if (pcoTemplate)
        category = static_cast<world::VehicleCategory>(pcoTemplate->getVehicleCategory());  

     
    const std::map<world::VehicleCategory, float>::const_iterator entry = m_vehicleTimers.find(category);

    if (objectTemplate->getClassID() == world::CID_LadderContainerTemplate)   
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

     
    world::VehicleCategory category = static_cast<world::VehicleCategory>(4);
    const world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<const world::IPlayerControlObjectTemplate*>(
            objectTemplate->queryInterface(world::IID_IPlayerControlObjectTemplate));    
    if (pcoTemplate)
        category = static_cast<world::VehicleCategory>(pcoTemplate->getVehicleCategory());  

    const std::map<world::VehicleCategory, float>::const_iterator entry = m_vehicleDamage.find(category);
    if (entry == m_vehicleDamage.end())
        return m_defaultDamage;
    return entry->second;
}

 
 
bool CombatAreaManager::isAiPositionInside(const Vec3& position,
                                         const std::vector<CombatArea*>& areas) const
/* RECON: different 33:62885 */ {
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
            if (hit)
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
            if (hit)
                inside = false;
        }
    }
    return inside;
}

 
bool CombatAreaManager::getAiCombatAreas(std::vector<CombatArea*>& areas) const
/* RECON: different 33:60671 */ {
    for (unsigned int i = 0; i < m_areas.size(); ++i)
        if (m_areas[i]->m_usedByPathFinding)
            areas.push_back(m_areas[i]);
    return areas.size() == 1;
}

 
float CombatAreaManager::calculateCircumferenceSqrs(CombatArea* area) const
/* RECON: different 33:67287 */ {
    if (area->m_points.empty())
        return -1.0f;
    float sum = 0.0f;
    for (__typeof__(area->m_points.begin()) point = area->m_points.begin(); point + 1 != area->m_points.end(); ++point)
    {
        const float x = point->x - (point + 1)->x;
        const float z = point->y - (point + 1)->y;
        sum += x * x + z * z;
    }
    return sum;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:964 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
