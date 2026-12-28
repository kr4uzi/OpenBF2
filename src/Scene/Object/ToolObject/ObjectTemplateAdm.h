/* RECON: partial */ #line 1 "Scene/Object/ToolObject/ObjectTemplateAdm.h"
 
 
 
 

#ifndef SCENE_OBJECT_TOOLOBJECT_OBJECTTEMPLATEADM_H      
#define SCENE_OBJECT_TOOLOBJECT_OBJECTTEMPLATEADM_H

#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace io {
extern const unsigned int IID_IMemStream;
}
}
}

#include "../../../Core/Ids.h"
#include "../../../Core/SmartItf.h"
#include "../../../Math/Vec3.h"
#include "../../../Math/Mat4.h"

namespace dice {
namespace hfe {

namespace world {
class IObject;
class IObjectTemplate;
extern const unsigned int IID_ICameraObject;
extern const unsigned int IID_IPlayerControlObject;
extern const unsigned int CID_SpringTemplate;
extern const unsigned int CID_FloatingBundleTemplate;
extern const unsigned int CID_EngineTemplate;
extern const unsigned int CID_EffectBundleTemplate;
extern const unsigned int CID_WheelEffectBundleTemplate;
extern const unsigned int CID_AirDraftEffectBundleTemplate;
extern const unsigned int CID_GroundEffectBundleTemplate;
extern const unsigned int CID_WingTemplate;
}
namespace io { class IMemStream; class IStream; class File; }
template <typename T> class StringHash;

namespace tool {

extern const char* const DefaultLayer;                

class ObjectTemplateAdm
{
public:
    struct Layer
    {
        Layer() : hidden(false) /* RECON: unverified */ {}
        Layer(const std::string& n) : name(n), hidden(false) /* RECON: unverified */ {}

        std::string name;                             
        bool        hidden;                           
    };

    ObjectTemplateAdm();
    ~ObjectTemplateAdm();

     
     
     
     
     
     
     
    world::IObject* createObject(const world::IObjectTemplate* objectTemplate, const Vec3& position,
                                 const Vec3& rotation);
    world::IObject* createObject(const world::IObjectTemplate* objectTemplate, const Vec3& position);    
    world::IObject* createObject(const world::IObjectTemplate* objectTemplate);                          

     
     
     
    bool activateObject(world::IObject* object, bool toggle);
    void setActiveObject(world::IObject* object);     

     
     
    world::IObjectTemplate* setActiveObjectTemplate(const world::IObjectTemplate* objectTemplate);
    void setActiveObjectTemplate(const std::string& className, const world::IObjectTemplate* objectTemplate);

     
    world::IObject* getObjectFromName(const std::string& name);
     
    const world::IObjectTemplate* getTemplateFromName(const std::string& name);

     
     
     
    void start(world::IObject* object);
    void stop(world::IObject* object);
    void forceStart(world::IObject* object);
    void forceStop(world::IObject* object);

     
     
     
     
     
    std::string getTemplateType(const world::IObjectTemplate* objectTemplate);
    std::string getObjectTemplateInfo(const world::IObjectTemplate* objectTemplate);
    std::string getObjectInfo(const world::IObject* object);
    std::string listObjectsOfTemplate(const world::IObjectTemplate* objectTemplate);

     
     
     
    std::string printObjectCreationScript(world::IObject* object);
    std::string printTemplateCreationScript(const world::IObjectTemplate* objectTemplate);

     
     
     
    void deleteObject(world::IObject* object);
    void deleteTemplate(const world::IObjectTemplate* objectTemplate);

    std::string listMeshes();
    std::string listTextures();
    std::string listObjects();
    std::string listTemplates(const std::string& prefix);
    void deleteAllTemplates();
    void deleteAllObjects();

    bool saveTemplate(const world::IObjectTemplate*, const std::string&);
    bool saveAllUsedTemplates(const std::string&) const;
    bool saveVehicleTemplate(const world::IObjectTemplate*, const std::string&);
    bool saveTemporaryVehicleTemplate(const world::IObjectTemplate*, const std::string&);
    void saveTemplateHierarchy(io::IStream*, const world::IObjectTemplate*, StringHash<std::string>&);
    int getTemplateCategory(const world::IObjectTemplate*);
    void saveTemplateHierarchy2(io::IStream*, io::IStream*, io::IStream*,
                               const world::IObjectTemplate*, StringHash<std::string>&);
    void saveVehiclesTemplateHierarchy(io::IStream*, const world::IObjectTemplate*, StringHash<std::string>&);
    bool saveTemplateToFile(const std::string& templateName, const std::string&);
    bool saveAllSpawnTemplates(const std::string&, bool spawnPoints, bool objectSpawners, bool controlPoints);
    std::string listAllVehicles();
     
    Vec3 setObjectToGround(world::IObject*);
    Vec3 getGroundPos(const Vec3&);
    bool saveAllTemplates(const std::string&);
    bool saveAllObjects(const std::string&, bool spawnPoints, bool objectSpawners, bool controlPoints);
    bool saveAllSpawners();
    void saveSpawners(bool spawnPoints, bool objectSpawners, bool controlPoints);
    bool saveAllTemplatesAndObjects(const std::string& objects, const std::string& templates);
    bool loadAllObjects(const std::string& file, const std::string& path);
    bool loadAllTemplates(const std::string& file, const std::string& path);
    bool loadAllTemplatesAndObjects(const std::string&, const std::string&,
                                   const std::string&, const std::string&);
    void updateTemplate(const world::IObjectTemplate*);
    void updateAllTemplates();
    Mat4 getMoveObjectToCameraMatrix(world::IObject*);

    void deleteAllLayers();
    int getLayerId(const std::string& name);
    bool getLayerName(int id, std::string& name);
    void setActiveLayer(const std::string& name);
    void setActiveLayerId(int id);
    std::string listLayers();
    void createNewLayer(const std::string& name);
    void removeLayer(const std::string& name);
     
    void renameLayer(const std::string& name, const std::string& existing);
    void hideLayer(const std::string& name);
    void showLayer(const std::string& name);
    void activateNextLayer();
    bool isLayerHidden(int id);

    void quickReloadTemplate(const world::IObjectTemplate*);
    void quickReloadActiveTemplate(const world::IObjectTemplate*);
    bool setShowEntryPoints(bool);
    void saveAllEffects();
    int restoreFolderFromArchive(const std::string&);
    void saveTreeStructure(io::IStream*, const world::IObjectTemplate*, int depth);
    int saveTemplateTreeStructure(const std::string& templateName, const std::string& file);
    int saveFolderToArchive(const std::string&, bool, bool);
    int addArchiveFiles(const std::string&, std::vector<std::string>&, bool);

    static std::string mActiveLayer;
    static int mActiveLayerId;
    static std::string mDefaultSaveObjectFile;
    static std::string mDefaultSaveObjectTemplateFile;

private:
    friend struct ObjectTemplateAdmConsoleAccess;
     
    void initMemStream();

    unsigned char m_flag0;                            
    unsigned char m_flag1;                            
    Layer         m_layers[128];                      
    SmartItf<io::IMemStream, &io::IID_IMemStream> m_memStream;  
};

 
 
extern ObjectTemplateAdm objectTemplateAdm;

}  
}  
}  

#endif  
