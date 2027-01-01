/* RECON: partial 33:2704 */ #line 1 "Game/Objects/Game/ForceObject.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 

#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
#include "../../../Platform/X87Compat.h"  
#endif
#include "ForceObject.h"
#include "../../../Physics/DragArithmetic.h"

#include <cfloat>                                        
#include <cmath>

#include "../ForceObjectTemplate.h"
#include "../ObjectLayoutAccess.h"                       
#include "../../../Core/Ids.h"                           
#include "../../../Core/System.h"                        
#include "../../../Math/Mat4.h"
#include "../../../Physics/IPhysicsNode.h"               
#include "../../../IO/Input/PlayerInput.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace dice {
namespace hfe {
namespace world {

 
 
ForceObject::ForceObject(const ForceObjectTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
    , m_template(objectTemplate)                                                      
    , m_input(0.0f)                                                                   
    , m_dword144(-1)                                                                  
{
    updateFlags(0x800u, 0u);
}

void ForceObject::disableCachedObject()
{
    SimpleObject::disableCachedObject();
    m_dword144 = -1;
}


void ForceObject::enableCachedObject()
{
    SimpleObject::enableCachedObject();
}

void ForceObject::handleMessage(TemplateMessage, IPlayer*, bool) {}

 
void ForceObject::handlePlayerInput(IPlayer*, const io::PlayerInput& input, float, unsigned int)
{
    const int axis = m_template->input;
    m_input = axis < 64 && (input.mappingFlags & (1ULL << axis)) != 0
        ? input.inputs[axis] : 0.0f;
}
static int stub_5(int*) /* RECON: stub 33:21150 */ { int a[40]; a[0] = 0; a[1] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; } ForceObject::~ForceObject() /* RECON: unverified */ {}                                                        

 
 
void ForceObject::initNetworkableComp() {}

 
 
 
#if DEDICATED && !defined(_MSC_VER)
static inline IPlayerControlObject* findPlayerControlObject(IObject* object) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    while (object) {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
        if (pco) return pco;
        object = object_detail::LayoutAccess::parent(object);
    }
    return 0;
}

static inline Vec3 copyVector(const Vec3& v) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float* f = &v.x;
    return Vec3(f[0], f[1], f[2]);
}

struct VectorCopy // [CHOSEN, not recovered] invented helper struct
{
    float x, y, z;
    VectorCopy(const Vec3& other) /* RECON: unverified */ { set(&other.x); }
    void set(float x_, float y_, float z_) /* RECON: unverified */ { x = x_; y = y_; z = z_; }
    void set(const float* v) /* RECON: unverified */ { set(v[0], v[1], v[2]); }
};

static inline void scaleVector(Vec3& v, float scale) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
}

static inline void normalizeVector(Vec3& v) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float sq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (fabsf(sq - 1.0f) < FLT_EPSILON) return;
    if (fabsf(sq) < FLT_EPSILON) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return;
    }
    scaleVector(v, 1.0f / sqrtf(sq));
}
#endif

