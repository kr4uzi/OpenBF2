#line 1 "Scene/Object/ToolObject/ModuleToolObject.cpp"
 
 
 
#include "../../../Core/ConsoleObjectMacro.h"
#include "../ObjectTemplateUtil.h"                         
#include "../ObjectTypes/Base/ObjectTemplateManager.h"     
#include "../ObjectManager.h"                              
#include "ObjectTemplateAdm.h"
#include "../../../Game/Objects/IObject.h"                 

#include <sstream>
#include <string>

namespace dice {
namespace hfe {
namespace tool {

namespace {
 
const char* const kToolObjectConsoleTag = "tool.moduleToolObject";
bool consoleSaveAllObjects(std::string path)
{ return objectTemplateAdm.saveAllObjects(path, false, false, false); }
bool consoleLoadAllObjects(std::string file)
{ return objectTemplateAdm.loadAllObjects(file, "level/"); }
Vec3 consoleSetObjectToGround(world::IObject_ptrproxy object)
{ return objectTemplateAdm.setObjectToGround(object.ptr); }
bool consoleSaveTemplate(const world::IObjectTemplate* objectTemplate)
{ return objectTemplateAdm.saveTemplate(objectTemplate, "object/"); }
bool consoleSaveAllTemplates()
{ return objectTemplateAdm.saveAllTemplates(ObjectTemplateAdm::mDefaultSaveObjectTemplateFile); }
bool consoleLoadAllTemplates()
{ return objectTemplateAdm.loadAllTemplates("ObjectTemplates.con", "object/"); }
bool consoleSaveAllTemplatesAndObjects()
{
    return objectTemplateAdm.saveAllTemplatesAndObjects(ObjectTemplateAdm::mDefaultSaveObjectFile,
                                                       ObjectTemplateAdm::mDefaultSaveObjectTemplateFile);
}
bool consoleLoadAllTemplatesAndObjects()
{ return objectTemplateAdm.loadAllTemplatesAndObjects("Objects.con", "level/", "ObjectTemplates.con", "object/"); }
void consoleQuickReloadTemplate(world::IObjectTemplate_ptrproxy objectTemplate)
{ objectTemplateAdm.quickReloadTemplate(objectTemplate.ptr); }
void consoleQuickReloadActiveTemplate()
{ objectTemplateAdm.quickReloadActiveTemplate(world::objectTemplateManager->getActiveObjectTemplate()); }
std::string consoleGetActiveLayer() { return ObjectTemplateAdm::mActiveLayer; }
int consoleGetActiveLayerId() { return ObjectTemplateAdm::mActiveLayerId; }
void consoleRenameLayer(std::string name, std::string existing = ObjectTemplateAdm::mActiveLayer)
{ objectTemplateAdm.renameLayer(name, existing); }
int consoleSaveTemplateTreeStructure(std::string name, std::string path)
{ return objectTemplateAdm.saveTemplateTreeStructure(name, path); }
int consoleSaveFolderToArchive(std::string path, bool first, bool second)
{ return objectTemplateAdm.saveFolderToArchive(path, first, second); }
world::IObjectTemplate_ptrproxy consoleGetActiveObjectTemplate()
{
    world::IObjectTemplate_ptrproxy result;
    result.ptr = world::objectTemplateManager->getActiveObjectTemplate();
    return result;
}
world::IObject_ptrproxy consoleGetActiveObject()
{ return world::IObject_ptrproxy(world::objectManager->getActiveObject()); }
}  

BF2_CONSOLE_OBJECT("Object", 2, 0)

 
 
 
namespace {
 
 
 
class ConsoleClass125 : public ::dice::hfe::ConsoleObjectBaseImpl
{
public:
    ConsoleClass125()
    {
        m_objectName     = ::dice::hfe::consoleDefaultName();
        m_access         = ::dice::hfe::consoleDefaultAccess();
        m_category       = ::dice::hfe::consoleDefaultCategory();
        m_functionName   = "create";
        m_type           = 0;
        m_minNoArgs      = 0;
        m_maxNoArgs      = 3;
        m_returnType     = "world::IObject_ptrproxy";
        m_hasReturnValue = false;
        m_isDynamic      = false;                                     
        m_argTypes[0]    = "world::IObjectTemplate_ptrproxy";
        m_argTypes[1]    = "Vec3";
        m_argTypes[2]    = "Vec3";
        for (int i = 0; i < 3; ++i)
            m_argNeedsConversion[i] = (std::string(m_argTypes[i]) == "std::string") ? 0 : -1;
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);
    }
    virtual bool isObjectActive() const { return true; }
     
     
    virtual void executeObjectMethod()
    {
        world::IObject* object;
        switch (m_argCount)
        {
        case 0:
            m_hasReturnValue = true;
            object = objectTemplateAdm.createObject(world::objectTemplateManager->getActiveObjectTemplate());
            break;
        case 1: {
            const world::IObjectTemplate_ptrproxy objectTemplate = BF2_CC_ARG(world::IObjectTemplate_ptrproxy, 0);
            m_hasReturnValue = true;
            object = objectTemplateAdm.createObject(objectTemplate.ptr);
            break;
        }
        case 2: {
            const world::IObjectTemplate_ptrproxy objectTemplate = BF2_CC_ARG(world::IObjectTemplate_ptrproxy, 0);
            const Vec3 position = BF2_CC_ARG(Vec3, 1);
            m_hasReturnValue = true;
            object = objectTemplateAdm.createObject(objectTemplate.ptr, position);
            break;
        }
        case 3: {
            const world::IObjectTemplate_ptrproxy objectTemplate = BF2_CC_ARG(world::IObjectTemplate_ptrproxy, 0);
            const Vec3 position = BF2_CC_ARG(Vec3, 1);
            const Vec3 rotation = BF2_CC_ARG(Vec3, 2);
            m_hasReturnValue = true;
            object = objectTemplateAdm.createObject(objectTemplate.ptr, position, rotation);
            break;
        }
        default:
            return;
        }
        m_returnValue.ptr = object;
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        BF2_CC_CONVERT(world::IObjectTemplate_ptrproxy, 1)
        BF2_CC_CONVERT(Vec3, 2)
        BF2_CC_CONVERT(Vec3, 3)
    }
    BF2_CC_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
private:
    world::IObject_ptrproxy m_returnValue;                
};
static ConsoleClass125 s_consoleClass125;
}  

 
 
 
 
namespace {
class ConsoleClassObjectActive : public ::dice::hfe::ConsoleObjectBaseImpl
{
public:
    ConsoleClassObjectActive()
    {
        m_objectName     = ::dice::hfe::consoleDefaultName();
        m_access         = ::dice::hfe::consoleDefaultAccess();
        m_category       = ::dice::hfe::consoleDefaultCategory();
        m_functionName   = "active";
        m_type           = 1;
        m_minNoArgs      = 0;
        m_maxNoArgs      = 1;
        m_returnType     = "world::IObject_ptrproxy";
        m_hasReturnValue = false;
        m_isDynamic      = false;
        m_argTypes[0]    = "world::IObject_ptrproxy";
        m_argNeedsConversion[0] = (std::string(m_argTypes[0]) == "std::string") ? 0 : -1;
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);
    }
    virtual bool isObjectActive() const { return true; }
    virtual void executeObjectMethod()
    {
        if (m_argCount == 1)
        {
            m_hasReturnValue = false;
            objectTemplateAdm.setActiveObject(BF2_CC_ARG(world::IObject_ptrproxy, 0).ptr);
        }
        else if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue.ptr = world::objectManager->getActiveObject();
        }
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static world::IObject_ptrproxy s;
            std::istringstream in(value);
            in >> s;
            m_args[0] = reinterpret_cast<std::string*>(&s);
        }
    }
    BF2_CC_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
private:
    world::IObject_ptrproxy m_returnValue;
};
static ConsoleClassObjectActive s_consoleClassObjectActive;
}  

 
 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(info, objectTemplateAdm.getObjectInfo, std::string, true,
                                         world::IObject_ptrproxy,
                                         world::objectManager->getActiveObject(), kToolObjectConsoleTag)

 
 
