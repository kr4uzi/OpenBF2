/* RECON: partial 33:1730 */ #line 1 "Game/Objects/Base/BundleTemplate.cpp"
 
 
 
#include <iostream>
#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"
#include "BundleTemplate.h"
#include "Bundle.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Sound/ISoundObjectTemplate.h"
#if !DEDICATED
#include "../../../Core/ContentError.h"
#include "../../Main/Game.h"
#endif

#include <cstdio>
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

int BundleTemplate::mActiveMemberId = -1;

namespace {

const unsigned int IID_ISoundObjectTemplate = 0x00985FD2u;

inline void setRow(float* row, float x, float y, float z, float w)
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

template <class T>
inline void readValue(io::IStream* stream, T& value)
/* RECON: unverified */ {
    stream->read(&value, sizeof(T));
}

IObjectTemplate* resolveTemplate(const BundleTemplate* owner,
                                 BundleTemplate::TemplateInfo* info)
/* RECON: unverified */ {
    IObjectTemplate* objectTemplate = info->m_template.get();
    if (!objectTemplate)
    {
        objectTemplate = objectTemplateManager->getTemplate(info->m_templateName);    
        WeakPtr<IObjectTemplate> cached = objectTemplate
            ? objectTemplate->getWeakPtr()
            : const_cast<BundleTemplate*>(owner)->getWeakPtr();
        info->m_template = cached;
        objectTemplate = info->m_template.get();
    }
    return objectTemplate == owner ? 0 : objectTemplate;
}

inline Vec3 getRotationAngles(const Mat4& transform)  // [CHOSEN, not recovered] helper and its name guessed
/* RECON: unverified */ {
    float z, x, y;
    getRotationZXY(transform, z, x, y);
    return Vec3(-y, -x, -z);
}

inline std::ostream& writeVector(std::ostream& out, const Vec3& v)  // [CHOSEN, not recovered] helper and its name guessed
/* RECON: unverified */ {
    out << v.x << '/';
    out << v.y << '/';
    return out << v.z;
}

}  

BundleTemplate::TemplateInfo::TemplateInfo(const std::string& templateName)
    : m_templateName(templateName)
    , m_template()
    , m_inputId(-1)
    , m_unknown50(false)
/* RECON: different 33:13431 33:27337 */ {
    for (int i = 0; i != 16; ++i)
        m_transformation.m[i] = 0.0f;
    m_transformation.m[0] = 1.0f;
    m_transformation.m[5] = 1.0f;
    m_transformation.m[10] = 1.0f;
    m_transformation.m[15] = 1.0f;
}

BundleTemplate::TemplateInfo::~TemplateInfo()
/* RECON: unverified */ {
}

BundleTemplate::BundleTemplate()
    : m_refCount2(1)
    , m_templateInfos()
    , m_explodePartAtDestroy(false)
    , m_killHeatSeekingMissile(false)
{
}

BundleTemplate::~BundleTemplate()
/* RECON: different 33:16036 33:30362 33:65230 */ {
    for (std::vector<TemplateInfo*>::iterator it = m_templateInfos.begin();
         it != m_templateInfos.end(); ++it)
    {
        delete *it;
    }
}

void BundleTemplate::addRef()
{
    ++m_refCount2;
}

int BundleTemplate::getRef()
{
    return m_refCount2;
}

int BundleTemplate::release()
{
    int refs = m_refCount2; --refs; m_refCount2 = refs;
    if (refs == 0)
        delete this;
    return refs;
}

void* BundleTemplate::queryInterface(unsigned int iid) const
{
    char* self = reinterpret_cast<char*>(const_cast<BundleTemplate*>(this));
    if (iid == IID_IBase)
        return self;
    if (iid == IID_IObjectTemplate)
        return self;
    if (iid == IID_ISimpleObjectTemplate)
        return self + 0x30;
    if (iid == IID_IBundleTemplate)
        return self + 0x164;
    if (iid == io::IID_IConsoleSaveable)
        return self + 8;
    return 0;
}

