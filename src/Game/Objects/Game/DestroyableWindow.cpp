/* RECON: partial 33:1247 */ #line 1 "Game/Objects/Game/DestroyableWindow.cpp"
 
#include <iostream>
#include "DestroyableWindowsBundle.h"
#include "WindowEffectArithmetic.h"
#include "../TemplateLeaves.h"
#include "../../GameLogic/GameLogicCollision.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Physics/ICollisionMesh.h"

#include <cmath>
#include <sstream>

namespace dice { namespace hfe { namespace world {

DestroyableWindow::DestroyableWindow(const DestroyableWindowTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_refCount(1), m_isBroken(false) {}
DestroyableWindow::~DestroyableWindow() {}
void DestroyableWindow::initNetworkableComp() {}
bool DestroyableWindow::getIsBroken() const { return m_isBroken; }
void DestroyableWindow::addRef() { ++m_refCount; }
int DestroyableWindow::getRef() { return m_refCount; }

 
int DestroyableWindow::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
void* DestroyableWindow::queryInterface(unsigned int iid) const
/* RECON: different 33:12042 */ {
    DestroyableWindow* self = const_cast<DestroyableWindow*>(this);
    if (iid == IID_IBase || iid == IID_IObject) return static_cast<IObject*>(self);
    if (iid == io::IID_IConsoleSaveable) return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

void DestroyableWindow::setIsBroken(bool broken)
/* RECON: different 33:57157 */ {
    if (broken != m_isBroken)
    {
        if (broken)
        {
            updateFlags(0, 0x100);
            if (hasCollisionLod(2))
            {
                ICollisionMesh* mesh = static_cast<ICollisionMesh*>(m_collisionMesh);
                const LocalBoundingBox* box = mesh->getBoundingBox(2);
                const unsigned short* faces = static_cast<const unsigned short*>(mesh->getFaceVector(2));
                const Vec3* vertices = static_cast<const Vec3*>(mesh->getVertexVector(2));
                const Vec3& a = vertices[faces[0]];
                const Vec3& b = vertices[faces[1]];
                const Vec3& c = vertices[faces[2]];
#if DEDICATED && !defined(_MSC_VER)
                const Vec3 normal=window_effect_arithmetic::normal(a,b,c);
#else
                const Vec3 ab(b.x - a.x, b.y - a.y, b.z - a.z);
                const Vec3 ac(c.x - a.x, c.y - a.y, c.z - a.z);
                Vec3 normal(ab.y * ac.z - ab.z * ac.y,
                               ab.z * ac.x - ab.x * ac.z,
                               ab.x * ac.y - ab.y * ac.x);
                const float lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
                if (!(std::fabs(lengthSq - 1.0f) < 1.1920929e-7f))
                {
                    if (!(std::fabs(lengthSq) < 1.1920929e-7f))
                    {
                        const float inverse = 1.0f / std::sqrt(lengthSq);
                        normal.x *= inverse; normal.y *= inverse; normal.z *= inverse;
                    }
                    else normal.x = normal.y = normal.z = 0.0f;
                }
#endif
                if (box->m_derivedDataDirty) const_cast<LocalBoundingBox*>(box)->calcRadius();
                Vec3 centre = box->m_centre;
                const Mat4& absolute = getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
                const Vec3 position=window_effect_arithmetic::centre(absolute,centre);
#elif !DEDICATED
                absolute.transformPoint(centre);  
                const Vec3 position = centre;
#else
                const Vec3 position(
                    absolute.m[0] * centre.x + absolute.m[4] * centre.y + absolute.m[8] * centre.z + absolute.m[12],
                    absolute.m[1] * centre.x + absolute.m[5] * centre.y + absolute.m[9] * centre.z + absolute.m[13],
                    absolute.m[2] * centre.x + absolute.m[6] * centre.y + absolute.m[10] * centre.z + absolute.m[14]);
#endif
                const Vec3 up(0, 1, 0);
                 
#if DEDICATED && !defined(_MSC_VER)
                const Mat4 effectTransform=window_effect_arithmetic::effectCopy(
                    GameLogicCollision::getCollisionEffectTransformation(position,up,normal));
#else
                const Mat4 effectTransform = GameLogicCollision::getCollisionEffectTransformation(position, up, normal);
#endif
                IObject* root = getRootParent(this);
                if (root && root->m_template->getClassID() == CID_DestroyableWindowsBundleTemplate)
                {
                    DestroyableWindowsBundleTemplate* parentTemplate = const_cast<DestroyableWindowsBundleTemplate*>(
                        static_cast<const DestroyableWindowsBundleTemplate*>(root->m_template));
                    IObjectTemplate* effectTemplate = parentTemplate->getEffectTemplate(*box);
                    if (effectTemplate)
                    {
                        IObject* effect = effectTemplate->createObject();
                        effect->setAbsoluteTransformation(effectTransform);
                        effect->init();
                        effect->handleMessage(static_cast<TemplateMessage>(0), 0, false);
                    }
                }
            }
        }
        else updateFlags(0x100, 0);
    }
    m_isBroken = broken;
}

bool DestroyableWindow::handleCollision(IObject* other, const Vec3& a, const Vec3& b,
    const Vec3& c, int first, int second, CollisionFaceInfo* firstFace, CollisionFaceInfo* secondFace)
{
    if (m_isBroken) return false;
    IObject* root = getRootParent(this);
    if (root && root->m_template->getClassID() == CID_DestroyableWindowsBundleTemplate && getGeometryPart() != -1)
        static_cast<DestroyableWindowsBundle*>(root)->handleChildCollision(this);
    return SimpleObject::handleCollision(other, a, b, c, first, second, firstFace, secondFace);
}

 
DestroyableWindowTemplate::DestroyableWindowTemplate()
/* RECON: different 33:23050 33:42024 */ {
    m_refCount = 1;
    _dword168 = 0;
    _dword16C = 1;
}
static int stub_11(int*) /* RECON: stub 33:42024 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; } bool DestroyableWindowTemplate::makeScript(io::IStream* stream)
{
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
     
    std::ostringstream out;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
IObject* DestroyableWindowTemplate::createObject() const { return new DestroyableWindow(this); }
} } }
/* RECON: missing 33:14028 dice::hfe::world::DestroyableWindowTemplate::queryInterface */
/* RECON: missing 33:19514 _ZThn8_N4dice3hfe5world25DestroyableWindowTemplate6addRefEv */
/* RECON: missing 33:21068 dice::hfe::world::DestroyableWindowTemplate::release */
/* RECON: missing 33:27676 dice::hfe::world::DestroyableWindowTemplate::getClassID */
/* RECON: missing 33:27701 dice::hfe::world::DestroyableWindowTemplate::addRef */
/* RECON: missing 33:30506 _ZThn8_NK4dice3hfe5world25DestroyableWindowTemplate14queryInterfaceEj */
/* RECON: missing 33:33706 dice::hfe::world::DestroyableWindowTemplate::~DestroyableWindowTemplate */
/* RECON: missing 33:35135 _ZThn48_NK4dice3hfe5world25DestroyableWindowTemplate14queryInterfaceEj */
/* RECON: missing 33:39782 _ZThn8_N4dice3hfe5world25DestroyableWindowTemplate6getRefEv */
/* RECON: missing 33:42448 dice::hfe::world::DestroyableWindowTemplate::queryImplementation */
/* RECON: missing 33:52321 dice::hfe::world::DestroyableWindowTemplate::~DestroyableWindowTemplate */
/* RECON: missing 33:52700 _ZThn48_N4dice3hfe5world25DestroyableWindowTemplate6getRefEv */
/* RECON: missing 33:56291 _ZThn48_N4dice3hfe5world25DestroyableWindowTemplate7releaseEv */
/* RECON: missing 33:59518 dice::hfe::world::DestroyableWindowTemplate::getRef */
/* RECON: missing 33:59781 _ZThn8_N4dice3hfe5world25DestroyableWindowTemplate7releaseEv */
/* RECON: missing 33:65400 _ZThn48_N4dice3hfe5world25DestroyableWindowTemplate6addRefEv */
