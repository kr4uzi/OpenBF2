/* RECON: partial 33:2767 */ #line 1 "Game/Objects/Game/Spring.cpp"
 
#include <iostream>
#include "Spring.h"

#include <string>

#include "../../../Core/Ids.h"
#include "../../../Physics/IPhysicsNode.h"                    
#include "../../../Physics/PhysicsSpring.h"                   
#include "../../../Physics/ResponseArithmetic.h"
#include "../../../Scene/Object/ObjectUtil.h"                 
#include "../../../Sound/WheelSound.h"
#include "../IObjectTemplate.h"
#include "../ObjectLayoutAccess.h"                           
#include "../ObjectTemplate.h"                                
#include "../TemplateLeaves.h"                                
#include "../Fx/WheelEffectBundle.h"

namespace dice {
namespace hfe {
namespace world {

namespace {
    typedef object_detail::LayoutAccess L;

    inline void assignVec3(Vec3& to, const Vec3& from)
    /* RECON: unverified */ {
        to.x = from.x;
        to.y = from.y;
        to.z = from.z;
    }

    inline Vec3 addVec3(const Vec3& a, const Vec3& b)
    /* RECON: unverified */ {
        return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
    }
}

bool isEffectBundle(const IObjectTemplate* objectTemplate)
/* RECON: different 33:46235 */ {
    int result = 0;
    if (objectTemplate)
    {
        if (objectTemplate->getClassID() == CID_EffectBundleTemplate
            || objectTemplate->getClassID() == CID_WheelEffectBundleTemplate)
            result = true;
    }
    return result;
}

 
 
 
Spring::Spring(const SpringTemplate* objectTemplate)
    : Bundle(objectTemplate),
      m_hasContact(false),
      m_byte13D(false),
      m_occupied(false),
      m_dword140(0),
      m_material(-1),
      m_prevMaterial(-1),
      m_rotationSpeed(0.0f)
/* RECON: different 33:53333 33:54496 */ {
    updateFlags(0x800u, 0u);
    m_wheelSound = std::auto_ptr<WheelSound>(new WheelSound(objectTemplate, this));
}

 
 
void Spring::init()
{
    Bundle::init();
    if (IBase* component = queryComponent(IID_IPhysicsNode, IID_IPhysicsNode))      
        static_cast<PhysicsSpring*>(static_cast<IPhysicsNode*>(component))->setRelationToParentPosition(getRelativePosition());    
    for (IObject* child = getChild(); child; child = L::sibling(child))               
    {
        const IObjectTemplate* t = L::objectTemplate(child);                          
        if (!isEffectBundle(t))
            continue;
        child->handleMessage(static_cast<TemplateMessage>(1), 0, false);             
        if (m_parent && t->getClassID() == CID_WheelEffectBundleTemplate)
            static_cast<WheelEffectBundle*>(child)->setRotationMatrixPtr(&m_parent->getAbsoluteTransformation());
    }
}

 
 
 
 
 
IObject* Spring::getEngine() const
{
    IObject* engine = m_engine.get();                                                 
    if (engine)
        return engine;
    if (L::responsePhysics(const_cast<Spring*>(this)))                                
    {
        IObject* walk = m_parent;                                                     
        while (walk)
        {
            if (L::objectTemplate(walk)->getClassID() == CID_EngineTemplate)
            {
                m_engine = walk->getWeakPtr();
                break;
            }
            walk = walk->getParent();
        }
    }
    return m_engine.get();
}

 
 
 
void Spring::initNetworkableComp()
/* RECON: different 33:55890 */ {
    if (m_template && m_template->getNetworkableInfo().compare("") == 0)
        setNetworkableComp(this, CID_SpringNetworkable);                              
}

Spring::~Spring()
/* RECON: unverified */ {
}

 
 
 
 
 
 
void Spring::handleUpdate(float dt, unsigned int flags)
/* RECON: different 33:25085 */ {
    if (flags & 4u)
        return;
    if (getChild())
    {
        if (m_hasContact)
        {
            if (m_material != m_prevMaterial)
            {
                for (IObject* child = getChild(); child; child = L::sibling(child))
                {
                    if (L::objectTemplate(child)->getClassID() != CID_WheelEffectBundleTemplate)
                        continue;
                    const Vec3& pos = getAbsolutePosition();                          
                    Vec3 rel;
                    rel.x = m_contactPosition.x - pos.x;
                    rel.y = m_contactPosition.y - pos.y;
                    rel.z = m_contactPosition.z - pos.z;
                    WheelEffectBundle* wheel = static_cast<WheelEffectBundle*>(child);
                    wheel->setCurrentMaterial(m_material, rel, (flags & 4u) != 0);
                    Plane3 plane;
                    plane.normal = m_contactNormal;
                     
                     
#if DEDICATED && !defined(_MSC_VER)
                     
                    using namespace response_arithmetic;
                    plane.d=((float)(-dot(load(m_contactPosition),load(m_contactNormal))));
#elif defined(_WIN32)
                    plane.d = -(m_contactPosition.y * m_contactNormal.y
                        + m_contactPosition.z * m_contactNormal.z
                        + m_contactPosition.x * m_contactNormal.x);
#else
                    plane.d = -(m_contactPosition.y * m_contactNormal.y
                        + m_contactPosition.x * m_contactNormal.x
                        + m_contactPosition.z * m_contactNormal.z);
#endif
                    wheel->setCollisionPlane(plane);
                }
                m_prevMaterial = m_material;
            }
            m_hasContact = false;
        }
        else if (m_prevMaterial != -1)
        {
            for (IObject* child = getChild(); child; child = L::sibling(child))
            {
                if (L::objectTemplate(child)->getClassID() != CID_WheelEffectBundleTemplate)
                    continue;
                static_cast<WheelEffectBundle*>(child)->setCurrentMaterial(-1, Vec3::getZero(), (flags & 4u) != 0);
            }
            m_material = -1;
            m_prevMaterial = -1;
        }
    }
    m_wheelSound->update(dt);
}

 
 
 
void Spring::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:15965 */ {
    const int m = static_cast<int>(message);
    if (m == 2)
        m_occupied = true;                                                            
    else if (m == 3)
    {
        m_occupied = false;
        m_rotationSpeed = 0.0f;                                                       
    }
    Bundle::handleMessage(message, player, flag);
}

 
 
 
bool Spring::handleCollision(IObject* other, const Vec3& v1, const Vec3& v2, const Vec3& v3,
                             int i1, int i2, CollisionFaceInfo* f1, CollisionFaceInfo* f2)
/* RECON: different 33:29401 */ {
    m_hasContact = true;                                                              
    IPhysicsNode* node = static_cast<IPhysicsNode*>(L::physicsNode(this));            
    m_material = i2;                                                                  
    if (node->getUnderWater() > 0.0f)                                                 
        m_material = 1;
    assignVec3(m_contactNormal, v2);
    assignVec3(m_contactPosition, addVec3(getAbsolutePosition(), v3));
    return Bundle::handleCollision(other, v1, v2, v3, i1, i2, f1, f2);
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:2772 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