namespace {
class ConsoleClassObjectDelete : public ::dice::hfe::ConsoleObjectBaseImpl
{
public:
    ConsoleClassObjectDelete()
    {
        m_objectName     = ::dice::hfe::consoleDefaultName();
        m_access         = ::dice::hfe::consoleDefaultAccess();
        m_category       = ::dice::hfe::consoleDefaultCategory();
        m_functionName   = "delete";
        m_type           = 0;
        m_minNoArgs      = 0;
        m_maxNoArgs      = 1;
        m_returnType     = "void";
        m_hasReturnValue = false;
        m_isDynamic      = false;
        m_argTypes[0]    = "world::IObject_ptrproxy";
        m_argNeedsConversion[0] = (std::string(m_argTypes[0]) == "std::string") ? 0 : -1;
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);
    }
    virtual bool isObjectActive() const { return true; }
    virtual void executeObjectMethod()
    {
        m_hasReturnValue = false;
        world::IObject* object = (m_argCount == 1)
            ? BF2_CC_ARG(world::IObject_ptrproxy, 0).ptr
            : world::objectManager->getActiveObject();
        objectTemplateAdm.deleteObject(object);
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static world::IObject_ptrproxy s;
            std::istringstream in(value);
            in >> s;
            m_args[0] = reinterpret_cast<std::string*>(&s);
        }
    }
    BF2_CC_NO_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
};
static ConsoleClassObjectDelete s_consoleClassObjectDelete;
}  

 
 
