/* RECON: partial 33:1844 */ #line 1 "Game/Objects/Base/SimpleObjectTemplate.cpp"
 
#include <iostream>
#include "../../../Core/Ids.h"
#include "../TemplateArithmetic.h"
#include "../../../Core/Debug.h"
#include "../../../Core/SmartItf.h"                   
#include "../IObjectTemplateComponent.h"              
#include "../../../Physics/CollisionManager.h"
#include "../../../Physics/StaticPhysicsNode.h"           
#include "../../../Physics/StaticResponsePhysics.h"       
#include "../../../Physics/PointPhysicsNode.h"            
#include "../../../Physics/RotationalPointPhysicsNode.h"
#include "../../../Physics/PhysicsNode.h"
#include "../../../Physics/PhysicsType.h"
#include "../../../Physics/SoldierPhysicsNode.h"
#include "../../../Physics/PointResponsePhysics.h"
#include "../../../Physics/RotationalPointResponsePhysics.h"
#include "../../../Physics/ResponsePhysics.h"
#include "../../../Physics/SoldierResponse.h"
#include "../../../Physics/PhysicsNodeManager.h"          
#include "../../../Physics/ResponsePhysicsManager.h"      
#include "../../IGameLogic.h"                             
#include "../../../Physics/Material.h"                    
#include "../../../Physics/MaterialManager.h"             
#include "SimpleObjectTemplate.h"
#include "../../../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>
#include "../../../Core/StringUtil.h"
#include "../../../IO/Stream/IStream.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"   
#include "../../../Geom/IGeometryTemplate.h"
#if !DEDICATED
#include "../../Main/Game.h"
#include "../../../Sound/BfSound.h"
#include "../../../Sound/SoundObjectTemplate.h"
#include "../../../Geom/GeometryTemplateManager.h"
#endif

#include <cfloat>
#include <cmath>
#include <algorithm>
#include <sstream>
#include "SimpleObject.h"

namespace dice {
namespace hfe {

#if !DEDICATED
 
 
 
extern IBase* g_geometryTemplateManager;
#endif

namespace world {
#if !DEDICATED
namespace {
 
void storeTemplateVector(Vec3& destination, const Vec3& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float z = (value.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    destination.y = ((float)(y));
    std::memcpy(&destination.x, &x, sizeof(x));
    destination.z = ((float)(z));
}
}
 
void SimpleObjectTemplate::setDragOffset(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_dragOffset, value); }
 
void SimpleObjectTemplate::setDragModifier(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_dragModifier, value); }
 
void SimpleObjectTemplate::setCenterOfMassOffset(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_centerOfMassOffset, value); }
 
void SimpleObjectTemplate::setCenterOfCollisionOffset(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_centerOfCollisionOffset, value); }
 
void SimpleObjectTemplate::setInertiaModifier(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_inertiaModifier, value); }
 
void SimpleObjectTemplate::setPortalPassingPosition(const Vec3& value)
/* RECON: unverified */ { storeTemplateVector(m_portalPassingPosition, value); }
 
void SimpleObjectTemplate::setAnimatedUVRotationScale(const Vec2& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    m_animatedUVRotationScale.y = ((float)(y));
    std::memcpy(&m_animatedUVRotationScale.x, &x, sizeof(x));
}

 
void SimpleObjectTemplate::setAnimatedUVTranslationMax(const Vec2& value)
/* RECON: unverified */ {
     
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    m_animatedUVTranslationMax.y = ((float)(y));
    std::memcpy(&m_animatedUVTranslationMax.x, &x, sizeof(x));
}
#endif

extern IBase* materialManager;       

namespace {

 
 
inline bool equals(const Vec3& value, const Vec3& reference)  // [CHOSEN, not recovered] helper name chosen
/* RECON: unverified */ {
    return fabsf((float)(value.x - reference.x)) <= FLT_EPSILON &&
           fabsf(value.y - reference.y) <= FLT_EPSILON &&
           fabsf(value.z - reference.z) <= FLT_EPSILON;
}

// The single bits of SimpleObjectTemplate::m_physicsFlags.
struct PhysicsFlags  // [CHOSEN, not recovered] invented bit-field view of the flags
{
    bool isSleeping : 1;
    bool hasMobilePhysics : 1;
    bool hasCollisionPhysics : 1;
};

inline bool notEquals(const Vec3& value, const Vec3& reference)  // [CHOSEN, not recovered] helper name chosen
/* RECON: unverified */ {
    return !equals(value, reference);
}

inline float lengthSquared(const Vec3& value)  // [CHOSEN, not recovered] helper name chosen
/* RECON: unverified */ {
    return value.x * value.x + value.y * value.y + value.z * value.z;
}

}

 
 
 
 
