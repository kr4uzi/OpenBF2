/* RECON: partial 33:920 */ #line 1 "Game/Objects/SpawnPointTemplate.cpp"
 
#include <iostream>
#include "SpawnPointTemplate.h"
#include "../../IO/Stream/IStream.h"
#include <cmath>
#include <sstream>
#include "SpawnPoint.h"                  

#include "../../Core/Ids.h"

namespace dice {
namespace hfe {

 
 
 
 
 
 
 
SpawnPointTemplate::SpawnPointTemplate()
    : m_refCount(1),
      m_spawnPositionOffset(0.0f, 1.02f, 0.0f)
/* RECON: different 33:14936 33:53366 */ {
    m_spawnPreventionDelay = 0.0f;
    m_group = 0;
    m_controlPointId = 0xFFFFFFFFu;               
    m_active = true;                              
    m_enterOnSpawn = false;
    m_aiEnterOnSpawn = false;
    m_spawnAsParaTroper = false;
    m_minSpawnHeight = -1.0f;                     
    m_scatterSpawnPositions = false;
    m_onlyForHuman = false;
    m_onlyForAI = false;
    m_allowSpawnCloseToVehicle = false;

    updateFlags(0x50, 0);
}

 
SpawnPointTemplate::~SpawnPointTemplate()
/* RECON: unverified */ {
}

 
 
IBase* SpawnPointTemplate::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    SpawnPointTemplate* object = new SpawnPointTemplate;
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result)
        object->release();
    return result;
}

 
void SpawnPointTemplate::addRef()  { ++m_refCount; }
int  SpawnPointTemplate::getRef()  { return m_refCount; }

int SpawnPointTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

 
 
 
 
 
void* SpawnPointTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:33657 */ {
    if (iid == IID_IBase || iid == world::IID_IObjectTemplate)
        return static_cast<world::IObjectTemplate*>(const_cast<SpawnPointTemplate*>(this));
    if (iid == IID_ISpawnPointTemplate)
        return static_cast<ISpawnPointTemplate*>(const_cast<SpawnPointTemplate*>(this));
    return iid == io::IID_IConsoleSaveable ? static_cast<io::IConsoleSaveable*>(const_cast<SpawnPointTemplate*>(this)) : 0;
}

unsigned int SpawnPointTemplate::getClassID() const { return CID_SpawnPointTemplate; }

 
 
 
void* SpawnPointTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_SpawnPointTemplate)
        return this;
    return classId == world::CID_ObjectTemplate ? this : 0;
}

 
 
