/* RECON: partial 33:1896 */ #line 1 "RendMisc/EnvMapSystem/EnvMapObject.cpp"
 
 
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
/* RECON: unverified */ {
    setSize(1.0f);
    setIsStatic(true);
}
 
 
 
void EnvMapObjectTemplate::resetDefaults()
/* RECON: unverified */ {
    setSize(1.0f);
    setIsStatic(true);
}
const std::string& EnvMapObjectTemplate::getName() const /* RECON: unverified */ { return m_name; }
void EnvMapObjectTemplate::setSize(float value) /* RECON: unverified */ { m_size=value; }
float EnvMapObjectTemplate::getSize() const /* RECON: unverified */ { return m_size; }
void EnvMapObjectTemplate::setIsStatic(bool flag) /* RECON: unverified */ { m_isStatic=flag; }
bool EnvMapObjectTemplate::getIsStatic() const /* RECON: unverified */ { return m_isStatic; }
EnvMapObjectTemplate::~EnvMapObjectTemplate() /* RECON: unverified */ {}

 
EnvMapObject::EnvMapObject(world::EditableEnvMapObject* owner)
    : m_enabled(true),m_owner(owner),m_entry(0),m_value10(1),m_count(0),m_limit(20)
/* RECON: unverified */ {}
 
void EnvMapObject::setEnabled(bool enabled) /* RECON: unverified */ { m_enabled=enabled; }
bool EnvMapObject::getEnabled() const /* RECON: unverified */ { return m_enabled; }
unsigned int EnvMapObject::getCount() const /* RECON: unverified */ { return m_count; }
EnvMapObject::~EnvMapObject() /* RECON: unverified */ {}  

bool EnvMapObject::update(const Mat4& transform,EnvMapObjectTemplate* objectTemplate,float)
/* RECON: unverified */ {
     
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
/* RECON: unverified */ {
    static_cast<EnvMapManager*>(g_EnvMapManager)->removeEntry(m_entry);
    m_entry=0;
    m_count=0;
}
 
void EnvMapObject::release()
/* RECON: unverified */ {
     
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
/* RECON: unverified */ {
    return static_cast<Rend::IEnvMapManager*>(manager)->createObject(owner);
}
}

 
EditableEnvMapObject::EditableEnvMapObject(const EnvMapTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_envMapObject(0)
/* RECON: different 33:10962 33:20848 */ {
    Object::updateFlags(0x1802, 0);
    IBase* manager = classManager->getSingleton(std::string("EnvMapManager"));
    if (manager) m_envMapObject = createWorldEnvMap(manager, this);
}

 
EditableEnvMapObject::~EditableEnvMapObject() /* RECON: different 33:12198 33:21313 33:35470 */ {}

 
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

 
bool EditableEnvMapObject::makeScript(io::IStream* stream) /* RECON: different 33:45956 */ { return Object::makeScript(stream); }

 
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
/* RECON: missing 33:11562 _ZThn8_N4dice3hfe5world14EnvMapTemplate6addRefEv */
/* RECON: missing 33:16330 _ZThn48_N4dice3hfe5world14EnvMapTemplate7releaseEv */
/* RECON: missing 33:25488 _ZThn48_NK4dice3hfe5world14EnvMapTemplate14queryInterfaceEj */
/* RECON: missing 33:30077 _ZThn8_N4dice3hfe5world14EnvMapTemplate7releaseEv */
/* RECON: missing 33:30720 _ZThn48_N4dice3hfe5world14EnvMapTemplate6addRefEv */
/* RECON: missing 33:35460 dice::hfe::world::EnvMapTemplate::getRef */
/* RECON: missing 33:37660 _ZThn8_NK4dice3hfe5world14EnvMapTemplate14queryInterfaceEj */
/* RECON: missing 33:48961 dice::hfe::world::EnvMapTemplate::queryImplementation */
/* RECON: missing 33:53229 _ZThn8_N4dice3hfe5world14EnvMapTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:53595 _ZThn8_N4dice3hfe5world14EnvMapTemplate6getRefEv */
/* RECON: missing 33:54099 dice::hfe::world::EnvMapTemplate::addRef */
/* RECON: missing 33:57978 _ZThn48_N4dice3hfe5world14EnvMapTemplate6getRefEv */
/* RECON: missing 33:61587 dice::hfe::world::EnvMapTemplate::queryInterface */
/* RECON: missing 33:61813 dice::hfe::world::EnvMapTemplate::release */
/* RECON: missing 33:65215 dice::hfe::world::EnvMapTemplate::getClassID */
