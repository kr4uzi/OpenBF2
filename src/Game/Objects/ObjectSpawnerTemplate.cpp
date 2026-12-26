/* RECON: partial */ #line 1 "Game/Objects/Game/ObjectSpawner.cpp"
 

#include "ObjectSpawnerTemplate.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>

#include "../../Core/Ids.h"
#include "Game/ObjectSpawner.h"                   
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../IGameLogic.h"                        
#include "../GameServer/ServerSettings.h"         

namespace dice {
namespace hfe {
namespace world {

 
ObjectSpawnerTemplate::ObjectSpawnerTemplate()
/* RECON: different 33:21077 33:59201 */ {
    m_refCount = 1;                               
     
     
     
    for (int i = 0; i < 3; ++i)
        m_objectTemplates[i].resolved = 0;

    m_minSpawnDelay = 30.0f;                      
    m_maxSpawnDelay = 60.0f;                      
    m_timeToLive = 60.0f;                         
    m_distance = 50.0f;                           
    m_team = 0;                                   
    m_nrOfObjectToSpawn = -1;                     
    m_maxNrOfObjectSpawned = 1;                   
    m_radius = 5.0f;                              
    m_useButtonRadius = 0.0f;                     
    m_spawnOffset.x = 0.0f;                       
    m_spawnOffset.y = 0.0f;
    m_spawnOffset.z = 0.0f;
    m_damageWhenLost = 50.0f;                     
    m_controlPointId = -1;                        
    m_holdObject = false;                         
    m_teamOnVehicle = false;                      
    m_byte1C2 = false;                            
    m_spawnDelayAtStart = false;                  
    m_activeOnStart = true;                       

    updateFlags(0x50, 0);                         
}

ObjectSpawnerTemplate::~ObjectSpawnerTemplate() /* RECON: different 33:11156 33:28968 */ {}

void ObjectSpawnerTemplate::addRef()  { ++m_refCount; }
int  ObjectSpawnerTemplate::getRef()  { return m_refCount; }
int  ObjectSpawnerTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
 
void* ObjectSpawnerTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)            return const_cast<ObjectSpawnerTemplate*>(this);
    if (iid == IID_IObjectTemplate)  return const_cast<ObjectSpawnerTemplate*>(this);
    if (iid == IID_ISimpleObjectTemplate)
        return static_cast<ISimpleObjectTemplate*>(const_cast<ObjectSpawnerTemplate*>(this));
    if (iid == IID_IObjectSpawnerTemplate)
        return static_cast<IObjectSpawnerTemplate*>(const_cast<ObjectSpawnerTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<ObjectSpawnerTemplate*>(this));
    return 0;
}

unsigned int ObjectSpawnerTemplate::getClassID() const { return CID_ObjectSpawnerTemplate; }

 
void* ObjectSpawnerTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:64942 */ {
    if (classId == CID_ObjectSpawnerTemplate ||
        classId == CID_SimpleObjectTemplate ||
        classId == CID_ObjectTemplate)
        return this;
    return 0;
}

 
IObject* ObjectSpawnerTemplate::createObject() const
{
    return new ObjectSpawner(this);
}

 
bool ObjectSpawnerTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:52995 */ {
    std::ostringstream out;
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
    for (unsigned int i = 0; i < 3; ++i)
        if (!m_objectTemplates[i].name.empty()) out << "ObjectTemplate.setObjectTemplate " << i << " " << m_objectTemplates[i].name << std::endl;
    if (m_minSpawnDelay != 30.0f) out << "ObjectTemplate.minSpawnDelay " << m_minSpawnDelay << std::endl;
    if (m_maxSpawnDelay != 60.0f) out << "ObjectTemplate.maxSpawnDelay " << m_maxSpawnDelay << std::endl;
    if (m_spawnDelayAtStart) out << "ObjectTemplate.spawnDelayAtStart " << m_spawnDelayAtStart << std::endl;
    if (m_timeToLive != 60.0f) out << "ObjectTemplate.TimeToLive " << m_timeToLive << std::endl;
    if (m_distance != 50.0f) out << "ObjectTemplate.Distance " << m_distance << std::endl;
    if (m_nrOfObjectToSpawn != -1) out << "ObjectTemplate.nrOfObjectToSpawn " << m_nrOfObjectToSpawn << std::endl;
    if (m_maxNrOfObjectSpawned != 1) out << "ObjectTemplate.maxNrOfObjectSpawned " << m_maxNrOfObjectSpawned << std::endl;
    if (m_radius != 5.0f) out << "ObjectTemplate.radius " << m_radius << std::endl;
    if (m_useButtonRadius != 0.0f) out << "ObjectTemplate.useButtonRadius " << m_useButtonRadius << std::endl;
    if (m_spawnOffset.x != 0.0f || m_spawnOffset.y != 0.0f || m_spawnOffset.z != 0.0f)
    {
        std::ostream& line = out << "ObjectTemplate.spawnOffset ";
        line << m_spawnOffset.x << '/';
        line << m_spawnOffset.y << '/';
        line << m_spawnOffset.z << std::endl;
    }
    if (m_team) out << "ObjectTemplate.team " << m_team << std::endl;
    if (m_holdObject) out << "ObjectTemplate.holdObject " << m_holdObject << std::endl;
    if (m_teamOnVehicle) out << "ObjectTemplate.teamOnVehicle " << m_teamOnVehicle << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
std::string ObjectSpawnerTemplate::getObjectTemplate() const
/* RECON: different 33:61209 */ {
    std::stringstream out;
    for (unsigned int i = 0; i < 3; ++i)
        if (!m_objectTemplates[i].name.empty()) out << m_objectTemplates[i].name << std::endl;
    return out.str();
}

 
std::string ObjectSpawnerTemplate::getObjectTemplate(unsigned int index) const
{
    std::stringstream out;
    if (!m_objectTemplates[index].name.empty()) out << m_objectTemplates[index].name;
    return out.str();
}

 
 
void ObjectSpawnerTemplate::setObjectTemplate(unsigned int index, std::string name)
/* RECON: different 33:52238 */ {
    if (serverSettings->getNoVehicles() || gameLogic->getNoVehiclesMode())
    {
        if (gameLogic->isOmitted(name))
            name.assign("dummy");
    }

    SpawnSlot& slot = m_objectTemplates[index];
    slot.name.assign(name);
    if (!slot.name.empty())
        slot.resolved = objectTemplateManager->getTemplate(slot.name);
}

 
void ObjectSpawnerTemplate::setObjectTemplate(std::string name)
{
    setObjectTemplate(0u, name);
}

void  ObjectSpawnerTemplate::setSpawnDelay(float v)      { m_minSpawnDelay = v; m_maxSpawnDelay = v; }
 
 
void  ObjectSpawnerTemplate::spawnDelay(float v)         { m_minSpawnDelay = v; m_maxSpawnDelay = v; }
void  ObjectSpawnerTemplate::setMaxSpawnDelay(float v)   { m_maxSpawnDelay = v; }
float ObjectSpawnerTemplate::getMaxSpawnDelay()          { return m_maxSpawnDelay; }
void  ObjectSpawnerTemplate::setMinSpawnDelay(float v)   { m_minSpawnDelay = v; }
float ObjectSpawnerTemplate::getMinSpawnDelay()          { return m_minSpawnDelay; }
void  ObjectSpawnerTemplate::setSpawnDelayAtStart(bool v){ m_spawnDelayAtStart = v; }
bool  ObjectSpawnerTemplate::getSpawnDelayAtStart()      { return m_spawnDelayAtStart; }
void  ObjectSpawnerTemplate::setTimeToLive(float v)      { m_timeToLive = v; }
float ObjectSpawnerTemplate::getTimeToLive()             { return m_timeToLive; }
void  ObjectSpawnerTemplate::setDistance(float v)        { m_distance = v; }
float ObjectSpawnerTemplate::getDistance()               { return m_distance; }
void  ObjectSpawnerTemplate::setTeam(unsigned int v)     { m_team = v; }
unsigned int ObjectSpawnerTemplate::getTeam()            { return m_team; }
void  ObjectSpawnerTemplate::setActiveOnStart(bool v)    { m_activeOnStart = v; }
bool  ObjectSpawnerTemplate::getActiveOnStart()          { return m_activeOnStart; }
void  ObjectSpawnerTemplate::setNrOfObjectToSpawn(int v) { m_nrOfObjectToSpawn = v; }
int   ObjectSpawnerTemplate::getNrOfObjectToSpawn()      { return m_nrOfObjectToSpawn; }
void  ObjectSpawnerTemplate::setRadius(float v)          { m_radius = v; }
float ObjectSpawnerTemplate::getRadius()                 { return m_radius; }
void  ObjectSpawnerTemplate::setMaxNrOfObjectSpawned(unsigned int v) { m_maxNrOfObjectSpawned = v; }
unsigned int ObjectSpawnerTemplate::getMaxNrOfObjectSpawned()        { return m_maxNrOfObjectSpawned; }
void  ObjectSpawnerTemplate::setUseButtonRadius(float v) { m_useButtonRadius = v; }
float ObjectSpawnerTemplate::getUseButtonRadius()        { return m_useButtonRadius; }
void  ObjectSpawnerTemplate::setEffectOnSpawn(std::string v)   { m_effectOnSpawn.assign(v); }
const std::string& ObjectSpawnerTemplate::getEffectOnSpawn()   { return m_effectOnSpawn; }
void  ObjectSpawnerTemplate::setSpawnOffset(Vec3 v)      /* RECON: different 33:50868 */ { m_spawnOffset = v; }
Vec3  ObjectSpawnerTemplate::getSpawnOffset()            /* RECON: different 33:65440 */ { return m_spawnOffset; }
void  ObjectSpawnerTemplate::setDamageWhenLost(float v)  { m_damageWhenLost = v; }
float ObjectSpawnerTemplate::getDamageWhenLost()         { return m_damageWhenLost; }
void  ObjectSpawnerTemplate::setHoldObject(bool v)       { m_holdObject = v; }
bool  ObjectSpawnerTemplate::getHoldObject()             { return m_holdObject; }
void  ObjectSpawnerTemplate::setTeamOnVehicle(bool v)    { m_teamOnVehicle = v; }
bool  ObjectSpawnerTemplate::getTeamOnVehicle()          { return m_teamOnVehicle; }

 
 
void ObjectSpawnerTemplate::preCache() const
/* RECON: different 33:50309 */ {
    const_cast<ObjectSpawnerTemplate*>(this)->updateFlags(0x20, 0);

    for (int i = 0; i <= 2; ++i)
    {
        IObjectTemplate* t = m_objectTemplates[i].resolved;
        if (t)
        {
            gameLogic->addPreStoredTemplate(t->getId(), 1, 0);
            if (!(t->getFlags() & 0x20))
                t->preCache();
        }
    }
}

}  
}  
}  
