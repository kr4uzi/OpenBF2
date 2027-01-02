/* RECON: partial 33:2032 */ #line 1 "Game/Objects/GameLogicComp/ArmorGLCompTemplate.cpp"
 
 
#include <iostream> // [CHOSEN, not recovered] retained existing stream include
#include "ArmorGLCompTemplate.h" // [CHOSEN, not recovered] retained template header path

#include "../../../Core/Ids.h" // [CHOSEN, not recovered] retained existing identifiers include
#include "../../../Core/Debug.h" // [CHOSEN, not recovered] retained diagnostic header path
#include "../../../IO/Stream/IStream.h" // [CHOSEN, not recovered] retained existing stream interface include
#include <sstream> // [CHOSEN, not recovered] retained existing string stream include
#include "../../../Core/StringUtil.h" // [CHOSEN, not recovered] retained existing string utility include
#include "../IObjectTemplate.h" // [CHOSEN, not recovered] retained existing template interface include
#include "../ObjectTemplate.h" // [CHOSEN, not recovered] retained existing object template include
#include "ArmorGLComp.h" // [CHOSEN, not recovered] retained component header path

#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h" // [CHOSEN, not recovered] retained existing template manager include
#include "../../../Scene/Object/ObjectUtil.h" // [CHOSEN, not recovered] retained existing object utility include