bool SimpleObjectTemplate::makeScript(io::IStream* stream)
{
#if !DEDICATED
     
     
    if (!m_geometry.empty() && g_geometryTemplateManager)
    {
        geom::IGeometryTemplate* geometry =
            static_cast<geom::IGeometryTemplateManager*>(g_geometryTemplateManager)
                ->getTemplate(m_geometry);
        if (geometry)
        {
            io::IConsoleSaveable* saveable = static_cast<io::IConsoleSaveable*>(
                geometry->queryInterface(io::IID_IConsoleSaveable));
            if (saveable)
                saveable->makeScript(stream);
        }
    }
#endif
    BF_ASSERT(stream);  // [CHOSEN, not recovered] assertion condition guessed

    if (!ObjectTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    const std::string prefix("ObjectTemplate");

    if (!m_geometry.empty())
        script << "ObjectTemplate.geometry " << m_geometry << std::endl;

    if (!m_collisionMesh.empty())
    {
        script << "ObjectTemplate.setCollisionMesh " << extractFileNameWithoutExt(m_collisionMesh)
               << std::endl;

        for (std::size_t i = 0; i < m_materialVector.size(); ++i)
        {
            script << "ObjectTemplate.mapMaterial " << i << " " << m_materialVector[i].first << " "
                   << m_materialVector[i].second << std::endl;
        }
    }

    if (m_drag > 0.0f)
    {
        script << prefix << ".drag " << m_drag << std::endl;
        if (m_dragOffset.x != 0.0f || m_dragOffset.y != 0.0f || m_dragOffset.z != 0.0f)
        {
            std::ostream& out = script << prefix << ".dragOffset ";
            out << m_dragOffset.x << '/';
            out << m_dragOffset.y << '/';
            out << m_dragOffset.z << std::endl;
        }
    }

    if (m_dragModifier.x != 1.0f || m_dragModifier.y != 1.0f || m_dragModifier.z != 1.0f)
    {
        std::ostream& out = script << "ObjectTemplate.dragModifier ";
        out << m_dragModifier.x << '/';
        out << m_dragModifier.y << '/';
        out << m_dragModifier.z << std::endl;
    }

    if (1.0f > m_mass || m_mass > 1.0f)
        script << "ObjectTemplate.mass " << m_mass << std::endl;

    if (notEquals(m_inertiaModifier, TemplateVec3(1.0f, 1.0f, 1.0f)))
    {
        std::ostream& out = script << "ObjectTemplate.inertiaModifier ";
        out << m_inertiaModifier.x << '/';
        out << m_inertiaModifier.y << '/';
        out << m_inertiaModifier.z << std::endl;
    }

    if (m_gravityModifier != 1.0f)
        script << "ObjectTemplate.gravityModifier " << m_gravityModifier << std::endl;

    if (m_floaterMod != 1.0f)
        script << "ObjectTemplate.floaterMod " << m_floaterMod << std::endl;

    if (m_treeCollisionDiameter != 0.0f)
        script << "ObjectTemplate.treeCollisionDiameter " << m_treeCollisionDiameter << std::endl;

    if (lengthSquared(m_centerOfCollisionOffset) != 0.0f)
    {
        std::ostream& out = script << "ObjectTemplate.centerOfCollisionOffset ";
        out << m_centerOfCollisionOffset.x << '/';
        out << m_centerOfCollisionOffset.y << '/';
        out << m_centerOfCollisionOffset.z << std::endl;
    }

    script << "ObjectTemplate.hasMobilePhysics "
           << reinterpret_cast<const PhysicsFlags&>(m_physicsFlags).hasMobilePhysics << std::endl;

    if (reinterpret_cast<const PhysicsFlags&>(m_physicsFlags).hasCollisionPhysics)
        script << "ObjectTemplate.hasCollisionPhysics "
               << reinterpret_cast<const PhysicsFlags&>(m_physicsFlags).hasCollisionPhysics
               << std::endl;

    if (m_physicsType)
        script << "ObjectTemplate.physicsType " << static_cast<PhysicsType>(m_physicsType)
               << std::endl;

    if (reinterpret_cast<const PhysicsFlags&>(m_physicsFlags).isSleeping)
        script << "ObjectTemplate.isSleeping "
               << reinterpret_cast<const PhysicsFlags&>(m_physicsFlags).isSleeping << std::endl;

    if (m_handleCollisionSpeed != 1.0f)
        script << "ObjectTemplate.handleCollisionSpeed " << m_handleCollisionSpeed << std::endl;

    if (notEquals(m_relativePositionOffset, TemplateVec3(0.0f, 0.0f, 0.0f)))
    {
        std::ostream& out = script << "ObjectTemplate.relativePositionOffset ";
        out << m_relativePositionOffset.x << '/';
        out << m_relativePositionOffset.y << '/';
        out << m_relativePositionOffset.z << std::endl;
    }

    if (m_grip != 2)
        script << "ObjectTemplate.grip " << static_cast<int>(m_grip) << std::endl;

    if (m_collisionGroups)
        script << "ObjectTemplate.collisionGroups " << m_collisionGroups << std::endl;

    if (!m_aiTemplate.empty())
        script << "ObjectTemplate.aiTemplate " << m_aiTemplate << std::endl;

    if (m_material != -1)
        script << "ObjectTemplate.material " << m_material << std::endl;

    if (m_animatedUVTranslation)
    {
        script << "ObjectTemplate.animatedUVTranslation " << m_animatedUVTranslation << std::endl;
        std::ostream& speed = script << "ObjectTemplate.animatedUVTranslationSpeed ";
        speed << m_animatedUVTranslationSpeed.x << '/';
        speed << m_animatedUVTranslationSpeed.y << std::endl;
        std::ostream& maximum = script << "ObjectTemplate.animatedUVTranslationMax ";
        maximum << m_animatedUVTranslationMax.x << '/';
        maximum << m_animatedUVTranslationMax.y << std::endl;
        std::ostream& size = script << "ObjectTemplate.animatedUVTranslationSize ";
        size << m_animatedUVTranslationSize.x << '/';
        size << m_animatedUVTranslationSize.y << std::endl;
        script << "ObjectTemplate.animatedUVTranslationReverse " << m_animatedUVTranslationReverse
               << std::endl;
        script << "ObjectTemplate.animatedUVTranslationIndex " << m_animatedUVTranslationIndex
               << std::endl;
    }

    if (m_animatedUVRotation)
    {
        script << "ObjectTemplate.animatedUVRotation " << m_animatedUVRotation << std::endl;
        script << "ObjectTemplate.animatedUVRotationRadius " << m_animatedUVRotationRadius
               << std::endl;
        std::ostream& scale = script << "ObjectTemplate.animatedUVRotationScale ";
        scale << m_animatedUVRotationScale.x << '/';
        scale << m_animatedUVRotationScale.y << std::endl;
        script << "ObjectTemplate.animatedUVRotationIndex " << m_animatedUVRotationIndex
               << std::endl;
        script << "ObjectTemplate.animatedUVRotationReverse " << m_animatedUVRotationReverse
               << std::endl;
    }

    if (m_rotateAsAnimatedUV)
    {
        script << "ObjectTemplate.rotateAsAnimatedUV " << m_rotateAsAnimatedUV << std::endl;
        script << "ObjectTemplate.rotateAsAnimatedUVReverse " << m_rotateAsAnimatedUVReverse
               << std::endl;
        script << "ObjectTemplate.rotateAsAnimatedUVObject " << m_rotateAsAnimatedUVObject
               << std::endl;
    }

    if (m_otherCollisionLod != -1)
        script << "ObjectTemplate.otherCollisionLod " << m_otherCollisionLod << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void SimpleObjectTemplate::addRef()
{
    ++m_refCount;
}

 
int SimpleObjectTemplate::getRef()
{
    return m_refCount;
}


 
 
int SimpleObjectTemplate::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;
    if (refs == 0)
        delete this;
    return refs;
}

void* SimpleObjectTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IObjectTemplate*>(const_cast<SimpleObjectTemplate*>(this));
    if (iid == IID_IObjectTemplate)
        return static_cast<IObjectTemplate*>(const_cast<SimpleObjectTemplate*>(this));
    if (iid == IID_ISimpleObjectTemplate)
        return static_cast<ISimpleObjectTemplate*>(const_cast<SimpleObjectTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<SimpleObjectTemplate*>(this));
    return 0;
}

