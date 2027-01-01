/* RECON: partial 33:890 */ #line 1 "Physics/MaterialManager.cpp"
 
 
#include <iostream>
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

// The cell table keeps the address of the hash functor its constructor was given (a temporary).
template <>
inline Hash<unsigned int, world::IMMCell*, UIntHashFunc>::Hash(unsigned int maxSize)  // [CHOSEN, not recovered] invented specialisation of the constructor
/* RECON: unverified */ {
    const UIntHashFunc& hashFunc = UIntHashFunc();
    m_maxSize = maxSize;
    m_hashFunc = &hashFunc;

    m_buckets = new Node*[m_maxSize];
    for (unsigned int i = 0; i < m_maxSize; ++i)
        m_buckets[i] = 0;
}

namespace world {

IMaterial::~IMaterial()
{
}

Material::Material()
    : m_type(1), m_friction(1.0f), m_elasticity(0.0f), m_resistance(0.01f),
      m_projectileCollisionHardness(0.0f), m_damageLoss(-1.0f), m_minDamageLoss(0.0f),
      m_maxDamageLoss(100000.0f), m_penetrationDeviation(0.1f),
      m_overrideNeverPenetrate(false), m_hasWaterPhysics(false), m_isBarbwire(false),
      m_isOneSided(false), m_isSeeThrough(false)
{
}

MaterialManager::MaterialManager()
    : m_refCount(1)
    , m_attMaterial(10001)
    , m_defMaterial(10001)
    , m_speedDamage(0.1f)
    , m_defaultDamage(1.0f)
    , m_cells(10000)             
/* RECON: different 33:36787 */ {
     
     
}

MaterialManager::~MaterialManager()
{
    MaterialManager::removeAll();
}

Material* MaterialManager::createMaterial(const std::string& name)
{
    Material* material = new Material();
    for (int id = 0; id < 255; ++id)
    {
        if (m_materials.find(id) == m_materials.end())
        {
            m_materials.insert(std::make_pair((unsigned int)id, (IMaterial*)material));
            material->setName(name);
            return material;
        }
    }
    return 0;
}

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

 
 
void MaterialManager::removeMaterial(unsigned int id)
{
    if (!(id < 10000u))
    {
        char message[320];
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            std::sprintf(message, "%s(%d): %s %u", __FILE__, __LINE__, "id < 10000", id);
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }
    std::map<unsigned int, IMaterial*>::iterator it = m_materials.find(id);
    if (it != m_materials.end())
    {
        delete it->second;
        m_materials.erase(it);
    }
}

static int stub_9(int*) /* RECON: stub 33:22106 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_9(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_9(a); } return x+y+z; }  
unsigned int getMaterialHashKey(unsigned int a, unsigned int b)
{
    return a * 10000u + b;
}

 
 
void killMMCell(const IMMCell* cell)
{
    if (cell)
        delete cell;                                      
}

 
 
void MaterialManager::removeAll()
{
    std::map<unsigned int, IMaterial*>::iterator i;
    for (i = m_materials.begin(); i != m_materials.end(); ++i)
        delete i->second;
    m_materials.clear();

    typedef Hash<unsigned int, IMMCell*, UIntHashFunc> CellTable;
    CellTable& cells = m_cells;
    for (unsigned int bucket = 0; bucket < cells.m_maxSize; ++bucket)
    {
        for (CellTable::Node* n = cells.m_buckets[bucket]; n != 0; n = n->next)
            killMMCell(n->value);
    }
    cells.clear();
}

 
 
 
unsigned int MaterialManager::getMaterialId(const std::string& name)
{
    std::map<unsigned int, IMaterial*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); ++it)
        if (compareIgnoreCase(static_cast<Material*>(it->second)->getName(), name) == 0)
            return it->first;
    return 0;
}

 
unsigned int MaterialManager::getAttMaterial() const   /* RECON: unverified */ { return m_attMaterial; }
unsigned int MaterialManager::getDefMaterial() const   /* RECON: unverified */ { return m_defMaterial; }
float        MaterialManager::getSpeedDamage() const   /* RECON: unverified */ { return m_speedDamage; }
float        MaterialManager::getDefaultDamage() const /* RECON: unverified */ { return m_defaultDamage; }

Material* MaterialManager::getMaterialPtr(unsigned int id)
/* RECON: different 33:43709 */ {
    std::map<unsigned int, IMaterial*>::iterator it;
    it = m_materials.find(id);
    std::map<unsigned int, IMaterial*>::iterator end = m_materials.end();
    if (it != end)
        return static_cast<Material*>(it->second);
    if (id)
        return getMaterialPtr(0u);
    return 0;
}
bool MaterialManager::saveMaterials(io::IStream* stream)
{
    std::ostringstream out;
    std::map<unsigned int, IMaterial*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); ++it)
    {
        Material* material = static_cast<Material*>(it->second);
        if (material->getName().empty())
            continue;
        out << "Material.active " << static_cast<int>(it->first) << std::endl;
        out << "Material.name \"" << material->getName() << "\"" << std::endl;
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
    typedef std::map<unsigned int, IMaterial*> MaterialMap;  // [CHOSEN, not recovered] local type name is invented
    MaterialMap::iterator a;
    for (a = const_cast<MaterialMap&>(getMaterialMap()).begin(); a != const_cast<MaterialMap&>(getMaterialMap()).end(); a++)  // [CHOSEN, not recovered] cast stands for non-const getMaterialMap() result
    {
        MaterialMap::iterator b;
        for (b = const_cast<MaterialMap&>(getMaterialMap()).begin(); b != const_cast<MaterialMap&>(getMaterialMap()).end(); b++)  // [CHOSEN, not recovered] cast stands for non-const getMaterialMap() result
        {
            MMCell* cell = static_cast<MMCell*>(getCell(a->first, b->first));
            if (!cell)
                continue;
            out << "MaterialManager.createCell " << static_cast<int>(a->first) << " " << static_cast<int>(b->first) << std::endl;
            if (cell->m_damageMod >= 0.0f) out << "MaterialManager.damageMod " << cell->m_damageMod << std::endl;
            std::map<unsigned int, IObjectTemplate*>::iterator effect;
            for (effect = cell->m_effectTemplates.begin(); effect != cell->m_effectTemplates.end(); effect++)
                if (effect->second) out << "MaterialManager.setEffectTemplate " << effect->first << " " << effect->second->getName() << std::endl;
            std::map<unsigned int, IObjectTemplate*>::iterator decal;
            for (decal = cell->m_decalTemplates.begin(); decal != cell->m_decalTemplates.end(); decal++)
                if (decal->second) out << "MaterialManager.setDecalTemplate " << decal->first << " " << decal->second->getName() << std::endl;
            std::map<unsigned int, MMCell::CellSound>::iterator sound;
            for (sound = cell->m_soundTemplates.begin(); sound != cell->m_soundTemplates.end(); sound++)
                if (sound->second.soundTemplate) out << "MaterialManager.setSoundTemplate " << sound->first << " " << sound->second.soundTemplate->getName() << std::endl;
        }
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
 
Material* MaterialManager::getMaterialByName(const std::string& name)
{
    std::map<unsigned int, IMaterial*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); it++)
    {
        Material* material = static_cast<Material*>(it->second);
        if (compareIgnoreCase(material->getName(), name) == 0)
            return material;
    }
    return 0;
}

 
 
