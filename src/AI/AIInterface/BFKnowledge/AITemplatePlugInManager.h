#line 1 "AI/AIInterface/BFKnowledge/AITemplatePlugInManager.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPLUGINMANAGER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATEPLUGINMANAGER_H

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

class AITemplatePlugIn;

class AITemplatePlugInManager
{
public:
     
     
    struct MgrTemplatePlugIn
    {
          std::string m_name;
          AITemplatePlugIn* m_plugIn;
    };

    AITemplatePlugInManager();
     
    ~AITemplatePlugInManager();

    virtual int reset();                               

     
     
    std::string create(std::string type, std::string name);
    void setActive(std::string name);                  
    std::string getActive() const;
    AITemplatePlugIn* getActiveTemplatePlugIn() const;
     
    AITemplatePlugIn* getTemplatePlugIn(std::string name);

     
    void getAllUsedTemplates(std::list<AITemplatePlugIn*>& out) const;
     
    std::string getWorkingFileAndPath(AITemplatePlugIn* object) const;
     
    void getAllUsedTemplateFiles(std::list<std::string>& out) const;

    static AITemplatePlugInManager* m_instance;       

private:
       
     
      std::map<std::string, MgrTemplatePlugIn*> m_byName;
      MgrTemplatePlugIn* m_active;            
     
     
      std::map<AITemplatePlugIn*, std::string> m_workingFiles;
};

}  
}  
}  

#endif  