namespace dice {
namespace hfe {
namespace world {

 
 
ArmorGLCompTemplate::ArmorGLCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)                         
    , m_alignLastEffectToHitDirection(false)     
    , m_showDamageAsDirt(-1.0f)                  
    , m_wreckHitPoints(10.0f)                    
    , m_hitPoints(10.0f)                         
    , m_maxHitPoints(10.0f)                      
    , m_maxWreckHitPoints(10.0f)                 
    , m_attackDamage(1.0f)                       
    , m_angleMod(0.0f)                           
    , m_speedMod(1.0f)                           
    , m_defaultMaterial(-1)                      
    , m_explosionRadius(0.0f)                    
    , m_explosionDamage(0.0f)                    
    , m_explosionMaterial(0)                     
    , m_explosionForce(0.0f)                     
    , m_explosionForceMod(1.0f)                  
    , m_explosionForceMax(10.0f)                 
    , m_wreckExplosionRadius(0.0f)               
    , m_wreckExplosionDamage(0.0f)               
    , m_wreckExplosionMaterial(0)                
    , m_wreckExplosionForce(0.0f)                
    , m_wreckExplosionForceMod(1.0f)             
    , m_wreckExplosionForceMax(100.0f)           
    , m_hpLostWhileCriticalDamage(1.0f)          
    , m_hpLostWhileUpSideDown(0.0f)              
    , m_hpLostWhileInWater(0.0f)                 
    , m_hpLostWhileInDeepWater(0.0f)             
    , m_waterDamageDelay(3.0f)                   
    , m_deepWaterDamageDelay(1.0f)               
    , m_waterLevel(-0.30000001f)                 
    , m_deepWaterLevel(1.0f)                     
    , m_canBeRepairedWhenWreck(false)            
    , m_criticalDamage(0.0f)                     
    , m_timeToStayAsWreck(20.0f)                 
    , m_timeToStayAfterDestroyed(0.0f)           
    , m_wreckDelay(0.0f)                         
    , m_hideChildrenOnSpectacularDeath(false)    
    , m_destroyOnSpectacularDeath(false)         
    , m_canBeDestroyed(true)                     
    , m_useMMOnDeath(true)                       
{
     
     
     
     
     
     
     
}

 
 
ArmorGLCompTemplate::~ArmorGLCompTemplate()
{
    std::map<int, DamageEffects*>::iterator it = NULL;
    for (it = m_damageEffects.begin(); it != m_damageEffects.end(); ++it)
    {
        DamageEffects* effects = it->second;
        delete effects;
    }

    std::map<int, DamageEffects*>::iterator wreckIt = NULL;
    for (wreckIt = m_wreckDamageEffects.begin(); wreckIt != m_wreckDamageEffects.end(); ++wreckIt)
    {
        DamageEffects* effects = wreckIt->second;
        delete effects;
    }
}

 
 
 
 
void ArmorGLCompTemplate::preCache()
/* RECON: different 33:35527 */ {
    const bool wasPreCaching = ObjectTemplate::getIsPreCaching();
    ObjectTemplate::setIsPreCaching(true);

    for (std::map<int, DamageEffects*>::const_iterator it = m_damageEffects.begin();
         it != m_damageEffects.end(); ++it)
        it->second->preCache();

    for (std::map<int, DamageEffects*>::const_iterator it = m_wreckDamageEffects.begin();
         it != m_wreckDamageEffects.end(); ++it)
        it->second->preCache();

    ObjectTemplate::setIsPreCaching(wasPreCaching);
}
IObjectComponent* ArmorGLCompTemplate::createComponent() // [CHOSEN, not recovered] retained placement after preCache
{
    if (m_needsBuild) // [CHOSEN, not recovered] retained flag name and positive test
    {
        if (m_hitPoints > m_maxHitPoints) // [CHOSEN, not recovered] retained field names and comparison spelling
        { // [CHOSEN, not recovered] group diagnostic with existing clamp
            while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Hit points exceed maximum: " << m_hitPoints; // [CHOSEN, not recovered] removed diagnostic, text guessed
            m_hitPoints = m_maxHitPoints; // [CHOSEN, not recovered] retained direct hit point assignment
        }
        if (m_wreckHitPoints > m_maxWreckHitPoints) // [CHOSEN, not recovered] retained wreck names and comparison spelling
            m_wreckHitPoints = m_maxWreckHitPoints; // [CHOSEN, not recovered] retained direct wreck point assignment

        for (unsigned int i = 0; i < m_queuedEffectNames.size(); ++i) // [CHOSEN, not recovered] retained unsigned index and prefix increment
            addEffect(m_queuedEffectNames[i], m_queuedEffectPos[i], m_queuedEffectDir[i], // [CHOSEN, not recovered] retained queue names and direct indexing
                      m_queuedEffectStates[i], m_queuedEffectFlags[i]); // [CHOSEN, not recovered] retained state and flag queue names

        for (unsigned int i = 0; i < m_queuedWreckNames.size(); ++i) // [CHOSEN, not recovered] retained separate index and prefix increment
            addWreckEffect(m_queuedWreckNames[i], m_queuedWreckVecs[i], m_queuedWreckValues[i]); // [CHOSEN, not recovered] retained wreck queue names and indexing

        preCache(); // [CHOSEN, not recovered] retained implicit receiver spelling
        m_needsBuild = false; // [CHOSEN, not recovered] retained flag name and false literal
    }

    return new ArmorGLComp(this); // [CHOSEN, not recovered] retained direct return of allocation
}

void ArmorGLCompTemplate::objectCreated(IObject*)          {}

 
 
void ArmorGLCompTemplate::objectDestroyed(IObject*)        {}

static inline std::ostream& writeVec3(std::ostream& s, const Vec3& v)
/* RECON: unverified */ {
    s << v.x << '/';
    s << v.y << '/';
    return s << v.z;
}
static int stub_7(int*) /* RECON: stub 33:64919 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }
bool ArmorGLCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream out;
    if (m_maxHitPoints != 10.0f) out << "ObjectTemplate.armor.maxHitPoints " << m_maxHitPoints << std::endl;
    if (m_hitPoints != 10.0f) out << "ObjectTemplate.armor.hitPoints " << m_hitPoints << std::endl;
    if (m_defaultMaterial != -1) out << "ObjectTemplate.armor.defaultMaterial " << m_defaultMaterial << std::endl;
    if (m_hpLostWhileUpSideDown != 0.0f) out << "ObjectTemplate.armor.hpLostWhileUpSideDown " << m_hpLostWhileUpSideDown << std::endl;
    if (m_hpLostWhileInWater != 0.0f) out << "ObjectTemplate.armor.hpLostWhileInWater " << m_hpLostWhileInWater << std::endl;
    if (m_hpLostWhileInDeepWater != 0.0f) out << "ObjectTemplate.armor.hpLostWhileInDeepWater " << m_hpLostWhileInDeepWater << std::endl;
    if (m_hpLostWhileCriticalDamage != 1.0f) out << "ObjectTemplate.armor.hpLostWhileCriticalDamage " << m_hpLostWhileCriticalDamage << std::endl;
    if (m_waterDamageDelay != 3.0f) out << "ObjectTemplate.armor.waterDamageDelay " << m_waterDamageDelay << std::endl;
    if (m_deepWaterDamageDelay != 1.0f) out << "ObjectTemplate.armor.deepWaterDamageDelay " << m_deepWaterDamageDelay << std::endl;
    if (m_waterLevel != 1.0f) out << "ObjectTemplate.armor.waterLevel " << m_waterLevel << std::endl;
    if (m_deepWaterLevel != 1.0f) out << "ObjectTemplate.armor.deepWaterLevel " << m_deepWaterLevel << std::endl;
    if (m_explosionForce != 0.0f) out << "ObjectTemplate.armor.explosionForce " << m_explosionForce << std::endl;
    if (m_explosionForceMod != 1.0f) out << "ObjectTemplate.armor.explosionForceMod " << m_explosionForceMod << std::endl;
    if (m_explosionForceMax != 10.0f) out << "ObjectTemplate.armor.explosionForceMax " << m_explosionForceMax << std::endl;
    if (m_explosionDamage != 0.0f) out << "ObjectTemplate.armor.explosionDamage " << m_explosionDamage << std::endl;
    if (m_explosionRadius != 0.0f) out << "ObjectTemplate.armor.explosionRadius " << m_explosionRadius << std::endl;
    if (m_explosionMaterial) out << "ObjectTemplate.armor.explosionMaterial " << m_explosionMaterial << std::endl;
    if (m_wreckExplosionForce != 0.0f) out << "ObjectTemplate.armor.wreckExplosionForce " << m_wreckExplosionForce << std::endl;
    if (m_wreckExplosionForceMod != 1.0f) out << "ObjectTemplate.armor.wreckExplosionForceMod " << m_wreckExplosionForceMod << std::endl;
    if (m_wreckExplosionForceMax != 100.0f) out << "ObjectTemplate.armor.wreckExplosionForceMax " << m_wreckExplosionForceMax << std::endl;
    if (m_wreckExplosionDamage != 0.0f) out << "ObjectTemplate.armor.wreckExplosionDamage " << m_wreckExplosionDamage << std::endl;
    if (m_wreckExplosionRadius != 0.0f) out << "ObjectTemplate.armor.wreckExplosionRadius " << m_wreckExplosionRadius << std::endl;
    if (m_wreckExplosionMaterial) out << "ObjectTemplate.armor.wreckExplosionMaterial " << m_wreckExplosionMaterial << std::endl;
    if (m_wreckHitPoints != 10.0f) out << "ObjectTemplate.armor.wreckHitPoints " << m_wreckHitPoints << std::endl;
    if (m_timeToStayAsWreck != 20.0f) out << "ObjectTemplate.armor.timeToStayAsWreck " << m_timeToStayAsWreck << std::endl;
    if (m_timeToStayAfterDestroyed != 0.0f) out << "ObjectTemplate.armor.timeToStayAfterDestroyed " << m_timeToStayAfterDestroyed << std::endl;
    if (m_criticalDamage != 0.0f) out << "ObjectTemplate.armor.criticalDamage " << m_criticalDamage << std::endl;
    if (m_angleMod != 0.0f) out << "ObjectTemplate.armor.angleMod " << m_angleMod << std::endl;
    if (m_attackDamage != 1.0f) out << "ObjectTemplate.armor.attackDamage " << m_attackDamage << std::endl;
    if (m_speedMod != 1.0f) out << "ObjectTemplate.armor.speedMod " << m_speedMod << std::endl;
    if (m_wreckDelay != 0.0f) out << "ObjectTemplate.armor.wreckDelay " << m_wreckDelay << std::endl;
    if (m_canBeRepairedWhenWreck) out << "ObjectTemplate.armor.canBeRepairedWhenWreck 1" << std::endl;
    if (m_alignLastEffectToHitDirection) out << "ObjectTemplate.armor.alignLastEffectToHitDirection " << m_alignLastEffectToHitDirection << std::endl;
    if (m_hideChildrenOnSpectacularDeath) out << "ObjectTemplate.armor.hideChildrenOnSpectacularDeath 1" << std::endl;
    if (m_destroyOnSpectacularDeath) out << "ObjectTemplate.armor.destroyOnSpectacularDeath 1" << std::endl;
    if (!m_canBeDestroyed) out << "ObjectTemplate.armor.canBeDestroyed 0" << std::endl;
    if (m_showDamageAsDirt > -1.0f) out << "ObjectTemplate.armor.showDamageAsDirt " << m_showDamageAsDirt << std::endl;
    if (!m_useMMOnDeath) out << "ObjectTemplate.armor.useMMOnDeath 0" << std::endl;
    for (int i = 0; i < (int)m_queuedEffectNames.size(); ++i)
    {
        if (m_queuedEffectFlags[i])
            writeVec3(writeVec3(out << "ObjectTemplate.armor.addArmorEffectSpectacular " << m_queuedEffectStates[i] << " "
                                    << m_queuedEffectNames[i] << " ", m_queuedEffectPos[i]) << " ",
                      m_queuedEffectDir[i]) << std::endl;
        else
            writeVec3(writeVec3(out << "ObjectTemplate.armor.addArmorEffect " << m_queuedEffectStates[i] << " "
                                    << m_queuedEffectNames[i] << " ", m_queuedEffectPos[i]) << " ",
                      m_queuedEffectDir[i]) << std::endl;
    }
    for (int i = 0; i < (int)m_queuedWreckNames.size(); ++i)
        writeVec3(writeVec3(out << "ObjectTemplate.armor.addWreckArmorEffect " << m_queuedWreckValues[i] << " "
                                << m_queuedWreckNames[i] << " ", m_queuedWreckVecs[i]) << " ",
                  m_queuedWreckDirs[i]) << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
void ArmorGLCompTemplate::addEffect(std::string name, Vec3 position, Vec3 direction, // [CHOSEN, not recovered] retained parameter names and function placement
                                    int damageState, bool spectacular) // [CHOSEN, not recovered] retained state and flag names
{
    std::map<int, DamageEffects*>::iterator it = NULL; // [CHOSEN, not recovered] iterator name and null spelling inferred

    if (compareIgnoreCase("none", name.c_str()) == 0) // [CHOSEN, not recovered] retained explicit equality test
    {
        m_damageEffects.insert(std::make_pair(damageState, static_cast<DamageEffects*>(0))); // [CHOSEN, not recovered] retained map name and null cast
        return; // [CHOSEN, not recovered] early return follows sibling
    }

    IObjectTemplate* effectTemplate = objectTemplateManager->getTemplate(name); // [CHOSEN, not recovered] mutable pointer inferred from conversion temporaries
    if (!effectTemplate) // [CHOSEN, not recovered] retained negated pointer test
        return; // [CHOSEN, not recovered] early return follows sibling

    DamageEffects* effects = 0; // [CHOSEN, not recovered] retained local name and initial zero
    if ((it = m_damageEffects.find(damageState)) == m_damageEffects.end()) // [CHOSEN, not recovered] combined test keeps both iterator temporaries
    {
        effects = new DamageEffects(); // [CHOSEN, not recovered] retained parenthesized allocation form
        if (!effects) // [CHOSEN, not recovered] retained negated allocation test
            Debug(DebugTypeError, __FILE__, 358).getStream() << "Unable to allocate memory!"; // [CHOSEN, not recovered] inferred enum name and stream access
        m_damageEffects.insert(std::make_pair(damageState, effects)); // [CHOSEN, not recovered] retained pair construction and map name
    }
    else // [CHOSEN, not recovered] retained separate existing entry path
    {
        effects = it->second; // [CHOSEN, not recovered] retained mapped pointer local
    }

    if (!spectacular) // [CHOSEN, not recovered] negation puts ordinary list first
    {
        effects->m_effects.push_back(effectTemplate); // [CHOSEN, not recovered] retained list name and push_back
        { // [CHOSEN, not recovered] limit copy to one insertion
            const Vec3 value(position); // [CHOSEN, not recovered] named copy of position argument
            effects->m_positions.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
        }
        { // [CHOSEN, not recovered] limit copy to one insertion
            const Vec3 value(direction); // [CHOSEN, not recovered] named copy of direction argument
            effects->m_directions.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
        }
    }
    else // [CHOSEN, not recovered] spectacular branch placed second
    {
        effects->m_spectacularEffects.push_back(effectTemplate); // [CHOSEN, not recovered] retained list name and push_back
        { // [CHOSEN, not recovered] limit copy to one insertion
            const Vec3 value(position); // [CHOSEN, not recovered] named copy of position argument
            effects->m_spectacularPositions.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
        }
        { // [CHOSEN, not recovered] limit copy to one insertion
            const Vec3 value(direction); // [CHOSEN, not recovered] named copy of direction argument
            effects->m_spectacularDirections.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
        }
    }
}

 
 
void ArmorGLCompTemplate::addWreckEffect(std::string name, Vec3 vec, int damageState) // [CHOSEN, not recovered] retained parameter names and function placement
{
    std::map<int, DamageEffects*>::iterator it = NULL; // [CHOSEN, not recovered] iterator name and null spelling follow addEffect

    if (compareIgnoreCase("none", name.c_str()) == 0) // [CHOSEN, not recovered] retained explicit comparison with zero
    {
        m_wreckDamageEffects.insert(std::make_pair(damageState, static_cast<DamageEffects*>(0))); // [CHOSEN, not recovered] retained map name and null cast
        return; // [CHOSEN, not recovered] early return follows addEffect
    }

    IObjectTemplate* effectTemplate = objectTemplateManager->getTemplate(name); // [CHOSEN, not recovered] mutable pointer inferred from conversion temporary
    if (!effectTemplate) // [CHOSEN, not recovered] retained negated pointer test
        return; // [CHOSEN, not recovered] early return follows addEffect

    DamageEffects* effects = 0; // [CHOSEN, not recovered] retained local name and initial zero
    if ((it = m_wreckDamageEffects.find(damageState)) == m_wreckDamageEffects.end()) // [CHOSEN, not recovered] combined assignment and test follow addEffect
    {
        effects = new DamageEffects(); // [CHOSEN, not recovered] retained parenthesized allocation form
        if (!effects) // [CHOSEN, not recovered] retained negated allocation test
            Debug(DebugTypeError, __FILE__, 401).getStream() << "Unable to allocate memory!"; // [CHOSEN, not recovered] enum and stream access follow addEffect
        m_wreckDamageEffects.insert(std::make_pair(damageState, effects)); // [CHOSEN, not recovered] retained map name and pair construction
    }
    else // [CHOSEN, not recovered] retained separate existing entry path
    {
        effects = it->second; // [CHOSEN, not recovered] retained mapped pointer local
    }

    effects->m_effects.push_back(effectTemplate); // [CHOSEN, not recovered] retained list name and push_back
    { // [CHOSEN, not recovered] scope position copy to its insertion
        const Vec3 value(vec); // [CHOSEN, not recovered] named const copy follows addEffect
        effects->m_positions.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
    }
    { // [CHOSEN, not recovered] scope direction copy to its insertion
        const Vec3 value(vec); // [CHOSEN, not recovered] named const copy follows addEffect
        effects->m_directions.push_back(value); // [CHOSEN, not recovered] retained list name and push_back
    }
}

 
 
void ArmorGLCompTemplate::addArmorEffect(int damageState, const std::string& name, // [CHOSEN, not recovered] parameter names follow sibling methods
                                         const Vec3& position, const Vec3& direction) // [CHOSEN, not recovered] vector names follow sibling method
{
    IBase* const effectTemplate = objectTemplateManager->getTemplate(name); // [CHOSEN, not recovered] base pointer type and name inferred
    if (effectTemplate) // [CHOSEN, not recovered] null test phrasing follows siblings
        turnOffPreCacheOnTemplateAndAllChildren(static_cast<IObjectTemplate*>(effectTemplate)); // [CHOSEN, not recovered] cast from inferred base pointer

    m_queuedEffectNames.push_back(name); // [CHOSEN, not recovered] retained existing name queue identifier
    m_queuedEffectPos.push_back(position); // [CHOSEN, not recovered] retained existing position queue identifier
    m_queuedEffectDir.push_back(direction); // [CHOSEN, not recovered] retained existing direction queue identifier
    m_queuedEffectStates.push_back(damageState); // [CHOSEN, not recovered] retained existing state queue identifier
    m_queuedEffectFlags.push_back(false); // [CHOSEN, not recovered] retained flag name and false literal
}
void ArmorGLCompTemplate::addArmorEffectSpectacular(int damageState, const std::string& name,
                                                    const Vec3& position, const Vec3& direction)
/* RECON: different 33:68168 */ {
    IObjectTemplate* effectTemplate = objectTemplateManager->getTemplate(name);
    if (effectTemplate)
        turnOffPreCacheOnTemplateAndAllChildren(effectTemplate);

    m_queuedEffectNames.push_back(name);
    m_queuedEffectPos.push_back(position);
    m_queuedEffectDir.push_back(direction);
    m_queuedEffectStates.push_back(damageState);
    m_queuedEffectFlags.push_back(true);            
}
void ArmorGLCompTemplate::addWreckArmorEffect(int damageState, const std::string& name,
                                              const Vec3& vec, const Vec3& unused)
/* RECON: different 33:55178 */ {
    IObjectTemplate* effectTemplate = objectTemplateManager->getTemplate(name);
    if (effectTemplate)
        turnOffPreCacheOnTemplateAndAllChildren(effectTemplate);

    m_queuedWreckNames.push_back(name);
    m_queuedWreckVecs.push_back(vec);
    m_queuedWreckDirs.push_back(unused);            
    m_queuedWreckValues.push_back(damageState);
}

 
 
 
 
 
void ArmorGLCompTemplate::addRepairPoint(const Vec3& position, float radius)
/* RECON: different 33:44942 */ {
    RepairPoint point;
    point.position = position;
    point.radius   = radius;
    m_repairPoints.push_back(point);
}
void ArmorGLCompTemplate::addRef()  { ++m_refCount; }

 
 
 
 
 
int  ArmorGLCompTemplate::getRef()  { return m_refCount; }
int ArmorGLCompTemplate::release()
{
    int remaining = m_refCount;
    remaining--;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}
void* ArmorGLCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:21818 */ {
    void* result = const_cast<ArmorGLCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IArmorGLCompTemplate)
        return result;
    result = 0;
    if (iid == io::IID_IConsoleSaveable)
        result = static_cast<io::IConsoleSaveable*>(const_cast<ArmorGLCompTemplate*>(this));
    return result;
}
unsigned int ArmorGLCompTemplate::getClassID() const  { return CID_ArmorGLCompTemplate; }
unsigned int ArmorGLCompTemplate::getInterfaceID()    { return IID_IArmorGLCompTemplate; }
void ArmorGLCompTemplate::setTemplate(IObjectTemplate*)    {}
void* ArmorGLCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == getClassID())
        return this;
    return 0;
}
void  ArmorGLCompTemplate::setWreckHitPoints(float v) { m_wreckHitPoints = v; m_maxWreckHitPoints = v; }
float ArmorGLCompTemplate::getWreckHitPoints()        { return m_wreckHitPoints; }
void  ArmorGLCompTemplate::setHitPoints(float v) { m_hitPoints = v; }
float ArmorGLCompTemplate::getHitPoints()       { return m_hitPoints; }
void  ArmorGLCompTemplate::setMaxHitPoints(float v) { m_maxHitPoints = v; }
float ArmorGLCompTemplate::getMaxHitPoints()       { return m_maxHitPoints; }
void  ArmorGLCompTemplate::setAttackDamage(float v) { m_attackDamage = v; }
float ArmorGLCompTemplate::getAttackDamage()       { return m_attackDamage; }
void  ArmorGLCompTemplate::setAngleMod(float v) { m_angleMod = v; }
float ArmorGLCompTemplate::getAngleMod()       { return m_angleMod; }
void  ArmorGLCompTemplate::setSpeedMod(float v) { m_speedMod = v; }
float ArmorGLCompTemplate::getSpeedMod()       { return m_speedMod; }
void ArmorGLCompTemplate::setDefaultMaterial(int v)     { m_defaultMaterial = v; }
int  ArmorGLCompTemplate::getDefaultMaterial() const    { return m_defaultMaterial; }
void  ArmorGLCompTemplate::setExplosionRadius(float v) { m_explosionRadius = v; }
float ArmorGLCompTemplate::getExplosionRadius()       { return m_explosionRadius; }
void  ArmorGLCompTemplate::setExplosionDamage(float v) { m_explosionDamage = v; }
float ArmorGLCompTemplate::getExplosionDamage()       { return m_explosionDamage; }
void  ArmorGLCompTemplate::setExplosionMaterial(int v) { m_explosionMaterial = v; }
int   ArmorGLCompTemplate::getExplosionMaterial()       { return m_explosionMaterial; }
void  ArmorGLCompTemplate::setExplosionForce(float v) { m_explosionForce = v; }
float ArmorGLCompTemplate::getExplosionForce()       { return m_explosionForce; }
void  ArmorGLCompTemplate::setExplosionForceMax(float v) { m_explosionForceMax = v; }
float ArmorGLCompTemplate::getExplosionForceMax()       { return m_explosionForceMax; }
void  ArmorGLCompTemplate::setExplosionForceMod(float v) { m_explosionForceMod = v; }
float ArmorGLCompTemplate::getExplosionForceMod()       { return m_explosionForceMod; }
void  ArmorGLCompTemplate::setWreckExplosionRadius(float v) { m_wreckExplosionRadius = v; }
float ArmorGLCompTemplate::getWreckExplosionRadius()       { return m_wreckExplosionRadius; }
void  ArmorGLCompTemplate::setWreckExplosionDamage(float v) { m_wreckExplosionDamage = v; }
float ArmorGLCompTemplate::getWreckExplosionDamage()       { return m_wreckExplosionDamage; }
void  ArmorGLCompTemplate::setWreckExplosionMaterial(int v) { m_wreckExplosionMaterial = v; }
int   ArmorGLCompTemplate::getWreckExplosionMaterial()       { return m_wreckExplosionMaterial; }
void  ArmorGLCompTemplate::setWreckExplosionForce(float v) { m_wreckExplosionForce = v; }
float ArmorGLCompTemplate::getWreckExplosionForce()       { return m_wreckExplosionForce; }
void  ArmorGLCompTemplate::setWreckExplosionForceMax(float v) { m_wreckExplosionForceMax = v; }
float ArmorGLCompTemplate::getWreckExplosionForceMax()       { return m_wreckExplosionForceMax; }
void  ArmorGLCompTemplate::setWreckExplosionForceMod(float v) { m_wreckExplosionForceMod = v; }
float ArmorGLCompTemplate::getWreckExplosionForceMod()       { return m_wreckExplosionForceMod; }
void  ArmorGLCompTemplate::setHpLostWhileCriticalDamage(float v) { m_hpLostWhileCriticalDamage = v; }
float ArmorGLCompTemplate::getHpLostWhileCriticalDamage()       { return m_hpLostWhileCriticalDamage; }
void  ArmorGLCompTemplate::setHpLostWhileUpSideDown(float v) { m_hpLostWhileUpSideDown = v; }
float ArmorGLCompTemplate::getHpLostWhileUpSideDown()       { return m_hpLostWhileUpSideDown; }
void  ArmorGLCompTemplate::setHpLostWhileInWater(float v) { m_hpLostWhileInWater = v; }
float ArmorGLCompTemplate::getHpLostWhileInWater()       { return m_hpLostWhileInWater; }
void  ArmorGLCompTemplate::setHpLostWhileInDeepWater(float v) { m_hpLostWhileInDeepWater = v; }
float ArmorGLCompTemplate::getHpLostWhileInDeepWater()       { return m_hpLostWhileInDeepWater; }
void  ArmorGLCompTemplate::setWaterDamageDelay(float v) { m_waterDamageDelay = v; }
float ArmorGLCompTemplate::getWaterDamageDelay()       { return m_waterDamageDelay; }
void  ArmorGLCompTemplate::setDeepWaterDamageDelay(float v) { m_deepWaterDamageDelay = v; }
float ArmorGLCompTemplate::getDeepWaterDamageDelay()       { return m_deepWaterDamageDelay; }
void  ArmorGLCompTemplate::setWaterLevel(float v) { m_waterLevel = v; }
float ArmorGLCompTemplate::getWaterLevel()       { return m_waterLevel; }
void  ArmorGLCompTemplate::setDeepWaterLevel(float v) { m_deepWaterLevel = v; }
float ArmorGLCompTemplate::getDeepWaterLevel()       { return m_deepWaterLevel; }
void  ArmorGLCompTemplate::setCanBeRepairedWhenWreck(bool v) { m_canBeRepairedWhenWreck = v; }
bool  ArmorGLCompTemplate::getCanBeRepairedWhenWreck()       { return m_canBeRepairedWhenWreck; }
void  ArmorGLCompTemplate::setCriticalDamage(float v) { m_criticalDamage = v; }
float ArmorGLCompTemplate::getCriticalDamage()       { return m_criticalDamage; }
void  ArmorGLCompTemplate::setTimeToStayAsWreck(float v) { m_timeToStayAsWreck = v; }
float ArmorGLCompTemplate::getTimeToStayAsWreck()       { return m_timeToStayAsWreck; }
void  ArmorGLCompTemplate::setTimeToStayAfterDestroyed(float v) { m_timeToStayAfterDestroyed = v; }
float ArmorGLCompTemplate::getTimeToStayAfterDestroyed()       { return m_timeToStayAfterDestroyed; }
void  ArmorGLCompTemplate::setAlignLastEffectToHitDirection(bool v) { m_alignLastEffectToHitDirection = v; }