Material* MaterialManager::getMaterialById(unsigned int id)
{
    std::map<unsigned int, IMaterial*>::iterator it;
    for (it = m_materials.begin(); it != m_materials.end(); it++)
    {
        if (id == (*it).first)
            return static_cast<Material*>((*it).second);
    }
    return 0;
} 

 
 
Material* MaterialManager::getMaterialPtr()
{
    return getMaterialPtr(m_attMaterial);
}

 
 
 
const std::map<unsigned int, IMaterial*>& MaterialManager::getMaterialMap()
{
    return m_materials;
}

 
void MaterialManager::setSpeedDamage(float v)   { m_speedDamage = v; }

 
 
 
 
 
 
 
void MaterialManager::setDefaultDamage(float v) { m_defaultDamage = v; }

 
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

 
 

 
 
 
void MaterialManager::setAttMaterial(unsigned int id)
/* RECON: different 33:32977 */ {
    if (!(id < 10000u))
    {
        char message[320];
        char number[8];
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
        char message[352];
        char number[8];
         
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }
    m_defMaterial = id;
}

 
 
 
 
 
IMMCell* MaterialManager::getCreateCell(unsigned int a, unsigned int b)
/* RECON: different 33:47192 */ {
    if (a >= 10000u || b >= 10000u)
        return 0;
    const unsigned int key = getMaterialHashKey(a, b);
    m_attMaterial = a;
    m_defMaterial = b;
    IMMCell* cell;
    const bool found = m_cells.get(key, cell);
    if (found)
        return cell;
    cell = new MMCell();
    m_cells.insertUnique(key, cell);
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

 
 
 
float MaterialManager::getDamageMod(unsigned int a, unsigned int b)
{
    IMMCell* cell = getCell(a, b);
    if (cell)
    {
        float mod = cell->getDamageMod();
        if (mod != -1.0f)
            return mod;
    }
    cell = getCell(a, 0u);
    if (cell)
    {
        float mod = cell->getDamageMod();
        if (mod != -1.0f)
            return mod;
    }
    return m_defaultDamage;
}

void* MaterialManager::getDecalTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    if (cell)
    {
        IObjectTemplate* t = cell->getDecalTemplate(index, true);
        if (t)
            return t;
    }
    cell = getCell(a, 0u);
    if (cell)
    {
        IObjectTemplate* t = cell->getDecalTemplate(index, true);
        if (t)
            return t;
    }
    return 0;
}

