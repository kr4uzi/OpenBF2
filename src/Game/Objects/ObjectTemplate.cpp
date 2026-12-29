/* RECON: partial 33:3064 */ #line 1 "Game/Objects/ObjectTemplate.cpp"
 
 
 
 
 
 
 
#include <iostream>
#include "ObjectTemplate.h"
#include "ObjectLayoutAccess.h"
 
 
 
#include "../../Core/Ids.h"
#include "IObjectTemplateComponent.h"
#include "../../Core/StringUtil.h"    
#include "../../Physics/PhysicsNodeManager.h"
#include "../../Physics/ResponsePhysicsManager.h"
#include "../../Core/ClassManager.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Stream/IStream.h"
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"

#include <cstring>
#include <sstream>

namespace dice {
namespace hfe {
namespace Vars {
int getInt(const char* name, int defaultValue);
}
}
}

namespace {
int g_listPhysicsNodes = dice::hfe::Vars::getInt("phy-list-physics-nodes", 0);
int g_listResponsePhysics = dice::hfe::Vars::getInt("phy-list-response-physics", 0);
}

namespace dice {
namespace hfe {

extern ClassManager* classManager;       

namespace world {

extern const unsigned int CID_ObjectTemplate;

 
extern PhysicsNodeManager*     physicsNodeManager;           
                                                             
extern ResponsePhysicsManager* responsePhysicsManager;       
                                                             

extern const unsigned int IID_IPhysicsNode;
extern const unsigned int IID_IResponsePhysics;

namespace {
struct FrameScratch
{
    unsigned char bytes[336];
    FrameScratch() /* RECON: unverified */ {}
};
}

 
void* ObjectTemplate::queryImplementation(unsigned int classId)
{
    return (classId == CID_ObjectTemplate) ? this : 0;
}

ObjectTemplate::ObjectTemplate()
    : m_templateId(0)
    , m_flags(0)
    , m_cullRadiusScale(1.0f)
    , m_specialMaterials(0)
{
     
     
}

 
 
 
ObjectTemplate::~ObjectTemplate()
{
}

 
bool ObjectTemplate::writeBinary(io::IStream* stream) const
/* RECON: different 33:66902 */ {
    const std::string& info = getNetworkableInfo();      
    unsigned int length = (unsigned int)info.size();     

    stream->write(&length, 4);                           
    stream->write(info.data(), length);

    unsigned int flags = getFlags();                     
    stream->write(&flags, 4);
    return true;
}

 
 
bool ObjectTemplate::readBinary(io::IStream* stream)
{
    FrameScratch scratch;
    io::read(stream, m_networkableInfo);
    stream->read(&m_flags, 4);                           
    return true;
}

 
 
unsigned int ObjectTemplate::updateFlags(unsigned int set, unsigned int clear)
/* RECON: different 33:19908 */ {
    m_flags = ~clear & (set | m_flags);
    return m_flags;
}

 
void ObjectTemplate::setComponent(unsigned int classId, IBase* component)
/* RECON: different 33:44003 */ {
    {
        FrameScratch scratch;
    }
    if (!component)
    {
        m_componentMap.erase(classId);
        return;
    }

    IObjectTemplateComponent* comp = static_cast<IObjectTemplateComponent*>(
        component->queryInterface(IID_IObjectTemplateComponent));

    comp->setTemplate(this);                             

    m_componentMap[classId].replaceQueriedInterface(comp, component);
                                                         
}

 
IObjectTemplateComponent* ObjectTemplate::queryComponent(unsigned int classId)
{
    ComponentMap::iterator it = m_componentMap.find(classId);
    return (it == m_componentMap.end()) ? 0 : it->second.get();
}

 
IObjectTemplateComponent* ObjectTemplate::getComponentFromClassID(unsigned int classId) const
{
    ComponentMap::const_iterator it;
    for (it = m_componentMap.begin(); it != m_componentMap.end(); ++it)
    {
        IObjectTemplateComponent* comp = static_cast<IObjectTemplateComponent*>(
            it->second->queryInterface(IID_IObjectTemplateComponent));    
        if (comp && comp->getClassID() == classId)                        
            return comp;
    }
    return 0;
}

 
 
void ObjectTemplate::objectCreated(IObject* obj)
/* RECON: different 33:60561 */ {
    for (ComponentMap::iterator it = m_componentMap.begin(); it != m_componentMap.end(); ++it)
    {
        IObjectTemplateComponent* c = static_cast<IObjectTemplateComponent*>(
            it->second->queryInterface(IID_IObjectTemplateComponent));
        if (!c)
            continue;

        c->objectCreated(obj);                           

        IObjectComponent* inst = c->createComponent();   
        if (inst)
        {
            obj->setComponent(inst->getInterfaceID(), inst);
            inst->release();                             
        }
    }
}

 
void ObjectTemplate::objectDestroyed(IObject* obj)
/* RECON: different 33:22447 */ {
    for (ComponentMap::iterator it = m_componentMap.begin(); it != m_componentMap.end(); ++it)
    {
        IBase* held = it->second.get();

        IObjectTemplateComponent* c = static_cast<IObjectTemplateComponent*>(
            held->queryInterface(IID_IObjectTemplateComponent));
        if (!c)
            continue;

        c->objectDestroyed(obj);                         

        IObjectComponent* oc = static_cast<IObjectComponent*>(
            held->queryInterface(IID_IObjectComponent));
        if (oc)
            obj->setComponent(oc->getInterfaceID(), 0);  
    }
}

 
 
 

void ObjectTemplate::removePhysicsNodeComponent(IObject* obj) const
{
    FrameScratch scratch;
    IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(obj));
    if (!node)
        return;

