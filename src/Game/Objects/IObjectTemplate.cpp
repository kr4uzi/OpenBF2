/* RECON: partial 33:2990 */ #line 1 "Game/Objects/IObjectTemplate.cpp"
 
 
 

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
/* RECON: different 33:17961 33:26840 33:52974 */ {
    WeakPtr<IObjectTemplate>::Ctrl* control =
        static_cast<WeakPtr<IObjectTemplate>::Ctrl*>(m_weakRef);
    if (control)
    {
        control->target = 0;
        if (control->refCount-- == 1)
            ::operator delete(control);
    }
}

 
WeakPtr<IObjectTemplate> IObjectTemplate::getWeakPtr()
/* RECON: different 33:57588 */ {
    typedef WeakPtr<IObjectTemplate> TemplateWeakPtr;
    TemplateWeakPtr::Ctrl* control = static_cast<TemplateWeakPtr::Ctrl*>(m_weakRef);
    if (!control)
    {
        control = static_cast<TemplateWeakPtr::Ctrl*>(::operator new(sizeof(TemplateWeakPtr::Ctrl)));
        control->refCount = 1;           
        control->target = this;
        m_weakRef = control;
    }

    TemplateWeakPtr result;
    result.m_ctrl = control;
    ++control->refCount;                 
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
