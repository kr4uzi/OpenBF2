#line 1 "RendMisc/EnvMapSystem/EnvMapObject.cpp"
 
 
#ifdef BF2_IMAGE_RENDDX9
#include "EnvMapObject.h"
#include "EnvMapManager.h"
#include "../../../RendDX9Abi/BfMemory.h"
#include "../../../RendDX9Abi/Frontier.h"
#include <cfloat>
#include <cmath>
#include <new>
namespace dice { namespace hfe { namespace Rend {

 
EnvMapObjectTemplate::EnvMapObjectTemplate(const std::string& name) : m_name(name)
{
    setSize(1.0f);
    setIsStatic(true);
}
 
 
 
void EnvMapObjectTemplate::resetDefaults()
{
    setSize(1.0f);
    setIsStatic(true);
}
const std::string& EnvMapObjectTemplate::getName() const { return m_name; }
void EnvMapObjectTemplate::setSize(float value) { m_size=value; }
float EnvMapObjectTemplate::getSize() const { return m_size; }
void EnvMapObjectTemplate::setIsStatic(bool flag) { m_isStatic=flag; }
bool EnvMapObjectTemplate::getIsStatic() const { return m_isStatic; }
EnvMapObjectTemplate::~EnvMapObjectTemplate() {}

 
EnvMapObject::EnvMapObject(world::EditableEnvMapObject* owner)
    : m_enabled(true),m_owner(owner),m_entry(0),m_value10(1),m_count(0),m_limit(20)
{}
 
void EnvMapObject::setEnabled(bool enabled) { m_enabled=enabled; }
bool EnvMapObject::getEnabled() const { return m_enabled; }
unsigned int EnvMapObject::getCount() const { return m_count; }
EnvMapObject::~EnvMapObject() {}  

bool EnvMapObject::update(const Mat4& transform,EnvMapObjectTemplate* objectTemplate,float)
{
     
    const float y=static_cast<float>(std::floor(static_cast<double>(transform.m[13])));
    const Vec3 position(static_cast<float>(std::floor(static_cast<double>(transform.m[12]))),
        y,static_cast<float>(std::floor(static_cast<double>(transform.m[14]))));
    if(m_entry)
    {
         
        if(!(std::fabs(m_entry->position.x-position.x)<=FLT_EPSILON &&
             std::fabs(m_entry->position.y-position.y)<=FLT_EPSILON &&
             std::fabs(m_entry->position.z-position.z)<=FLT_EPSILON))
            m_entry->position=position;
    }
    else if(m_count>=m_limit)
    {
         
         
        ::renddx9abi::logf("RendMisc/EnvMapSystem/EnvMapObject.cpp:77 Exceeding maximum amout of envMaps %u",m_limit);
    }
    else
    {
        void* const storage=::renddx9abi::engineAlloc(sizeof(EnvMapEntry));
        m_entry=storage ? new(storage) EnvMapEntry : 0;
        if(m_entry)
        {
            m_count=1;
            m_entry->flag=objectTemplate->getIsStatic();
            m_entry->position=position;
        }
    }
    return m_entry!=0;
}
void EnvMapObject::clear()
{
    static_cast<EnvMapManager*>(g_EnvMapManager)->removeEntry(m_entry);
    m_entry=0;
    m_count=0;
}
 
void EnvMapObject::release()
{
     
    static_cast<EnvMapManager*>(g_EnvMapManager)->removeEntry(m_entry);
    m_entry=0;
    m_count=0;
    static_cast<EnvMapManager*>(g_EnvMapManager)->queueRemoval(this);
}
} } }
#else
 
 
#include "EnvMapObject.h"
#include "IEnvMapManager.h"
#include "../../Game/Objects/Fx/EditableEnvMapObject.h"
#include "../../Game/Objects/TemplateLeaves.h"
#include "../../Core/ClassManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {
namespace {
 
Rend::EnvMapObject* createWorldEnvMap(IBase* manager, EditableEnvMapObject* owner)
{
    return static_cast<Rend::IEnvMapManager*>(manager)->createObject(owner);
}
}

 
EditableEnvMapObject::EditableEnvMapObject(const EnvMapTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_envMapObject(0)
{
    Object::updateFlags(0x1802, 0);
    IBase* manager = classManager->getSingleton(std::string("EnvMapManager"));
    if (manager) m_envMapObject = createWorldEnvMap(manager, this);
}

 
EditableEnvMapObject::~EditableEnvMapObject() {}

 
void EditableEnvMapObject::init()
{
    Object::init();
    if (m_envMapObject)
    {
        Rend::EnvMapObjectTemplate* objectTemplate = static_cast<Rend::EnvMapObjectTemplate*>(
            static_cast<const EnvMapTemplate*>(m_template)->m_envMap);
        const Mat4& transform = getAbsoluteTransformation();
        m_envMapObject->update(transform, objectTemplate, 1.0f);
    }
}

 
void EditableEnvMapObject::destroy(bool force)
{
    if (m_envMapObject) m_envMapObject->release();
    Object::destroy(force);
}

 
bool EditableEnvMapObject::makeScript(io::IStream* stream) { return Object::makeScript(stream); }

 
void EditableEnvMapObject::handleUpdate(float, unsigned int)
{
    if (m_envMapObject && m_envMapObject->getCount())
    {
        Rend::EnvMapObjectTemplate* objectTemplate = static_cast<Rend::EnvMapObjectTemplate*>(
            static_cast<const EnvMapTemplate*>(m_template)->m_envMap);
        const Mat4& transform = getAbsoluteTransformation();
        m_envMapObject->update(transform, objectTemplate, 1.0f);
    }
}

 
void EditableEnvMapObject::handleVisualUpdate(float, float)
{
    if (m_envMapObject) m_envMapObject->setEnabled(true);
}

 
Rend::EnvMapObject* EditableEnvMapObject::getEnvMapObject() const { return m_envMapObject; }
} } }
#endif
