/* RECON: partial 33:2691 */ #line 1 "Game/Objects/Game/Floatingbundle.cpp"
 
#include <iostream>
#include "FloatingBundle.h"

#include "../../../Core/Debug.h"
#include "../../../Core/IBase.h"
#include "../../../Core/Ids.h"
#include "../../../Physics/PhysicsFloatingBundle.h"
#include "../GameLogicComp/IArmorGLComp.h"                  
#include "../ObjectLayoutAccess.h"                           
#include "../RotationalBundleLeaves.h"                         

namespace dice {
namespace hfe {
namespace world {

 
FloatingBundle::FloatingBundle(const FloatingBundleTemplate* objectTemplate)
    : RotationalBundle(objectTemplate)
    , m_floaterAngle(0.0f)                                                            
{
}

void FloatingBundle::init()
{
    RotationalBundle::init();
    m_floaterAngle = 0.0f;
}

 
void FloatingBundle::enableCachedObject()
{
    RotationalBundle::enableCachedObject();
    m_floaterAngle = 0.0f;
}

void FloatingBundle::disableCachedObject()
{
    m_floaterAngle = 0.0f;
    RotationalBundle::disableCachedObject();
}

void FloatingBundle::handleUpdate(float dt, unsigned int)
/* RECON: different 33:23660 */ {
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
    PhysicsFloatingBundle* node = static_cast<PhysicsFloatingBundle*>(
        static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(this)));    
    if (node)
    {
      if (m_parent)                                                                   
      {
        if (t->m_maxRotation.y > 0.0f)                                                
        {
            calculateAndClipAngle(t, 1, dt);                                          
            m_floaterAngle = -m_currentRotation.y;                                    
        }
         
         
         
         
         
         
        IObject* parent = m_parent;
        IArmorGLComp* armor = static_cast<IArmorGLComp*>(
            parent->queryComponent(IID_IArmorGLComp, IID_IArmorGLComp));
        if (!armor)
        {
            node->m_floaterValue = m_floaterAngle;
            return;
        }
        if (armor->getHitPoints() <= 0.0f)
            m_floaterAngle = -50.0f;
      }
      node->m_floaterValue = m_floaterAngle;                                          
    }
    else
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Floatingbundle.cpp", 93) << "No physicsNodeComp!";
    }
}

 
static int stub_5(int*) /* RECON: stub 33:23660 */ { int a[40]; a[0] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }  
void FloatingBundle::handleMessage(TemplateMessage, IPlayer*, bool)
{
    if (!object_detail::LayoutAccess::physicsNode(this))
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Floatingbundle.cpp", 129) << "No pshyicsNodeComp!";
}

 
FloatingBundle::~FloatingBundle() /* RECON: unverified */ {}                                                  

}  
}  
}  
