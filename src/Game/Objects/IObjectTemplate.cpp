/* RECON: partial 33:2990 */ #line 1 "Game/Objects/IObjectTemplate.cpp"
 
 
 
#include <iostream>
#include "IObjectTemplate.h"
#include "../../Core/StringUtil.h"

namespace dice {
namespace hfe {
namespace world {

IObjectTemplate::IObjectTemplate()
    : m_weakRef(0)
{
}

 
IObjectTemplate::~IObjectTemplate()
{
    typedef WeakPtr<IObjectTemplate>::Ctrl Ctrl;
    if (m_weakRef)
    {
        static_cast<Ctrl*>(m_weakRef)->target = 0;
        Ctrl* control = static_cast<Ctrl*>(m_weakRef);
        if (--control->refCount == 0)
            ::operator delete(control);
    }
}

 
WeakPtr<IObjectTemplate> IObjectTemplate::getWeakPtr()
/* RECON: different 33:57588 */ {
    typedef WeakPtr<IObjectTemplate> TemplateWeakPtr;
    TemplateWeakPtr::Ctrl* control = static_cast<TemplateWeakPtr::Ctrl*>(m_weakRef);
    if (control == 0)
    {
        control = new TemplateWeakPtr::Ctrl;
        control->refCount = 1;
        control->target = this;
        m_weakRef = control;
    }

    TemplateWeakPtr result;
    result.m_ctrl = control;
    ++result.m_ctrl->refCount;
    return result;
}

bool IObjectTemplate::writeBinary(io::IStream*) const
{
    return false;
}

bool IObjectTemplate::readBinary(io::IStream*)
{
    return false;
}

void IObjectTemplate::setCollisionMesh(const std::string&)
{
}

const std::string& IObjectTemplate::getCollisionMesh() const
{
    return getEmptyString();
}

IObjectTemplate::ComponentMap* IObjectTemplate::getComponentMap()
{
    return 0;
}

}  
}  
}  