unsigned int BundleTemplate::getClassID() const
{
    return CID_BundleTemplate;
}

 
 
 
void BundleTemplate::addDriverDecals(IObject* object) const
/* RECON: different 33:64881 */ {
    for (std::vector<TemplateInfo*>::const_iterator it = m_templateInfos.begin();
         it != m_templateInfos.end(); ++it)
    {
        TemplateInfo* info = *it;
        IObjectTemplate* objectTemplate = resolveTemplate(this, info);
        if (!objectTemplate)
            continue;

        const unsigned int classId = objectTemplate->getClassID();
        if (classId != CID_DecalTemplate || objectTemplate->getClassID() != classId)
            continue;

        if ((m_physicsFlags & 0x04u) == 0)
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Base/BundleTemplate.cpp", 124)
                << "Can only add static decals to objects with collision";
        }

        IPlayerControlObject* playerControlObject = 0;
        for (IObject* parent = object; parent && !playerControlObject;
             parent = parent->getParent())
        {
            playerControlObject = static_cast<IPlayerControlObject*>(
                parent->queryInterface(IID_IPlayerControlObject));
        }

        if (playerControlObject)
        {
            playerControlObject->setDriverDecalObject(object);
            playerControlObject->addDriverDecalTransformation(info->m_transformation);
        }
    }
}

bool BundleTemplate::makeScript(io::IStream* stream)
{
    if (SimpleObjectTemplate::makeScript(stream))
    {
        bool hasMembers = false;
        if (!m_templateInfos.empty())
            hasMembers = true;

        std::ostringstream separator;
        separator << "rem -------------------------------------" << std::endl;
        const std::string text = separator.str();

        if (hasMembers)
            stream->write(text.c_str(), static_cast<unsigned int>(text.length()));

        for (std::vector<TemplateInfo*>::iterator it = m_templateInfos.begin();
             it != m_templateInfos.end(); ++it)
        {
            const TemplateInfo* info = *it;
            makeMemberScript(info, stream);
        }

        if (hasMembers)
            stream->write(text.c_str(), static_cast<unsigned int>(text.length()));

        return true;
    }
    return false;
}

