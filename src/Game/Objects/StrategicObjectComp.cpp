/* RECON: partial 33:2098 */ #line 1 "Game/Objects/StrategicObjectComp.cpp"
 

#include "StrategicObjectComp.h"

#include "IObject.h"
#include "StrategicObjectCompTemplate.h"
#include "../IGameLogic.h"
#include "../../Core/Ids.h"

namespace dice { namespace hfe { extern IGameLogic* gameLogic; } }

namespace dice {
namespace hfe {
namespace world {

StrategicObjectComp::StrategicObjectComp(StrategicObjectCompTemplate* componentTemplate)
    : m_refCount(1), m_template(componentTemplate), m_object(0), m_index(0), m_holder(0)
{
}
StrategicObjectComp::~StrategicObjectComp() /* RECON: different 33:19949 33:40764 33:46055 */ {}  
void StrategicObjectComp::addRef() { ++m_refCount; }
int StrategicObjectComp::getRef() { return m_refCount; }
int StrategicObjectComp::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining)
        delete this;
    return remaining;
}
void* StrategicObjectComp::queryInterface(unsigned int iid) const
/* RECON: different 33:55247 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent || iid == IID_IStrategicObjectComp)
        return const_cast<StrategicObjectComp*>(this);
    return 0;
}
unsigned int StrategicObjectComp::getInterfaceID() const { return IID_IStrategicObjectComp; }
void StrategicObjectComp::init(IObject* object)
/* RECON: unverified 33:58096 */ {
    m_object = object;
    gameLogic->addStrategicObject(object);  
}
void StrategicObjectComp::destroy() /* RECON: unverified 33:18122 */ { gameLogic->removeStrategicObject(m_object); }
void StrategicObjectComp::setObject(IObject* object) { m_object = object; }
IObject* StrategicObjectComp::getObject() const { return m_object; }
bool StrategicObjectComp::hasUpdate() const { return false; }
void StrategicObjectComp::handleUpdate(float) {}
const std::string& StrategicObjectComp::getStrategicObjectName() { return m_template->getStrategicObjectName(); }
const std::string& StrategicObjectComp::getIntactIconName() { return m_template->getIntactIcon(); }
const std::string& StrategicObjectComp::getDestroyedIconName() { return m_template->getDestroyedIcon(); }
intptr_t StrategicObjectComp::getIntactIconPtr() { return m_template->getIntactIconPtr(); }
intptr_t StrategicObjectComp::getDestroyedIconPtr() { return m_template->getDestroyedIconPtr(); }
int StrategicObjectComp::getPart() { return m_template->getPart(); }
int StrategicObjectComp::getIndex() { return m_index; }
void StrategicObjectComp::setIndex(int index) { m_index = index; }
void* StrategicObjectComp::getHudInfo() { return &m_template->m_strategicObjectName; }
void* StrategicObjectComp::getHudIcons() { return &m_template->m_destroyedIcon; }
bool StrategicObjectComp::has3dMapIcon() const { return m_template->has3dMapIcon(); }
int StrategicObjectComp::get3dMapIcon() const { return m_template->get3dMapIcon(); }
bool StrategicObjectComp::isOnePiece() const { return m_template->getIsOnePiece(); }
bool StrategicObjectComp::isPartOfDestroyedHolder() const
/* RECON: different 33:18414 */ {
    return m_holder && m_holder->getNrDestroyedObjects() > 0;
}
const Vec3& StrategicObjectComp::getHolderPosition() const
/* RECON: unverified 33:63378 */ {
    if (!m_holder)
        return Vec3::getZero();
     
    static Vec3 position(0.0f, 0.0f, 0.0f);
    position = m_holder->getPosition();
    return position;
}
#if defined(_WIN64) || defined(__LP64__)
 
 

#else

#endif

 
StrategicObjectHolder::StrategicObjectHolder()
    : m_nrObjects(0)
    , m_nrDestroyedObjects(0)
    , m_float18(0.0f)
    , m_float1C(0.0f)
    , m_float20(0.0f)
/* RECON: unverified */ {
}

void StrategicObjectHolder::addObject(IObject* object)
{
    m_objects.push_back(object);
    ++m_nrObjects;
}

 
void StrategicObjectHolder::removeObject(IObject* object)
{
    for (unsigned int i = 0; i < m_objects.size(); ++i)
    {
        if (m_objects[i] == object)
        {
            m_objects[i] = 0;
            --m_nrObjects;
            return;
        }
    }
}

IObject* StrategicObjectHolder::getObjectByIndex(unsigned int index) const
{
    if (index < m_objects.size())
        return m_objects[index];
    return 0;
}

 
Vec3 StrategicObjectHolder::getPosition() const
/* RECON: different 33:63673 */ {
    Vec3 result;
    result.x = 0.0f;
    result.y = 0.0f;
    result.z = 0.0f;

    if (m_nrObjects <= 0)
        return result;

    for (unsigned int i = 0; i < m_objects.size(); ++i)
    {
        IObject* object = m_objects[i];
        if (!object)
            continue;                                   

        const Vec3& pos = object->getAbsolutePosition();    
        result.x += pos.x;
        result.y += pos.y;
        result.z += pos.z;
    }

    const float inv = 1.0f / static_cast<float>(m_nrObjects);
    result.x *= inv;
    result.y *= inv;
    result.z *= inv;
    return result;
}

}  
}  
}  
