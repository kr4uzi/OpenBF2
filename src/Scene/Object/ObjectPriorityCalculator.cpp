/* RECON: partial 33:3032 */ #line 1 "Scene/Object/ObjectPriorityCalculator.cpp"
#include <iostream>
#include "ObjectPriorityCalculator.h"
#include "ObjectManager.h"
#include "../../Core/Ids.h"
#include "../../Game/Objects/IObject.h"
#include "../../RendMisc/IRenderView.h"
#if !DEDICATED
#include "../../RendMisc/IRenderer.h"
#include "../../Game/Main/BF2ClientSeams.h"    
#endif
#include <cmath>
#include <vector>

namespace dice { namespace hfe { namespace world {
 
ObjectPriorityCalculator::ObjectPriorityCalculator() : m_refCount(1) /* RECON: unverified */ {}
void ObjectPriorityCalculator::addRef() { ++m_refCount; }
int ObjectPriorityCalculator::getRef() { return m_refCount; }
 
int ObjectPriorityCalculator::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
 
void* ObjectPriorityCalculator::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ObjectPriorityCalculator*>(this);
    return (iid == IID_IObjectPriorityCalculator) ? const_cast<ObjectPriorityCalculator*>(this) : 0;
}
IBase* ObjectPriorityCalculator::create(unsigned int iid, IBase* outer)
/* RECON: different 33:37248 */ {
    if (outer) return 0;
    ObjectPriorityCalculator* calculator = new ObjectPriorityCalculator;
    IBase* result = static_cast<IBase*>(calculator->queryInterface(iid));
    if (!result) calculator->release();
    return result;
}

#if DEDICATED
 
 
void ObjectPriorityCalculator::update()
/* RECON: different 33:67025 */ {
    std::vector<IObject*> objects;
#if defined(_MSC_VER)
    typedef dx9rend::IRenderView* (__thiscall* GetCamera)(void*);
    typedef void (__thiscall* SetPriority)(void*, float);
#else
    typedef dx9rend::IRenderView* (*GetCamera)(void*);
    typedef void (*SetPriority)(void*, float);
#endif
    GetCamera* renderVtable = *reinterpret_cast<GetCamera* volatile*>(0);
    dx9rend::IRenderView* camera = renderVtable[0x48 / 4](0);
    const float radius = 2.0f * camera->getFarPlane();
    renderVtable = *reinterpret_cast<GetCamera* volatile*>(0);
    camera = renderVtable[0x48 / 4](0);
    const Mat4& transform = *camera->getViewMatrixPtr();
    const float* position = &transform.m[12];
    Vec3 center(position[0], position[1], position[2]);
    objectManager->getObjectsFromGrid(center, radius, objects, 0);
    for (std::vector<IObject*>::const_iterator i = objects.begin(); i != objects.end(); ++i)
    {
        IObject* object = *i;
        IBase* priority = object->queryComponent(geom::IID_IGeometry, io::IID_IResourcePriority);
        if (!priority) continue;
        const Vec3& absolute = object->getAbsolutePosition();
        center.set(absolute.x - position[0], absolute.y - position[1], absolute.z - position[2]);
        const float distance = std::sqrt(center.x * center.x + center.y * center.y + center.z * center.z);
        if (radius > distance)
            (*reinterpret_cast<SetPriority**>(priority))[0x10 / 4](priority, radius / distance);
    }
}
#else
 
 
 
void ObjectPriorityCalculator::update()
/* RECON: unverified */ {
    std::vector<IObject*> objects;
#if defined(_MSC_VER)
    typedef void (__thiscall* SetPriority)(void*, float);
#else
    typedef void (*SetPriority)(void*, float);
#endif
    const float radius =
        2.0f * static_cast<dx9rend::IRenderer*>(g_renderer)->getRenderView()->getFarPlane();
    const Mat4& transform =
        *static_cast<dx9rend::IRenderer*>(g_renderer)->getRenderView()->getViewMatrixPtr();
    const float* position = &transform.m[12];
    const Vec3 center(position[0], position[1], position[2]);
    objectManager->getObjectsFromGrid(center, radius, objects, 0);
    for (std::vector<IObject*>::const_iterator i = objects.begin(); i != objects.end(); ++i)
    {
        IBase* priority = (*i)->queryComponent(geom::IID_IGeometry, io::IID_IResourcePriority);
        if (!priority) continue;
        const Vec3& absolute = (*i)->getAbsolutePosition();
        const Vec3 delta(absolute.x - position[0], absolute.y - position[1], absolute.z - position[2]);
        const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        if (radius > distance)
            (*reinterpret_cast<SetPriority**>(priority))[0x10 / 4](priority, radius / distance);
    }
}
#endif
} } }
