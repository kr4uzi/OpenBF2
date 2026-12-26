/* RECON: partial 33:1723 */ #line 1 "Game/Objects/Base/Bundle.cpp"
 
 
#include <iostream>
#include "Bundle.h"
#include "BundleLaunchArithmetic.h"
#include "../GeometryPartAccess.h"    
#include "BundleTemplate.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Physics/CollisionManager.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/ResponseArithmetic.h"
#include "../GameLogicComp/IArmorGLComp.h"
#if !DEDICATED
#include "../../Main/Game.h"
#endif

#include <cfloat>
#include <cmath>

namespace dice {
namespace hfe {
namespace world {

static Vec3 debugMeshMaterialColors[10] =
{
    Vec3(0.66f, 0.66f, 0.185f),
    Vec3(0.185f, 0.66f, 0.185f),
    Vec3(0.185f, 0.185f, 0.66f),
    Vec3(0.185f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.185f),
    Vec3(0.66f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.66f),
    Vec3(0.185f, 0.185f, 0.185f),
    Vec3(1.0f, 1.0f, 1.0f),
    Vec3(0.0f, 0.0f, 0.0f)
};

namespace {

class CollisionMeshRef
{
public:
    explicit CollisionMeshRef(ICollisionMesh* mesh) : m_mesh(mesh) /* RECON: unverified */ {}
    ~CollisionMeshRef()
    /* RECON: unverified */ {
        if (m_mesh)
            m_mesh->release();
    }
    ICollisionMesh* get() const /* RECON: unverified */ { return m_mesh; }

private:
    ICollisionMesh* m_mesh;
};

#if defined(_MSC_VER)
#  define BF2_BUNDLE_VCALL __thiscall
#else
#  define BF2_BUNDLE_VCALL
#endif

#if defined(_MSC_VER)
template <class Fn>
inline Fn bundleVslot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}
#endif

 
 
void setGeometryPartTransformation(geom::IGeometry* geometry,
                                   const Mat4& transformation, int part)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int slot = 0x4C;
    typedef void (BF2_BUNDLE_VCALL* Fn)(void*, const Mat4&, int);
    bundleVslot<Fn>(geometry, slot)(geometry, transformation, part);
#else
    geometry_part::setTransform(geometry, &transformation, part);                 
#endif
}

 
 
void normalizeInPlace(Vec3& value)
/* RECON: unverified */ {
    const float squaredLength = value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(squaredLength - 1.0f) < FLT_EPSILON)
        return;

    if (std::fabs(squaredLength) >= FLT_EPSILON)
    {
        const float inverse = 1.0f / std::sqrt(squaredLength);
        value.x *= inverse;
        value.y *= inverse;
        value.z *= inverse;
    }
    else
    {
        value.x = 0.0f;
        value.y = 0.0f;
        value.z = 0.0f;
    }
}

#undef BF2_BUNDLE_VCALL

}  

void setChildPartGeometries(IObject* object, geom::IGeometry* geometry)
/* RECON: different 33:21561 */ {
    while (object && !object->m_geometry)
    {
        SimpleObjectTemplate* objectTemplate = static_cast<SimpleObjectTemplate*>(
            const_cast<IObjectTemplate*>(object->m_template)->queryImplementation(
                CID_SimpleObjectTemplate));
        if (objectTemplate && objectTemplate->m_geometryPart > 0)
            setGeometryPartTransformation(geometry,
                                          object->getAbsoluteTransformation(),
                                          objectTemplate->m_geometryPart);

        setChildPartGeometries(object->getChild(), geometry);
        object = object->m_sibling;
    }
}

void setChildPartCollisionMeshes(const IObjectTemplate* objectTemplate,
                                 IObject* object, const std::string& collisionMesh)
/* RECON: different 33:19067 */ {
    if (!object || object->m_collisionMesh)
        return;

    SimpleObjectTemplate* childTemplate = static_cast<SimpleObjectTemplate*>(
        const_cast<IObjectTemplate*>(object->m_template)->queryImplementation(
            CID_SimpleObjectTemplate));
    if (childTemplate && childTemplate->m_collisionPart > 0)
    {
        CollisionMeshRef mesh(collisionManager->getCollisionMeshPart(
            collisionMesh, childTemplate->m_collisionPart));
        if (mesh.get())
        {
            mesh.get()->createMaterialMapping(objectTemplate);
            object->setComponent(IID_ICollisionMesh, mesh.get());
        }
    }

    setChildPartCollisionMeshes(objectTemplate, object->getChild(), collisionMesh);
    setChildPartCollisionMeshes(objectTemplate, object->m_sibling, collisionMesh);
}
static int stub_5(int*) /* RECON: stub 33:19067 */ { int a[40]; a[0] = 0; a[1] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }
void turnOffChildFloaters(IObject* object)
{
    if (!object)
        return;

    const IObjectTemplate* objectTemplate = object->getTemplate();
    SimpleObjectTemplate* simpleTemplate = static_cast<SimpleObjectTemplate*>(
        const_cast<IObjectTemplate*>(objectTemplate)->queryImplementation(
            CID_SimpleObjectTemplate));
    if (simpleTemplate)
        simpleTemplate->m_floaterMod = 0.0f;

    turnOffChildFloaters(object->getChild());
    turnOffChildFloaters(object->getSibling());
}

Bundle::Bundle(const BundleTemplate* objectTemplate)
    : SimpleObject(objectTemplate),
      m_bundleTransformation(&Mat4::getIdentity())
{
}

 
Bundle::~Bundle() {}

