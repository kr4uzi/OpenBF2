/* RECON: partial */ #line 1 "Geom/GeometryTemplateManager.h"
 
 

#ifndef BF2_GEOM_GEOMETRYTEMPLATEMANAGER_H
#define BF2_GEOM_GEOMETRYTEMPLATEMANAGER_H

#include <cstdint>
#include <vector>
#include "../../RendDX9Abi/HfeAbi.h"
#include <string>
#include "../Core/IBase.h"

#include <map>

namespace dice {
namespace hfe {
namespace geom {

class IGeometryTemplate;

 
 
class IGeometryOptimizer : public IBase
{
public:
    virtual unsigned int getClassId() const = 0;
    virtual bool optimize() = 0;
};

 
 
struct GeometryTemplateNameLess
{
    bool operator()(const std::string& a, const std::string& b) const;
};

 
typedef std::map<std::string, IGeometryTemplate*, GeometryTemplateNameLess>
    GeometryTemplateRegistry;

#define BF2_GTM_RESERVED(offset) virtual void reserved_##offset() = 0

class IGeometryTemplateManager : public IBase
{
public:
     
     
    virtual void registerTemplate(IGeometryTemplate* value,
                                  const ::renddx9abi::HostString& name) = 0;     
    virtual IGeometryTemplate* createTemplate(unsigned int classId,
                                              const ::renddx9abi::HostString& name) = 0;  
    virtual IGeometryTemplate* getTemplate(const ::renddx9abi::HostString& name) = 0;     
    virtual void setActive(IGeometryTemplate* value) = 0;                         
    virtual IGeometryTemplate* getActive() const = 0;                             
    virtual void removeTemplate(const ::renddx9abi::HostString& name) = 0;        
    virtual void clear() = 0;                                                     

     
     
    virtual const std::vector<uint32_t>& slot_0x2C() = 0;                   
    virtual const ::renddx9abi::HostString& slot_0x30(uint32_t unused) = 0;  
    BF2_GTM_RESERVED(34);
    BF2_GTM_RESERVED(38);
     
     
    virtual void loadUsedTemplates() = 0;                                 
    virtual void resetTemplateUse() = 0;                                  
    virtual int getUsedTemplateCount() = 0;                               
    BF2_GTM_RESERVED(48);
     
    virtual IGeometryOptimizer* createOptimizer(unsigned int classId, const std::string& key) = 0;  
    virtual IGeometryOptimizer* registerOptimizer(const std::string& className,
                                                 const std::string& key) = 0;     
    virtual bool runOptimizers() = 0;                                             
    virtual void clearOptimizers() = 0;                                          
    virtual void visitTemplateClassIds() = 0;                                     
     
    virtual GeometryTemplateRegistry* getTemplateRegistry() = 0;            

protected:
    ~IGeometryTemplateManager() /* RECON: unverified */ {}
};

 
 
extern IBase* g_GeometryTemplateManager;

 
 
void geometryTemplateManagerRearmTechniques(IBase* manager);

}  
}  
}  

#endif  
