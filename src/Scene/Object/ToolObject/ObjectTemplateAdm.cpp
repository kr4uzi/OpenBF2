/* RECON: partial 33:3126 */ #line 1 "Scene/Object/ToolObject/ObjectTemplateAdm.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 
 

#include "ObjectTemplateAdm.h"
#include "../../../Platform/X87Compat.h"
#if defined(_WIN32)
#include <windows.h>
#elif !DEDICATED
#include <dirent.h>
#include <sys/stat.h>
#endif

#include "../../../Core/Ids.h"                           
#include "../../../Game/IGame.h"                         
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../IO/Console/IConsoleSaveable.h"
#include "../../../IO/Stream/MemStream.h"
#include "../../../Math/Mat4.h"
#include "../ObjectManager.h"
#include "../ObjectUtil.h"
#include "../ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Game/Objects/Base/BundleTemplate.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Hash.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/File/File.h"
#include "../../../IO/File/FileManager.h"
#include "../../../IO/Network/NetworkableInfo.h"
#if !DEDICATED
#include "../../../Geom/GeometryTemplateManager.h"
#endif
#include "../../../IO/Console/Console.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Game/Objects/TemplateLeaves.h"
#include "../../../Game/Objects/IEntryPointObject.h"
#include "../../../Geom/IScaleable.h"
#include "../../../Platform/X87Compat.h"

#include <cstdio>
#include <cstdlib>
#include <list>
#include <map>
#include <sstream>

namespace dice {
namespace hfe {

#if !DEDICATED
extern IBase* g_geometryTemplateManager;
#else
namespace geom {
class IGeometryTemplate;

// The part of the geometry template manager which the server's code still names.
class IGeometryTemplateManager : public IBase  // [CHOSEN, not recovered] local copy, shared header does not compile here
{
public:
    virtual void registerTemplate(IGeometryTemplate* value, const std::string& name) = 0;
    virtual IGeometryTemplate* createTemplate(unsigned int classId, const std::string& name) = 0;
    virtual IGeometryTemplate* getTemplate(const std::string& name) = 0;
    virtual void setActive(IGeometryTemplate* value) = 0;
    virtual IGeometryTemplate* getActive() const = 0;
    virtual void removeTemplate(const std::string& name) = 0;
    virtual void clear() = 0;
    virtual const std::vector<unsigned int>& slot_0x2C() = 0;  // [CHOSEN, not recovered] name and element type not known
    virtual const std::string& slot_0x30(unsigned int id) = 0;  // [CHOSEN, not recovered] name and argument type not known
};
}
// The dedicated server has no geometry templates; its manager is a null pointer.
static geom::IGeometryTemplateManager* const g_geometryTemplateManager = 0;  // [CHOSEN, not recovered] name and form of the constant
#endif
namespace io {
extern IBase* networkableInfoManager;
}

 
 
// The table of saved names builds its nodes in place.
template <>
struct Hash<std::string, std::string, StringHashFunc>::Node
{
    Node() /* RECON: unverified */ {}
    Node(Node* nextNode, const std::string& nodeKey) : next(nextNode), key(nodeKey) /* RECON: unverified */ {}