    if (physicsNodeManager)                                               
        physicsNodeManager->removePhysicsNode(node);                      

    obj->setComponent(IID_IPhysicsNode, 0);                               
}

void ObjectTemplate::removeResponsePhysicsComponent(IObject* obj) const
{
    FrameScratch scratch;
    if (!object_detail::LayoutAccess::responsePhysics(obj))
        return;

     
     
    if (responsePhysicsManager)                                           
        responsePhysicsManager->removeObject(obj);                        

    obj->setComponent(IID_IResponsePhysics, 0);                           
}

 
namespace {
bool g_isPreCaching = false;                             
}

void ObjectTemplate::templateInitialize()                     {}
const std::string& ObjectTemplate::getCreator() const         { return getEmptyString(); }

 
void ObjectTemplate::setCreator(const std::string&)           {}

const std::string& ObjectTemplate::getModifiedByUser() const  { return getEmptyString(); }
void ObjectTemplate::setModifiedByUser(const std::string&)    {}

void ObjectTemplate::setId(unsigned int v)   { m_templateId = v; }                  
unsigned int ObjectTemplate::getId() const   { return m_templateId; }

unsigned int ObjectTemplate::getFlags() const { return m_flags; }                   
void ObjectTemplate::setNetworkableInfo(const std::string& v) { m_networkableInfo.assign(v); }   
 
 
 
 
const std::string& ObjectTemplate::getNetworkableInfo() const { return m_networkableInfo; }

void  ObjectTemplate::setCullRadiusScale(float v) { m_cullRadiusScale = v; }        

float ObjectTemplate::getCullRadiusScale() const  { return m_cullRadiusScale; }
void ObjectTemplate::setPhysicsComponent(IObject*) const         {}

void ObjectTemplate::removePhysicsComponent(IObject*) const      {}
void ObjectTemplate::setPhysicsNodeComponent(IObject*) const     {}

 
 
void ObjectTemplate::setResponsePhysicsComponent(IObject*) const {}
void ObjectTemplate::setGameLogicComponents(IObject*)            {}
void ObjectTemplate::removeGameLogicComponents(IObject*) const   {}
 
void ObjectTemplate::setHudComponents(IObject*)                  {}
void ObjectTemplate::removeHudComponents(IObject*) const         {}
const Vec3& ObjectTemplate::getAnchor() const        { return Vec3::getZero(); }
void ObjectTemplate::setAnchor(const Vec3&)                   {}

const Vec3& ObjectTemplate::getAnchorOffset() const  { return Vec3::getZero(); }
void ObjectTemplate::setAnchorOffset(const Vec3&)             {}
Vec3 ObjectTemplate::getAnchorPos() const
{
    const Vec3& zero = Vec3::getZero();
    return Vec3(zero.x, zero.y, zero.z);
}
void ObjectTemplate::setIsOvergrowth(bool)                    {}
bool ObjectTemplate::getIsOvergrowth() const         { return false; }
std::vector<std::pair<std::string, unsigned int> >* ObjectTemplate::getMaterialVector()
{
    return 0;
}
ObjectTemplate::ComponentMap* ObjectTemplate::getComponentMap() { return &m_componentMap; }   
void ObjectTemplate::setMaterial(int)                         {}

int  ObjectTemplate::getMaterial() const             { return 0; }
void ObjectTemplate::setSpecialMaterials(unsigned int v) { m_specialMaterials = v; }   

unsigned int ObjectTemplate::getSpecialMaterials() const { return m_specialMaterials; }
unsigned int ObjectTemplate::getClassID() const   { return CID_ObjectTemplate; }
 
 
bool ObjectTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:35053 */ {
    std::ostringstream script;

     
    if ((getFlags() & 0x80) && !(getFlags() & 1))
    {
        script << "ObjectTemplate.create "
               << objectTemplateManager->getClassNameFromTemplateClassID(getClassID())
               << " " << getName() << std::endl;
    }
    else
    {
        script << "ObjectTemplate.activeSafe "
               << objectTemplateManager->getClassNameFromTemplateClassID(getClassID())
               << " " << getName() << std::endl;
    }

    if (!m_networkableInfo.empty())
        script << "ObjectTemplate.setNetworkableInfo " << getNetworkableInfo() << std::endl;

    if (getFlags() & 0x0001) script << "ObjectTemplate.saveInSeparateFile 1" << std::endl;
    if (getFlags() & 0x0002) script << "ObjectTemplate.createNotInGrid 1" << std::endl;
    if (getFlags() & 0x0004) script << "ObjectTemplate.createInvisible 1" << std::endl;
    if (getFlags() & 0x0008) script << "ObjectTemplate.createVisibleInEditor 1" << std::endl;
    if (getFlags() & 0x0010) script << "ObjectTemplate.isNotSaveable 1" << std::endl;
    if ((getFlags() & 0x80) != 0)           
        script << "ObjectTemplate.createdInEditor 1" << std::endl;
    if (getFlags() & 0x0200) script << "ObjectTemplate.isDestructable 1" << std::endl;
    if (getFlags() & 0x0800) script << "ObjectTemplate.castsDynamicShadow 1" << std::endl;
    if (getFlags() & 0x1000) script << "ObjectTemplate.hasRelativeOffset 1" << std::endl;

    const std::string text = script.str();
    if (stream->write(text.c_str(), static_cast<unsigned int>(text.length())) != text.length())
        return false;

    for (ComponentMap::iterator it = m_componentMap.begin(); it != m_componentMap.end(); ++it)
    {
        IBase* component = reinterpret_cast<IBase*>(it->second.get());

        IObjectTemplateComponent* templateComponent =
            static_cast<IObjectTemplateComponent*>(static_cast<IBase*>(
                component->queryInterface(IID_IObjectTemplateComponent)));
        if (!templateComponent)
            continue;

        io::IConsoleSaveable* saveable = static_cast<io::IConsoleSaveable*>(
            component->queryInterface(io::IID_IConsoleSaveable));
        if (!saveable)
            continue;

        unsigned int classId = templateComponent->getClassID();
        std::string qualifiedName;
        if (!classManager->getClassName(classId, qualifiedName))
            continue;
        const std::string name =
            qualifiedName.substr(qualifiedName.rfind(".") + 1);

        std::ostringstream header;
        header << "rem ---BeginComp:" << name << " ---" << std::endl;
        header << "ObjectTemplate.createComponent " << name << std::endl;

        const std::string headerText = header.str();
        stream->write(headerText.c_str(), static_cast<unsigned int>(headerText.length()));

        if (!saveable->makeScript(stream))
            return false;

        const char* endMarker = "rem ---EndComp ---\n";
        stream->write(endMarker, static_cast<unsigned int>(std::strlen(endMarker)));
    }

    return true;
}

const std::string& ObjectTemplate::getName() const { return m_templateName; }
void ObjectTemplate::setName(const std::string& v) { m_templateName.assign(v); }    
void ObjectTemplate::setIsPreCaching(bool on) /* RECON: different 33:49182 */ { g_isPreCaching = on; }

 
 
bool ObjectTemplate::getIsPreCaching()        /* RECON: different 33:19884 */ { return g_isPreCaching; }


 
 
 
void ObjectTemplate::preCache() const
{
    if (getFlags() & 0x20)                   
        return;

    IObject* obj = createObject();           
    if (!obj)
        return;

     
     
     
    obj->init();
    obj->forceDestroy();
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3072 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