void Bundle::init()
/* RECON: different 33:50078 */ {
    SimpleObject::init();
    const BundleTemplate* objectTemplate = static_cast<const BundleTemplate*>(m_template);
    objectTemplate->addBundleChilds(this);

    if (m_geometry)
        setChildPartGeometries(getChild(),
                               static_cast<geom::IGeometry*>(m_geometry));

    IObjectTemplate* simpleTemplate = static_cast<IObjectTemplate*>(
        const_cast<BundleTemplate*>(objectTemplate)->queryImplementation(
            CID_SimpleObjectTemplate));
    if (m_collisionMesh)
        setChildPartCollisionMeshes(simpleTemplate, getChild(),
                                    objectTemplate->getCollisionMesh());

    turnOffChildFloaters(getChild());
#if !DEDICATED
     
    if (!isDedicated() && !m_parent)
    {
        static_cast<const BundleTemplate*>(m_template)->addDriverDecals(this);
        for (IObject* child = getChild(); child; child = child->getSibling())
        {
            BundleTemplate* childTemplate = static_cast<BundleTemplate*>(
                const_cast<IObjectTemplate*>(child->m_template)->queryImplementation(
                    CID_BundleTemplate));
            if (childTemplate)
                childTemplate->addDriverDecals(child);
        }
        return;
    }
#endif
    if (!m_parent)
        return;

    IBundleTemplate* parentTemplate = static_cast<IBundleTemplate*>(
        const_cast<IObjectTemplate*>(m_parent->getTemplate())->queryInterface(
            IID_IBundleTemplate));
    if (!parentTemplate)
        return;

    m_bundleTransformation = &parentTemplate->getTransformation(getChildId());
}

void Bundle::enableCachedObject()
{
    if (m_geometry)
        setChildPartGeometries(getChild(), static_cast<geom::IGeometry*>(m_geometry));
    SimpleObject::enableCachedObject();
}

bool Bundle::handleCollision(IObject* object, const Vec3& position,
                             const Vec3& normal, const Vec3& velocity,
                             int material, int collisionLod,
                             CollisionFaceInfo*, CollisionFaceInfo*)
{
    return SimpleObject::handleCollision(object, position, normal, velocity,
                                         material, collisionLod, 0, 0);
}

 
 
void Bundle::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:35284 */ {
    const BundleTemplate* objectTemplate = static_cast<const BundleTemplate*>(m_template);
    for (IObject* child = getChild(); child; child = child->m_sibling)
        child->handleMessage(message, player, flag);

    if (objectTemplate->m_explodePartAtDestroy && message == static_cast<TemplateMessage>(24))
    {
        IObjectComponent* armor = 0;
        for (IObject* object = this; object; object = object->m_parent)
        {
            armor = object->m_armorComponent;
            if (armor)
                break;
        }

        if (armor && static_cast<IArmorGLComp*>(armor)->isSendingMessage())
        {
            updateFlags(0x800u, 0);

            IObject* parent = m_parent;
            if (parent)
            {
                parent->removeChild(this);

#if DEDICATED && !defined(_MSC_VER)
                 
                 
                const float doubled=bundle_launch_arithmetic::doubledRadius(getRootParent(parent)->getPhysicBoundingRadius());
                const Vec3& position=getAbsolutePosition();
                const Vec3 raised=bundle_launch_arithmetic::raised(position,doubled);
                const Vec3& rootPosition=getRootParent(parent)->getAbsolutePosition();
                const Vec3 launch=bundle_launch_arithmetic::launch(raised,rootPosition);
#else
                const float radius =
                    getRootParent(parent)->getPhysicBoundingRadius();

                const Vec3& position = getAbsolutePosition();
                Vec3 launch(position.x, radius + radius + position.y, position.z);

                const Vec3& rootPosition = getRootParent(parent)->getAbsolutePosition();
                launch.x -= rootPosition.x;
                launch.y -= rootPosition.y;
                launch.z -= rootPosition.z;

                normalizeInPlace(launch);
                launch.x *= 10.0f;
                launch.y *= 10.0f;
                launch.z *= 10.0f;
#endif

#if DEDICATED && !defined(_MSC_VER)
                IPhysicsNode* const node=static_cast<IPhysicsNode*>(m_physicsNode);  
                if(node)node->getIsMobile();
                else Debug(DEBUGTYPE_6,"Game/Objects/Base/Bundle.cpp",277)<<"No physicsNodeComp!";
                node->setPositionalSpeed(launch);
                const Vec3 stop(0,0,0);node->setRotationalSpeed(stop);
#else
                if (m_physicsNode)
                    static_cast<IPhysicsNode*>(m_physicsNode)->getIsMobile();
                else
                    Debug(DEBUGTYPE_6, "Game/Objects/Base/Bundle.cpp", 277)
                        << "No physicsNodeComp!";

                static_cast<IPhysicsNode*>(m_physicsNode)->setPositionalSpeed(launch);
                const Vec3 stop(0.0f, 0.0f, 0.0f);
                static_cast<IPhysicsNode*>(m_physicsNode)->setRotationalSpeed(stop);
#endif
            }
        }
    }

    SimpleObject::handleMessage(message, player, flag);
}

void Bundle::setInputId(char inputId)
{
    Object::setInputId(inputId);
    const BundleTemplate* objectTemplate = static_cast<const BundleTemplate*>(m_template);
    for (IObject* child = getChild(); child; child = child->getSibling())
    {
        if (child->getChildId() >= 0 &&
            child->getChildId() <
                static_cast<int>(objectTemplate->m_templateInfos.size()))
        {
            const int mapped = objectTemplate
                ->m_templateInfos[child->getChildId()]->m_inputId;
            if (mapped >= 0)
                child->setInputId(static_cast<char>(mapped));
            else
                child->setInputId(inputId);
        }
    }
}

const Mat4* Bundle::getBundleTransformation() const { return m_bundleTransformation; }

void Bundle::handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int) {}

}  
}  
}  