BF2_CONSOLE_METHOD_0_DISCARD_STATIC_ACTIVE(deleteAll, objectTemplateAdm.deleteAllObjects,
                                          std::string, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(list, objectTemplateAdm.listObjects,
                                       std::string, true, kToolObjectConsoleTag)

 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(printScript, objectTemplateAdm.printObjectCreationScript,
                                         std::string, true, world::IObject_ptrproxy,
                                         world::objectManager->getActiveObject(), kToolObjectConsoleTag)

 
 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(listObjectsOfTemplate, objectTemplateAdm.listObjectsOfTemplate,
                                         std::string, true, world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(),
                                         kToolObjectConsoleTag)

 
 
 
 
 
#define BF2_TOOL_OBJECT_MESSAGE_ROW(ClassName, fnLiteral, admTarget)                               \
namespace {                                                                                        \
class ClassName : public ::dice::hfe::ConsoleObjectBaseImpl                                        \
{                                                                                                  \
public:                                                                                            \
    ClassName()                                                                                    \
    {                                                                                              \
        m_objectName     = ::dice::hfe::consoleDefaultName();                                      \
        m_access         = ::dice::hfe::consoleDefaultAccess();                                    \
        m_category       = ::dice::hfe::consoleDefaultCategory();                                  \
        m_functionName   = (fnLiteral);                                                            \
        m_type           = 0;                                                                      \
        m_minNoArgs      = 0;                                                                      \
        m_maxNoArgs      = 1;                                                                      \
        m_returnType     = "void";                                                                 \
        m_hasReturnValue = false;                                                                  \
        m_isDynamic      = false;                                         \
        m_argTypes[0]    = "world::IObject_ptrproxy";                                              \
        m_argNeedsConversion[0] = (std::string(m_argTypes[0]) == "std::string") ? 0 : -1;         \
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);                    \
    }                                                                                              \
    virtual bool isObjectActive() const { return true; }                                           \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount == 0)                                                                       \
        {                                                                                          \
            m_hasReturnValue = false;                                                              \
            objectTemplateAdm.admTarget(world::objectManager->getActiveObject());                  \
        }                                                                                          \
        else if (m_argCount == 1)                                                                  \
        {                                                                                          \
            m_hasReturnValue = false;                                                              \
            objectTemplateAdm.admTarget(BF2_CC_ARG(world::IObject_ptrproxy, 0).ptr);               \
        }                                                                                          \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        if (index == 1)                                                                            \
        {                                                                                          \
            static world::IObject_ptrproxy s;                                                      \
            std::istringstream in(value);                                                          \
            in >> s;                                                                               \
            m_args[0] = reinterpret_cast<std::string*>(&s);                                        \
        }                                                                                          \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static ClassName s_##ClassName;                                                                    \
}