void ForceObject::handleUpdate(float, unsigned int)
/* RECON: different 33:47760 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (m_template->onlyWhenOccupied) {
        IPlayerControlObject* pco = findPlayerControlObject(this);
        if (!pco || !pco->isOccupied()) { m_dword144 = -1; return; }
    }
    if (m_template->startDelay > 0.0f) {
        if (m_dword144 == -1) {
            const unsigned int tick = WorldPref::getTickCount();
            const long long delay = (long long)(30.0f * m_template->startDelay);
            const unsigned int deadline = tick + (unsigned int)delay;
            m_dword144 = (int)deadline;
            return;
        }
        if ((unsigned int)m_dword144 > WorldPref::getTickCount()) return;
    }
    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));
    if (!physicsNode) return;
    const VectorCopy direction(*reinterpret_cast<const Vec3*>(
        &(m_template->useAbsoluteDirection ? getRelativeTransformation() : getAbsoluteTransformation()).m[8]));
    if (m_input != 0.0f) {
        const Vec3& f = *reinterpret_cast<const Vec3*>(m_template->rotationalForce);
        if (std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z) > 0.0f) {
            const Vec3& g = *reinterpret_cast<const Vec3*>(m_template->rotationalForce);
            const Vec3 rotation(g.x * m_input, g.y * m_input, m_input * g.z);
            addRotationalAcceleration(rotation);
        }
    }
    if (m_template->isCounterForce) {
        IPhysicsNode* const node = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(getRootParent(this)));
        if (node) {
            const Mat4& rootTransform = getRootParent(this)->getAbsoluteTransformation();
            const VectorCopy rootDirection(*reinterpret_cast<const Vec3*>(&rootTransform.m[8]));
            Vec3 speed = copyVector(node->getPositionalSpeed());
            const float speedLength = std::sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
            normalizeVector(speed);
            const Vec3 against(-direction.x, -direction.y, -direction.z);
            const float dot = speed.x * against.x
                            + speed.y * against.y
                            + speed.z * against.z;
            if (dot * speedLength < 4.0f) return;
        }
    }
    const float magnitude = m_template->force * m_input + m_template->constantForce;
    if (magnitude == 0.0f) return;
    const Vec3 force(direction.x * magnitude, direction.y * magnitude, magnitude * direction.z);
    physicsNode->addAccelerationAtAbsolutePosition(getAbsolutePosition(), force);
#else
    if (m_template->onlyWhenOccupied)                                     
    {
        IPlayerControlObject* pco = 0;
        for (IObject* walk = this; walk; walk = object_detail::LayoutAccess::parent(walk))    
        {
            pco = static_cast<IPlayerControlObject*>(
                      walk->queryInterface(IID_IPlayerControlObject));    
            if (pco)
                break;
        }
        if (!pco || !pco->isOccupied())                                   
        {
            m_dword144 = -1;                                              
            return;
        }
    }

    if (m_template->startDelay > 0.0f)                                    
    {
        if (m_dword144 == -1)
        {
             
             
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
            m_dword144 = WorldPref::getTickCount()
                       + ((int)(30.0f * m_template->startDelay));
#else
            m_dword144 = WorldPref::getTickCount()
                       + static_cast<int>(30.0f * m_template->startDelay);
#endif
            return;
        }
        if (m_dword144 > WorldPref::getTickCount())
            return;
    }

    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));   
    if (!physicsNode)
        return;

     
    const Mat4& transform = m_template->useAbsoluteDirection              
                              ? getRelativeTransformation()               
                              : getAbsoluteTransformation();              
    Vec3 direction;
    direction.x = transform.m[8];
    direction.y = transform.m[9];
    direction.z = transform.m[10];

    if (m_input != 0.0f)                                                  
    {
        const float* const rotationalForce = m_template->rotationalForce;             
        if (std::sqrt(rotationalForce[0] * rotationalForce[0]
                    + rotationalForce[1] * rotationalForce[1]
                    + rotationalForce[2] * rotationalForce[2]) > 0.0f)
        {
            Vec3 rotational;
            rotational.x = rotationalForce[0] * m_input;
            rotational.y = rotationalForce[1] * m_input;
            rotational.z = m_input * rotationalForce[2];
            addRotationalAcceleration(rotational);
        }
    }

    if (m_template->isCounterForce)                                       
    {
        IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(getRootParent(this)));
         
        if (rootNode)
        {
             
            const Mat4& rootTransform = getRootParent(this)->getAbsoluteTransformation();
            Vec3 rootForward;
            rootForward.x = rootTransform.m[8];
            rootForward.y = rootTransform.m[9];
            rootForward.z = rootTransform.m[10];
            (void)rootForward;

            Vec3 speed = rootNode->getPositionalSpeed();                  
            const float speedLength = std::sqrt(speed.y * speed.y
                                              + speed.x * speed.x
                                              + speed.z * speed.z);

             
            const float lengthSquared = speed.y * speed.y
                                      + speed.x * speed.x
                                      + speed.z * speed.z;
            if (!(std::fabs(lengthSquared - 1.0f) < FLT_EPSILON))
            {
                if (std::fabs(lengthSquared) < FLT_EPSILON)
                {
                    speed.x = 0.0f;
                    speed.y = 0.0f;
                    speed.z = 0.0f;
                }
                else
                {
                    const float inverseLength = 1.0f / std::sqrt(lengthSquared);
                    speed.x *= inverseLength;
                    speed.y *= inverseLength;
                    speed.z *= inverseLength;
                }
            }

            Vec3 against;
            against.x = -direction.x;
            against.y = -direction.y;
            against.z = -direction.z;

            if (speedLength * (speed.y * against.y
                             + speed.x * against.x
                             + speed.z * against.z) < 4.0f)
                return;
        }
    }

    const float magnitude = m_input * m_template->force                   
                          + m_template->constantForce;                    
    if (magnitude == 0.0f)
        return;

    Vec3 force;
    force.x = direction.x * magnitude;
    force.y = direction.y * magnitude;
    force.z = magnitude * direction.z;
    physicsNode->addAccelerationAtAbsolutePosition(getAbsolutePosition(), force);    
#endif
}

 
 
 
 
 
void ForceObject::addRotationalAcceleration(const Vec3& acceleration)
{
    IObject* const root = getRootParent(this);
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));
    const float radius = root->getPhysicBoundingRadius();
    float* const axis = (float*)&acceleration;
    if (axis[0] != 0.0f)
    {
        node->addAccelerationAtAbsolutePosition(Vec3(radius, 0.0f, 0.0f),
                                                Vec3(0.0f, 0.0f, -axis[0]));
        node->addAccelerationAtAbsolutePosition(Vec3(-radius, 0.0f, 0.0f),
                                                Vec3(0.0f, 0.0f, axis[0]));
    }
    if (axis[1] != 0.0f)
    {
        node->addAccelerationAtAbsolutePosition(Vec3(0.0f, radius, 0.0f),
                                                Vec3(0.0f, 0.0f, -axis[1]));
        node->addAccelerationAtAbsolutePosition(Vec3(0.0f, -radius, 0.0f),
                                                Vec3(0.0f, 0.0f, axis[1]));
    }
    if (axis[2] != 0.0f)
    {
        node->addAccelerationAtAbsolutePosition(Vec3(radius, 0.0f, 0.0f),
                                                Vec3(0.0f, -axis[2], 0.0f));
        node->addAccelerationAtAbsolutePosition(Vec3(-radius, 0.0f, 0.0f),
                                                Vec3(0.0f, axis[2], 0.0f));
    }
}

}  
}  
}  
/* RECON: missing 33:18830 dice::hfe::world::ForceObjectTemplate::getClassID */
/* RECON: missing 33:21150 _ZThn8_N4dice3hfe5world19ForceObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:29684 dice::hfe::world::ForceObjectTemplate::createObject */
/* RECON: missing 33:31701 dice::hfe::world::ForceObjectTemplate::~ForceObjectTemplate */
/* RECON: missing 33:65629 dice::hfe::world::ForceObjectTemplate::queryImplementation */
/* RECON: missing 33:66241 dice::hfe::world::ForceObjectTemplate::~ForceObjectTemplate */