world::IObject* SpawnPointTemplate::createObject() const
{
    return new SpawnPoint(this);                      
}

 
void  SpawnPointTemplate::setSpawnPositionOffset(Vec3& v)
/* RECON: different 33:32076 */ {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    Vec3* dst = &m_spawnPositionOffset;
    dst->x = x;
    dst->y = y;
    dst->z = z;
}
Vec3& SpawnPointTemplate::getSpawnPositionOffset()          { return m_spawnPositionOffset; }
void  SpawnPointTemplate::setSpawnPreventionDelay(float v)  { m_spawnPreventionDelay = v; }
float SpawnPointTemplate::getSpawnPreventionDelay()         { return m_spawnPreventionDelay; }
void  SpawnPointTemplate::setGroup(unsigned int v)          { m_group = v; }
unsigned int SpawnPointTemplate::getGroup()                 { return m_group; }
void  SpawnPointTemplate::setControlPointId(unsigned int v) { m_controlPointId = v; }
unsigned int SpawnPointTemplate::getControlPointId() const  { return m_controlPointId; }
void  SpawnPointTemplate::setActive(bool v)                 { m_active = v; }
bool  SpawnPointTemplate::getActive()                       { return m_active; }
void  SpawnPointTemplate::setEnterOnSpawn(bool v)           { m_enterOnSpawn = v; }
bool  SpawnPointTemplate::getEnterOnSpawn()                 { return m_enterOnSpawn; }
void  SpawnPointTemplate::setAIEnterOnSpawn(bool v)         { m_aiEnterOnSpawn = v; }
bool  SpawnPointTemplate::getAIEnterOnSpawn()               { return m_aiEnterOnSpawn; }
void  SpawnPointTemplate::setSpawnAsParaTroper(bool v)      { m_spawnAsParaTroper = v; }
bool  SpawnPointTemplate::getSpawnAsParaTroper()            { return m_spawnAsParaTroper; }
void  SpawnPointTemplate::setMinSpawnHeight(float v)        { m_minSpawnHeight = v; }
float SpawnPointTemplate::getMinSpawnHeight() const         { return m_minSpawnHeight; }
void  SpawnPointTemplate::setScatterSpawnPositions(bool v)  { m_scatterSpawnPositions = v; }
bool  SpawnPointTemplate::getScatterSpawnPositions()        { return m_scatterSpawnPositions; }
void  SpawnPointTemplate::setOnlyForAI(bool v)              { m_onlyForAI = v; }
bool  SpawnPointTemplate::getOnlyForAI() const              { return m_onlyForAI; }
void  SpawnPointTemplate::setOnlyForHuman(bool v)           { m_onlyForHuman = v; }
bool  SpawnPointTemplate::getOnlyForHuman() const           { return m_onlyForHuman; }
void  SpawnPointTemplate::setAllowSpawnCloseToVehicle(bool v){ m_allowSpawnCloseToVehicle = v; }
bool  SpawnPointTemplate::getAllowSpawnCloseToVehicle() const{ return m_allowSpawnCloseToVehicle; }

 
 
