#line 1 "Physics/MaterialManager.cpp"
 
 

#include "MaterialManager.h"
#include "MMCell.h"                  
#include "Material.h"                
#include "../Core/StringUtil.h"
#include "../IO/Stream/IStream.h"
#include "../Game/Objects/IObjectTemplate.h"
#include <cstdio>
#include <cstdlib>
#if defined(_MSC_VER)
#include <intrin.h>                  
#endif
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
void MaterialManager::addRef()
{
    ++m_refCount;
}

int MaterialManager::getRef()
{
    return m_refCount;
}

int MaterialManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0)
        delete this;

    return remaining;
}

void* MaterialManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<MaterialManager*>(this);

     
     
     
     
    if (iid == 0xC4AE)
        return const_cast<MaterialManager*>(this);

    return 0;
}

 
 
 
MaterialManager::MaterialManager()
    : m_refCount(1)
    , m_unknown10(0)
    , m_attMaterial(10001)
    , m_defMaterial(10001)
    , m_speedDamage(0.1f)
    , m_defaultDamage(1.0f)
    , m_cells(10000)             
{
     
     
}

 
 
 
MaterialManager::~MaterialManager()
{
    MaterialManager::removeAll();
}

 
 
Material* MaterialManager::createMaterial(const std::string& name)
{
    Material* material = new Material();
    unsigned int id = 0;
    while (m_materials.find(id) != m_materials.end())
    {
        if (++id > 254u)
            return 0;
    }
    m_materials.insert(std::make_pair(id, material));
    material->setName(name);
    return material;
}

 
 
void MaterialManager::removeMaterial(unsigned int id)
{
    if (!(id < 10000u))
    {
         
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }
    std::map<unsigned int, Material*>::iterator it = m_materials.find(id);
    if (it != m_materials.end())
    {
        delete it->second;
        m_materials.erase(it);
    }
}

 
unsigned int MaterialManager::getMaterialId(const std::string& name)
{
    for (std::map<unsigned int, Material*>::iterator it = m_materials.begin(); it != m_materials.end(); ++it)
        if (compareIgnoreCase(it->second->getName(), name) == 0)
            return it->first;
    return 0;
}

 
 
Material* MaterialManager::getMaterialByName(const std::string& name)
{
    for (std::map<unsigned int, Material*>::iterator it = m_materials.begin(); it != m_materials.end(); ++it)
    {
        Material* material = it->second;
        if (compareIgnoreCase(material->getName(), name) == 0)
            return material;
    }
    return 0;
}

 
 