SimpleObjectTemplate::SimpleObjectTemplate()
    : m_refCount(1)
    , m_geometryPart(-1)
    , m_collisionPart(0)
    , m_drag(0.0f)
    , m_dragOffset(0.0f, 0.0f, 0.0f)
    , m_dragModifier(1.0f, 1.0f, 1.0f)
    , m_mass(1.0f)
    , m_centerOfMassOffset(0.0f, 0.0f, 0.0f)
    , m_centerOfCollisionOffset(0.0f, 0.0f, 0.0f)
    , m_inertiaModifier(1.0f, 1.0f, 1.0f)
    , m_gravityModifier(1.0f)
    , m_floaterMod(1.0f)
    , m_unknown8C(0.0f, 0.0f, 0.0f)
    , m_unknown98(1.0f, 1.0f, 1.0f)
    , m_treeCollisionDiameter(0.0f)
    , m_otherCollisionLod(-1)
    , m_physicsFlags(m_physicsFlags & 0x80)
    , m_physicsType(0)
    , m_grip(2)
    , m_physicsFrequency(0)
    , m_collisionGroups(0)
    , m_material(-1)
    , m_isPortalPassing(0)
    , m_portalPassingPosition(0.0f, 0.0f, 0.0f)
    , m_animatedUVTranslation(false)
    , m_animatedUVTranslationSpeed(0.0f, 0.0f)
    , m_animatedUVTranslationMax(0.2f, 0.0f)
    , m_animatedUVTranslationSize(8.0f, 0.0f)
    , m_animatedUVTranslationIndex(0)
    , m_animatedUVTranslationReverse(false)
    , m_animatedUVRotation(false)
    , m_animatedUVRotationScale(1.0f, 1.0f)
    , m_animatedUVRotationIndex(0)
    , m_animatedUVRotationRadius(0.3f)
    , m_animatedUVRotationReverse(false)
    , m_rotateAsAnimatedUV(false)
    , m_rotateAsAnimatedUVReverse(false)
    , m_relativePositionOffset(0.0f, 0.0f, 0.0f)
    , m_handleCollisionSpeed(1.0f)
    , m_anchor(0.0f, 0.0f, 0.0f)
    , m_anchorOffset(0.0f, 0.0f, 0.0f)
    , _byte160(false)
{
}