inline bool isSameVec3(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and place are guessed
/* RECON: unverified */ {
    const float eps = 1.19209290e-7f;
    const float* p = &a.x; // [CHOSEN, not recovered] pointer reads keep the load order
    const float* q = &b.x; // [CHOSEN, not recovered] pointer reads keep the load order
    return std::fabs(p[0] - q[0]) <= eps &&
           std::fabs(p[1] - q[1]) <= eps &&
           std::fabs(p[2] - q[2]) <= eps;
}

inline bool isDifferentVec3(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and place are guessed
/* RECON: unverified */ {
    return !isSameVec3(a, b);
}

bool SpawnPointTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:18606 */ {
    std::ostringstream out;
    if (!world::ObjectTemplate::makeScript(stream)) return false;
    if (isDifferentVec3(m_spawnPositionOffset, Vec3(0.0f, 1.02f, 0.0f)))
    {
        std::ostream& line = out << "ObjectTemplate.setSpawnPositionOffset "; // [CHOSEN, not recovered] local's name; kept stream is proven
        line << m_spawnPositionOffset.x << '/';
        line << m_spawnPositionOffset.y << '/';
        line << m_spawnPositionOffset.z << std::endl;
    }
    if (m_spawnPreventionDelay != 0.0f) out << "ObjectTemplate.setSpawnPreventionDelay " << m_spawnPreventionDelay << std::endl;
    if (m_group) out << "ObjectTemplate.setGroup " << static_cast<int>(m_group) << std::endl;
    if (m_controlPointId != 0xFFFFFFFFu) out << "ObjectTemplate.setControlPointId " << static_cast<int>(m_controlPointId) << std::endl;
    if (m_enterOnSpawn) out << "ObjectTemplate.setEnterOnSpawn " << m_enterOnSpawn << std::endl;
    if (m_aiEnterOnSpawn) out << "ObjectTemplate.setAIEnterOnSpawn " << m_aiEnterOnSpawn << std::endl;
    if (m_spawnAsParaTroper) out << "ObjectTemplate.setSpawnAsParaTroper " << m_spawnAsParaTroper << std::endl;
    if (m_scatterSpawnPositions) out << "ObjectTemplate.setScatterSpawnPositions " << m_scatterSpawnPositions << std::endl;
    if (m_onlyForHuman) out << "ObjectTemplate.setOnlyForHuman " << m_onlyForHuman << std::endl;
    if (m_onlyForAI) out << "ObjectTemplate.setOnlyForAI " << m_onlyForAI << std::endl;
    if (m_allowSpawnCloseToVehicle) out << "ObjectTemplate.setAllowSpawnCloseToVehicle " << m_allowSpawnCloseToVehicle << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
/* RECON: missing 33:11218 dice::hfe::world::ObjectTemplate::setAnchor */
/* RECON: missing 33:12624 dice::hfe::world::ObjectTemplate::setPhysicsNodeComponent */
/* RECON: missing 33:13040 dice::hfe::world::ObjectTemplate::getCreator */
/* RECON: missing 33:15770 dice::hfe::world::ObjectTemplate::setNetworkableInfo */
/* RECON: missing 33:16060 dice::hfe::world::ObjectTemplate::getMaterial */
/* RECON: missing 33:16900 dice::hfe::world::ObjectTemplate::getAnchorPos */
/* RECON: missing 33:18490 dice::hfe::world::ObjectTemplate::getFlags */
/* RECON: missing 33:19035 dice::hfe::world::ObjectTemplate::setModifiedByUser */
/* RECON: missing 33:19065 dice::hfe::world::ObjectTemplate::getAnchor */
/* RECON: missing 33:19183 dice::hfe::world::ObjectTemplate::templateInitialize */
/* RECON: missing 33:22061 dice::hfe::world::ObjectTemplate::setMaterial */
/* RECON: missing 33:24494 dice::hfe::world::ObjectTemplate::removeGameLogicComponents */
/* RECON: missing 33:27779 dice::hfe::world::ObjectTemplate::setGameLogicComponents */
/* RECON: missing 33:32298 dice::hfe::world::ObjectTemplate::setHudComponents */
/* RECON: missing 33:36541 dice::hfe::world::ObjectTemplate::setResponsePhysicsComponent */
/* RECON: missing 33:41023 dice::hfe::world::ObjectTemplate::setSpecialMaterials */
/* RECON: missing 33:41140 dice::hfe::world::ObjectTemplate::getIsOvergrowth */
/* RECON: missing 33:43914 dice::hfe::world::ObjectTemplate::removeHudComponents */
/* RECON: missing 33:46683 dice::hfe::world::ObjectTemplate::getNetworkableInfo */
/* RECON: missing 33:48374 dice::hfe::world::ObjectTemplate::setCullRadiusScale */
/* RECON: missing 33:50301 dice::hfe::world::ObjectTemplate::setAnchorOffset */
/* RECON: missing 33:53999 dice::hfe::world::ObjectTemplate::getAnchorOffset */
/* RECON: missing 33:54570 dice::hfe::world::ObjectTemplate::getModifiedByUser */
/* RECON: missing 33:55406 dice::hfe::world::IObjectTemplate::getCollisionMesh */
/* RECON: missing 33:56463 dice::hfe::world::ObjectTemplate::setPhysicsComponent */
/* RECON: missing 33:59258 dice::hfe::world::ObjectTemplate::getComponentMap */
/* RECON: missing 33:59398 dice::hfe::world::ObjectTemplate::setId */
/* RECON: missing 33:61497 dice::hfe::world::ObjectTemplate::getMaterialVector */
/* RECON: missing 33:63390 dice::hfe::world::ObjectTemplate::getId */
/* RECON: missing 33:63604 dice::hfe::world::ObjectTemplate::getCullRadiusScale */
/* RECON: missing 33:65490 dice::hfe::world::ObjectTemplate::getSpecialMaterials */
/* RECON: missing 33:65500 dice::hfe::world::ObjectTemplate::removePhysicsComponent */
/* RECON: missing 33:67519 dice::hfe::world::ObjectTemplate::setIsOvergrowth */
/* RECON: missing 33:67732 dice::hfe::world::IObjectTemplate::setCollisionMesh */
/* RECON: missing 33:68344 dice::hfe::world::ObjectTemplate::setCreator */
