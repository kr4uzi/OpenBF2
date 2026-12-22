/* RECON: partial */ #line 1 "Game/Objects/Base/BundleTemplate.h"
 
 

#ifndef GAME_OBJECTS_BUNDLETEMPLATE_H      
#define GAME_OBJECTS_BUNDLETEMPLATE_H

#include "SimpleObjectTemplate.h"
#include "../../../Math/Mat4.h"         
#include <string>
#include <vector>

namespace dice {
namespace hfe {
class HudInformationLayer;
namespace world {

struct BaseTemplateConsoleAccess;
class KitTemplate;

 
 
class IBundleTemplate : public IBase
{
public:
    virtual void addTemplate(const std::string&) = 0;                          
    virtual void removeTemplate(int) = 0;                                      
    virtual int getNoTemplates() const = 0;                                    
    virtual void setTransformation(const Mat4&, int) = 0;                      
    virtual std::string getTemplate(int) const = 0;                            
    virtual const Mat4& getTransformation(int) const = 0;                      
    virtual void renameChildTemplate(const std::string&, const std::string&) = 0;  

protected:
    ~IBundleTemplate() /* RECON: unverified */ {}
};

class BundleTemplate : public SimpleObjectTemplate, public IBundleTemplate
{
    friend struct BaseTemplateConsoleAccess;        
    friend class ::dice::hfe::HudInformationLayer;
    friend class KitTemplate;
public:
     
     
     
     
     
     
     
    class TemplateInfo
    {
    public:
        explicit TemplateInfo(const std::string& templateName);
        virtual ~TemplateInfo();

        std::string              m_templateName;
        WeakPtr<IObjectTemplate> m_template;
        int                      m_inputId;
        Mat4                     m_transformation;
        bool                     m_unknown50;        
    };

     
     
public:
    BundleTemplate();

    virtual void  addRef();                                             
    virtual int   getRef();                                             
    virtual int   release();                                            
    virtual void* queryInterface(unsigned int iid) const;               
     
    virtual unsigned int getClassID() const;                            
    virtual ~BundleTemplate();                                          

    virtual bool writeBinary(io::IStream*) const;                       
    virtual bool readBinary(io::IStream*);                              
    virtual void* queryImplementation(unsigned int cid);                
    virtual IObject* createObject() const;                              
    virtual bool makeScript(io::IStream*);                              
     
    virtual ObjectTemplate* addSoundTemplate(const std::string&);       

     
     
     
     
     
    virtual void addBundleChilds(IObject*) const;                       
    virtual void addDriverDecals(IObject*) const;                       

     
    virtual bool makeMemberScript(const TemplateInfo*, io::IStream*);   

     
     
    virtual void addTemplate(const std::string& templateName);          
    virtual void removeTemplate(int index);                             
     
    virtual std::string getTemplate(int index) const;                   
     
    virtual int   getNoTemplates() const;                               

    virtual void  setTransformation(const Mat4&, int index);            
     
    virtual const Mat4& getTransformation(int index) const;             

    virtual void  renameChildTemplate(const std::string& from,
                                      const std::string& to);           
     
    virtual TemplateInfo* createTemplateInfo(const std::string&);       

     
    void setInputId(int inputId, int index);
    void setPosition(const Vec3&, int index);
    void setRotation(const Vec3&, int index);
    std::string listTemplates() const;
    void clearTemplateList();
    Vec3 getRotation(int index) const;
    Vec3 getPosition(int index) const;
    void setActiveTemplate(int index);
     
     
    bool getKillHeatSeekingMissile() const /* RECON: unverified */ { return m_killHeatSeekingMissile; }

protected:
    friend class Bundle;
     
     
      int m_refCount2;

     
      std::vector<TemplateInfo*> m_templateInfos;

     
      bool m_explodePartAtDestroy;
      bool m_killHeatSeekingMissile;    
     

    static int mActiveMemberId;
};

}  
}  
}  

#endif  
