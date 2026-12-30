/* RECON: partial 33:4313 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateUnit.cpp"
#include <iostream>
#include "AITemplateUnit.h"

#include <vector>

#include "AIObjectUnit.h"
#include "BFGame.h"                                           
#include "IAIObject.h"
#include "IWeapon.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"    
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {
 
 
 
inline IAISettings* settings()
/* RECON: unverified */ {
    return static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings);
}

// Local form of checkPointer.h for the strength tables. It reports the position in that header,
// but writes through Debug::getStream(). Belongs into the header once its other users allow it.
inline int* checkPointer(int* p)
/* RECON: unverified */ {
    if (!p)
        Debug(DebugTypeError, "AI/AIDLL/AI/AIUtils/checkPointer.h", 46, "").getStream()
            << "AI::Allocation failed";

    return p;
}


static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
io::PlayerInputMap pcoIdToPositionSelect(int pcoId)
{
    switch (pcoId)
    {
    case 0: return io::PIPositionSelect1;
    case 1: return io::PIPositionSelect2;
    case 2: return io::PIPositionSelect3;
    case 3: return io::PIPositionSelect4;
    case 4: return io::PIPositionSelect5;
    case 5: return io::PIPositionSelect6;
    case 6: return io::PIPositionSelect7;
    case 7: return io::PIPositionSelect8;
    default:
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AITemplateUnit.cpp", 66, "")
            << "No valid PcoId found at position:" << pcoId;
        return io::PINone;
    }
}
}  

 
AITemplateUnit::AITemplateUnit(int maxAmmo, int* battleStrengths, int* strategicStrengths,
                               int equipmentType)
    : m_maxAmmo(maxAmmo), m_battleStrengths(battleStrengths), m_strategicStrengths(strategicStrengths),
      m_equipmentType(equipmentType), m_initialized(false), m_useNoPathfindingToGetToObject(false),
      m_hasExposedSoldier(false), m_alwaysTargetSoldier(false), m_cullDistance(1000.0f),
      m_cullDistanceSquared(1000000.0f), m_selectKey(io::PIPositionSelect1)
{
}

 
 
AITemplateUnit::AITemplateUnit()
    : m_maxAmmo(-1),
      m_battleStrengths(checkPointer(new int[settings()->getNBattleStrengths()])),
      m_strategicStrengths(checkPointer(new int[settings()->getNStrategicStrengths()])),
      m_equipmentType(777), m_initialized(false), m_useNoPathfindingToGetToObject(false),
      m_hasExposedSoldier(false), m_alwaysTargetSoldier(false), m_cullDistance(1000.0f),
      m_cullDistanceSquared(1000000.0f), m_selectKey(io::PIPositionSelect1)
{
    int i;
    for (i = 0; i < settings()->getNStrategicStrengths(); ++i)
        m_strategicStrengths[i] = 0;
    for (i = 0; i < settings()->getNBattleStrengths(); ++i)
        m_battleStrengths[i] = 0;
}

 
 
AITemplateUnit::~AITemplateUnit()
/* RECON: different 33:14052 33:15502 33:57222 */ {
    delete[] m_battleStrengths;
    delete[] m_strategicStrengths;
}

static int stub_5(int*) /* RECON: stub 33:57222 */ { int a[40]; a[0] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }  
IAIObjectPlugIn* AITemplateUnit::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkPointer(new AIObjectUnit(object, this));
}

 
void AITemplateUnit::initFromObject(world::IObject* object)
{
    if (m_initialized)
        return;

    m_maxAmmo = 0;
    const int battleCount = settings()->getNBattleStrengths();                       
    for (int i = 0; i < battleCount; ++i)
        m_battleStrengths[i] = 0;
    traverseObjects(object);

    IAIObject* const aiObject = static_cast<IAIObject*>(object->getAIComponent());    
    if (aiObject->isPrimary())                                                       
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        m_selectKey = pcoIdToPositionSelect(pco->getPcoId());                        
        int iterator;
        for (IAIObject* secondary = aiObject->getFirstSecondaryObject(iterator); secondary;    
             secondary = aiObject->getSecondaryObject(iterator))                     
        {
            world::IPlayerControlObject* const seat = static_cast<world::IPlayerControlObject*>(
                secondary->getObject()->queryInterface(world::IID_IPlayerControlObject));
            const io::PlayerInputMap key = pcoIdToPositionSelect(seat->getPcoId());
            static_cast<AIObjectUnit*>(secondary->getUnit())->m_template->m_selectKey = key;    
        }
    }
}

 
 
 
void AITemplateUnit::traverseObjects(world::IObject* object)
/* RECON: different 33:28716 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())      
        return;
    if (!object->queryInterface(world::IID_IObject))
        return;
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        object->queryInterface(world::IID_IPlayerControlObject));
    if (!pco)
        return;

    m_initialized = true;
    std::vector<world::IObject*>::const_iterator it;
    const std::vector<world::IObject*>* const weapons =
        static_cast<const std::vector<world::IObject*>*>(pco->getWeapons());        
    IWeapon* weapon;
    const int battleCount = settings()->getNBattleStrengths();
    it = weapons->begin();
    while (it != weapons->end())
    {
        weapon = static_cast<IWeapon*>((*it++)->queryComponent(IID_IWeapon, IID_IWeapon));
        if (weapon)
        {
            const int ammo = weapon->getAmmo();
            if (ammo)
            {
                if (ammo >= 0)
                    m_maxAmmo += ammo;
                for (int j = 0; j < battleCount; ++j)
                {
                    int* const strengths = m_battleStrengths;
                    const int mine = strengths[j];
                    const int theirs = weapon->getStrength(j);
                    strengths[j] = (mine >= theirs) ? mine : theirs;
                }
            }
        }
    }
}

 
const std::string& AITemplateUnit::getEquipmentTypeName()
{
    return settings()->getVehicle(m_equipmentType);
}

 
 
 
 
void AITemplateUnit::setEquipmentTypeName(const std::string& name)
{
    m_equipmentType = settings()->getVehicle(name);
}

 
int AITemplateUnit::getId()
{
    return 5;
}

}  
}  
}  