void* MaterialManager::getEffectTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    if (cell)
    {
        IObjectTemplate* t = cell->getEffectTemplate(index, true);
        if (t)
            return t;
    }
    cell = getCell(a, 0u);
    if (cell)
    {
        IObjectTemplate* t = cell->getEffectTemplate(index, true);
        if (t)
            return t;
    }
    return 0;
}

 
 
IObjectTemplate* MaterialManager::getSoundTemplate(unsigned int a, unsigned int b, int index)
{
    IMMCell* cell = getCell(a, b);
    if (cell)
    {
        IObjectTemplate* t = cell->getSoundTemplate(index, true);
        if (t)
            return t;
    }
    cell = getCell(a, 0u);
    if (cell)
    {
        IObjectTemplate* t = cell->getSoundTemplate(index, true);
        if (t)
            return t;
    }
    return 0;
}

 
 
void* MaterialManager::getSound(unsigned int a, unsigned int b, int index, bool flag)
{
    IMMCell* cell = getCell(a, b);
    if (cell)
    {
        void* s = cell->getSound(index, flag);
        if (s)
            return s;
    }
    cell = getCell(a, 0u);
    if (cell)
    {
        void* s = cell->getSound(index, flag);
        if (s)
            return s;
    }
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

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:896 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:12661 std::_Rb_tree::_M_erase */
/* RECON: missing 33:15450 dice::hfe::world::MaterialManager::getSpeedDamage */
/* RECON: missing 33:18698 dice::hfe::world::MMCell::setSoundTemplate */
/* RECON: missing 33:22679 std::_Rb_tree::find */
/* RECON: missing 33:24613 dice::hfe::world::MaterialManager::getDefaultDamage */
/* RECON: missing 33:25953 dice::hfe::world::MMCell::setDamageMod */
/* RECON: missing 33:30091 dice::hfe::world::MMCell::getDamageMod */
/* RECON: missing 33:30200 std::_Rb_tree::_M_insert */
/* RECON: missing 33:42757 std::_Rb_tree::insert_unique */
/* RECON: missing 33:44355 std::_Rb_tree::find */
/* RECON: missing 33:47762 std::_Rb_tree::_M_erase */
/* RECON: missing 33:49359 std::_Rb_tree::_M_insert */
/* RECON: missing 33:50281 std::_Rb_tree::insert_unique */
/* RECON: missing 33:54563 dice::hfe::world::MMCell::setEffectTemplate */
/* RECON: missing 33:61903 dice::hfe::world::MaterialManager::getDefMaterial */
/* RECON: missing 33:64546 dice::hfe::world::MMCell::setDecalTemplate */