BF2_TOOL_OBJECT_MESSAGE_ROW(ConsoleClass138, "start",      start)
BF2_TOOL_OBJECT_MESSAGE_ROW(ConsoleClass139, "stop",       stop)
BF2_TOOL_OBJECT_MESSAGE_ROW(ConsoleClass140, "forceStart", forceStart)
BF2_TOOL_OBJECT_MESSAGE_ROW(ConsoleClass141, "forceStop",  forceStop)
#undef BF2_TOOL_OBJECT_MESSAGE_ROW

 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(saveAll, consoleSaveAllObjects, bool, true, std::string,
                                        ObjectTemplateAdm::mDefaultSaveObjectFile, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(loadAll, consoleLoadAllObjects, bool, true, std::string,
                                        std::string("Objects.con"), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_1_RET_STATIC_ACTIVE(setObjectToGround, consoleSetObjectToGround, Vec3, true,
                                       world::IObject_ptrproxy, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_1_RET_STATIC_ACTIVE(getGroundPos, objectTemplateAdm.getGroundPos, Vec3, true,
                                       Vec3, kToolObjectConsoleTag)

 
 
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 0)

 
 
 
namespace {
class ConsoleClass150 : public ::dice::hfe::ConsoleObjectBaseImpl
{
public:
    ConsoleClass150()
    {
        m_objectName     = ::dice::hfe::consoleDefaultName();
        m_access         = ::dice::hfe::consoleDefaultAccess();
        m_category       = ::dice::hfe::consoleDefaultCategory();
        m_functionName   = "active";
        m_type           = 1;
        m_minNoArgs      = 0;
        m_maxNoArgs      = 1;
        m_returnType     = "world::IObjectTemplate_ptrproxy";
        m_hasReturnValue = false;
        m_isDynamic      = false;                                     
        m_argTypes[0]    = "world::IObjectTemplate_ptrproxy";
        m_argNeedsConversion[0] = (std::string(m_argTypes[0]) == "std::string") ? 0 : -1;
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);
    }
    virtual bool isObjectActive() const { return true; }
    virtual void executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue.ptr = world::objectTemplateManager->getActiveObjectTemplate();
        }
        else if (m_argCount == 1)
        {
            m_hasReturnValue = false;
            objectTemplateAdm.setActiveObjectTemplate(BF2_CC_ARG(world::IObjectTemplate_ptrproxy, 0).ptr);
        }
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static world::IObjectTemplate_ptrproxy s;
            std::istringstream in(value);
            in >> s;
            m_args[0] = reinterpret_cast<std::string*>(&s);
        }
    }
    BF2_CC_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
private:
    world::IObjectTemplate_ptrproxy m_returnValue;        
};
static ConsoleClass150 s_consoleClass150;
}  

namespace {
void consoleObjectTemplateActiveSafe(const std::string& className, world::IObjectTemplate_ptrproxy tmpl)
{
    objectTemplateAdm.setActiveObjectTemplate(className, tmpl.ptr);
}
}  
BF2_CONSOLE_METHOD_2(activeSafe, consoleObjectTemplateActiveSafe, std::string, world::IObjectTemplate_ptrproxy, kToolObjectConsoleTag)

 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(info, objectTemplateAdm.getObjectTemplateInfo, std::string, true,
                                         world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)

 
 