bool  ArmorGLCompTemplate::getAlignLastEffectToHitDirection()       { return m_alignLastEffectToHitDirection; }
void  ArmorGLCompTemplate::setWreckDelay(float v) { m_wreckDelay = v; }
float ArmorGLCompTemplate::getWreckDelay()       { return m_wreckDelay; }
void  ArmorGLCompTemplate::setHideChildrenOnSpectacularDeath(bool v) { m_hideChildrenOnSpectacularDeath = v; }

 
 

 
 
 
bool  ArmorGLCompTemplate::getHideChildrenOnSpectacularDeath()       { return m_hideChildrenOnSpectacularDeath; }

 
 
 
 
 
 
void  ArmorGLCompTemplate::setDestroyOnSpectacularDeath(bool v) { m_destroyOnSpectacularDeath = v; }

 
 
bool  ArmorGLCompTemplate::getDestroyOnSpectacularDeath()       { return m_destroyOnSpectacularDeath; }

void  ArmorGLCompTemplate::setCanBeDestroyed(bool v) { m_canBeDestroyed = v; }

 
bool  ArmorGLCompTemplate::getCanBeDestroyed()       { return m_canBeDestroyed; }

 
 
 
 
void ArmorGLCompTemplate::setShowDamageAsDirt(float v)  { m_showDamageAsDirt = v; }

 
 
 
 
float ArmorGLCompTemplate::getShowDamageAsDirt() const  { return m_showDamageAsDirt; }

 
 
void  ArmorGLCompTemplate::setUseMMOnDeath(bool v) { m_useMMOnDeath = v; }


 
 
bool  ArmorGLCompTemplate::getUseMMOnDeath()       { return m_useMMOnDeath; }

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:2038 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:12722 std::vector::_M_fill_insert */
/* RECON: missing 33:23519 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:25912 std::vector::erase */
/* RECON: missing 33:42955 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:56401 std::__uninitialized_copy_aux */
/* RECON: missing 33:58854 std::fill */
/* RECON: missing 33:61349 std::__uninitialized_copy_aux */
