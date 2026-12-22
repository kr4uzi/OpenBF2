#line 1 "AI/AIInterface/BFKnowledge/AITemplateManager.h"
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEMANAGER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEMANAGER_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "AIAdapterTypes.h"

#include "../../../IO/File/IFileSystem.h"    

namespace dice {
namespace hfe {

class IBase;

namespace ai {

class AITemplate;    

class AITemplateManager
{
public:
     
     
    struct MgrTemplate
    {
          std::string m_name;           
          AITemplate* m_template;
    };

    AITemplateManager();
     
    ~AITemplateManager();

    virtual int reset();                        

     
     
     
    std::string create(std::string name);
    std::string addPlugIn(std::string name);
    void setActive(std::string name);           
    std::string getActive() const;
    AITemplate* getActiveTemplate() const;      

     
     
    void createWreckTemplates();

     
    AITemplate* getTemplate(std::string name);

     
    void getAllUsedTemplates(std::list<AITemplate*>& out) const;
     
    std::string getWorkingFileAndPath(AITemplate* object) const;
     
    void getAllUsedTemplateFiles(std::list<std::string>& out) const;

    static AITemplateManager* m_instance;       

private:
       
     
      std::map<std::string, MgrTemplate*, NoCaseStringCompare> m_byName;
     
     
     
      MgrTemplate* m_active;
      void* m_unknown14;
     
     
     
     
     
      std::map<AITemplate*, std::string> m_workingFiles;
};

}  
}  
}  

#endif  