namespace {
class ConsoleClassObjectTemplateDelete : public ::dice::hfe::ConsoleObjectBaseImpl
{
public:
    ConsoleClassObjectTemplateDelete()
    {
        m_objectName     = ::dice::hfe::consoleDefaultName();
        m_access         = ::dice::hfe::consoleDefaultAccess();
        m_category       = ::dice::hfe::consoleDefaultCategory();
        m_functionName   = "delete";
        m_type           = 0;
        m_minNoArgs      = 0;
        m_maxNoArgs      = 1;
        m_returnType     = "void";
        m_hasReturnValue = false;
        m_isDynamic      = false;
        m_argTypes[0]    = "world::IObjectTemplate_ptrproxy";
        m_argNeedsConversion[0] = (std::string(m_argTypes[0]) == "std::string") ? 0 : -1;
        ::dice::hfe::consoleBindingList(kToolObjectConsoleTag).push_back(this);
    }
    virtual bool isObjectActive() const { return true; }
    virtual void executeObjectMethod()
    {
        m_hasReturnValue = false;
        const world::IObjectTemplate* objectTemplate = (m_argCount == 1)
            ? BF2_CC_ARG(world::IObjectTemplate_ptrproxy, 0).ptr
            : world::objectTemplateManager->getActiveObjectTemplate();
        objectTemplateAdm.deleteTemplate(objectTemplate);
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static world::IObjectTemplate_ptrproxy s;
            std::istringstream in(value);
            in >> s;
            m_args[0] = reinterpret_cast<std::string*>(&s);
        }
    }
    BF2_CC_NO_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
};
static ConsoleClassObjectTemplateDelete s_consoleClassObjectTemplateDelete;
}  

 
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(update, objectTemplateAdm.updateTemplate, void, true,
                                             world::IObjectTemplate_ptrproxy,
                                             world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(updateAll, objectTemplateAdm.updateAllTemplates, true, kToolObjectConsoleTag)
 
 
 
 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(list, objectTemplateAdm.listTemplates, std::string, true,
                                        std::string, std::string(), kToolObjectConsoleTag)
 
 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(printScript, objectTemplateAdm.printTemplateCreationScript,
                                         std::string, true, world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(),
                                         kToolObjectConsoleTag)

 
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(saveAll, consoleSaveAllTemplates, bool, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(save, consoleSaveTemplate, bool, true,
                                         world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(loadAll, consoleLoadAllTemplates, bool, true, kToolObjectConsoleTag)

 
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(type, objectTemplateAdm.getTemplateType, std::string, true,
                                         world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(),
                                         kToolObjectConsoleTag)

BF2_CONSOLE_OBJECT("Editor", 2, 0)
 
BF2_CONSOLE_METHOD_1_RET_STATIC_ACTIVE(saveAllUsedTemplates, objectTemplateAdm.saveAllUsedTemplates,
                                       bool, true, std::string, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_DISCARD_STATIC_ACTIVE(deleteAllObjects, objectTemplateAdm.deleteAllObjects,
                                          std::string, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(listObjects, objectTemplateAdm.listObjects,
                                       std::string, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(getActiveObjectTemplate, consoleGetActiveObjectTemplate,
                                       world::IObjectTemplate_ptrproxy, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(getActiveObject, consoleGetActiveObject,
                                       world::IObject_ptrproxy, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(saveAllTemplates, consoleSaveAllTemplates, bool, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(saveAllObjects, consoleSaveAllObjects, bool, true, std::string,
                                        ObjectTemplateAdm::mDefaultSaveObjectFile, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(saveAllSpawners, objectTemplateAdm.saveAllSpawners,
                                       bool, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_3_STATIC_ACTIVE(saveSpawners, objectTemplateAdm.saveSpawners, true,
                                   bool, bool, bool, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(saveAllTemplatesAndObjects, consoleSaveAllTemplatesAndObjects,
                                       bool, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(loadAllObjects, consoleLoadAllObjects, bool, true, std::string,
                                        std::string("Objects.con"), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(loadAllTemplatesAndObjects, consoleLoadAllTemplatesAndObjects,
                                       bool, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(listAllVehicles, objectTemplateAdm.listAllVehicles,
                                       std::string, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(updateAllTemplates, objectTemplateAdm.updateAllTemplates, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_VALUE(listTemplates, objectTemplateAdm.listTemplates, std::string, true,
                                        std::string, std::string(), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(setActiveObject, objectTemplateAdm.setActiveObject,
                                             world::IObject_ptrproxy, true, world::IObject_ptrproxy,
                                             world::objectManager->getActiveObject(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(setActiveObjectTemplate, objectTemplateAdm.setActiveObjectTemplate,
                                             world::IObjectTemplate_ptrproxy, true, world::IObjectTemplate_ptrproxy,
                                             world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(deleteTemplate, objectTemplateAdm.deleteTemplate, void, true,
                                             world::IObjectTemplate_ptrproxy,
                                             world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(updateTemplate, objectTemplateAdm.updateTemplate, void, true,
                                             world::IObjectTemplate_ptrproxy,
                                             world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(deleteObject, objectTemplateAdm.deleteObject, void, true,
                                             world::IObject_ptrproxy,
                                             world::objectManager->getActiveObject(), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(printTemplateCreationScript, objectTemplateAdm.printTemplateCreationScript,
                                         std::string, true, world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(printObjectCreationScript, objectTemplateAdm.printObjectCreationScript,
                                         std::string, true, world::IObject_ptrproxy,
                                         world::objectManager->getActiveObject(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_RET_STATIC_ACTIVE(listObjectsOfTemplate, objectTemplateAdm.listObjectsOfTemplate,
                                         std::string, true, world::IObjectTemplate_ptrproxy,
                                         world::objectTemplateManager->getActiveObjectTemplate(), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(start, objectTemplateAdm.start, void, true, world::IObject_ptrproxy,
                                             world::objectManager->getActiveObject(), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_DISCARD_STATIC_ACTIVE(stop, objectTemplateAdm.stop, void, true, world::IObject_ptrproxy,
                                             world::objectManager->getActiveObject(), kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(quickReloadTemplate, consoleQuickReloadTemplate, true,
                                   world::IObjectTemplate_ptrproxy, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(quickReloadActiveTemplate, consoleQuickReloadActiveTemplate, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_2_DISCARD_STATIC_ACTIVE(saveTemplateToFile, objectTemplateAdm.saveTemplateToFile,
                                          bool, true, std::string, std::string, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(saveAllEffects, objectTemplateAdm.saveAllEffects, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_3_RET_ACTIVE(saveFolderToArchive, consoleSaveFolderToArchive, int, true,
                                std::string, bool, bool, kToolObjectConsoleTag)

 
 
struct ObjectTemplateAdmConsoleAccess
{
    static bool saveVehicles() { return objectTemplateAdm.m_flag1; }
    static void saveVehicles(bool value) { objectTemplateAdm.m_flag1 = value; }
    static bool showEntryPoints() { return objectTemplateAdm.m_flag0; }
};
 
BF2_CONSOLE_PROPERTY_STATIC(saveVehicles, bool, ObjectTemplateAdmConsoleAccess::saveVehicles(),
                             ObjectTemplateAdmConsoleAccess::saveVehicles, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_2_RET(saveTemplateTreeStructure, consoleSaveTemplateTreeStructure, int,
                         std::string, std::string, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(listMeshes, objectTemplateAdm.listMeshes, std::string, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(listTextures, objectTemplateAdm.listTextures, std::string, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(deleteAllLayers, objectTemplateAdm.deleteAllLayers, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(getActiveLayer, consoleGetActiveLayer, std::string, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(getActiveLayerId, consoleGetActiveLayerId, int, true, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_RET_STATIC_ACTIVE(listLayers, objectTemplateAdm.listLayers, std::string, true, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(setActiveLayer, objectTemplateAdm.setActiveLayer, true,
                                    std::string, std::string(DefaultLayer), kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(setActiveLayerId, objectTemplateAdm.setActiveLayerId, true, int, 0, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(removeLayer, objectTemplateAdm.removeLayer, true,
                                    std::string, ObjectTemplateAdm::mActiveLayer, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(hideLayer, objectTemplateAdm.hideLayer, true,
                                    std::string, ObjectTemplateAdm::mActiveLayer, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_0_1_STATIC_VALUE(showLayer, objectTemplateAdm.showLayer, true,
                                    std::string, ObjectTemplateAdm::mActiveLayer, kToolObjectConsoleTag)
BF2_CONSOLE_METHOD_1_2_STATIC_ACTIVE(renameLayer, consoleRenameLayer, true,
                                     std::string, std::string, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(createNewLayer, objectTemplateAdm.createNewLayer, true, std::string, kToolObjectConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(createNewLayer, objectTemplateAdm.createNewLayer, true, std::string, kToolObjectConsoleTag)
 
BF2_CONSOLE_PROPERTY_STATIC(ShowEntryPoints, bool, ObjectTemplateAdmConsoleAccess::showEntryPoints(),
                             objectTemplateAdm.setShowEntryPoints, kToolObjectConsoleTag)

 
ConsoleObjectList& toolObjectConsoleObjects()
{
    return consoleBindingList(kToolObjectConsoleTag);
}

}  
}  
}  
