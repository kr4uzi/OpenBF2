#line 1 "AI/AIInterface/BFKnowledge/KitTemplateManager.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_KITTEMPLATEMANAGER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_KITTEMPLATEMANAGER_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "AIAdapterTypes.h"

namespace dice {
namespace hfe {

class IBase;

namespace ai {

class KitTemplate;

class IKitTemplateManager
{
public:
    IKitTemplateManager();
    virtual IKitTemplate* getTemplate(KitType type) const = 0;
    virtual const std::vector<IKitTemplate*>& getAllTemplates() const = 0;
    virtual bool reset() = 0;

     
    virtual ~IKitTemplateManager();
};

class KitTemplateManager : public IKitTemplateManager
{
public:
    KitTemplateManager();
    virtual ~KitTemplateManager();

    virtual IKitTemplate* getTemplate(KitType type) const;
    virtual const std::vector<IKitTemplate*>& getAllTemplates() const;
    virtual bool reset();

    std::string create(std::string name, KitType type);
    void setActive(std::string name);
    std::string getActive();
    KitTemplate* getActiveTemplate() const;
    KitTemplate* getTemplate(const std::string& name) const;
    void getAllUsedTemplates(std::list<KitTemplate*>& templates) const;
    std::string getWorkingFileAndPath(KitTemplate* kit) const;
    void getAllUsedTemplateFiles(std::list<std::string>& files) const;

    static KitTemplateManager* m_instance;       

private:
       
     
     
      std::map<std::string, KitTemplate*> m_byName;
      std::map<std::string, KitTemplate*>::iterator m_active;
      std::map<KitTemplate*, std::string> m_workingFiles;
      std::vector<IKitTemplate*> m_byKitType;    
};

}  
}  
}  

#endif  
