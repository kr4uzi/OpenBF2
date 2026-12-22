#line 1 "Game/Objects/Game/EntryPoint.cpp"
 

#include "EntryPoint.h"

#include "../../../Core/Ids.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../TemplateLeaves.h"                        

namespace dice {
namespace hfe {
namespace world {

namespace {
     
     
    unsigned int g_entryPointLastUpdateFlags = 0;
}

 
 
EntryPoint::EntryPoint(const EntryPointTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
    , m_refCount(1)
    , m_linkedPlayerControlObject(0)
{
}

 
EntryPoint::~EntryPoint()
{
}

 
 
void EntryPoint::addRef()  { ++m_refCount; }
int  EntryPoint::getRef()  { return m_refCount; }
int  EntryPoint::release()
{
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                              
    return left;
}

void* EntryPoint::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<EntryPoint*>(this);
    if (iid == IID_IEntryPointObject)
        return static_cast<IEntryPointObject*>(const_cast<EntryPoint*>(this));           
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<EntryPoint*>(this));        
    return 0;
}

 
 
 
 
void EntryPoint::init()
{
    SimpleObject::init();
    if (m_parent)
    {
        IObject* p = m_parent;
        void* pco = 0;
        for (;;)
        {
            pco = p->queryInterface(IID_IPlayerControlObject);
            if (pco)
                break;
            p = p->getParent();                                                         
            if (!p)
                break;
        }
        m_linkedPlayerControlObject = static_cast<IPlayerControlObject*>(pco);         
    }
}

 
void EntryPoint::handleUpdate(float, unsigned int flags)
{
    g_entryPointLastUpdateFlags = flags;
}

 
 
bool EntryPoint::enter(IPlayer*, int&)
{
    if (!m_linkedPlayerControlObject)
        return true;
    return !m_linkedPlayerControlObject->isOccupied();
}


bool EntryPoint::exit(IPlayer*)                                       { return true; }
IPlayer* EntryPoint::getPlayer() const                                { return 0; }
IPlayerControlObject* EntryPoint::getLinkedPlayerControlObject()      { return m_linkedPlayerControlObject; }

}  
}  
}  
