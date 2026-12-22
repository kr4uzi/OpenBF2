/* RECON: partial 33:2007 */ #line 1 "Game/Objects/GameLogicComp/AbilityGLComp.cpp"
 

#include "AbilityGLComp.h"

#include "../AbilityGLCompTemplate.h"
#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
AbilityGLComp::AbilityGLComp(AbilityGLCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
{
}

 
AbilityGLComp::~AbilityGLComp()
/* RECON: different 33:25775 33:33357 33:51305 */ {
}

 
 
 
 
void AbilityGLComp::addRef()  { ++m_refCount; }
int  AbilityGLComp::getRef()  { return m_refCount; }

int AbilityGLComp::release()
/* RECON: different 33:15014 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
 
void* AbilityGLComp::queryInterface(unsigned int iid) const
/* RECON: different 33:24200 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent || iid == IID_IAbilityGLComp)
        return const_cast<AbilityGLComp*>(this);
    return 0;
}

unsigned int AbilityGLComp::getInterfaceID() const  { return IID_IAbilityGLComp; }

 
void AbilityGLComp::init(IObject* object)       { m_object = object; }
void AbilityGLComp::setObject(IObject* object)  { m_object = object; }
IObject* AbilityGLComp::getObject() const       { return m_object; }

void AbilityGLComp::handleUpdate(float)         {}                                    

 
 
 
AbilityGLInfo* AbilityGLComp::getGLInfo()
{
    return &m_template->m_info;
}

 
 
bool AbilityGLComp::hasUpdate()
{
    return false;
}

}  
}  
}  
/* RECON: missing 33:51226 dice::hfe::world::IObjectComponent::destroy */