bool SimpleObjectTemplate::writeBinary(io::IStream* stream) const
{
    if (!ObjectTemplate::writeBinary(stream))
        return false;
    return true;
}

 
bool SimpleObjectTemplate::readBinary(io::IStream* stream)
{
    if (!ObjectTemplate::readBinary(stream))
        return false;
    return true;
}

 
IObject* SimpleObjectTemplate::createObject() const
{
    if (!_byte160)
        const_cast<SimpleObjectTemplate*>(this)->CheckForSpecialMaterials();
    return new SimpleObject(this);
}
static int stub_19(int*) /* RECON: stub 33:67318 */ { int a[40]; a[0] = 0; stub_19(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_19(a); } return x+y+z; }
void SimpleObjectTemplate::setPhysicsComponent(IObject*) const
{
    Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 413)
        << "Should not set PhysicsComponent but PhysicsNodeComponent!";
}

void SimpleObjectTemplate::setResponsePhysicsComponent(IObject* object) const
/* RECON: different 33:10383 */ {
    if ((m_physicsFlags & 0x04) == 0)           
        return;

    buildResponsePhysics(object);
}
static int stub_21(int*) /* RECON: stub 33:10383 */ { int a[40]; a[0] = 0; stub_21(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_21(a); } return x+y+z; }
void SimpleObjectTemplate::removePhysicsComponent(IObject*) const
{
    Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 489)
        << "Removing physicsComponent, not physicsNodeComponent!";
}

void SimpleObjectTemplate::setPhysicsNodeComponent(IObject* object) const
/* RECON: different 33:60678 */ {
    if ((m_physicsFlags & 0x04) == 0)           
        return;

    buildPhysicsNode(object);
}

 
 
 
 
