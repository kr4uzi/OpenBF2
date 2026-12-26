/* RECON: partial 33:3120 */ #line 1 "Game/Objects/Projectiles/IProjectileObject.cpp"
 
#include "IProjectileObject.h"

namespace dice { namespace hfe { namespace world {
 
IProjectileObject::IProjectileObject() : m_weakControl(0) {}

 
IProjectileObject::~IProjectileObject()
{
    if (m_weakControl)
    {
        m_weakControl->target = 0;
        WeakPtr<IProjectileObject>::Ctrl* control = m_weakControl;
        if (--control->refCount == 0)
            ::operator delete(control);
    }
}

 
WeakPtr<IProjectileObject> IProjectileObject::getWeakPtr()
/* RECON: different 33:25458 */ {
    if (!m_weakControl)
    {
        WeakPtr<IProjectileObject>::Ctrl* control = static_cast<WeakPtr<IProjectileObject>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<IProjectileObject>::Ctrl)));
        control->refCount = 1;
        control->target = this;
        m_weakControl = control;
    }
    WeakPtr<IProjectileObject> result;
    result.m_ctrl = m_weakControl;
    ++m_weakControl->refCount;
    return result;
}
} } }
