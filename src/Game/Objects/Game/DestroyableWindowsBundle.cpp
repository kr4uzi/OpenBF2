/* RECON: partial 33:1253 */ #line 1 "Game/Objects/Game/DestroyableWindowsBundle.cpp"
 
#include <iostream>
#include "DestroyableWindowsBundle.h"
#include "WindowEffectArithmetic.h"
#include "../../../Core/ConsoleVectorCopy.h"
#include "../GeometryPartAccess.h"    
#include "../TemplateLeaves.h"
#include "../../IGame.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/Stream/IStream.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectUtil.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#if !DEDICATED
#include "../../../Geom/GeometryTemplateManager.h"
#include "../../../Geom/IGeometryTemplate.h"
#endif

#include <cmath>
#include <sstream>

namespace dice { namespace hfe {
#if !DEDICATED
extern IBase* g_geometryTemplateManager;
#endif
float DWB_DEFAULT_EFFECT_SIZES[3] = { 0.2f, 1.0f, 1.8f };
namespace world {
#if !DEDICATED
 
void DestroyableWindowsBundleTemplate::setWindowSizeVector(Vec3 value)
/* RECON: unverified */ {
    windowSizeVector = value;
}
 
Vec3 DestroyableWindowsBundleTemplate::getWindowSizeVector() const
/* RECON: unverified */ {
    return loadConsoleVector(windowSizeVector);
}
#endif
namespace {
 
 
 
 
 
#if defined(_MSC_VER)
#define BF2_WINDOWS_CALL __thiscall
const unsigned int partSlot = 0x4C, getSecondarySlot = 0xCC, setSecondarySlot = 0xC8;
template<class F> F geometrySlot(void* geometry, unsigned int offset)
/* RECON: unverified */ {
    return reinterpret_cast<F>((*static_cast<void***>(geometry))[offset / 4]);
}
void* secondaryGeometry(void* geometry)
/* RECON: unverified */ {
    typedef void* (BF2_WINDOWS_CALL* F)(void*);
    return geometrySlot<F>(geometry, getSecondarySlot)(geometry);
}
void setSecondaryGeometry(void* geometry, void* secondary)
/* RECON: unverified */ {
    typedef void (BF2_WINDOWS_CALL* F)(void*, void*);
    geometrySlot<F>(geometry, setSecondarySlot)(geometry, secondary);
}
void setPartTransformation(void* geometry, const Mat4& matrix, int part)
/* RECON: unverified */ {
    typedef void (BF2_WINDOWS_CALL* F)(void*, const Mat4&, int);
    geometrySlot<F>(geometry, partSlot)(geometry, matrix, part);
}
#undef BF2_WINDOWS_CALL
#else
 
void* secondaryGeometry(void* geometry) /* RECON: unverified */ { return geometry_part::getNextGeometry(geometry); }
void setSecondaryGeometry(void* geometry, void* secondary) /* RECON: unverified */ { geometry_part::setNextGeometry(geometry, secondary); }
void setPartTransformation(void* geometry, const Mat4& matrix, int part)
/* RECON: unverified */ { geometry_part::setTransform(geometry, &matrix, part); }
#endif
}

 
DestroyableWindowsBundle::DestroyableWindowsBundle(const DestroyableWindowsBundleTemplate* objectTemplate)
    : Bundle(objectTemplate), m_refCount(1), m_states(~0u), m_previousStates(0)
/* RECON: different 33:23861 33:64323 */ {
#if !DEDICATED
     
     
    if (m_geometry && !objectTemplate->m_geometry.empty() && g_geometryTemplateManager)
    {
        geom::IGeometryTemplate* geometryTemplate =
            static_cast<geom::IGeometryTemplateManager*>(g_geometryTemplateManager)->getTemplate(
                objectTemplate->m_geometry);
        if (geometryTemplate)
        {
            void* instance = geometryTemplate->createInstance();
            if (instance)
            {
                geometry_part::getSubgeomCount(instance);  
                geometry_part::setNextGeometry(m_geometry, instance);
                geometry_part::setOwnerObject(instance, this);
                geometry_part::setSubgeom(instance, 2);
            }
        }
    }
#endif
}
DestroyableWindowsBundle::~DestroyableWindowsBundle()
/* RECON: different 33:31648 33:51684 33:55622 */ {
    if (m_geometry && secondaryGeometry(m_geometry))
    {
        static_cast<IBase*>(secondaryGeometry(m_geometry))->release();
        setSecondaryGeometry(m_geometry, 0);
    }
}
void DestroyableWindowsBundle::addRef() { ++m_refCount; }
int DestroyableWindowsBundle::getRef() { return m_refCount; }
int DestroyableWindowsBundle::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
void* DestroyableWindowsBundle::queryInterface(unsigned int iid) const
/* RECON: different 33:27332 */ {
    DestroyableWindowsBundle* self = const_cast<DestroyableWindowsBundle*>(this);
    void* result = static_cast<IObject*>(self);
    if (iid == IID_IBase || iid == IID_IObject) return result;
    result = iid == io::IID_IConsoleSaveable ? static_cast<io::IConsoleSaveable*>(self) : 0;
    return result;
}
void DestroyableWindowsBundle::init()
{
    Bundle::init();
    updateStates(~0u);
}
void DestroyableWindowsBundle::handleMessage(TemplateMessage message, IPlayer* player, bool network)
{
    if (message == static_cast<TemplateMessage>(29)) updateStates(~0u);
    Bundle::handleMessage(message, player, network);
}
 
bool DestroyableWindowsBundle::handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
    int, int, CollisionFaceInfo*, CollisionFaceInfo*) { return false; }

void DestroyableWindowsBundle::updateStates(unsigned int states)
/* RECON: different 33:44047 */ {
    if (m_previousStates != states)
    {
         
        if (states == ~0u && game && game->queryInterface(IID_IGameServer))
        {
            const float delay = static_cast<const DestroyableWindowsBundleTemplate*>(m_template)->respawnDelay;
            if (delay > 0.0f) objectManager->postMessage(this, static_cast<TemplateMessage>(29), delay);
        }
        m_states = states;
        void* geometry = m_geometry;
        for (IObject* child = getChild(); child; child = child->m_sibling)
        {
            if (child->m_template->getClassID() != CID_DestroyableWindowTemplate) continue;
            const int part = child->getGeometryPart();
            if (part == -1) continue;
             
            const bool intact = (m_states & (1u << (static_cast<unsigned int>(part) & 31))) != 0;
            static_cast<DestroyableWindow*>(child)->setIsBroken(!intact);
            if (geometry)
            {
                setPartTransformation(geometry, intact ? getAbsoluteTransformation() : Mat4::getZero(), part);
                if (secondaryGeometry(geometry))
                {
                     
#if defined(_MSC_VER)
                    void* secondary = secondaryGeometry(geometry);
                    const Mat4& transform = intact ? Mat4::getZero() : getAbsoluteTransformation();
#else
                    const Mat4& transform = intact ? Mat4::getZero() : getAbsoluteTransformation();
                    void* secondary = secondaryGeometry(geometry);
#endif
                    setPartTransformation(secondary, transform, part);
                }
            }
        }
    }
    m_previousStates = m_states;
}
void DestroyableWindowsBundle::initNetworkableComp()
/* RECON: different 33:63657 */ {
    if (m_template && m_template->getNetworkableInfo().compare("") == 0)
        setNetworkableComp(this, CID_DestroyableWindowsBundleNetworkable);
}
unsigned int DestroyableWindowsBundle::getNumStates() const
{
    return static_cast<const DestroyableWindowsBundleTemplate*>(m_template)->numWindows;
}
void DestroyableWindowsBundle::handleChildCollision(DestroyableWindow* child)
{
    const int part = child->getGeometryPart();
    if (part != -1) m_states &= ~(1u << part);
    updateStates(m_states);
}

 
IObject* DestroyableWindowsBundleTemplate::createObject() const { return new DestroyableWindowsBundle(this); }
IObjectTemplate* DestroyableWindowsBundleTemplate::getEffectTemplate(const LocalBoundingBox& box)
/* RECON: different 33:35955 */ {
    LocalBoundingBox& bounds = const_cast<LocalBoundingBox&>(box);
#if DEDICATED && !defined(_MSC_VER)
     
     
    const float x=((float)((bounds.getSize().x)));
    const float z=bounds.getSize().z;
    const float width=(((z))>((x)))?z:x;
    const float height=(bounds.getSize().y);
#else
    const float x = bounds.getSize().x;
    const float z = bounds.getSize().z;
    const float width = z > x ? z : x;
    const float height = bounds.getSize().y;
#endif
#if DEDICATED && !defined(_MSC_VER)
    const int index=window_effect_arithmetic::effectIndex(width,height,windowSizeVector);
    const int widthIndex=index/3,heightIndex=index%3;
#else
    const float sizes[] = {windowSizeVector.x, windowSizeVector.y, windowSizeVector.z};
    int widthIndex = 0, heightIndex = 0;
    for (int i = 2; i >= 0; --i) if (width > sizes[i]) { widthIndex = i; break; }
    for (int i = 2; i >= 0; --i) if (height > sizes[i]) { heightIndex = i; break; }
#endif
    IObjectTemplate*& effect = m_effectTemplates[widthIndex * 3 + heightIndex];
    if (!effect)
        effect = objectTemplateManager->getTemplate(effectTemplateBaseName + formatString("%dX%d", widthIndex, heightIndex));
    return effect;
}
namespace {
inline bool equals(const Vec3& value, const float* sizes)
/* RECON: unverified */ {
    return std::fabs(sizes[0] - value.x) <= 1.1920929e-7f &&
           std::fabs(sizes[1] - value.y) <= 1.1920929e-7f &&
           std::fabs(sizes[2] - value.z) <= 1.1920929e-7f;
}
inline bool differs(const Vec3& value, const float* sizes) /* RECON: unverified */ { return !equals(value, sizes); }
}
bool DestroyableWindowsBundleTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:59144 */ {
    if (!BundleTemplate::makeScript(stream)) return false;
    std::ostringstream out;
#if !DEDICATED
     
    if (m_geometry.empty() && g_geometryTemplateManager)
    {
        geom::IGeometryTemplate* geometryTemplate =
            static_cast<geom::IGeometryTemplateManager*>(g_geometryTemplateManager)->getTemplate(m_geometry);
        if (geometryTemplate)
        {
            void* geometry = geometryTemplate->createInstance();
            if (geometry)
                numWindows = geometry_part::count(geometry);
             
        }
    }
#endif
    out << "ObjectTemplate.respawnDelay " << respawnDelay << std::endl;
    out << "ObjectTemplate.clientHitDetection " << clientHitDetection << std::endl;
    out << "ObjectTemplate.setNumWindows " << numWindows << std::endl;
    if (!equalsIgnoreCase(effectTemplateBaseName, "e_destroyableWindow_"))
        out << "ObjectTemplate.effectTemplateBaseName " << effectTemplateBaseName << std::endl;
    if (differs(windowSizeVector, DWB_DEFAULT_EFFECT_SIZES))
    {
        std::ostream& line = out << "ObjectTemplate.setWindowSizeVector ";
        line << windowSizeVector.x << '/';
        line << windowSizeVector.y << '/';
        line << windowSizeVector.z << std::endl;
    }
    std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
} } }
/* RECON: missing 33:15508 _ZThn48_N4dice3hfe5world32DestroyableWindowsBundleTemplate6getRefEv */
/* RECON: missing 33:16127 dice::hfe::world::DestroyableWindowsBundleTemplate::release */
/* RECON: missing 33:16879 dice::hfe::world::DestroyableWindowsBundleTemplate::queryInterface */
/* RECON: missing 33:19052 _ZThn8_N4dice3hfe5world32DestroyableWindowsBundleTemplate7releaseEv */
/* RECON: missing 33:21905 _ZThn8_NK4dice3hfe5world32DestroyableWindowsBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:25293 _ZThn8_N4dice3hfe5world32DestroyableWindowsBundleTemplate6addRefEv */
/* RECON: missing 33:31156 dice::hfe::world::DestroyableWindowsBundleTemplate::~DestroyableWindowsBundleTemplate */
/* RECON: missing 33:36534 _ZThn8_N4dice3hfe5world32DestroyableWindowsBundleTemplate6getRefEv */
/* RECON: missing 33:36586 dice::hfe::world::DestroyableWindowsBundleTemplate::getClassID */
/* RECON: missing 33:39928 _ZThn356_N4dice3hfe5world32DestroyableWindowsBundleTemplate6getRefEv */
/* RECON: missing 33:45043 _ZThn48_N4dice3hfe5world32DestroyableWindowsBundleTemplate6addRefEv */
/* RECON: missing 33:46790 _ZThn356_NK4dice3hfe5world32DestroyableWindowsBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:48633 dice::hfe::world::DestroyableWindowsBundleTemplate::addRef */
/* RECON: missing 33:52022 _ZThn356_N4dice3hfe5world32DestroyableWindowsBundleTemplate7releaseEv */
/* RECON: missing 33:52319 _ZThn48_NK4dice3hfe5world32DestroyableWindowsBundleTemplate14queryInterfaceEj */
/* RECON: missing 33:54851 dice::hfe::world::DestroyableWindowsBundleTemplate::getRef */
/* RECON: missing 33:57607 dice::hfe::world::DestroyableWindowsBundleTemplate::queryImplementation */
/* RECON: missing 33:59495 _ZThn48_N4dice3hfe5world32DestroyableWindowsBundleTemplate7releaseEv */
/* RECON: missing 33:63811 _ZThn356_N4dice3hfe5world32DestroyableWindowsBundleTemplate6addRefEv */
/* RECON: missing 33:65998 dice::hfe::world::DestroyableWindowsBundleTemplate::~DestroyableWindowsBundleTemplate */
