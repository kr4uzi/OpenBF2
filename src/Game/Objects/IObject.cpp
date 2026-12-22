#line 1 "Game/Objects/IObject.cpp"
 
 

#include "IObject.h"
#include "Object.h"
#include "../../Physics/ICollisionMesh.h"        
#include "../../Scene/Object/ObjectManager.h"
#include "../../Core/Ids.h"                         

#include <new>

namespace dice {
namespace hfe {
namespace world {

bool IObject::useForceDestroy = false;

#if !DEDICATED
 
const Mat4& IObject::getTransformation() const
{
    return m_parent ? getRelativeTransformation() : getAbsoluteTransformation();
}
 
void IObject::setTransformation(const Mat4& transform)
{
    if (m_parent)
        setRelativeTransformation(transform);
    else
        setAbsoluteTransformation(transform);
}
#endif

IObject::IObject()
    : m_interpolationTransformation(0),
      m_gridCullerObject(0),
      m_latencyCullerObject(0),
      m_objectCacheId(0),
      m_gridRefreshQueued(false),
      m_weakControl(0)
{
     
}

 
IObject::~IObject()
{
    if (m_weakControl)
    {
        m_weakControl->target = 0;
        if (m_weakControl->refCount-- == 1)
            ::operator delete(m_weakControl);
    }
    ::operator delete(m_interpolationTransformation);
}

WeakPtr<IObject> IObject::getWeakPtr()
{
    if (!m_weakControl)
    {
        m_weakControl = static_cast<WeakPtr<IObject>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<IObject>::Ctrl)));
        m_weakControl->refCount = 1;
        m_weakControl->target = this;
    }

    WeakPtr<IObject> result;
    result.m_ctrl = m_weakControl;
    ++m_weakControl->refCount;
    return result;
}

void IObject::disableCachedObject() {}
void IObject::enableCachedObject() {}

unsigned int IObject::getObjectCacheID() const { return m_objectCacheId; }
void IObject::setObjectCacheID(unsigned int id) { m_objectCacheId = id; }

void IObject::forceDestroy()
{
    useForceDestroy = true;
    destroy(true);
    useForceDestroy = false;
}

void IObject::setGridCullerObject(CullerObject* object) { m_gridCullerObject = object; }
CullerObject* IObject::getGridCullerObject() const { return m_gridCullerObject; }
void IObject::setLatencyCullerObject(CullerObject* object) { m_latencyCullerObject = object; }
CullerObject* IObject::getLatencyCullerObject() const { return m_latencyCullerObject; }

int IObject::getGeometryPart() const { return 0; }

 
bool IObject::hasCollisionLod(int lod) const
{
    if (!m_collisionMesh)
        return false;
    return static_cast<ICollisionMesh*>(m_collisionMesh)->hasLod(lod);
}

void IObject::SetActiveLod(ObjectLodType) {}
io::INetworkable* IObject::getNetworkable() const { return m_networkable; }
void* IObject::getDecalObject() const { return 0; }
std::string IObject::getArmorInfo() { return std::string(); }
bool IObject::isCreatedByLocalPlayer() const { return false; }

void IObject::internal_assignNewObjectID()
{
    objectManager->unregisterObject(this);
    m_objectId = objectManager->getNewID();
    objectManager->registerObject(this);

    if (m_weakControl)
    {
        m_weakControl->target = 0;
        if (m_weakControl->refCount-- == 1)
            ::operator delete(m_weakControl);
        m_weakControl = 0;
    }

    if (getChild())
        getChild()->internal_assignNewObjectID();
    if (m_sibling)
        m_sibling->internal_assignNewObjectID();
}

void IObject::destroyObject() { Object::internalDestroyObject(this); }

 
 
 
IPlayerControlObject* findOwningPlayerControlObject(IObject* object)
{
    while (object)
    {
        if (void* const pco = object->queryInterface(IID_IPlayerControlObject))
            return static_cast<IPlayerControlObject*>(pco);
        object = object->getParent();                  
    }
    return 0;
}

}  
}  
}  