    Node*       next;
    std::string key;
    std::string value;
};

// It keeps the address of the hash function object it was built with.
template <>
inline Hash<std::string, std::string, StringHashFunc>::Hash(unsigned int maxSize)
/* RECON: unverified */ {
    StringHashFunc hashFunc;

    m_maxSize = maxSize;
    m_hashFunc = &hashFunc;

    m_buckets = new Node*[m_maxSize];
    for (unsigned int i = 0; i < m_maxSize; ++i)
        m_buckets[i] = 0;
}

template <>
bool Hash<std::string, std::string, StringHashFunc>::exists(const std::string& key,
                                                            unsigned int bucket) const;

template <typename T> class StringHash : public Hash<std::string, T, StringHashFunc>
{
public:
    typedef typename Hash<std::string, T, StringHashFunc>::Node NameNode;

    // Adds a name with an empty value.
    void add(const std::string& key, unsigned int bucket)
    /* RECON: unverified */ {
        this->m_buckets[bucket] = new NameNode(this->m_buckets[bucket], key);
    }

    // The same search as exists(), for the place where the original has it inline.
    bool contains(const std::string& key, unsigned int bucket) const  // [CHOSEN, not recovered] invented inline twin of exists
    /* RECON: unverified */ {
        for (NameNode* n = this->m_buckets[bucket]; n != 0; n = n->next)  // [CHOSEN, not recovered] body of the invented helper
        {
            if (StringHashFunc::equals(n->key, key))  // [CHOSEN, not recovered] body of the invented helper
                return true;  // [CHOSEN, not recovered] body of the invented helper
        }
        return false;  // [CHOSEN, not recovered] body of the invented helper
    }

    // Adds a name unless the table has it already; tells whether it was added.
    bool addUnique(const std::string& key)  // [CHOSEN, not recovered] invented helper, name not known
    /* RECON: unverified */ {
        const unsigned int bucket = this->bucketOf(key);  // [CHOSEN, not recovered] body of the invented helper
        if (contains(key, bucket))  // [CHOSEN, not recovered] body of the invented helper
            return false;  // [CHOSEN, not recovered] body of the invented helper
        add(key, bucket);  // [CHOSEN, not recovered] body of the invented helper
        return true;  // [CHOSEN, not recovered] body of the invented helper
    }
};

namespace tool {

const char* const DefaultLayer = "main";              

ObjectTemplateAdm objectTemplateAdm;                  

 
bool makeConsoleScript(const IBase* object, io::IStream* stream)
{
    if (!object || !stream)
        return false;
    io::IConsoleSaveable* saveable = static_cast<io::IConsoleSaveable*>(
        object->queryInterface(io::IID_IConsoleSaveable));
    if (!saveable)
        return false;
    return saveable->makeScript(stream);
}

 
ObjectTemplateAdm::~ObjectTemplateAdm()
/* RECON: unverified */ {
    if (m_memStream)
        m_memStream->release();
}

 
 
std::string getAsString(io::IMemStream* stream)
{
    if (!stream->getSize())
        return std::string("");
    std::string str(static_cast<const char*>(stream->getPtr()));
    str[stream->getSize()] = 0;
    return str;
}


ObjectTemplateAdm::ObjectTemplateAdm()
    : m_flag0(0), m_flag1(0)
{
    const char* const& layerName = DefaultLayer;
    m_layers[0] = Layer(layerName);
}


world::IObject* ObjectTemplateAdm::getObjectFromName(const std::string& name)
{
    if (name.empty())
        return world::objectManager->getActiveObject();
    return world::objectManager->getObjectFromNameHash(name);
}


const world::IObjectTemplate* ObjectTemplateAdm::getTemplateFromName(const std::string& name)
{
    if (name.empty())
        return world::objectTemplateManager->getActiveObjectTemplate();
    return world::objectTemplateManager->getTemplate(name);
}


void ObjectTemplateAdm::deleteObject(world::IObject* object)
{
    float hitInfo[84];
    if (!object)
        return;
    world::objectManager->getActiveObject();
    if (game)
        game->destroyObject(object);
    if (object == world::objectManager->getActiveObject())
        world::objectManager->setActiveObject(0);
}

 
 

inline void clearMatrixRows(Mat4& matrix)  // [CHOSEN, not recovered] move existing helper for inlining
/* RECON: unverified */ {  // [CHOSEN, not recovered] existing helper moved before first use
    float* row = matrix.m;  // [CHOSEN, not recovered] existing helper moved before first use
    for (int i = 3; i != -1; --i, row += 4)  // [CHOSEN, not recovered] existing helper moved before first use
    {  // [CHOSEN, not recovered] existing helper moved before first use
        row[0] = 0.0f;  // [CHOSEN, not recovered] existing helper moved before first use
        row[1] = 0.0f;  // [CHOSEN, not recovered] existing helper moved before first use
        row[2] = 0.0f;  // [CHOSEN, not recovered] existing helper moved before first use
        row[3] = 0.0f;  // [CHOSEN, not recovered] existing helper moved before first use
    }  // [CHOSEN, not recovered] existing helper moved before first use
}  // [CHOSEN, not recovered] existing helper moved before first use

inline void setMatrixRow(float* row, float x, float y, float z, float w)  // [CHOSEN, not recovered] overload for explicit row destinations
/* RECON: unverified */ {  // [CHOSEN, not recovered] local row assignment helper
    row[0] = x;  // [CHOSEN, not recovered] local row assignment helper
    row[1] = y;  // [CHOSEN, not recovered] local row assignment helper
    row[2] = z;  // [CHOSEN, not recovered] local row assignment helper
    row[3] = w;  // [CHOSEN, not recovered] local row assignment helper
}  // [CHOSEN, not recovered] local row assignment helper

world::IObject* ObjectTemplateAdm::createObject(const world::IObjectTemplate* objectTemplate,  // [CHOSEN, not recovered] placement chosen for scratch registers
                                                const Vec3& position, const Vec3& rotation)
/* RECON: different 33:28567 */ {
    std::string unused;  // [CHOSEN, not recovered] original string purpose unknown
    Vec3 objectPosition;  // [CHOSEN, not recovered] first zeroed triple suggests position
    Vec3 objectRotation;  // [CHOSEN, not recovered] second zeroed triple suggests rotation
    world::IObject* object = 0;  // [CHOSEN, not recovered] initial pointer value unobservable
    if (!objectTemplate)  // [CHOSEN, not recovered] handle null template on entry
    {
        activateObject(0, false);  // [CHOSEN, not recovered] first null activation on missing template
        return 0;  // [CHOSEN, not recovered] return immediately for missing template
    }
    world::objectTemplateManager->setActiveObjectTemplate(objectTemplate);
    if (!world::objectTemplateManager->getActiveObjectTemplate())  // [CHOSEN, not recovered] exit early for missing active template
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Could not activate template " << objectTemplate->getName();  // [CHOSEN, not recovered] removed diagnostic, text guessed
        activateObject(0, false);  // [CHOSEN, not recovered] separate activation on failed selection
        return 0;  // [CHOSEN, not recovered] separate return on failed selection
    }
    object = world::objectTemplateManager->getActiveObjectTemplate()->createObject();
    if (object)
    {
        object->setAbsolutePosition(position);
        const Mat4& transform = object->getParent() ? object->getRelativeTransformation()  // [CHOSEN, not recovered] bind selected transform by reference
                                                     : object->getAbsoluteTransformation();  // [CHOSEN, not recovered] conditional source selection form
        Mat4 m;
        float* rows = m.m;  // [CHOSEN, not recovered] keep destination across initialization loop
        clearMatrixRows(m);  // [CHOSEN, not recovered] use same file's clearing loop
        const float* row = transform.m;  // [CHOSEN, not recovered] access four rows through pointer
        setMatrixRow(rows, row[0], row[1], row[2], row[3]);  // [CHOSEN, not recovered] local overload for first row
        setMatrixRow(rows + 4, row[4], row[5], row[6], row[7]);  // [CHOSEN, not recovered] local overload for second row
        setMatrixRow(rows + 8, row[8], row[9], row[10], row[11]);  // [CHOSEN, not recovered] local overload for third row
        setMatrixRow(rows + 12, row[12], row[13], row[14], row[15]);  // [CHOSEN, not recovered] local overload for last row
        const float x = -rotation.x;  // [CHOSEN, not recovered] read negated angles in vector order
        const float y = -rotation.y;  // [CHOSEN, not recovered] read negated angles in vector order
        const float z = -rotation.z;  // [CHOSEN, not recovered] read negated angles in vector order
        setRotationZXY(m, z, y, x);  // [CHOSEN, not recovered] pass named negated angles
        if (object->getParent())
            object->setRelativeTransformation(m);
        else
            object->setAbsoluteTransformation(m);
        object->updateFlags(0x20000u, 0u);
        object->init();
    }
    activateObject(object, false);  // [CHOSEN, not recovered] activation shared after creation attempt
    return object;  // [CHOSEN, not recovered] share return for creation result
}


world::IObject* ObjectTemplateAdm::createObject(const world::IObjectTemplate* objectTemplate)
{
    Vec3 rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    Vec3 position;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    return createObject(objectTemplate, position, rotation);
}


world::IObject* ObjectTemplateAdm::createObject(const world::IObjectTemplate* objectTemplate,
                                                const Vec3& position)
{
    Vec3 rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    return createObject(objectTemplate, position, rotation);
}


void ObjectTemplateAdm::initMemStream()
/* RECON: different 33:19165 */ {
    if (m_memStream)
        m_memStream->clear();
    else
        m_memStream.create(io::CID_MemStream);
}

 
std::string ObjectTemplateAdm::printTemplateCreationScript(const world::IObjectTemplate* objectTemplate)
{
    initMemStream();
    makeConsoleScript(objectTemplate, m_memStream);
    return getAsString(m_memStream);
}

world::IObjectTemplate* ObjectTemplateAdm::setActiveObjectTemplate(const world::IObjectTemplate* objectTemplate)
{
    world::objectTemplateManager->setActiveObjectTemplate(objectTemplate);        
    return world::objectTemplateManager->getActiveObjectTemplate();               
}


void ObjectTemplateAdm::setActiveObjectTemplate(const std::string& className,
                                                const world::IObjectTemplate* objectTemplate)
{
    world::objectTemplateManager->getClassIDFromTemplateClassName(className);     
    if (objectTemplate)
    {
        std::string resolvedName =                                                
            world::objectTemplateManager->getClassNameFromTemplateClassID(objectTemplate->getClassID());
        BF_ASSERT(className == resolvedName);
    }
    world::objectTemplateManager->setActiveObjectTemplate(objectTemplate);
}


void ObjectTemplateAdm::deleteTemplate(const world::IObjectTemplate* objectTemplate)
/* RECON: different 33:18104 */ {
    if (!objectTemplate)
        return;
    const std::map<unsigned int, world::IObject*>& objects =
        world::objectManager->getAllObjectsFromGrid();
    std::map<unsigned int, world::IObject*>::const_iterator it(0);
    for (it = objects.begin(); it != objects.end(); ++it)
    {
        if (it->second->getTemplate() == objectTemplate && game)
            game->destroyObject(it->second);
    }
    world::objectTemplateManager->deleteTemplate(
        const_cast<world::IObjectTemplate*>(objectTemplate));
    if (objectTemplate == world::objectTemplateManager->getActiveObjectTemplate())
        world::objectTemplateManager->setActiveObjectTemplate(0);
}


 
 
 
 
 
 
 
 
 
std::string ObjectTemplateAdm::printObjectCreationScript(world::IObject* object)
{
    initMemStream();
    makeConsoleScript(object, m_memStream);
    return getAsString(m_memStream);
}



 
 
void ObjectTemplateAdm::start(world::IObject* object)
{
    if (object)
        object->handleMessage(static_cast<world::TemplateMessage>(0), 0, false);
}

 
 
void ObjectTemplateAdm::stop(world::IObject* object)
{
    if (object)
        object->handleMessage(static_cast<world::TemplateMessage>(1), 0, false);
}

 
 
void ObjectTemplateAdm::forceStart(world::IObject* object)
{
    if (object)
        object->handleMessage(static_cast<world::TemplateMessage>(0x40), 0, false);
}

 
 
 
void ObjectTemplateAdm::forceStop(world::IObject* object)
{
    if (object)
        object->handleMessage(static_cast<world::TemplateMessage>(0x41), 0, false);
}

 
 
 
 
void ObjectTemplateAdm::setActiveObject(world::IObject* object)  // [CHOSEN, not recovered] position in file chosen by register state
{
    activateObject(object, false);
}


std::string ObjectTemplateAdm::mActiveLayer = "None";
int ObjectTemplateAdm::mActiveLayerId = -1;
std::string ObjectTemplateAdm::mDefaultSaveObjectFile = "level/Objects.con";
std::string ObjectTemplateAdm::mDefaultSaveObjectTemplateFile = "object/ObjectTemplates.con";

 
std::string ObjectTemplateAdm::listObjectsOfTemplate(const world::IObjectTemplate* objectTemplate)
{
    std::string result;
    const std::map<unsigned int, world::IObject*>& objects =
        world::objectManager->getAllObjectsFromGrid();
    std::map<unsigned int, world::IObject*>::const_iterator it;
    for (it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* object = it->second;
        if (object->getTemplate() == objectTemplate)
            result += getObjectInfo(object) + "\n";
    }
    return result;
}


std::string ObjectTemplateAdm::listMeshes()
{
    std::string result;
    std::list<io::FileInfo> files;
    std::list<io::FileInfo>::iterator it(0);
    io::fileManager->findFiles("mesh/", true, files);
    for (it = files.begin(); it != files.end(); it++)
    {
        result += it->name.substr(0, static_cast<unsigned int>(it->name.size()) - 4);
        result += "\n";
    }
    return result;
}


std::string ObjectTemplateAdm::listTextures()
{
    std::string result;
    std::list<io::FileInfo> files;
    std::list<io::FileInfo>::iterator it;
    io::fileManager->findFiles("texture/", true, files);
    for (it = files.begin(); it != files.end(); it++)
    {
        result += it->name;
        result += "\n";
    }
    return result;
}


std::string ObjectTemplateAdm::listObjects()
/* RECON: different 33:46498 */ {
    std::stringstream out;
    const __typeof__(world::objectManager->getAllObjectsFromGrid()) &objects = world::objectManager->getAllObjectsFromGrid();
    for (__typeof__(objects.begin()) it = objects.begin(); it != objects.end(); ++it)
        if (it->second->getTemplate())
            out << static_cast<const void*>(it->second) << "\n";
    return out.str();
}


std::string ObjectTemplateAdm::getObjectInfo(const world::IObject* object)  // [CHOSEN, not recovered] placed before getObjectTemplateInfo, its address follows
{
    std::stringstream out;
    if (object)
    {
        if (object->getName().empty())
            out << "\"Untitled\"";
        else
            out << "\"" << object->getName() << "\"";
        out << " with ID " << object->getObjectId()
            << " of template " << getObjectTemplateInfo(object->getTemplate());
    }
    else
        out << "No object";
    return out.str();
}


std::string ObjectTemplateAdm::getObjectTemplateInfo(const world::IObjectTemplate* objectTemplate)
{
    std::stringstream out;
    if (objectTemplate)
        out << "\"" << objectTemplate->getName() << "\" of primitive "
            << world::objectTemplateManager->getClassNameFromTemplateClassID(objectTemplate->getClassID());
    else
        out << "No object template";
    return out.str();
}


std::string ObjectTemplateAdm::getTemplateType(const world::IObjectTemplate* objectTemplate)
{
    std::stringstream out;
    if (objectTemplate)
        out << world::objectTemplateManager->getClassNameFromTemplateClassID(objectTemplate->getClassID());
    else
        out << "No object template";
    return out.str();
}


bool ObjectTemplateAdm::activateObject(world::IObject* object, bool toggle)
{
    if (object && !object->getTemplate())
        return false;
    if (toggle && world::objectManager->getActiveObject()
        && world::objectManager->getActiveObject() == object)
    {
        world::objectManager->setActiveObject(0);
    }
    else
    {
        world::objectManager->setActiveObject(object);
        if (object)
            world::objectTemplateManager->setActiveObjectTemplate(object->getTemplate());
    }
    return true;
}


 
 
static int stub_29(int*) /* RECON: stub 33:46498 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_29(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_29(a); } return x+y+z; }  
std::string ObjectTemplateAdm::listTemplates(const std::string& prefix)
{
    std::stringstream out;
     
    std::list<world::IObjectTemplate*>::iterator it;
    world::ObjectTemplateManager* manager = world::objectTemplateManager;
    for (it = manager->m_globalTemplateList.begin();
         it != manager->m_globalTemplateList.end(); it++)
        if (compareIgnoreCase(prefix.c_str(), (*it)->getName().c_str(),
                              static_cast<int>(prefix.size())) == 0)
            out << (*it)->getName() << "\n";
    return out.str();
}

 
 
void ObjectTemplateAdm::deleteAllTemplates()
{
    world::ObjectTemplateManager* manager = world::objectTemplateManager;
    std::list<world::IObjectTemplate*>::iterator it;
    for (it = manager->m_globalTemplateList.begin(); it != manager->m_globalTemplateList.end(); it++)
        (*it)->release();
    manager->m_globalTemplateList.clear();
    manager->m_objTemplateNameHashes.clear();
}

 
void ObjectTemplateAdm::deleteAllObjects()
{
    setActiveObject(0);
    BF_ASSERT(world::objectManager);
    const std::map<unsigned int, world::IObject*>& objects =
        world::objectManager->getAllObjectsFromGrid();
    std::map<unsigned int, world::IObject*>::const_iterator it;
    for (it = objects.begin(); it != objects.end(); )
    {
        world::IObject* object = it->second;
        ++it;
        if (game)
            game->destroyObject(object);
    }
}


void makeDirectory(std::string path)
{
    Debug(DebugTypeError, "Scene/Object/ToolObject/ObjectTemplateAdm.cpp", 375, "").getStream()
        << "dep: this a broken function--don't use it";
    std::string::size_type separator = path.find('\\');
    if (separator == std::string::npos)
        separator = path.find('/');
    if (separator != std::string::npos)
    {
        std::string directory = path.substr(0, separator + 1);
        if (directory.empty())
            return;
        makeDirectory(path.substr(separator + 1));
    }
}


bool ObjectTemplateAdm::saveTemplate(const world::IObjectTemplate* objectTemplate,
                                     const std::string&)
/* RECON: different 33:54444 */ {
    StringHash<std::string> saved;
    std::string name = objectTemplate->getName();
    std::string path = world::objectTemplateManager->getWorkingFolderAndFile(name);
    if (path.empty())
    {
        if (objectTemplate->getClassID() == world::CID_EffectBundleTemplate ||
            objectTemplate->getClassID() == world::CID_WheelEffectBundleTemplate ||
            objectTemplate->getClassID() == world::CID_AirDraftEffectBundleTemplate ||
            objectTemplate->getClassID() == world::CID_GroundEffectBundleTemplate)
            path = "Objects/Effects/" + objectTemplate->getName() + "/Effects.con";
        else
            path = "Objects/" + objectTemplate->getName() + ".con";
    }
    if (objectTemplate->getFlags() & 1)
    {
        if (saved.addUnique(objectTemplate->getName()))  // [CHOSEN, not recovered] name of the inline helper not known
        {
            io::File file;
            std::string::size_type separator = path.rfind('\\');
            if (separator == std::string::npos)
                separator = path.rfind('/');
            std::string directory = path.substr(0, separator + 1);
            makeDirectory(directory);
            if (!file.open(path, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
                return false;
            saveTemplateHierarchy(file.getStream(), objectTemplate, saved);
            return true;
        }
    }
    return false;
}

 
void addFile(const std::string& path, io::File& destination)
{
    if (path.empty())
        return;
    io::File source;
    if (!source.open(path, static_cast<io::FileMode>(2), static_cast<io::FileAccess>(0), 0))
    {
        while (false)  // [CHOSEN, not recovered] removed diagnostic, text guessed
            Debug(DebugTypeError, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] removed diagnostic, type guessed
                << "Could not open " << path;  // [CHOSEN, not recovered] removed diagnostic, text guessed
        return;
    }
    __typeof__(path.rfind('\\')) separator = path.rfind('\\');
    if (separator == std::string::npos)
        separator = path.rfind('/');
    std::string directory = path.substr(0, separator + 1);
    destination.write("console.workingPath " + directory + "\r\n");
    int failures = 0;
    for (;;)
    {
        std::string line;
        if (!source.read(line, '\n'))
        {
            if (failures++ > 3)
            {
                while (false)  // [CHOSEN, not recovered] removed diagnostic, text guessed
                    Debug(DebugTypeError, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] removed diagnostic, type guessed
                        << "Could not read " << path;  // [CHOSEN, not recovered] removed diagnostic, text guessed
                break;
            }
            continue;
        }
        failures = 0;
        if (compareIgnoreCase(std::string("rem"), line, 3) == 0)
            continue;
        if (line == "\r\n" || line == "\r" || line == "\n")
            continue;
        if (compareIgnoreCase(std::string("include"), line, 7) == 0)
        {
            std::string filename = directory + line.substr(8, line.size() - 9);
            addFile(filename, destination);
            destination.write("console.workingPath " + directory + "\r\n");
        }
        else
            destination.write(line + "\r\n");
    }
}

bool ObjectTemplateAdm::saveVehicleTemplate(const world::IObjectTemplate* objectTemplate, const std::string&)  // [CHOSEN, not recovered] sibling parameter name and unnamed string
{
    StringHash<std::string> saved;  // [CHOSEN, not recovered] local name follows sibling functions
    std::string name = objectTemplate->getName();  // [CHOSEN, not recovered] local name and copy syntax inferred
    if (objectTemplate->getFlags() & 1)  // [CHOSEN, not recovered] positive test follows saveTemporaryVehicleTemplate
    {
        const std::string& key = objectTemplate->getName();  // [CHOSEN, not recovered] local reference follows sibling functions
        const unsigned int bucket = saved.bucketOf(key);  // [CHOSEN, not recovered] local and inline helper names inferred
        if (!saved.exists(key, bucket))  // [CHOSEN, not recovered] nested test follows saveTemporaryVehicleTemplate
        {
            saved.add(key, bucket);  // [CHOSEN, not recovered] inline insertion helper name inferred
            io::File file;  // [CHOSEN, not recovered] local name follows sibling functions
            if (!file.open("Objects/Vehicles/Assembly/" + objectTemplate->getName() + "/Objects.con",  // [CHOSEN, not recovered] negated open and path expression inferred
                           static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))  // [CHOSEN, not recovered] enum cast syntax follows sibling functions
                return false;  // [CHOSEN, not recovered] early return follows separate file cleanup
            saveVehiclesTemplateHierarchy(file.getStream(), objectTemplate, saved);  // [CHOSEN, not recovered] inline stream argument follows sibling functions
            return true;  // [CHOSEN, not recovered] success return inside nested tests
        }
    }
    return false;  // [CHOSEN, not recovered] shared failure return follows sibling functions
}
 
bool ObjectTemplateAdm::saveTemporaryVehicleTemplate(const world::IObjectTemplate* objectTemplate,  // [CHOSEN, not recovered] parameter name follows sibling functions
                                                     const std::string&)  // [CHOSEN, not recovered] unused parameter left unnamed
{
    StringHash<std::string> saved;  // [CHOSEN, not recovered] local name follows sibling functions
    if (!objectTemplate)  // [CHOSEN, not recovered] null guard written as early return
        return false;
    std::string name = objectTemplate->getName();  // [CHOSEN, not recovered] copy syntax and local name inferred
    if (objectTemplate->getFlags() & 1)  // [CHOSEN, not recovered] positive guard follows saveTemplateToFile
    {
        const std::string& key = objectTemplate->getName();  // [CHOSEN, not recovered] local name follows sibling functions
        const unsigned int bucket = saved.bucketOf(key);  // [CHOSEN, not recovered] local and inline helper names inferred
        if (!saved.exists(key, bucket))  // [CHOSEN, not recovered] nested check follows saveTemplateToFile
        {
            saved.add(key, bucket);  // [CHOSEN, not recovered] name of inline insertion helper inferred
            io::File file;  // [CHOSEN, not recovered] local name follows saveVehicleTemplate
            if (!file.open("Objects/Assembly/" + objectTemplate->getName() + "/Temporary.txt",  // [CHOSEN, not recovered] negated open follows sibling functions
                           static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))  // [CHOSEN, not recovered] enum cast syntax follows sibling functions
                return false;
            saveVehiclesTemplateHierarchy(file.getStream(), objectTemplate, saved);  // [CHOSEN, not recovered] inline stream argument follows saveVehicleTemplate
            return true;
        }
    }
    return false;  // [CHOSEN, not recovered] shared failure return follows saveTemplateToFile
}

 
void ObjectTemplateAdm::saveTemplateHierarchy(io::IStream* stream,
    const world::IObjectTemplate* objectTemplate, StringHash<std::string>& saved)
{
    if (!(objectTemplate->getFlags() & 0x10))
    {
        std::ostringstream out;
        out << "\n\nrem *** " << static_cast<const void*>(objectTemplate) << " ***\n";
        std::string text = out.str();
        stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
        makeConsoleScript(objectTemplate, stream);
    }
    std::string name;
    world::IBundleTemplate* bundle = static_cast<world::IBundleTemplate*>(objectTemplate->queryInterface(world::IID_IBundleTemplate));  // [CHOSEN, not recovered] local name and cast spelling
    if (bundle)
    {
        for (int index = 0; !(name = bundle->getTemplate(index)).empty(); ++index)  // [CHOSEN, not recovered] index name and loop syntax
        {
            const world::IObjectTemplate* child = getTemplateFromName(name);
            if (child && !(child->getFlags() & 1))
            {
                const std::string& key = child->getName();
                const unsigned int bucket = saved.bucketOf(key);  // [CHOSEN, not recovered] local and inline helper names inferred
                if (!saved.exists(key, bucket))
                {
                    saved.add(key, bucket);  // [CHOSEN, not recovered] name of inline helper unknown
                    saveTemplateHierarchy(stream, child, saved);
                }
            }
        }
    }
}


int ObjectTemplateAdm::getTemplateCategory(const world::IObjectTemplate* objectTemplate)
{
    if (objectTemplate->getClassID() == world::CID_SpringTemplate) return 1;
    if (objectTemplate->getClassID() == world::CID_FloatingBundleTemplate) return 1;
    if (objectTemplate->getClassID() == world::CID_EngineTemplate) return 1;
    if (objectTemplate->getClassID() == world::CID_EffectBundleTemplate) return 0;
    if (objectTemplate->getClassID() == world::CID_WheelEffectBundleTemplate) return 0;
    if (objectTemplate->getClassID() == world::CID_AirDraftEffectBundleTemplate) return 0;
    if (objectTemplate->getClassID() == world::CID_GroundEffectBundleTemplate) return 0;
    if (objectTemplate->getClassID() == world::CID_WingTemplate) return 1;
    objectTemplate->getClassID();
    return 0;
}


void ObjectTemplateAdm::saveTemplateHierarchy2(io::IStream* objects, io::IStream* physics,  // [CHOSEN, not recovered] stream names inferred from caller
    io::IStream* weapons, const world::IObjectTemplate* objectTemplate, StringHash<std::string>& saved)  // [CHOSEN, not recovered] parameter names inferred from caller
{
    const int category = getTemplateCategory(objectTemplate);  // [CHOSEN, not recovered] local name inferred from call
    if (!(objectTemplate->getFlags() & 0x10))  // [CHOSEN, not recovered] mask retained from omitted matching prefix
    {
        std::ostringstream out;  // [CHOSEN, not recovered] local name follows sibling function
        out << "\n\nrem *** " << static_cast<const void*>(objectTemplate) << " ***\n";  // [CHOSEN, not recovered] prefix retained from matching code
        std::string text = out.str();  // [CHOSEN, not recovered] local name follows sibling function
        if (category == 0)  // [CHOSEN, not recovered] branch syntax inferred from tests
        {
            objects->write(text.c_str(), static_cast<unsigned int>(text.size()));
            makeConsoleScript(objectTemplate, objects);
        }
        else if (category == 1)  // [CHOSEN, not recovered] branch syntax inferred from tests
        {
            physics->write(text.c_str(), static_cast<unsigned int>(text.size()));
            makeConsoleScript(objectTemplate, physics);
        }
        else
        {
            weapons->write(text.c_str(), static_cast<unsigned int>(text.size()));
            makeConsoleScript(objectTemplate, weapons);
        }
    }
    std::string name;  // [CHOSEN, not recovered] local name follows sibling function
    world::IBundleTemplate* bundle = static_cast<world::IBundleTemplate*>(  // [CHOSEN, not recovered] local name and cast spelling
        objectTemplate->queryInterface(world::IID_IBundleTemplate));
    if (bundle)
    {
        for (int index = 0; !(name = bundle->getTemplate(index)).empty(); ++index)  // [CHOSEN, not recovered] index name and loop syntax
        {
            const world::IObjectTemplate* child = getTemplateFromName(name);  // [CHOSEN, not recovered] local name follows sibling function
            if (child && !(child->getFlags() & 1))
            {
                const std::string& key = child->getName();  // [CHOSEN, not recovered] local name follows sibling function
                const unsigned int bucket = saved.bucketOf(key);  // [CHOSEN, not recovered] local and inline helper names inferred
                if (!saved.exists(key, bucket))
                {
                    saved.add(key, bucket);  // [CHOSEN, not recovered] name of inline helper unknown
                    saveTemplateHierarchy2(objects, physics, weapons, child, saved);
                }
            }
        }
    }
}


void ObjectTemplateAdm::saveVehiclesTemplateHierarchy(io::IStream* stream,
    const world::IObjectTemplate* objectTemplate, StringHash<std::string>&)
{
    if (!(objectTemplate->getFlags() & 0x10))
    {
        std::ostringstream out;
        out << "rem\nrem *** " << static_cast<const void*>(objectTemplate) << " ***\nrem\n";
        std::string text = out.str();
        stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
        makeConsoleScript(objectTemplate, stream);
    }
    std::string name;
    __typeof__(static_cast<world::IBundleTemplate*>(objectTemplate->queryInterface(world::IID_IBundleTemplate))) bundle = static_cast<world::IBundleTemplate*>(objectTemplate->queryInterface(world::IID_IBundleTemplate));
    if (bundle)
        for (int index = 0; !(name = bundle->getTemplate(index)).empty(); ++index)
            getTemplateFromName(name);
}


bool ObjectTemplateAdm::saveTemplateToFile(const std::string& templateName, const std::string&)  // [CHOSEN, not recovered] position in file chosen by register state
{
    StringHash<std::string> saved;
    const world::IObjectTemplate* objectTemplate = world::objectTemplateManager->getTemplate(templateName);
    if (!objectTemplate)
    {
        while (false)  // [CHOSEN, not recovered] compiled out message, only its stack space shows
            Debug(DebugTypeWarning, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
                << "Could not find template " << templateName;  // [CHOSEN, not recovered] guessed text
        return false;
    }
    std::string name = objectTemplate->getName();
    std::string path = "SavedObjects";
    path += "/";
    path += templateName;
    path += "/";
    if (objectTemplate->getFlags() & 1)
    {
        const std::string& key = objectTemplate->getName();
        const unsigned int bucket = saved.bucketOf(key);
        if (!saved.exists(key, bucket))
        {
            saved.add(key, bucket);  // [CHOSEN, not recovered] name of the inline helper not known
            io::File objects, physics, weapons;
            if (!objects.open(path + "Objects.con", static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
            {
                while (false)  // [CHOSEN, not recovered] compiled out message, only its stack space shows
                    Debug(DebugTypeError, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
                        << "Could not open " << path + "Objects.con";  // [CHOSEN, not recovered] guessed text
                return false;
            }
            if (!physics.open(path + "Physics.con", static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
            {
                while (false)  // [CHOSEN, not recovered] compiled out message as for the objects
                    Debug(DebugTypeError, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
                        << "Could not open " << path + "Physics.con";  // [CHOSEN, not recovered] guessed text
                return false;
            }
            if (!weapons.open(path + "Weapons.con", static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
            {
                while (false)  // [CHOSEN, not recovered] compiled out message as for the objects
                    Debug(DebugTypeError, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
                        << "Could not open " << path + "Weapons.con";  // [CHOSEN, not recovered] guessed text
                return false;
            }
            saveTemplateHierarchy2(objects.getStream(), physics.getStream(), weapons.getStream(), objectTemplate, saved);
            objects.close();
            physics.close();
            weapons.close();
            return true;
        }
    }
    return false;
}


bool isSpawnPointTemplate(const world::IObjectTemplate* objectTemplate);  // [CHOSEN, not recovered] forward declaration for chosen function order
bool isControlPointTemplate(const world::IObjectTemplate* objectTemplate);  // [CHOSEN, not recovered] forward declaration for chosen function order
bool isObjectSpawnerTemplate(const world::IObjectTemplate* objectTemplate);  // [CHOSEN, not recovered] forward declaration for chosen function order

bool ObjectTemplateAdm::saveAllSpawnTemplates(const std::string& path, bool spawnPoints,  // [CHOSEN, not recovered] body and position not checked against listing
                                              bool objectSpawners, bool controlPoints)
{
    std::list<world::IObjectTemplate*>::iterator it;
    StringHash<std::string> saved;
    std::string filename;
    filename += path;
    io::File file;
    if (!file.open(filename, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
        return false;
    const world::IObjectTemplate* objectTemplate;  // [CHOSEN, not recovered] declared here for stack slot order
    world::ObjectTemplateManager* manager = world::objectTemplateManager;  // [CHOSEN, not recovered] local name not known
    for (it = manager->m_globalTemplateList.begin(); it != manager->m_globalTemplateList.end(); it++)
    {
        objectTemplate = *it; // [CHOSEN, not recovered] statement form chosen
        const std::string& key = objectTemplate->getName();  // [CHOSEN, not recovered] local name not known
        const unsigned int bucket = saved.bucketOf(key);  // [CHOSEN, not recovered] local and inline helper names inferred
        if (!saved.exists(key, bucket))
        {
            saved.add(key, bucket);  // [CHOSEN, not recovered] name of inline helper unknown
            if ((spawnPoints && isSpawnPointTemplate(objectTemplate)) ||
                (objectSpawners && isObjectSpawnerTemplate(objectTemplate)) ||
                (controlPoints && isControlPointTemplate(objectTemplate)))
                saveTemplateHierarchy(file.getStream(), objectTemplate, saved);
        }
    }
    return true;
}


int ObjectTemplateAdm::restoreFolderFromArchive(const std::string&)  // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:12623 */ {
    std::fprintf(stderr, "[FRONTIER] dice::hfe::tool::ObjectTemplateAdm::restoreFolderFromArchive: IFlatArchive\n");
    std::fflush(stderr);
    std::abort();
}


bool ObjectTemplateAdm::saveAllTemplates(const std::string& path)  // [CHOSEN, not recovered] position in file chosen by register state
{
    std::list<world::IObjectTemplate*>::iterator it;
    StringHash<std::string> saved;
    std::ostringstream separate;
    separate << "rem\nrem *** Templates in separate files ***\nrem\n";
    world::ObjectTemplateManager* manager = world::objectTemplateManager;
    for (it = manager->m_globalTemplateList.begin(); it != manager->m_globalTemplateList.end(); it++)
    {
        const world::IObjectTemplate* objectTemplate = *it;
        if (objectTemplate && (objectTemplate->getFlags() & 1))
        {
            const std::string& key = objectTemplate->getName();
            const unsigned int bucket = saved.bucketOf(key);
            if (!saved.exists(key, bucket))
            {
                saved.add(key, bucket);
                io::File file;
                if (!file.open("object/" + objectTemplate->getName() + ".con",
                               static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
                {
                    while (false)   // compiled out in release builds
                        Debug(DebugTypeError, __FILE__, __LINE__).getStream()
                            << "Could not open " << "object/" + objectTemplate->getName() + ".con";
                    continue;
                }
                saveTemplateHierarchy(file.getStream(), objectTemplate, saved);
                separate << "run object/" << objectTemplate->getName() + ".con" << std::endl;
            }
        }
    }
    io::File file;
    if (!file.open(path, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
        return false;
    file.write(separate.str());
    for (it = manager->m_globalTemplateList.begin(); it != manager->m_globalTemplateList.end(); it++)
    {
        const world::IObjectTemplate* objectTemplate = *it;
        if (objectTemplate)
        {
            const std::string& key = objectTemplate->getName();
            const unsigned int bucket = saved.bucketOf(key);
            if (!saved.exists(key, bucket))
            {
                saved.add(key, bucket);
                if (!(objectTemplate->getFlags() & 0x10))
                {
                    std::ostringstream out;
                    out << "rem\nrem *** " << *it << " ***\nrem\n";
                    file.write(out.str());
                    makeConsoleScript(*it, file.getStream());
                }
            }
        }
    }
    return true;
}

bool isSpawnPoint(world::IObject* object);  // [CHOSEN, not recovered] forward declaration for chosen function order
bool isObjectSpawner(world::IObject* object);  // [CHOSEN, not recovered] forward declaration for chosen function order
bool isControlPoint(world::IObject* object);  // [CHOSEN, not recovered] forward declaration for chosen function order

bool ObjectTemplateAdm::saveAllObjects(const std::string& path, bool spawnPoints,  // [CHOSEN, not recovered] position in file chosen by register state
                                       bool objectSpawners, bool controlPoints)
{
    typedef std::map<unsigned int, world::IObject*> ObjectMap;

    const ObjectMap& initialObjects = world::objectManager->getAllObjectsFromGrid();
    ObjectMap::const_iterator it;
    for (it = initialObjects.begin(); it != initialObjects.end(); ++it)
    {
        world::IObject* object = it->second;
        ObjectMap::const_iterator otherIt = it;
        ++otherIt;
        for (; otherIt != initialObjects.end(); ++otherIt)
        {
            world::IObject* other = otherIt->second;
            if (object != other && object->getTemplate() == other->getTemplate())
            {
                const Vec3& position = object->getAbsoluteTransformation().getTranslation();
                const Vec3& otherPosition = other->getAbsoluteTransformation().getTranslation();
                const Vec3 delta(position.x - otherPosition.x, position.y - otherPosition.y,
                                 position.z - otherPosition.z);
                if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < 0.09f)  // [CHOSEN, not recovered] constant value not confirmed
                {
                    while (false)  // [CHOSEN, not recovered] compiled out message, only its stack space shows
                        Debug(DebugTypeWarning, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
                            << "Removed object at the same position: " << other->getName();  // [CHOSEN, not recovered] guessed text
                    other->destroy(true);
                }
            }
        }
    }
    world::objectManager->destroyObjects();
    std::string filename;
    filename += path;
    io::File file;
    if (!file.open(filename, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
        return false;
    const ObjectMap& objects = world::objectManager->getAllObjectsFromGrid();
    ObjectMap::const_iterator objectIt;
    for (objectIt = objects.begin(); objectIt != objects.end(); ++objectIt)
    {
        world::IObject* object = objectIt->second;
        std::string name = object->getTemplate()->getName();
        if (object && (object->getFlags() & 0x20000) &&
            spawnPoints == isSpawnPoint(object) && objectSpawners == isObjectSpawner(object) &&
            controlPoints == isControlPoint(object))
        {
            if (object->getParent())
                continue;
            if (!object->queryInterface(world::IID_ICameraObject))
            {
                std::ostringstream out;
                out << "rem\nrem *** " << object->getName() << " ***\nrem\n";
                file.write(out);
                makeConsoleScript(object, file.getStream());
            }
        }
    }
    const ObjectMap& objectsAgain = world::objectManager->getAllObjectsFromGrid();
    ObjectMap::const_iterator objectItAgain;
    for (objectItAgain = objectsAgain.begin(); objectItAgain != objectsAgain.end(); ++objectItAgain)
    {
        world::IObject* object = objectItAgain->second;
        std::string name = object->getTemplate()->getName();
        if (object && (object->getFlags() & 0x20000) &&
            spawnPoints == isSpawnPoint(object) && objectSpawners == isObjectSpawner(object) &&
            controlPoints == isControlPoint(object))
        {
            if (object->getParent())
                continue;
            if (object->queryInterface(world::IID_ICameraObject))
                continue;
            if (m_flag1 || !object->queryInterface(world::IID_IPlayerControlObject))
            {
                std::ostringstream out;
                out << "rem\nrem *** " << object->getName() << " ***\nrem\n";
                file.write(out);
                makeConsoleScript(object, file.getStream());
            }
        }
    }
    return true;
}


static int stub_42(int*) /* RECON: stub 33:46029 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_42(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_42(a); } return x+y+z; }  
std::string ObjectTemplateAdm::listAllVehicles()
{
    std::string result;
    world::ObjectTemplateManager* manager = world::objectTemplateManager;
    std::list<world::IObjectTemplate*>::iterator it;
    for (it = manager->m_globalTemplateList.begin(); it != manager->m_globalTemplateList.end(); it++)
    {
        world::IObjectTemplate* objectTemplate = *it;
        if (objectTemplate && objectTemplate->queryInterface(world::IID_IPlayerControlObjectTemplate))
        {
            result += objectTemplate->getName();
            result += "\n";
        }
    }
    return result;
}

 
Vec3 ObjectTemplateAdm::setObjectToGround(world::IObject* object)
{
    if (!object)
        return Vec3(0.0f, 0.0f, 0.0f);
    Vec3 position = object->getAbsolutePosition();
    Vec3 unused(0.0f, 0.0f, 0.0f), up(0.0f, 1.0f, 0.0f);
    float hitInfo[84];
    return position;
}

 
Vec3 ObjectTemplateAdm::getGroundPos(const Vec3& position)
/* RECON: different 33:13470 */ {
    float hitInfo[84];
    Vec3 result(position);
    return result;
}


bool ObjectTemplateAdm::saveAllTemplatesAndObjects(const std::string& objects, const std::string& templates)
/* RECON: different 33:21552 */ {
    bool result = false;
    if (saveAllTemplates(templates))
    {
        if (saveAllObjects(objects, false, false, false))
            result = true;
    }
    return result;
}

 
bool ObjectTemplateAdm::loadAllObjects(const std::string& file, const std::string& path)
{
    deleteAllObjects();
    io::mainConsole->run(path + file, "", "", "", "", "", "", "", "", io::Console::ignoredString_);
    world::objectManager->setActiveObject(0);
    return true;
}

 
bool ObjectTemplateAdm::loadAllTemplates(const std::string& file, const std::string& path)
{
    deleteAllTemplates();
    io::mainConsole->run(path + file, "", "", "", "", "", "", "", "", io::Console::ignoredString_);
    world::objectTemplateManager->setActiveObjectTemplate(0);
    return true;
}

 
bool ObjectTemplateAdm::loadAllTemplatesAndObjects(const std::string& objects, const std::string& objectPath,
    const std::string& templates, const std::string& templatePath)
{
    return loadAllTemplates(templates, templatePath) && loadAllObjects(objects, objectPath);
}

 
void ObjectTemplateAdm::updateTemplate(const world::IObjectTemplate* objectTemplate)
/* RECON: different 33:15725 */ {
    Vec3 unused1;
    Vec3 unused2;
    Vec3 unused3;
    Vec3 unused4;
    if (objectTemplate)
    {
        initMemStream();
        const std::map<unsigned int, world::IObject*>& objects =
            world::objectManager->getAllObjectsFromGrid();
        std::map<unsigned int, world::IObject*>::const_iterator it;
        for (it = objects.begin(); it != objects.end(); ++it)
            if (it->second->getTemplate() == objectTemplate)
            {
                makeConsoleScript(it->second, m_memStream);
                io::mainConsole->executeLine(getAsString(m_memStream), io::Console::ignoredString_,
                                             false, false, false, false, false);
            }
        activateObject(0, false);
    }
}

 
void ObjectTemplateAdm::updateAllTemplates()
{
    Vec3 position;
    Vec3 rotation;
    Vec3 scale;
    Vec3 offset;
    const __typeof__(world::objectManager->getAllObjectsFromGrid()) &objects = world::objectManager->getAllObjectsFromGrid();
    __typeof__(objects.begin()) it;
    for (it = objects.begin(); it != objects.end(); ++it)
        if (it->second->getTemplate() && it->second->getParent())
        {
            makeConsoleScript(it->second, m_memStream);
            io::mainConsole->executeLine(getAsString(m_memStream), io::Console::ignoredString_,
                                         false, false, false, false, false);
        }
    activateObject(0, false);
}

 
void ObjectTemplateAdm::deleteAllLayers()
{
    for (int i = 0; i < 128; ++i)
        m_layers[i].name.erase();
}

 
int ObjectTemplateAdm::getLayerId(const std::string& name)
{
    for (int i = 0; i < 128; ++i)
        if (m_layers[i].name == name)
            return i;
    return -1;
}

 
bool ObjectTemplateAdm::getLayerName(int id, std::string& name)
{
    if (static_cast<unsigned int>(id) >= 128)
        return false;
    name = m_layers[id].name;
    return true;
}

 
void ObjectTemplateAdm::setActiveLayer(const std::string& name)
{
    int id = getLayerId(name);
    if (id >= 0)
    {
        mActiveLayer = name;
        mActiveLayerId = id;
    }
}

 
void ObjectTemplateAdm::setActiveLayerId(int id)
{
    if (static_cast<unsigned int>(id) < 128 && !m_layers[id].name.empty())
    {
        mActiveLayer = m_layers[id].name;
        mActiveLayerId = id;
    }
}

 
std::string ObjectTemplateAdm::listLayers()
{
    std::string result;
    for (int i = 0; i < 128; ++i)
    {
        std::ostringstream out;
        if (!m_layers[i].name.empty())
        {
            out << i << ' ' << m_layers[i].name << (m_layers[i].hidden ? " is hidden " : " ")
                << (static_cast<int>(i) == mActiveLayerId ? "is active" : "") << std::endl;
            result += out.str();
        }
    }
    return result;
}

 
void ObjectTemplateAdm::createNewLayer(const std::string& name)
{
    if (getLayerId(name) < 1)
        for (int i = 0; i < 128; ++i)
            if (m_layers[i].name.empty())
            {
                m_layers[i].name = name;
                m_layers[i].hidden = false;
                setActiveLayerId(i);
                return;
            }
}

 
void ObjectTemplateAdm::removeLayer(const std::string& name)
{
    int id = getLayerId(name);
    if (id > 0)
        m_layers[id].name.erase();
}

 
void ObjectTemplateAdm::renameLayer(const std::string& name, const std::string& existing)
{
    int id = getLayerId(existing);
    if (id > 0)
        m_layers[id].name = name;
}

 
void ObjectTemplateAdm::hideLayer(const std::string& name)
{
    int id = getLayerId(name);
    if (id >= 0)
        m_layers[id].hidden = true;
}

 
void ObjectTemplateAdm::showLayer(const std::string& name)
{
    int id = getLayerId(name);
    if (id >= 0)
        m_layers[id].hidden = false;
}

 
void ObjectTemplateAdm::activateNextLayer()
/* RECON: different 33:24150 */ {
    for (int i = mActiveLayerId + 1; i < 128; ++i)
        if (!m_layers[i].name.empty())
        {
            setActiveLayerId(i);
            return;
        }
    for (int i = 0; i < mActiveLayerId; ++i)
        if (!m_layers[i].name.empty())
        {
            setActiveLayerId(i);
            return;
        }
}

 
bool ObjectTemplateAdm::isLayerHidden(int id)
{
    return static_cast<unsigned int>(id) < 128 ? m_layers[id].hidden : false;
}

 
void ObjectTemplateAdm::quickReloadTemplate(const world::IObjectTemplate*)
/* RECON: different 33:35758 */ {
    Debug(DebugTypeError, "Scene/Object/ToolObject/ObjectTemplateAdm.cpp", 1696, "") << "Tool removed";
}

// Writes the scripts of every template in use: object, geometry and networkable ones.
bool ObjectTemplateAdm::saveAllUsedTemplates(const std::string& path) const  // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:40183 */ {
    io::File file;
    if (!file.open(path, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
        return false;
    std::vector<const world::IObjectTemplate*> templates;
    world::ObjectTemplateManager* objectTemplates = world::objectTemplateManager;
    templates.reserve(2000);
    objectTemplates->getAllUsedTemplates(templates);
    while (false)  // [CHOSEN, not recovered] compiled out message, only its stack space shows
        Debug(DebugTypeInfo, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
            << "Used templates: " << templates.size();  // [CHOSEN, not recovered] guessed text
    std::vector<std::string> paths;
    while (false)  // [CHOSEN, not recovered] second compiled out message, only stack space shows
        Debug(DebugTypeInfo, __FILE__, __LINE__).getStream()  // [CHOSEN, not recovered] guessed type and form
            << "Saving used templates to " << path;  // [CHOSEN, not recovered] guessed text
    for (__typeof__(templates.begin()) it = templates.begin(); it != templates.end(); ++it)
    {
        const std::string& filename = objectTemplates->getWorkingFolderAndFile((*it)->getName());
        if (filename.empty())
            continue;
        if (compareIgnoreCase(std::string("objects/"), filename, 8) == 0)
        {
            __typeof__(paths.begin()) found = paths.begin();
            for (; found != paths.end(); ++found)
                if (equalsIgnoreCase(*found, filename))
                    break;
            if (found == paths.end())
                paths.push_back(filename);
        }
    }
    const __typeof__(static_cast<geom::IGeometryTemplateManager*>(
        g_geometryTemplateManager)->slot_0x2C()) &geometryTemplates = static_cast<geom::IGeometryTemplateManager*>(
        g_geometryTemplateManager)->slot_0x2C();
    for (__typeof__(geometryTemplates.begin()) it = geometryTemplates.begin(); it != geometryTemplates.end(); ++it)
    {
        if (!*it)
            continue;
        const std::string& filename = static_cast<geom::IGeometryTemplateManager*>(
            g_geometryTemplateManager)->slot_0x30(*it);
        if (!filename.empty() && compareIgnoreCase(std::string("objects/"), filename, 8) == 0)
        {
            __typeof__(paths.begin()) found = paths.begin();
            for (; found != paths.end(); ++found)
                if (equalsIgnoreCase(*found, filename))
                    break;
            if (found == paths.end())
                paths.push_back(filename);
        }
    }
    const __typeof__(static_cast<io::INetworkableInfoManager*>(
        io::networkableInfoManager)->getAllUsedTemplates()) &usedInfos = static_cast<io::INetworkableInfoManager*>(
        io::networkableInfoManager)->getAllUsedTemplates();
    for (__typeof__(usedInfos.begin()) it = usedInfos.begin(); it != usedInfos.end(); ++it)
    {
        if (!*it)
            continue;
        const std::string& filename = static_cast<io::INetworkableInfoManager*>(
            io::networkableInfoManager)->getWorkingFolderAndFile((*it)->getName());
        if (!filename.empty() && compareIgnoreCase(std::string("objects/"), filename, 8) == 0)
        {
            __typeof__(paths.begin()) found = paths.begin();
            for (; found != paths.end(); ++found)
                if (equalsIgnoreCase(*found, filename))
                    break;
            if (found == paths.end())
                paths.push_back(filename);
        }
    }
    for (__typeof__(paths.begin()) it = paths.begin(); it != paths.end(); ++it)
    {
        addFile(*it, file);
        __typeof__(it->rfind('\\')) separator = it->rfind('\\');
        if (separator == std::string::npos)
            separator = it->rfind('/');

        std::string directory = it->substr(0, separator + 1);
    }
    file.write(std::string("console.workingPath \"\"") + "\r\n");
    return true;
}

static int stub_65(int*) /* RECON: stub 33:35758 */ { int a[40]; a[0] = 0; stub_65(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_65(a); } return x+y+z; }  
void ObjectTemplateAdm::quickReloadActiveTemplate(const world::IObjectTemplate*)
{
    Debug(DebugTypeError, "Scene/Object/ToolObject/ObjectTemplateAdm.cpp", 1702) << "Tool removed";
}

 
void ObjectTemplateAdm::saveAllEffects()
{
}

static int stub_67(int*) /* RECON: stub 33:12623 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_67(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_67(a); } return x+y+z; }  
void ObjectTemplateAdm::saveTreeStructure(io::IStream* stream,
    const world::IObjectTemplate* objectTemplate, int depth)
{
    std::ostringstream out;
    for (int i = 0; i < depth * 4; ++i)
        out << " ";
    out << world::objectTemplateManager->getClassNameFromTemplateClassID(objectTemplate->getClassID())
        << " : " << static_cast<const void*>(objectTemplate) << "\n";
    std::string text = out.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
    world::IBundleTemplate* bundle = static_cast<world::IBundleTemplate*>(objectTemplate->queryInterface(world::IID_IBundleTemplate));
    std::string name;
    if (bundle)
        for (int index = 0; !(name = bundle->getTemplate(index)).empty(); ++index)
        {
            const world::IObjectTemplate* child = getTemplateFromName(name);
            if (child)
                saveTreeStructure(stream, child, depth + 1);
        }
}

 
 
int ObjectTemplateAdm::saveTemplateTreeStructure(const std::string& templateName, const std::string& path)
{
    const world::IObjectTemplate* objectTemplate = world::objectTemplateManager->getTemplate(templateName);
    if (!objectTemplate)
        return 0;
    io::File file;
    if (!file.open(path, static_cast<io::FileMode>(0), static_cast<io::FileAccess>(2), 0))
        return 0;
    saveTreeStructure(file.getStream(), objectTemplate, 0);
    return 1;
}

 
 
 
int ObjectTemplateAdm::addArchiveFiles(const std::string& folder,
                                      std::vector<std::string>& files, bool recursive)
{
#if defined(_WIN32)
    std::string filename;
    WIN32_FIND_DATAA data;
    const HANDLE search = FindFirstFileA((folder + "*").c_str(), &data);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                if (data.cFileName[0] != '.' && recursive)
                    addArchiveFiles(folder + data.cFileName + "/", files, true);
            }
            else
            {
                filename = data.cFileName;
                files.push_back(folder + filename);
            }
        } while (FindNextFileA(search, &data));
    }
    return static_cast<int>(files.size());
#elif !DEDICATED
     
     
     
    DIR* const directory = opendir(folder.c_str());
    if (directory)
    {
        while (dirent* entry = readdir(directory))
        {
            const std::string path = folder + entry->d_name;
            struct stat info;
            if (stat(path.c_str(), &info) != 0)
                continue;
            if (S_ISDIR(info.st_mode))
            {
                if (entry->d_name[0] != '.' && recursive)
                    addArchiveFiles(path + "/", files, true);
            }
            else
                files.push_back(path);
        }
        closedir(directory);
    }
    return static_cast<int>(files.size());
#else
    return 0;
#endif
}

 
bool isSpawnPoint(world::IObject* object)
{
    if (!object)
        return false;
    return object->queryInterface(IID_ISpawnPoint) != 0;
}

bool isControlPoint(world::IObject* object)
{
    if (!object || !object->getTemplate())
        return false;
    return object->getTemplate()->getClassID() == world::CID_ControlPointTemplate;
}

bool isObjectSpawner(world::IObject* object)
{
    if (!object || !object->getTemplate())
        return false;
    return object->getTemplate()->getClassID() == world::CID_ObjectSpawnerTemplate;
}

bool isSpawnPointTemplate(const world::IObjectTemplate* objectTemplate)
{
    if (!objectTemplate)
        return false;
    return objectTemplate->getClassID() == CID_SpawnPointTemplate;
}

bool isControlPointTemplate(const world::IObjectTemplate* objectTemplate)
{
    if (!objectTemplate)
        return false;
    return objectTemplate->getClassID() == world::CID_ControlPointTemplate;
}

bool isObjectSpawnerTemplate(const world::IObjectTemplate* objectTemplate)
{
    if (!objectTemplate)
        return false;
    return objectTemplate->getClassID() == world::CID_ObjectSpawnerTemplate;
}


static int stub_79(int*) /* RECON: stub 33:66641 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_79(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_79(a); } return x+y+z; }  
bool ObjectTemplateAdm::saveAllSpawners()
{
    saveAllObjects("temp/SoldierSpawns.con", true, false, false);
    saveAllObjects("temp/ObjectSpawns.con", false, true, false);
    saveAllObjects("temp/ControlPoints.con", false, false, true);
    saveAllSpawnTemplates("temp/SoldierSpawnTemplates.con", true, false, false);
    saveAllSpawnTemplates("temp/ObjectSpawnTemplates.con", false, true, false);
    saveAllSpawnTemplates("temp/ControlPointTemplates.con", false, false, true);
    return true;
}

 
void ObjectTemplateAdm::saveSpawners(bool spawnPoints, bool objectSpawners, bool controlPoints)
{
    if (spawnPoints)
    {
        saveAllObjects("temp/SoldierSpawns.con", true, false, false);
        saveAllSpawnTemplates("temp/SoldierSpawnTemplates.con", true, false, false);
    }
    if (objectSpawners)
    {
        saveAllObjects("temp/ObjectSpawns.con", false, true, false);
        saveAllSpawnTemplates("temp/ObjectSpawnTemplates.con", false, true, false);
    }
    if (controlPoints)
    {
        saveAllObjects("temp/ControlPoints.con", false, false, true);
        saveAllSpawnTemplates("temp/ControlPointTemplates.con", false, false, true);
    }
}


inline void setMatrixRow(Mat4& matrix, int index, float x, float y, float z, float w)
/* RECON: unverified */ {
    float* row = &matrix.m[index * 4];
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

inline void setTranslationMatrix(Mat4& matrix, float x, float y, float z)
/* RECON: unverified */ {
    setMatrixRow(matrix, 0, 1.0f, 0.0f, 0.0f, 0.0f);
    setMatrixRow(matrix, 1, 0.0f, 1.0f, 0.0f, 0.0f);
    setMatrixRow(matrix, 2, 0.0f, 0.0f, 1.0f, 0.0f);
    float* translation = &matrix.m[12];
    translation[3] = 1.0f;
    translation[0] = x;
    translation[1] = y;
    translation[2] = z;
}

inline void scaleInPlace(Vec3& vector, float scale)
/* RECON: unverified */ {
    vector.x *= scale;
    vector.y *= scale;
    vector.z *= scale;
}

Mat4 ObjectTemplateAdm::getMoveObjectToCameraMatrix(world::IObject* object)
/* RECON: different 33:31911 */ {
    Mat4 camera;
    clearMatrixRows(camera);
    camera.m[0] = 1.0f;
    camera.m[1] = 0.0f;
    camera.m[2] = 0.0f;
    camera.m[3] = 0.0f;
    camera.m[4] = 0.0f;
    camera.m[5] = 1.0f;
    camera.m[6] = 0.0f;
    camera.m[7] = 0.0f;
    camera.m[8] = 0.0f;
    camera.m[9] = 0.0f;
    camera.m[10] = 1.0f;
    camera.m[11] = 0.0f;
    camera.m[12] = 0.0f;
    camera.m[13] = 0.0f;
    camera.m[14] = 0.0f;
    camera.m[15] = 1.0f;

    Mat4 result;
    clearMatrixRows(result);
    result.m[15] = 1.0f;
    result.m[10] = 1.0f;
    result.m[5] = 1.0f;
    result.m[0] = 1.0f;
    Vec3 position(camera.m[12], camera.m[13], camera.m[14]);
    Vec3 forward(camera.m[8], camera.m[9], camera.m[10]);
    IBase* geometry = object->queryComponent(geom::IID_IGeometry, geom::IID_IGeometry);
    if (geometry)
        scaleInPlace(forward, object->getVisualBoundingRadius() * 3.0f);
    else
    {
        world::IObject* face = static_cast<world::IObject*>(object->queryInterface(world::IID_IObject));
        if (face && face->getChild() && world::object_detail::LayoutAccess::geometry(face))
            scaleInPlace(forward, static_cast<world::IObject*>(0)->getVisualBoundingRadius() * 3.0f);
        else
            scaleInPlace(forward, object->getVisualBoundingRadius() * 3.0f);
    }
    setTranslationMatrix(result, position.x + forward.x,
                         position.y + forward.y,
                         position.z + forward.z);
    return result;
}

 
 
 
 
 

 
 
 
 
 
int ObjectTemplateAdm::saveFolderToArchive(const std::string& folder, bool recursive, bool compress)
/* RECON: different 33:65012 */ {
    std::vector<std::string> files;
    std::string archiveName = folder + ".rfa";
    std::string filename;
    io::FileInfo info;
    void* buffer = 0;
    unsigned int capacity = 0;
    int count = 0;
    if (addArchiveFiles(folder + "/", files, recursive) < 1)
        return 0;
    (void)archiveName;
    (void)filename;
    (void)buffer;
    (void)capacity;
    (void)count;
    (void)compress;
    std::fprintf(stderr, "[FRONTIER] dice::hfe::tool::ObjectTemplateAdm::saveFolderToArchive: IFlatArchive writer\n");
    std::fflush(stderr);
    std::abort();
}

 
 
bool ObjectTemplateAdm::setShowEntryPoints(bool show)
/* RECON: different 33:31574 */ {
    const __typeof__(world::objectManager->getAllRegisteredObjects()) &objects = world::objectManager->getAllRegisteredObjects();
    for (__typeof__(objects.begin()) it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* object = it->second;
        __typeof__(static_cast<world::IEntryPointObject*>(object->queryInterface(world::IID_IEntryPointObject))) entry = static_cast<world::IEntryPointObject*>(object->queryInterface(world::IID_IEntryPointObject));
        if (entry)
        {
            __typeof__(static_cast<world::IObject*>(entry->queryInterface(world::IID_IObject))) face = static_cast<world::IObject*>(entry->queryInterface(world::IID_IObject));
            const float radius = static_cast<const world::EntryPointTemplate*>(face->getTemplate())->m_entryRadius;
#if !defined(_MSC_VER) || defined(BF2X87_CLIENT_FLOAT)
            const float expansion = ((float)((((((radius))+((radius))))-((0.6f)))));
#else
            const float expansion = static_cast<float>((static_cast<long double>(radius) + radius) - 0.6f);
#endif
            std::string geometryName = "dummySphere";
            world::setGeometry(static_cast<world::IObject*>(entry->queryInterface(world::IID_IObject)), geometryName);
            __typeof__(static_cast<geom::IScaleable*>(object->queryComponent(geom::IID_IGeometry, geom::IID_IScaleable))) scaleable = static_cast<geom::IScaleable*>(object->queryComponent(geom::IID_IGeometry, geom::IID_IScaleable));
            if (scaleable)
            {
                const Vec3 scale = scaleable->getScale();
#if !defined(_MSC_VER)
                 
                 
                const __typeof__((((expansion))+((scale.x)))) expandedX = (((expansion))+((scale.x)));
                const __typeof__((((expansion))+((scale.y)))) expandedY = (((expansion))+((scale.y)));
                const __typeof__((((expansion))+((scale.z)))) expandedZ = (((expansion))+((scale.z)));
                 
                ((float)(expandedX));
                __typeof__(((expandedX)/((scale.x)))) x = ((expandedX)/((scale.x)));
                ((float)(expandedY));
                __typeof__(((expandedY)/((scale.y)))) y = ((expandedY)/((scale.y)));
                ((float)(expandedZ));
                __typeof__(((expandedZ)/((scale.z)))) z = ((expandedZ)/((scale.z)));
                if (x < (0.05f)) x = (0.05f);
                if (y < (0.05f)) y = (0.05f);
                if (z < (0.05f)) z = (0.05f);
                Vec3 factors(((float)(x)), ((float)(y)), ((float)(z)));
#else
                const Vec3 expanded(expansion + scale.x, expansion + scale.y, expansion + scale.z);
                Vec3 factors(expanded.x / scale.x, expanded.y / scale.y, expanded.z / scale.z);
                if (factors.x < 0.05f) factors.x = 0.05f;
                if (factors.y < 0.05f) factors.y = 0.05f;
                 
                 
                if (factors.z < 0.05f) factors.z = 0.05f;
#endif
                const Vec3& current = scaleable->getScale();
#if !defined(_MSC_VER)
                const Vec3 resized(
                    ((float)((((factors.x))*((current.x))))),
                    ((float)((((factors.y))*((current.y))))),
                    ((float)((((factors.z))*((current.z))))));
#else
                const Vec3 resized(factors.x * current.x, factors.y * current.y, factors.z * current.z);
#endif
                scaleable->setScale(resized);
            }
            world::getGeometry(static_cast<world::IObject*>(entry->queryInterface(world::IID_IObject)), 0);
            static_cast<world::IObject*>(entry->queryInterface(world::IID_IObject))->updateFlags(2, 0);
        }
    }
    return show;
}

}

template <>
bool Hash<std::string, std::string, StringHashFunc>::exists(const std::string& key,
                                                            unsigned int bucket) const
{
    for (Node* n = m_buckets[bucket]; n != 0; n = n->next)
    {
        if (StringHashFunc::equals(n->key, key))
            return true;
    }
    return false;
}

}  
}  
/* RECON: missing 33:18701 dice::hfe::SmartItf::create */
