/* RECON: partial 33:2691 */ #line 1 "Game/Objects/Game/Floatingbundle.cpp"
 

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

FloatingBundle::~FloatingBundle() /* RECON: unverified */ {}                                                  

 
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
    PhysicsFloatingBundle* node = static_cast<PhysicsFloatingBundle*>(
        static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(this)));    
    if (!node)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Floatingbundle.cpp", 93) << "No physicsNodeComp!";
        return;
    }
    if (m_parent)                                                                     
    {
        const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
        if (t->m_maxRotation.y > 0.0f)                                                
        {
            calculateAndClipAngle(t, 1, dt);                                          
            m_floaterAngle = -m_currentRotation.y;                                    
        }
         
         
         
         
         
         
        IArmorGLComp* armor = static_cast<IArmorGLComp*>(
            m_parent->queryComponent(IID_IArmorGLComp, IID_IArmorGLComp));            
        if (armor && armor->getHitPoints() <= 0.0f)                                   
            m_floaterAngle = -50.0f;
    }
    node->m_floaterValue = m_floaterAngle;                                            
}

 
void FloatingBundle::handleMessage(TemplateMessage, IPlayer*, bool)
/* RECON: different 33:41819 */ {
    if (!object_detail::LayoutAccess::physicsNode(this))
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Floatingbundle.cpp", 129) << "No pshyicsNodeComp!";
}

}  
}  
}  
