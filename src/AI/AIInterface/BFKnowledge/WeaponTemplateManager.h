#line 1 "AI/AIInterface/BFKnowledge/WeaponTemplateManager.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_WEAPONTEMPLATEMANAGER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_WEAPONTEMPLATEMANAGER_H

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

class WeaponTemplate;    

class WeaponTemplateManager
{
public:
     
    struct MgrTemplate
    {
          std::string m_name;         
          WeaponTemplate* m_template;
    };

    WeaponTemplateManager(int kind);
     
    ~WeaponTemplateManager();

    virtual int reset();                        

     
     
    std::string create(std::string name);
    void setActive(std::string name);           
    std::string getActive() const;
    WeaponTemplate* getActiveTemplate() const;  

     
    WeaponTemplate* getTemplate(const std::string& name);

     
    void getAllUsedTemplates(std::list<WeaponTemplate*>& out) const;
     
    std::string getWorkingFileAndPath(WeaponTemplate* object) const;
     
    void getAllUsedTemplateFiles(std::list<std::string>& out) const;

    static WeaponTemplateManager* m_instance;       

private:
       
     
      std::map<std::string, MgrTemplate*, NoCaseStringCompare> m_byName;
      MgrTemplate* m_active;            
     
      int m_kind;
     
     
      std::map<WeaponTemplate*, std::string> m_workingFiles;
};

}  
}  
}  

#endif  