void SimpleObjectTemplate::CheckForSpecialMaterials()
{
    for (std::size_t i = 0; i < m_materialVector.size(); ++i)
    {
        Material* material = static_cast<MaterialManager*>(materialManager)
                                 ->getMaterialById(m_materialVector[i].second);
        if (!material)
            continue;
        if (material->getIsBarbwire())
            m_specialMaterials |= 1u;
        if (material->getHasWaterPhysics())
            m_specialMaterials |= 2u;
    }
    _byte160 = true;
}

 
 
SimpleObjectTemplate::~SimpleObjectTemplate()
/* RECON: unverified */ {
     
}

 
 
 
 
 
unsigned int SimpleObjectTemplate::getClassID() const
{
    return CID_SimpleObjectTemplate;
}

void* SimpleObjectTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_SimpleObjectTemplate)
        return this;
    if (classId == CID_ObjectTemplate)
        return this;
    return 0;
}

extern ResponsePhysicsManager* responsePhysicsManager;    

 
 
void SimpleObjectTemplate::buildPhysicsNode(IObject* object) const
/* RECON: unverified */ {
    const bool isSoldier =
        const_cast<SimpleObjectTemplate*>(this)->queryImplementation(CID_SoldierTemplate) != 0;

    if (isSoldier || (m_physicsFlags & 0x02) || m_physicsType == 4)
    {
         
        buildMobilePhysicsNode(object, isSoldier);
        return;
    }
    if (m_physicsType != 3)                     
        return;

    IPhysicsNode* node = new StaticPhysicsNode;
    node->setObject(object);
    object->setComponent(IID_IPhysicsNode, node);
    node->release();                            

    if (m_treeCollisionDiameter > 0.0f)
        node->setTreeCollisionRadius(m_treeCollisionDiameter * 0.5f);
}

void SimpleObjectTemplate::buildResponsePhysics(IObject* object) const
/* RECON: unverified */ {
    const bool isSoldier =
        const_cast<SimpleObjectTemplate*>(this)->queryImplementation(CID_SoldierTemplate) != 0;

    if (isSoldier || (m_physicsFlags & 0x02) || m_physicsType == 4)
    {
        buildMobileResponsePhysics(object);     
        return;
    }
    if (m_physicsType != 3)
        return;

    IResponsePhysics* rp = new StaticResponsePhysics;
    object->setComponent(IID_IResponsePhysics, rp);
    rp->release();
    rp->setObject(object);
    rp->setPermanentGrip(static_cast<unsigned char>(m_grip));    
    rp->addToCollisionGroup(m_collisionGroups);

    if (responsePhysicsManager)
        responsePhysicsManager->addObject(object);
    else
        Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 482, __FUNCTION__)
            << "No responsePhysicsManager allocated.";           
}

extern PhysicsNodeManager* physicsNodeManager;           

 
 
 
void SimpleObjectTemplate::buildMobilePhysicsNode(IObject* object) const
/* RECON: unverified */ {
    const bool isSoldier =
        const_cast<SimpleObjectTemplate*>(this)->queryImplementation(CID_SoldierTemplate) != 0;
    buildMobilePhysicsNode(object, isSoldier);
}

void SimpleObjectTemplate::buildMobilePhysicsNode(IObject* object, bool isSoldier) const
/* RECON: unverified */ {
    IPhysicsNode* node;
    if (isSoldier)
        node = new SoldierPhysicsNode;
    else if (m_physicsFlags & 0x02)
    {
        switch (m_physicsType)
        {
        case 1:  node = new PointPhysicsNode;            break;
        case 2:  node = new RotationalPointPhysicsNode;  break;
        case 3:  node = new PhysicsNode;                 break;
        case 4:  node = new PhysicsNode; node->setIsPlatformPhysics(true); break;
        default: return;                                  
        }
    }
    else
    {
        if (m_physicsType != 4)                           
            return;
        node = new PhysicsNode;
        node->setIsPlatformPhysics(true);
    }

    node->setObject(object);
    object->setComponent(IID_IPhysicsNode, node);
    node->release();
    if (m_treeCollisionDiameter > 0.0f)
        node->setTreeCollisionRadius(m_treeCollisionDiameter * 0.5f);

    if ((m_physicsFlags & 0x02) || isSoldier)
    {
        object->updateFlags(8, 0);
        node->setDrag(m_drag);
        node->setDragOffset(m_dragOffset);
        node->setDragModifier(m_dragModifier);
        node->setMass(m_mass);
        node->setCenterOfMassOffset(m_centerOfMassOffset);
        node->setCenterOfCollisionOffset(m_centerOfCollisionOffset);
        node->setInertiaModifier(m_inertiaModifier);
        node->setGravityModifier(m_gravityModifier);
        if (!isSoldier)
        {
            if ((m_physicsFlags & 0x01) == 0 && gameLogic->isServer())
                node->setIsAwake();
            else
                node->setIsSleeping();
        }
        node->setHandleCollisionSpeed(m_handleCollisionSpeed);
        node->setFloaterMod(m_floaterMod);
        if (m_otherCollisionLod != -1)
            node->setOtherCollisionLod(m_otherCollisionLod);
        if (node->getIsPlatformPhysics())
        {
            node->setMass(2000000.0f);
            node->setGravityModifier(0.0f);
            node->setIsSleeping();
        }
        physicsNodeManager->addPhysicsNode(node);
    }
}

