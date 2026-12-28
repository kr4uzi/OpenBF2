/* RECON: partial 33:1194 */ #line 1 "Game/Objects/Game/AmbientEffectArea.cpp"
 
#include <iostream>
#include "AmbientEffectArea.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Core/RandomSample.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>
#include "AmbientEffectAreaManager.h"

#include "../../../Core/Ids.h"
#include "../IObject.h"
#include "../../../Math/Vec3.h"
#include "../../../Core/Random.h"
#include "../../../Core/System.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../GameEvents/AmbientEffectAreaEvent.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../IPlayer.h"
#include "../ObjectLayoutAccess.h"
#include "../Fx/EffectBundle.h"
#include "../Fx/EffectBundleTemplate.h"
#include "../../../Core/Debug.h"
#include "../../Main/Game.h"                                             
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"  

#include <cmath>

namespace dice {
namespace hfe {
extern IGameLogic* gameLogic;
namespace world {
extern IBase* heightmapCluster;

 
 
int areaId = 0;

 
AmbientEffectAreaManager* AmbientEffectAreaManager::m_instance = 0;

AmbientEffectAreaManager::AmbientEffectAreaManager()
{
    if (!m_instance)
        m_instance = this;
}

 
 
 
AmbientEffectAreaManager::~AmbientEffectAreaManager()
{
    if (m_instance == this)
        m_instance = 0;
}

 
void AmbientEffectAreaManager::removeAll()
/* RECON: different 33:31634 */ {
    m_areas.clear();
    m_areasById.clear();
    areaId = 0;
}

 
 
void AmbientEffectAreaManager::addAmbientEffectArea(AmbientEffectArea* area)
{
    m_areas.insert(area);
    int id = area->m_id;
    m_areasById[id] = area;
}

 
 
 
 
void AmbientEffectAreaManager::removeAmbientEffectArea(AmbientEffectArea* area)
{
    m_areas.erase(m_areas.find(area));
    typedef std::map<int, AmbientEffectArea*>::iterator AreaIterator;
    std::list<AreaIterator> remove;
    AreaIterator it = AreaIterator();
    for (it = m_areasById.begin(); it != m_areasById.end(); it++)
        if (it->second == area)
            remove.push_back(it);
    for (std::list<AreaIterator>::iterator rit = remove.begin(); rit != remove.end(); rit++)
        m_areasById.erase(*rit);
}

 
 
bool AmbientEffectAreaManager::getAreasWithTriggerId(int triggerId, std::vector<IObject*>& objects)
{
    std::set<AmbientEffectArea*>::iterator it = std::set<AmbientEffectArea*>::iterator();
    for (it = m_areas.begin(); it != m_areas.end(); ++it)
    {
        AmbientEffectArea* area = *it;
        if (area->getTriggerId() == triggerId)
            objects.push_back(static_cast<IObject*>(area->queryInterface(IID_IObject)));
    }
    return objects.begin().base() != objects.end().base();
}

 
AmbientEffectArea* AmbientEffectAreaManager::getAreaFromId(int id)
{
    std::map<int, AmbientEffectArea*>::iterator it = m_areasById.find(id);
    return it == m_areasById.end() ? 0 : it->second;
}

 

 
 
static int stub_7(int*) /* RECON: stub 33:18106 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
AmbientEffectAreaTemplate::AmbientEffectAreaTemplate()
    : m_refCount(1), m_radius(0.0f), m_triggerId(-1), m_playAtEventPosition(false),
      m_numNetworkedEffects(0), m_projectOnHeightmap(true), m_attachToEventObject(true)
{
}

 
 
AmbientEffectAreaTemplate::~AmbientEffectAreaTemplate() {}

unsigned int AmbientEffectAreaTemplate::getClassID() const { return CID_AmbientEffectAreaTemplate; }

 
IObject* AmbientEffectAreaTemplate::createObject() const
{
    return new AmbientEffectArea(this);
}

 
void* AmbientEffectAreaTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_AmbientEffectAreaTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

 
 
void AmbientEffectAreaTemplate::addRef()  { ++m_refCount; }
int  AmbientEffectAreaTemplate::getRef()  { return m_refCount; }
int  AmbientEffectAreaTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}
void* AmbientEffectAreaTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<AmbientEffectAreaTemplate*>(this);
    if (iid == IID_IObjectTemplate) return const_cast<AmbientEffectAreaTemplate*>(this);
    if (iid == IID_ISimpleObjectTemplate)
        return static_cast<ISimpleObjectTemplate*>(const_cast<AmbientEffectAreaTemplate*>(this));
    if (iid == IID_IBundleTemplate)
        return static_cast<IBundleTemplate*>(const_cast<AmbientEffectAreaTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AmbientEffectAreaTemplate*>(this));
    return 0;
}

 

 
namespace {
 
 
 
unsigned int ambientRandom(int& seed)
/* RECON: unverified */ {
    Random random;
    random.m_seed = static_cast<unsigned int>(seed);
    const unsigned int raw = random.getRaw();
    seed = static_cast<int>(random.m_seed);
    return ((raw >> 7) | 1u) + 1u;
}

 
 
 
double ambientUnitRandom()
/* RECON: unverified */ {
    return static_cast<double>((static_cast<int>(Rand.getRaw() | 0x80u) >> 7) + 1)
        * (1.0 / 16777216.0);
}
#if DEDICATED
float ambientLifetimeSample(const RandomDistribution& distribution)
#else
double ambientLifetimeSample(const RandomDistribution& distribution)
#endif
/* RECON: unverified */ {
#if !DEDICATED || defined(_MSC_VER)
     
     
    const double sign = distribution.relative && ambientUnitRandom() <= 0.5 ? -1.0 : 1.0;
#endif
#if !DEDICATED
    double value;
#else
    float value;
#endif
    switch (distribution.distribution)
    {
    case CRD_NONE: value = distribution.value; break;
    case CRD_UNIFORM:
#if DEDICATED
         
        value = (((((((distribution.variation))-((distribution.value))))*((ambientUnitRandom()))))+((distribution.value)));
#else
        value = distribution.value + (double(distribution.variation) - distribution.value) * ambientUnitRandom();
#endif
        break;
    case CRD_EXPONENTIAL:
#if DEDICATED && !defined(_MSC_VER)
         
        value = (((((float)(log(ambientUnitRandom())))))*((-distribution.value)));
#else
         
        value = -double(distribution.value) * std::log(ambientUnitRandom());
#endif
        break;
    case CRD_NORMAL:
         
        value = normalSample(Rand, distribution.value, distribution.variation);
        break;
    default: value = 0; break;
    }
#if !DEDICATED || defined(_MSC_VER)
    return value * sign;
#else
    if (distribution.relative)
    {
        value = (((float)(value)));
        if (ambientUnitRandom() <= 0.5) value = -value;
    }
    return value;
#endif
}
}

 
 
 
AmbientEffectArea::AmbientEffectArea(const AmbientEffectAreaTemplate* objectTemplate)
    : Bundle(objectTemplate), m_refCount(1), m_template(objectTemplate)
/* RECON: different 33:21692 33:67868 */ {
    m_lastRandom = 0x759DC150;
    m_effectContainer = 0;
    m_effectTemplate = 0;
    m_id = areaId++;                 

     
     
    if (isDedicated())
        return;
    static const char* const file = "Game/Objects/Game/AmbientEffectArea.cpp";
    const std::string areaName = m_template->getName();
    if (m_template->m_linkedEffectContainer.empty())                           
    {
        Debug(DebugTypeError, file, 180, "") << "AmbientEffectArea has no linked effect."
            << " Area:" << areaName;
        return;
    }
    m_effectTemplate = objectTemplateManager->getTemplate(m_template->m_linkedEffectContainer);   
    if (!m_effectTemplate)
    {
        Debug(DebugTypeError, file, 173, "") << "Could not instantiate linked effect template."
            << " Area:" << areaName
            << " Linked template name: " << m_template->m_linkedEffectContainer;
        return;
    }
    if (m_effectTemplate->getClassID() != CID_BundleTemplate)                 
    {
        if (m_effectTemplate->getClassID() == CID_EffectBundleTemplate)       
        {
            ambientLifetimeSample(
                static_cast<const EffectBundleTemplate*>(m_effectTemplate)->m_dist2E0);   
            return;
        }
        Debug(DebugTypeError, file, 167, "")
            << "AmbientEffectArea linkedEffectContainer must be of type BundleTemplate or "
               "EffectBundleTemplate."
            << " Area:" << areaName;
        return;
    }
    IObject* const container = m_effectTemplate->createObject();               
    if (!container)
    {
         
         
        Debug(DebugTypeError2, file, 155, "") << "Failed to create effectcontainer of non-effectbundle type."
            << " Area: " << object_detail::LayoutAccess::objectTemplate(this)->getName();
        return;
    }
    container->init();                                                         
    m_effectContainer = container;
    addChild(container);
    for (IObject* child = container->getChild(); child; child = child->getSibling())    
    {
        const IObjectTemplate* const childTemplate = object_detail::LayoutAccess::objectTemplate(child);
        if (childTemplate->getClassID() == CID_EffectBundleTemplate)
            ambientLifetimeSample(static_cast<const EffectBundleTemplate*>(childTemplate)->m_dist2E0);
    }
}

 
 
 
 
 
static int stub_20(int*) /* RECON: stub 33:67868 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }  
AmbientEffectArea::~AmbientEffectArea()
{
    for (std::list<WeakPtr<IObject> >::iterator it = m_effects.begin(); it != m_effects.end(); ++it)
    {
        IObject* effect = it->get();
        if (effect)
            effect->destroy(true);
    }
    m_effects.clear();
    AmbientEffectAreaManager* manager = AmbientEffectAreaManager::m_instance;
    if (manager)
        manager->removeAmbientEffectArea(this);
}

 
void AmbientEffectArea::init()
{
    Bundle::init();
    AmbientEffectAreaManager* manager = AmbientEffectAreaManager::m_instance;
    if (manager)
        manager->addAmbientEffectArea(this);
}
void AmbientEffectArea::handleAmbientMessage(TemplateMessage message, IPlayer* player, const Vec3& position)
{
    if (message == 0)
        trigger(player, position);                    
}
void AmbientEffectArea::destroy(bool force) { SimpleObject::destroy(force); }

 
int   AmbientEffectArea::getTriggerId() const { return m_template->getTriggerId(); }

 
 
bool  AmbientEffectArea::isNetworked() const  { return m_template->getNumNetworkedEffects() > 0; }

 
float AmbientEffectArea::getRadius() const    { return m_template->getRadius(); }

 
void AmbientEffectArea::addRef()  { ++m_refCount; }

 
int  AmbientEffectArea::getRef()  { return m_refCount; }
int  AmbientEffectArea::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}
void* AmbientEffectArea::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<AmbientEffectArea*>(this);
    if (iid == IID_IObject) return const_cast<AmbientEffectArea*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AmbientEffectArea*>(this));    
    return 0;
}

 
 
void AmbientEffectArea::trigger(IPlayer* player, const Vec3& position)
/* RECON: different 33:42937 */ {
    if (m_template->m_numNetworkedEffects > 0 && !gameLogic->isServer())
        return;

    int effectIndex = 0;
    if (m_effectTemplate && m_effectTemplate->getClassID() == CID_EffectBundleTemplate)
    {
         
    }
    else if (m_effectContainer && m_effectTemplate->getClassID() == CID_BundleTemplate)
    {
         
        std::vector<IObject*> children;
        world::getChilds(m_effectContainer, children, 0, 0);
        m_lastRandom = static_cast<int>(((WorldPref::getTickCount() & 0x3FFu) + 92993u) & 0x7FFFFFFFu);
        float upper;
        if (isDedicated())
        {
             
             
            upper = static_cast<float>(m_template->m_numNetworkedEffects);
        }
        else
        {
             
            const std::size_t count = children.size();
            if (count == 1)
                return;
            upper = static_cast<float>(count);
        }
         
        const double chosen = 1.0 + (double(upper) - 1.0) * ambientRandom(m_lastRandom) * (1.0 / 16777216.0);
#if defined(_WIN32)
        effectIndex = static_cast<int>(chosen);
#else
         
        effectIndex = static_cast<int>(static_cast<float>(chosen));
#endif
    }
    else if (!isDedicated())
    {
         
         
        const std::string containerName = m_effectContainer
            ? object_detail::LayoutAccess::objectTemplate(m_effectContainer)->getName() : std::string();
        const std::string templateName = m_effectTemplate ? m_effectTemplate->getName() : std::string();
        Debug diagnostic(DebugTypeError2, "Game/Objects/Game/AmbientEffectArea.cpp", 288, "");
        const Vec3& areaPosition = getAbsolutePosition();
        const std::string& areaName = m_template->getName();
        diagnostic << "Error in AmbientEffectArea." << " Area:" << areaName << " Position:"
            << areaPosition << " Template:" << templateName << " Container:" << containerName
            << " TriggerId:" << m_template->m_triggerId;
        return;
    }

    IObject* eventObject = 0;
    Vec3 relative(0.0f, 0.0f, 0.0f);
    if (player && m_template->m_playAtEventPosition)
    {
        IObject* vehicle = player->getVehicle();
        if (vehicle)
        {
             
#if defined(_WIN32)
            const Vec3& areaPosition = getAbsolutePosition();
            const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
#else
            const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
            const Vec3& areaPosition = getAbsolutePosition();
#endif
            relative = Vec3(vehiclePosition.x - areaPosition.x,
                vehiclePosition.y - areaPosition.y, vehiclePosition.z - areaPosition.z);
        }
        if (m_template->m_attachToEventObject)
        {
            eventObject = vehicle;
            relative = Vec3(0.0f, 0.0f, 0.0f);
        }
    }
    else if (m_template->m_playAtEventPosition)
    {
        const Vec3& areaPosition = getAbsolutePosition();
        relative = Vec3(position.x - areaPosition.x,
            position.y - areaPosition.y, position.z - areaPosition.z);
    }
    else
    {
        const float x = static_cast<float>(ambientRandom(m_lastRandom) * (1.0 / 8388608.0) - 1.0);
        const float clamped = x < -1.0f ? -1.0f : (x > 1.0f ? 1.0f : x);
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        const float chord = sinf(acosf(clamped));  
        const float draw = static_cast<float>(ambientRandom(m_lastRandom));
        const float z = (((((((draw))*((1.0f / 16777216.0f))))*(((chord)-(-chord)))))+(-chord));
        relative.x = ((float)((((x))*((m_template->m_radius)))));
        relative.z = ((float)(((z)*((m_template->m_radius)))));
#else
#if defined(_WIN32)
         
        const float chord = static_cast<float>(std::sin(std::acos(double(clamped))));
#else
        const float chord = std::sin(std::acos(clamped));
#endif
        const double z = double(ambientRandom(m_lastRandom)) * (double(chord) - double(-chord))
            * (1.0 / 16777216.0) - chord;
        relative.x = x * m_template->m_radius;
        relative.z = static_cast<float>(z * m_template->m_radius);
#endif
    }

    if (m_template->m_projectOnHeightmap)
    {
         
         
#if defined(_WIN32)
        const Vec3& zPosition = getAbsolutePosition();
        const Vec3& xPosition = getAbsolutePosition();
        const float z = relative.z + zPosition.z;
        const float x = relative.x + xPosition.x;
#else
        const float z = getAbsolutePosition().z + relative.z;
        const float x = getAbsolutePosition().x + relative.x;
#endif
#if DEDICATED && !defined(_MSC_VER)
        const float height = ((float)(static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(x, z)));  
#else
        const float height = static_cast<float>(static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(x, z));
#endif
        relative.y = height - getAbsolutePosition().y;
    }

    if (isNetworked() && gameLogic->isServer())
    {
        unsigned short objectNetId = 0;
        if (eventObject)
        {
            io::INetworkable* networkable = eventObject->getNetworkable();
            if (networkable)
                objectNetId = networkable->m_networkableId;
        }
        game->sendGameEventToAllConnected(new AmbientEffectAreaEvent(this, effectIndex, relative, objectNetId));
    }
     
    if (!isDedicated())
        playEffect(relative, effectIndex, eventObject);
}
 
 
 
 
void AmbientEffectArea::playEffect(Vec3& position, int effectIndex, IObject* eventObject)
/* RECON: different 33:12010 */ {
    const IObjectTemplate* selected;
    if (m_effectTemplate && m_effectTemplate->getClassID() == CID_EffectBundleTemplate)
        selected = m_effectTemplate;
    else if (m_effectContainer && m_effectTemplate->getClassID() == CID_BundleTemplate)
    {
        std::vector<IObject*> children;
        world::getChilds(m_effectContainer, children, 0, 0);
        selected = object_detail::LayoutAccess::objectTemplate(children[effectIndex]);
    }
    else
    {
         
        const std::string containerName = m_effectContainer
            ? object_detail::LayoutAccess::objectTemplate(m_effectContainer)->getName() : std::string();
        const std::string templateName = m_effectTemplate ? m_effectTemplate->getName() : std::string();
#if !defined(_WIN32)
        const std::string& areaName = m_template->getName();
#endif
        Debug diagnostic(DebugTypeError2, "Game/Objects/Game/AmbientEffectArea.cpp", 380, "");
#if defined(_WIN32)
        const Vec3& areaPosition = getAbsolutePosition();
        const std::string& areaName = m_template->getName();
#endif
        diagnostic << "Error in AmbientEffectArea." << " Area:" << areaName << " Position:";
#if !defined(_WIN32)
        const Vec3& areaPosition = getAbsolutePosition();
#endif
        diagnostic << areaPosition << " Template:" << templateName << " Container:" << containerName
            << " TriggerId:" << m_template->m_triggerId;
        return;
    }
    if (!eventObject) eventObject = this;
    EffectBundle* effect = static_cast<EffectBundle*>(selected->createObject());
    if (!effect) return;
    for (std::list<WeakPtr<IObject> >::iterator i = m_effects.begin(); i != m_effects.end(); )
    {
        if (!i->get()) i = m_effects.erase(i);
        else ++i;
    }
    if (m_effects.size() > 10) return;
    m_effects.push_back(effect->getWeakPtr());
    effect->overRideTimeToLive(true);
    effect->init();
    const EffectBundleTemplate* t = static_cast<const EffectBundleTemplate*>(
        object_detail::LayoutAccess::objectTemplate(effect));
    const __typeof__(ambientLifetimeSample(t->m_dist2E0)) lifetime = ambientLifetimeSample(t->m_dist2E0);
    if (lifetime == -1.0 || lifetime == 30.0)
        effect->destroy(true);
    else
    {
        eventObject->addChild(effect);
        effect->setRelativePosition(position);
        effect->handleMessage(static_cast<TemplateMessage>(0), 0, false);
    }
}

static int stub_33(int*) /* RECON: stub 33:22060 */ { int a[40]; a[0] = 0; stub_33(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_33(a); } return x+y+z; }  
bool AmbientEffectAreaTemplate::makeScript(io::IStream* stream)
{
    if (!BundleTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    if (m_radius != 0.0f) out << "ObjectTemplate.radius " << m_radius << std::endl;
    out << "ObjectTemplate.triggerId " << m_triggerId << std::endl;
    if (m_playAtEventPosition) out << "ObjectTemplate.playAtEventPosition " << m_playAtEventPosition << std::endl;
    if (m_numNetworkedEffects > 0) out << "ObjectTemplate.numNetworkedEffects " << m_numNetworkedEffects << std::endl;
    if (!m_projectOnHeightmap) out << "ObjectTemplate.projectOnHeightmap " << m_projectOnHeightmap << std::endl;
    if (!m_linkedEffectContainer.empty()) out << "ObjectTemplate.linkedEffectContainer " << m_linkedEffectContainer << std::endl;
    const std::string text = out.str();
    const bool ok = stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
    return ok;
}

}  
}  
}  
/* RECON: missing 33:15837 dice::hfe::world::SimpleObject::getMaterial */
/* RECON: missing 33:17263 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate19setHasMobilePhysicsEb */
/* RECON: missing 33:19859 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate25getRelativePositionOffsetEv */
/* RECON: missing 33:21934 dice::hfe::world::SimpleObjectTemplate::setMaterial */
/* RECON: missing 33:25780 dice::hfe::world::SimpleObjectTemplate::getMaterial */
/* RECON: missing 33:26996 _ZThn48_NK4dice3hfe5world20SimpleObjectTemplate19getHasMobilePhysicsEv */
/* RECON: missing 33:27212 dice::hfe::world::SimpleObjectTemplate::getHasMobilePhysics */
/* RECON: missing 33:27816 dice::hfe::world::SimpleObjectTemplate::getGeometry */
/* RECON: missing 33:29798 dice::hfe::world::SimpleObjectTemplate::setGeometryPart */
/* RECON: missing 33:30110 _ZThn356_NK4dice3hfe5world14BundleTemplate17getTransformationEi */
/* RECON: missing 33:35786 dice::hfe::world::SimpleObjectTemplate::getRelativePositionOffset */
/* RECON: missing 33:37782 _ZThn48_NK4dice3hfe5world20SimpleObjectTemplate16getCollisionMeshEv */
/* RECON: missing 33:40076 dice::hfe::world::BundleTemplate::getNoTemplates */
/* RECON: missing 33:40505 dice::hfe::world::SimpleObjectTemplate::setRelativePositionOffset */
/* RECON: missing 33:42168 dice::hfe::world::SimpleObjectTemplate::getMaterialVector */
/* RECON: missing 33:43447 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate11setGeometryERKSs */
/* RECON: missing 33:44296 dice::hfe::world::SimpleObjectTemplate::setGeometry */
/* RECON: missing 33:48894 dice::hfe::world::SimpleObjectTemplate::setCollisionPart */
/* RECON: missing 33:49038 dice::hfe::world::SimpleObject::getDecalObject */
/* RECON: missing 33:56260 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate17getMaterialVectorEv */
/* RECON: missing 33:57573 dice::hfe::Random::getRaw */
/* RECON: missing 33:57837 dice::hfe::Random::getNormal */
/* RECON: missing 33:59857 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate11getGeometryEv */
/* RECON: missing 33:60173 dice::hfe::world::SimpleObjectTemplate::getCollisionMesh */
/* RECON: missing 33:61828 _ZThn356_NK4dice3hfe5world14BundleTemplate14getNoTemplatesEv */
/* RECON: missing 33:62274 dice::hfe::world::SimpleObjectTemplate::setHasMobilePhysics */
/* RECON: missing 33:64884 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate25setRelativePositionOffsetERKNS0_4Vec3E */
/* RECON: missing 33:67148 dice::hfe::world::BundleTemplate::getTransformation */