bool BundleTemplate::makeMemberScript(const TemplateInfo* info, io::IStream* stream)
{
    std::ostringstream out;
    IObjectTemplate* objectTemplate = objectTemplateManager->getTemplate(info->m_templateName);
    if (!objectTemplate)
        return false;
     
     
    if ((objectTemplate->getFlags() & 0x80u) == 0)
    {
        const bool firstFlagClear = (objectTemplate->getFlags() & 1u) == 0;  // [CHOSEN, not recovered] local name guessed
        if (firstFlagClear && (objectTemplate->getFlags() & 0x400u) == 0)
            return false;
    }

    out << "ObjectTemplate.addTemplate " << info->m_templateName << std::endl;
    if (info->m_transformation.m[12] < -0.001f || info->m_transformation.m[12] > 0.001f ||
        info->m_transformation.m[13] < -0.001f || info->m_transformation.m[13] > 0.001f ||
        info->m_transformation.m[14] < -0.001f || info->m_transformation.m[14] > 0.001f)
    {
        std::ostream& line = out << "ObjectTemplate.setPosition ";
        line << info->m_transformation.m[12] << '/';
        line << info->m_transformation.m[13] << '/';
        line << info->m_transformation.m[14] << std::endl;
    }
    const Vec3 rotation = getRotationAngles(info->m_transformation);  // [CHOSEN, not recovered] call to guessed helper
    if (rotation.x < -0.01f || rotation.x > 0.01f ||
        rotation.y < -0.01f || rotation.y > 0.01f ||
        rotation.z < -0.01f || rotation.z > 0.01f)
    {
        writeVector(out << "ObjectTemplate.setRotation ",  // [CHOSEN, not recovered] call to guessed helper
                    getRotationAngles(info->m_transformation)) << std::endl;  // [CHOSEN, not recovered] call to guessed helper
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

IObject* BundleTemplate::createObject() const { return new Bundle(this); }

bool BundleTemplate::readBinary(io::IStream* stream)
/* RECON: unverified 33:30038 */ {
    if (!SimpleObjectTemplate::readBinary(stream))
        return false;



    char buffer[304];  // [CHOSEN, not recovered] unused buffer for stack size
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        printf("%s %d %d %d\n", "readBinary", 0, 0, 0);
    readValue(stream, m_explodePartAtDestroy);

    int count;
    stream->read(&count, 4);
    for (int i = 0; i < count; ++i)
    {
        std::string name;
        io::read(stream, name);
        addTemplate(name);

        TemplateInfo* info = m_templateInfos[mActiveMemberId];
        stream->read(&info->m_inputId, 4);
        stream->read(&info->m_transformation, 64);
    }
    return true;
}

bool BundleTemplate::writeBinary(io::IStream* stream) const
{
    if (!SimpleObjectTemplate::writeBinary(stream))
        return false;


    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        printf("%s %d %d %d\n", "writeBinary", 0, 0, 0);
    bool explode = m_explodePartAtDestroy;
    stream->write(&explode, 1);

    int count = static_cast<int>(m_templateInfos.size());
    stream->write(&count, 4);
    for (std::vector<TemplateInfo*>::const_iterator it = m_templateInfos.begin();
         it != m_templateInfos.end(); ++it)
    {
        const TemplateInfo* info = *it;
        const unsigned int length = info->m_templateName.length();
        int lengthValue = static_cast<int>(length);
        stream->write(&lengthValue, 4);
        stream->write(info->m_templateName.data(), length);
        int inputId = info->m_inputId;
        stream->write(&inputId, 4);
        stream->write(&info->m_transformation, 64);
    }
    return true;
}

void BundleTemplate::addBundleChilds(IObject* object) const
/* RECON: different 33:48436 */ {
    char childId = 0;
    for (std::vector<TemplateInfo*>::const_iterator it = m_templateInfos.begin();
         it != m_templateInfos.end(); ++it, ++childId)
    {
        TemplateInfo* info = *it;
        IObjectTemplate* objectTemplate = resolveTemplate(this, info);
        if (!objectTemplate)
        {
#if !DEDICATED
             
             
             
             
            if (!isDedicated() && compareIgnoreCase(info->m_templateName.c_str(), "S_", 2) != 0)
                reportContentError("Game/Objects/Base/BundleTemplate.cpp", 213,
                    getName() + " addBundleChilds() template not found:" + info->m_templateName,
                    info->m_templateName);
#endif
            continue;
        }

        ISoundObjectTemplate* soundTemplate =
            static_cast<ISoundObjectTemplate*>(
                objectTemplate->queryInterface(IID_ISoundObjectTemplate));
        if (soundTemplate)
            soundTemplate->setRelativeTransformation(&info->m_transformation);

        IObject* child = objectTemplate->createObject();
        if (!child)
            continue;

        child->setChildId(childId);
        object->addChild(child);

        const IObjectTemplate* childObjectTemplate = child->getTemplate();
        ISimpleObjectTemplate* simpleTemplate = static_cast<ISimpleObjectTemplate*>(
            childObjectTemplate->queryInterface(IID_ISimpleObjectTemplate));
        if (simpleTemplate &&
            (childObjectTemplate->getFlags() & 0x1000u) != 0 &&
            !info->m_unknown50)
        {
            const Vec3 offset = simpleTemplate->getRelativePositionOffset();
            info->m_transformation.m[12] += offset.x;
            info->m_transformation.m[13] += offset.y;
            info->m_transformation.m[14] += offset.z;
            child->setRelativeTransformation(info->m_transformation);
            info->m_unknown50 = true;
        }
        else
            child->setRelativeTransformation(info->m_transformation);
        child->init();
    }
}

void* BundleTemplate::queryImplementation(unsigned int classId)
{
    void* self = this;
    if (classId == CID_BundleTemplate)
        return self;
    if (classId == CID_SimpleObjectTemplate)
        return self;
    return classId == CID_ObjectTemplate ? self : 0;
}

BundleTemplate::TemplateInfo*
BundleTemplate::createTemplateInfo(const std::string& templateName)
{
    return new TemplateInfo(templateName);
}

void BundleTemplate::addTemplate(const std::string& templateName)
/* RECON: unverified 33:32734 */ {
    if (templateName.substr(0, 2) == "S_")
    {
        char buffer[288];  // [CHOSEN, not recovered] unused buffer for stack size
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            printf("%s %d %d %d\n", "addTemplate", 0, 0, 0);
        for (unsigned int i = 0; i < m_templateInfos.size(); ++i)
        {
            if (compareIgnoreCase(m_templateInfos[i]->m_templateName.c_str(),
                                  templateName.c_str()) == 0)
            {
                mActiveMemberId = static_cast<int>(i);
                return;
            }
        }
    }

    m_templateInfos.push_back(createTemplateInfo(templateName));
    mActiveMemberId = static_cast<int>(m_templateInfos.size()) - 1;
}

void BundleTemplate::removeTemplate(int index)
/* RECON: different 33:45576 */ {
    std::vector<TemplateInfo*>::iterator it = m_templateInfos.begin();
    std::vector<TemplateInfo*>::iterator end = m_templateInfos.end();
    int i = 0;

    while (it != end && i != index)
    {
        ++it;
        ++i;
    }

    if (it == end)
        return;
    if (*it)
        delete *it;
    m_templateInfos.erase(it);
}

std::string BundleTemplate::getTemplate(int index) const
{
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return std::string();
    return m_templateInfos[index]->m_templateName;
}

std::string BundleTemplate::listTemplates() const
{
    std::string result;
    std::vector<TemplateInfo*>::const_iterator it;
    int i = 0;
    for (it = m_templateInfos.begin(); it != m_templateInfos.end(); ++it, ++i)
    {
        std::ostringstream line;
        line << i << " " << (*it)->m_templateName << std::endl;
        result += line.str();
    }
    return result;
}

int BundleTemplate::getNoTemplates() const
{
    return static_cast<int>(m_templateInfos.size());
}

void BundleTemplate::setTransformation(const Mat4& transformation, int index)
{
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return;
    TemplateInfo* info = m_templateInfos[index];
    const float* source = transformation.m;
    setRow(info->m_transformation.m, source[0], source[1], source[2], source[3]);
    setRow(info->m_transformation.m + 4, source[4], source[5], source[6], source[7]);
    setRow(info->m_transformation.m + 8, source[8], source[9], source[10], source[11]);
    setRow(info->m_transformation.m + 12, source[12], source[13], source[14], source[15]);
}

const Mat4& BundleTemplate::getTransformation(int index) const
/* RECON: different 33:67148 */ {
     
    return m_templateInfos[index]->m_transformation;
}

void BundleTemplate::renameChildTemplate(
    const std::string& from,
    const std::string& to)
{
    std::string name;
    for (std::vector<TemplateInfo*>::iterator it = m_templateInfos.begin();
         it != m_templateInfos.end(); ++it)
    {
        TemplateInfo* info = *it;
        if (compareIgnoreCase(info->m_templateName.c_str(), from.c_str()) == 0)
        {
            info->m_templateName = to;
            info->m_template = WeakPtr<IObjectTemplate>(0);
        }
    }
}

void BundleTemplate::setInputId(int inputId, int index)
{
    if (index >= 0 && index < static_cast<int>(m_templateInfos.size()))
        m_templateInfos[index]->m_inputId = inputId;
}

void BundleTemplate::setPosition(const Vec3& position, int index)
/* RECON: different 33:65757 */ {
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return;

    TemplateInfo* info = m_templateInfos[index];
    info->m_transformation.m[12] = position.x;
    info->m_transformation.m[13] = position.y;
    info->m_transformation.m[14] = position.z;
}

void BundleTemplate::setRotation(const Vec3& rotation, int index)
/* RECON: different 33:63970 */ {
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return;
    setRotationZXY(
        m_templateInfos[index]->m_transformation,
        -rotation.z,
        -rotation.y,
        -rotation.x);
}

void BundleTemplate::clearTemplateList()
{
     
     
    m_templateInfos.clear();
}

Vec3 BundleTemplate::getRotation(int index) const
/* RECON: unverified */ {
    Vec3 result(0.0f, 0.0f, 0.0f);
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return result;

    float a;
    float b;
    float c;
    getRotationZXY(m_templateInfos[index]->m_transformation, a, b, c);
    result.x = -c;
    result.y = -b;
    result.z = -a;
    return result;
}

Vec3 BundleTemplate::getPosition(int index) const
/* RECON: unverified */ {
    Vec3 result(0.0f, 0.0f, 0.0f);
    if (index < 0 || index >= static_cast<int>(m_templateInfos.size()))
        return result;

    const Mat4& transform = m_templateInfos[index]->m_transformation;
    result.x = transform.m[12];
    result.y = transform.m[13];
    result.z = transform.m[14];
    return result;
}

void BundleTemplate::setActiveTemplate(int index)
/* RECON: unverified 33:62873 */ {
    if (index >= 0 && index < static_cast<int>(m_templateInfos.size()))
        mActiveMemberId = index;
}

 
ObjectTemplate* BundleTemplate::addSoundTemplate(const std::string& name)
{
    ObjectTemplate* soundTemplate = SimpleObjectTemplate::addSoundTemplate(name);
    addTemplate(makeSoundTemplateName(name));     
    return soundTemplate;
}

}  
}  
}  