void SimpleObjectTemplate::buildMobileResponsePhysics(IObject* object) const
/* RECON: unverified */ {
    const bool isSoldier =
        const_cast<SimpleObjectTemplate*>(this)->queryImplementation(CID_SoldierTemplate) != 0;

    IResponsePhysics* rp;
    if (isSoldier)
        rp = new SoldierResponsePhysics;
    else if (m_physicsFlags & 0x02)
    {
        switch (m_physicsType)
        {
        case 1:  rp = new PointResponsePhysics;            break;
        case 2:  rp = new RotationalPointResponsePhysics;  break;
        case 3:
        case 4:  rp = new ResponsePhysics;                 break;
        default: return;
        }
    }
    else
    {
        if (m_physicsType != 4)
            return;
        rp = new ResponsePhysics;
    }

    object->setComponent(IID_IResponsePhysics, rp);
    rp->release();
    rp->setObject(object);
    rp->setPermanentGrip(static_cast<unsigned char>(m_grip));
    rp->addToCollisionGroup(m_collisionGroups);

    if (responsePhysicsManager)
        responsePhysicsManager->addObject(object);
    else
        Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 482, __FUNCTION__)
            << "No responsePhysicsManager allocated.";
}

 
 
void SimpleObjectTemplate::setGeometry(const std::string& geometry)
{
    m_geometry = geometry;
}

 
 
const std::string& SimpleObjectTemplate::getGeometry()
{
    return m_geometry;
}

void SimpleObjectTemplate::setGeometryPart(int part)
{
    m_geometryPart = part;
}

const std::string& SimpleObjectTemplate::getCollisionMesh() const
{
    return m_collisionMesh;
}

void SimpleObjectTemplate::setCollisionPart(int part)
{
    m_collisionPart = part;
}

std::vector<std::pair<std::string, unsigned int> >*
SimpleObjectTemplate::getMaterialVector()
{
    return &m_materialVector;
}

void SimpleObjectTemplate::setMaterial(int material)
{
    m_material = material;
}

int SimpleObjectTemplate::getMaterial() const
{
    return m_material;
}

void SimpleObjectTemplate::setRelativePositionOffset(const Vec3& offset)
/* RECON: different 33:40505 */ {
    const float x = offset.x;
    const float y = offset.y;
    const float z = offset.z;
    m_relativePositionOffset.x = x;
    m_relativePositionOffset.y = y;
    m_relativePositionOffset.z = z;
}

Vec3 SimpleObjectTemplate::getRelativePositionOffset()
/* RECON: different 33:35786 */ {
    const float y = m_relativePositionOffset.y;
    const float x = m_relativePositionOffset.x;
    const float z = m_relativePositionOffset.z;
    Vec3 result;
    result.y = y;
    result.x = x;
    result.z = z;
    return result;
}

void SimpleObjectTemplate::createComponent(const std::string& name)
/* RECON: different 33:39143 */ {
    const std::string fullName = "dice.hfe.world.TemplateComponent." + name;
    IBase* component = classManager->createInstance(fullName, IID_IObjectTemplateComponent, 0);    
    if (component)
    {
        char componentName[288];
        (void)componentName;
        const unsigned int interfaceId = static_cast<IObjectTemplateComponent*>(component)->getInterfaceID();    
        setComponent(interfaceId, component);                                       
        component->release();
    }
    if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 0, __FUNCTION__)
            << "Could not create component.";
}

