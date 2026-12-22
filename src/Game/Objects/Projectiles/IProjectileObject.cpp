#line 1 "Game/Objects/Projectiles/IProjectileObject.cpp"
 
#include "IProjectileObject.h"

namespace dice { namespace hfe { namespace world {
 
IProjectileObject::IProjectileObject() : m_weakControl(0) {}

 
IProjectileObject::~IProjectileObject()
{
    WeakPtr<IProjectileObject>::Ctrl* control = m_weakControl;
    if (control)
    {
        control->target = 0;
        if (--control->refCount == 0)
            ::operator delete(control);
    }
}

 
WeakPtr<IProjectileObject> IProjectileObject::getWeakPtr()
{
    if (!m_weakControl)
    {
        m_weakControl = static_cast<WeakPtr<IProjectileObject>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<IProjectileObject>::Ctrl)));
        m_weakControl->refCount = 1;
        m_weakControl->target = this;
    }
    WeakPtr<IProjectileObject> result;
    result.m_ctrl = m_weakControl;
    ++m_weakControl->refCount;
    return result;
}
} } }
