/* RECON: partial 33:2007 */ #line 1 "Game/Objects/GameLogicComp/AbilityGLComp.cpp"
 
#include <iostream>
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
{
}

 
 
 
 
void AbilityGLComp::addRef()  { ++m_refCount; }
int  AbilityGLComp::getRef()  { return m_refCount; }

int AbilityGLComp::release()
/* RECON: different 33:15014 */ {
    const int remaining = --m_refCount;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
 
void* AbilityGLComp::queryInterface(unsigned int iid) const
{
    AbilityGLComp* self = const_cast<AbilityGLComp*>(this);
    if (iid == IID_IBase)
        return self;
    if (iid == IID_IObjectComponent)
        return self;
    return (iid == IID_IAbilityGLComp) ? self : 0;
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