void SimpleObjectTemplate::deleteComponent(const std::string& name)
{
    const std::string fullName = "dice.hfe.world.TemplateComponent." + name;
    IBase* component = classManager->createInstance(fullName, IID_IObjectTemplateComponent, 0);    
    if (component)
    {
        char componentName[288];
        (void)componentName;
        const unsigned int interfaceId = static_cast<IObjectTemplateComponent*>(component)->getInterfaceID();    
        setComponent(interfaceId, 0);                                               
        component->release();                                                       
    }
    if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObjectTemplate.cpp", 0, __FUNCTION__)
            << "Could not delete component.";
}

void SimpleObjectTemplate::mapMaterial(
    unsigned int index,
    const std::string& name,
    unsigned int material)
/* RECON: different 33:42404 */ {
    const unsigned int size = m_materialVector.size();
    if (index >= size)
    {
        unsigned int newSize = size;
        if (newSize < index + 1)
            newSize = index + 1;
        m_materialVector.resize(newSize);
        m_materialVector[index] = std::make_pair(name, material);
    }
    else
    {
        m_materialVector[index].second = material;
    }
}

const Vec3& SimpleObjectTemplate::getAnchor() const
{
    return m_anchor;
}

void SimpleObjectTemplate::setAnchor(const Vec3& anchor)
/* RECON: different 33:27553 */ {
    const float x = anchor.x;
    const float y = anchor.y;
    const float z = anchor.z;
    m_anchor.x = x;
    m_anchor.y = y;
    m_anchor.z = z;
}

const Vec3& SimpleObjectTemplate::getAnchorOffset() const
{
    return m_anchorOffset;
}

void SimpleObjectTemplate::setAnchorOffset(const Vec3& offset)
/* RECON: different 33:34263 */ {
    const float x = offset.x;
    const float y = offset.y;
    const float z = offset.z;
    m_anchorOffset.x = x;
    m_anchorOffset.y = y;
    m_anchorOffset.z = z;
}

void SimpleObjectTemplate::setCollisionMesh(const std::string& mesh)
{
    m_collisionMesh = mesh;
     
    collisionManager->create(m_collisionMesh);
}

#if DEDICATED
 
 
Vec3 SimpleObjectTemplate::getAnchorPos() const
{
#if defined(_MSC_VER)
    typedef void* (__thiscall* FindGeometry)(void*, const std::string&);
    typedef Vec3 (__thiscall* TransformAnchor)(void*, const Vec3&);
#else
    typedef void* (*FindGeometry)(void*, const std::string&);
    typedef Vec3 (*TransformAnchor)(void*, const Vec3&);
#endif
    typedef void (*VirtualFn)();
    VirtualFn* managerVtable = *reinterpret_cast<VirtualFn* volatile*>(0);
    geom::IGeometryTemplate* geometry = static_cast<geom::IGeometryTemplate*>(
        reinterpret_cast<FindGeometry>(managerVtable[0x18 / 4])(0, m_geometry));
    if (geometry && geometry->getCompressVertexData())
    {
#if defined(_MSC_VER)
         
        const Vec3& offset = getAnchorOffset();
        const Vec3 anchor = reinterpret_cast<TransformAnchor>(
            (*reinterpret_cast<void***>(geometry))[0xA8 / 4])(geometry, getAnchor());
        return Vec3(anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z);
#else
        const Vec3 anchor = reinterpret_cast<TransformAnchor>(
            (*reinterpret_cast<VirtualFn**>(geometry))[0xA8 / 4])(geometry, getAnchor());
        const Vec3& offset = getAnchorOffset();
        return Vec3(anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z);
#endif
    }
#if defined(_MSC_VER)
    const Vec3& offset = getAnchorOffset();
    const Vec3& anchor = getAnchor();
    return Vec3(anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z);
#else
    const Vec3& anchor = getAnchor();
    const Vec3& offset = getAnchorOffset();
    return Vec3(anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z);
#endif
}
#else
 
 
 