bool MaterialManager::saveMaterials(io::IStream* stream)
{
    std::ostringstream out;
    for (std::map<unsigned int, Material*>::iterator it = m_materials.begin(); it != m_materials.end(); ++it)
    {
        Material* material = it->second;
        if (material->getName().empty())
            continue;
        out << "Material.active " << static_cast<int>(it->first) << std::endl;
        out << "Material.name \"" << material->getName() << '"' << std::endl;
        out << "Material.type " << material->getType() << std::endl;
        out << "Material.friction " << material->getFriction() << std::endl;
        out << "Material.elasticity " << material->getElasticity() << std::endl;
        out << "Material.resistance " << material->getResistance() << std::endl;
        if (material->getProjectileCollisionHardness() != 0.0f)
            out << "Material.projectileCollisionHardness " << material->getProjectileCollisionHardness() << std::endl;
        if (material->getDamageLoss() != -1.0f)
        {
            out << "Material.damageLoss " << material->getDamageLoss() << std::endl;
            if (material->getMinDamageLoss() != 0.0f)
                out << "Material.minDamageLoss " << material->getMinDamageLoss() << std::endl;
            if (material->getMaxDamageLoss() != 100000.0f)
                out << "Material.maxDamageLoss " << material->getMaxDamageLoss() << std::endl;
        }
        if (material->getPenetrationDeviation() != 0.1f)
            out << "Material.penetrationDeviation " << material->getPenetrationDeviation() << std::endl;
        if (material->getOverrideNeverPenetrate()) out << "Material.overrideNeverPenetrate 1" << std::endl;
        if (material->getHasWaterPhysics()) out << "Material.hasWaterPhysics " << material->getHasWaterPhysics() << std::endl;
        if (material->getIsBarbwire()) out << "Material.isBarbwire " << material->getIsBarbwire() << std::endl;
        if (material->getIsOneSided()) out << "Material.isOneSided " << material->getIsOneSided() << std::endl;
        if (material->getIsSeeThrough()) out << "Material.isSeeThrough " << material->getIsSeeThrough() << std::endl;
        out << std::endl;
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
 
 
bool MaterialManager::saveCells(io::IStream* stream)
{
    std::ostringstream out;
    for (std::map<unsigned int, Material*>::const_iterator a = getMaterialMap().begin(); a != getMaterialMap().end(); ++a)
    {
        for (std::map<unsigned int, Material*>::const_iterator b = getMaterialMap().begin(); b != getMaterialMap().end(); ++b)
        {
            MMCell* cell = static_cast<MMCell*>(getCell(a->first, b->first));
            if (!cell)
                continue;
            out << "MaterialManager.createCell " << static_cast<int>(a->first) << ' ' << static_cast<int>(b->first) << std::endl;
            if (cell->m_damageMod >= 0.0f) out << "MaterialManager.damageMod " << cell->m_damageMod << std::endl;
            for (__typeof__((cell->m_effectTemplates).begin()) ir6_5196=(cell->m_effectTemplates).begin(), er6_5196=(cell->m_effectTemplates).end(); ir6_5196!=er6_5196; ++ir6_5196) if (bool fr6_5196=false) {} else for (const __typeof__(*ir6_5196)& effect=*ir6_5196; !fr6_5196; fr6_5196=true)
                if (effect.second) out << "MaterialManager.setEffectTemplate " << effect.first << ' ' << effect.second->getName() << std::endl;
            for (__typeof__((cell->m_decalTemplates).begin()) ir5_5372=(cell->m_decalTemplates).begin(), er5_5372=(cell->m_decalTemplates).end(); ir5_5372!=er5_5372; ++ir5_5372) if (bool fr5_5372=false) {} else for (const __typeof__(*ir5_5372)& decal=*ir5_5372; !fr5_5372; fr5_5372=true)
                if (decal.second) out << "MaterialManager.setDecalTemplate " << decal.first << ' ' << decal.second->getName() << std::endl;
            for (__typeof__((cell->m_soundTemplates).begin()) ir4_5543=(cell->m_soundTemplates).begin(), er4_5543=(cell->m_soundTemplates).end(); ir4_5543!=er4_5543; ++ir4_5543) if (bool fr4_5543=false) {} else for (const __typeof__(*ir4_5543)& sound=*ir4_5543; !fr4_5543; fr4_5543=true)
                if (sound.second.soundTemplate) out << "MaterialManager.setSoundTemplate " << sound.first << ' ' << sound.second.soundTemplate->getName() << std::endl;
        }
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
unsigned int MaterialManager::getAttMaterial() const   { return m_attMaterial; }
unsigned int MaterialManager::getDefMaterial() const   { return m_defMaterial; }
float        MaterialManager::getSpeedDamage() const   { return m_speedDamage; }
float        MaterialManager::getDefaultDamage() const { return m_defaultDamage; }

void MaterialManager::setSpeedDamage(float v)   { m_speedDamage = v; }
void MaterialManager::setDefaultDamage(float v) { m_defaultDamage = v; }

 
const std::map<unsigned int, Material*>& MaterialManager::getMaterialMap()
{
    return m_materials;
}

 
 
Material* MaterialManager::getMaterialPtr()
{
    return getMaterialPtr(m_attMaterial);
}

 
 
Material* MaterialManager::getMaterialPtr(unsigned int id)
{
    std::map<unsigned int, Material*>::iterator it = m_materials.find(id);
    if (it != m_materials.end())
        return it->second;
    if (id)
        return getMaterialPtr(0u);
    return 0;
}

 
 
Material* MaterialManager::getMaterialById(unsigned int id)
{
    std::map<unsigned int, Material*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); it++)
    {
        if (id == (*it).first)
            return (*it).second;
    }
    return 0;
} 

 
 
 
IBase* MaterialManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    MaterialManager* self = new MaterialManager();        

    void* itf = self->queryInterface(iid);                
    if (itf == 0)
        self->release();                                  

    return static_cast<IBase*>(itf);
}

 
void killMMCell(const IMMCell* cell)
{
    if (cell)
        delete cell;                                      
}

 
 
 
 
 
 
 
void MaterialManager::removeAll()
{
    for (std::map<unsigned int, Material*>::iterator i = m_materials.begin();
         i != m_materials.end(); ++i)
    {
        if (i->second)                                    
            delete i->second;                             
    }
    m_materials.clear();                                  

    typedef Hash<unsigned int, IMMCell*, UIntHashFunc> CellTable;
    for (unsigned int bucket = 0; bucket < m_cells.m_maxSize; ++bucket)
    {
        for (CellTable::Node* n = m_cells.m_buckets[bucket]; n != 0; n = n->next)
            killMMCell(n->value);                         
    }
    m_cells.clear();                                      
}

 
unsigned int getMaterialHashKey(unsigned int a, unsigned int b)
{
    return a * 10000u + b;
}

 
 

 
 
 
void MaterialManager::setAttMaterial(unsigned int id)
{
    if (!(id < 10000u))
    {
         
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }
    if (m_materials.find(id) == m_materials.end())
    {
        Material* m = new Material();
        if (!m)
            return;
        m_materials.insert(std::make_pair(id, m));
    }
    m_attMaterial = id;
}

 
 
void MaterialManager::setDefMaterial(unsigned int id)
{
    if (!(id < 10000u))
    {
         
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }
    m_defMaterial = id;
}

 
 
 
 
 
IMMCell* MaterialManager::getCreateCell(unsigned int a, unsigned int b)
{
    if (a >= 10000u || b >= 10000u)
        return 0;
    const unsigned int key = getMaterialHashKey(a, b);
    m_defMaterial = b;
    m_attMaterial = a;
    IMMCell* cell;
    if (!m_cells.get(key, cell))
    {
        cell = new MMCell();
        m_cells.insert(key, cell);
    }
    return cell;
}

 
IMMCell* MaterialManager::getCreateCell()
{
    const unsigned int a = m_attMaterial;
    if (a < 10000u && m_defMaterial < 10000u)
        return getCreateCell(a, m_defMaterial);
    return 0;
}

IMMCell* MaterialManager::getCell(unsigned int a, unsigned int b)
{
    if (a > 9999u || b > 9999u)
        return 0;
    const unsigned int key = getMaterialHashKey(a, b);
    IMMCell* cell;
    if (m_cells.get(key, cell))
        return cell;
    return 0;
}

 
 
IMMCell* MaterialManager::getCell()
{
    const unsigned int a = m_attMaterial;
    if (a <= 9999u && m_defMaterial <= 9999u)
        return getCell(a, m_defMaterial);
    return 0;
}

 
 
 
float MaterialManager::getFrictionForMaterial(unsigned int id)
{
    Material* m = getMaterialPtr(id);
    if (!m)
    {
        m = getMaterialPtr(0u);
        if (!m)
            return 1.0f;
    }
    return m->getFriction();                                     
}

float MaterialManager::getElasticityForMaterial(unsigned int id)
{
    Material* m = getMaterialPtr(id);
    if (!m)
    {
        m = getMaterialPtr(0u);
        if (!m)
            return 1.0f;
    }
    return m->getElasticity();                                   
}

float MaterialManager::getResistanceForMaterial(unsigned int id)
{
    Material* m = getMaterialPtr(id);
    if (!m)
    {
        m = getMaterialPtr(0u);
        if (!m)
            return 1.0f;
    }
    return m->getResistance();                                   
}

 
 
float MaterialManager::getDamageMod(unsigned int a, unsigned int b)
{
    IMMCell* cell = getCell(a, b);                                
    float mod;
    if (!cell || (mod = cell->getDamageMod()) == -1.0f)
    {
        cell = getCell(a, 0u);
        if (!cell)
            return m_defaultDamage;
        mod = cell->getDamageMod();
        if (mod == -1.0f)
            return m_defaultDamage;
    }
    return mod;
}

 
 
void* MaterialManager::getEffectTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    void* result;
    if (!cell || (result = cell->getEffectTemplate(index, true)) == 0)    
    {
        cell = getCell(a, 0u);
        if (!cell)
            return 0;
        result = cell->getEffectTemplate(index, true);
        if (!result)
            return 0;
    }
    return result;
}

 
 
void* MaterialManager::getDecalTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    IObjectTemplate* result = 0;
    if (cell)
        result = cell->getDecalTemplate(index, true);
    if (!result)
    {
        cell = getCell(a, 0u);
        if (!cell)
            return 0;
        result = cell->getDecalTemplate(index, true);
        if (!result)
            return 0;
    }
    return result;
}

 
 
 
IObjectTemplate* MaterialManager::getSoundTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    IObjectTemplate* result = 0;
    if (cell)
        result = cell->getSoundTemplate(index, true);
    if (!result)
    {
        cell = getCell(a, 0u);
        if (!cell)
            return 0;
        result = cell->getSoundTemplate(index, true);
        if (!result)
            return 0;
    }
    return result;
}

 
 
void* MaterialManager::getSound(unsigned int a, unsigned int b, int index, bool flag)
{
    IMMCell* cell = getCell(a, b);
    void* result;
    if (!cell || (result = cell->getSound(index, flag)) == 0)
    {
        cell = getCell(a, 0u);
        if (!cell)
            return 0;
        result = cell->getSound(index, flag);
        if (!result)
            return 0;
    }
    return result;
}

}  
}  
}  
