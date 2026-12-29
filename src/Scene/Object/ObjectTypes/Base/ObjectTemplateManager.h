/* RECON: partial */ #line 1 "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_OBJECTTEMPLATEMANAGER_H      
#define GAME_OBJECTS_OBJECTTEMPLATEMANAGER_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../../../Core/Hash.h"
#include "../../../../Core/IBase.h"
#include "../../../../Game/IEventListener.h"      

namespace dice {
namespace hfe {
namespace tool { class ObjectTemplateAdm; }
namespace world {

class IObjectTemplate;
class IObject;

}

// The name table keeps the address of the hash function object it was built with.
template <>
inline Hash<std::string, const world::IObjectTemplate*, StringHashNoCaseHashFunc>::Hash(
    unsigned int maxSize)
/* RECON: unverified */ {
    StringHashNoCaseHashFunc hashFunc;

    m_maxSize = maxSize;
    m_hashFunc = &hashFunc;

    m_buckets = new Node*[m_maxSize];
    for (unsigned int i = 0; i < m_maxSize; ++i)
        m_buckets[i] = 0;
}

namespace world {




 
class ObjectTemplateManager : public IBase, public IEventListener
{
public:
    ObjectTemplateManager();

     
    virtual void  addRef();                                           
    virtual int   getRef();                                           
    virtual int   release();                                          
    virtual void* queryInterface(unsigned int iid) const;             

     
    virtual void setEngineIsInitialized();                            
    virtual void registerTemplateClass(unsigned int classId,
                                       const std::string& name);      
    virtual void getTemplateClasses(
        std::list<std::pair<unsigned int, std::string> >& out) const;             
     
    virtual const std::string& getClassNameFromTemplateClassID(unsigned int) const;  
    virtual unsigned int getClassIDFromTemplateClassName(const std::string&) const;  

     
    virtual IObjectTemplate* getTemplate(const std::string& name) const;           
    virtual IObjectTemplate* getTemplate(const std::string& name,
                                         unsigned int classId) const;              
    virtual IObjectTemplate* getTemplate(IObject* obj,
                                         unsigned int classId) const;              
    virtual IObjectTemplate* getTemplate(const IObjectTemplate* t,
                                         unsigned int classId) const;              

    virtual bool renameTemplate(const std::string& from,
                                const std::string& to);               
    virtual void deleteAll(bool);                                     
    virtual void deleteAllNotUsed();                                  
    virtual bool deleteTemplate(const std::string& name);             
    virtual bool deleteTemplate(IObjectTemplate*);                    

    virtual IObject* getObjectOfCIDAndInputId(IObject* obj, unsigned int cid, int id) const;  
    virtual IObject* getObjectOfIIDAndInputId(IObject* obj, unsigned int iid, int id) const;  

     
     
     
    virtual IObjectTemplate* getActiveObjectTemplate() const;         
    virtual void setActiveObjectTemplate(const IObjectTemplate*);     

     
    virtual IObjectTemplate* createTemplate(unsigned int classId,
                                            const std::string& name);        
    virtual IObjectTemplate* createTemplate(const std::string& className,
                                            const std::string& name);        

     
    virtual IObjectTemplate* getTemplate(unsigned int templateId) const;     

    virtual std::list<IObjectTemplate*>* getGlobalTemplateList();     

     
    virtual bool setWorkingFolderAndFile(const std::string& templateName,
                                         const std::string& file);    
    virtual const std::string& getWorkingFolderAndFile(
        const std::string& templateName) const;                       

    virtual void getAllUsedTemplates(
        std::vector<const IObjectTemplate*>& out) const;              
    virtual void preCacheObjects() const;                             

     
     
    virtual void writeBinary(const std::string& file) const;          
    virtual void readBinary(const std::string& file);                 
    virtual void setDisplayError(bool);                               
    virtual unsigned int getClassID() const;                          

    virtual ~ObjectTemplateManager();                                 

     
     
     
     
    virtual void handleEvent(EventCategory cat, unsigned int id,
                             EventNode* node, void* data);            

private:
     
    friend class tool::ObjectTemplateAdm;

     
     
      int   m_refCount;                               

      std::map<unsigned int, const IObjectTemplate*> m_objTemplateTree;   
      std::map<unsigned int, std::string>            m_workingFolders;    

      unsigned int m_objectTemplateIdCounter;         
     
     
      unsigned int m_soundObjectTemplateIdCounter;
      bool         m_displayError;                    

      std::list<IObjectTemplate*> m_globalTemplateList;

     
      Hash<std::string, const IObjectTemplate*, StringHashNoCaseHashFunc>
                   m_objTemplateNameHashes;

      std::map<unsigned int, std::string> m_tempClasses;    

      const IObjectTemplate* m_activeTemplate;        
      bool                   m_engineInitialized;     
};

extern ObjectTemplateManager* objectTemplateManager;

}  
}  
}  

#endif  