Vec3 SimpleObjectTemplate::getAnchorPos() const
/* RECON: unverified */ {
#if !DEDICATED && (defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS))
    geom::IGeometryTemplateManager* const manager =
        static_cast<geom::IGeometryTemplateManager*>(::dice::hfe::g_geometryTemplateManager);
    geom::IGeometryTemplate* const geometry = manager->getTemplate(m_geometry);
#else
     
#if defined(_MSC_VER) && defined(_M_IX86)
    typedef IBase* (__thiscall* GetTemplateFn)(void*, const std::string&);
#else
    typedef IBase* (*GetTemplateFn)(void*, const std::string&);
#endif
    void* const manager = ::dice::hfe::g_geometryTemplateManager;
    geom::IGeometryTemplate* const geometry = static_cast<geom::IGeometryTemplate*>(
        ((GetTemplateFn)((*reinterpret_cast<void***>(manager))[0x18 / 4]))(
            manager, m_geometry));
#endif
    if (geometry && geometry->getCompressVertexData())
    {
        const Vec3& offset = getAnchorOffset();                           
        const Vec3& anchor = getAnchor();                                 
        Vec3 scratch;
        const Vec3* const quantized = geometry->decompressPosition(&scratch, &anchor);
        return Vec3(offset.x + quantized->x, offset.y + quantized->y, offset.z + quantized->z);
    }
    const Vec3& offset = getAnchorOffset();                               
    const Vec3& anchor = getAnchor();                                     
    return Vec3(anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z);
}
#endif

void SimpleObjectTemplate::setHasMobilePhysics(bool mobile)
{
    unsigned char flags = m_physicsFlags;
    const unsigned int raw = static_cast<unsigned int>(mobile);
    unsigned char bit = static_cast<unsigned char>(raw & 1u);
    bit = static_cast<unsigned char>(bit << 1);
    flags = static_cast<unsigned char>(flags & 0xFDu);
    flags = static_cast<unsigned char>(flags | bit);
    m_physicsFlags = flags;
}

 
bool SimpleObjectTemplate::getHasMobilePhysics() const
{
    const unsigned char mobile = (m_physicsFlags >> 1) & 1;
    return mobile != 0;
}

 
ObjectTemplate* SimpleObjectTemplate::addSoundTemplate(const std::string& name)
{
    ObjectTemplate* soundTemplate = static_cast<ObjectTemplate*>(
        objectTemplateManager->createTemplate(9986001u, makeSoundTemplateName(name)));
    soundTemplate->updateFlags(0x400, 0);
    return soundTemplate;
}

 
 
 
std::string SimpleObjectTemplate::makeSoundTemplateName(const std::string& suffix) const
{
    std::string name = "S_";
    name += getName();
    name += '_';
    name += suffix;
    return name;
}

 
 
void SimpleObjectTemplate::checkPhysicsTypes()
/* RECON: different 33:22719 */ {
    const unsigned char flags = m_physicsFlags;

    const unsigned char bit3 = (flags >> 3) & 1;
    if (bit3) { m_physicsType = 1; return; }
    const unsigned char bit4 = (flags >> 4) & 1;
    if (bit4) { m_physicsType = 2; return; }
    const unsigned char bit5 = (flags >> 5) & 1;
    if (bit5) { m_physicsType = 3; return; }
    const unsigned char bit6 = (flags >> 6) & 1;
    if (bit6) { m_physicsType = 4; return; }

     
}

 
 

 
void SimpleObjectTemplate::setDestroyableWindowsTemplate(const std::string&)
{
     
}

 
 
std::string SimpleObjectTemplate::getDestroyableWindowsTemplate() const
/* RECON: different 33:29740 */ {
    std::allocator<char> alloc;
    return std::string("", alloc);
}

void* SimpleObjectTemplate::createSoundFromTemplate(const std::string& name, IObject* owner) const
{
#if DEDICATED
    if (DEDICATED)
        return 0;
    const std::string templateName = makeSoundTemplateName(name);
    return objectTemplateManager->getTemplate(templateName, 9986001u);
#else
    if (isDedicated() || !g_bfSound)
        return 0;

    SoundObjectTemplate* const objectTemplate = static_cast<SoundObjectTemplate*>(
        objectTemplateManager->getTemplate(makeSoundTemplateName(name), 9986001u));
    if (!objectTemplate)
        return 0;

    ISoundObjectTemplate* const soundTemplate = objectTemplate;
    if (!soundTemplate->impl()
        || !soundTemplate->impl()->getFilename()
        || !*soundTemplate->impl()->getFilename())
    {
        return 0;
    }
    return g_bfSound->createSound(soundTemplate->impl(), owner);
#endif
}

}  
}  
}  
