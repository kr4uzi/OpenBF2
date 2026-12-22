#line 1 "Game/Objects/IObjectTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_IOBJECTTEMPLATE_H      
#define GAME_OBJECTS_IOBJECTTEMPLATE_H

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../Core/ClassManager.h"      
#include "../../Core/IPersistant.h"
#include "../../Core/SmartPtr.h"
#include "../../Core/WeakPtr.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

 
 
namespace io { class IStream; }

namespace world {

class IObject;
class IObjectTemplateComponent;

class IObjectTemplate : public IPersistant
{
public:
     
    typedef std::map<unsigned int, SmartPtr<IObjectTemplateComponent> > ComponentMap;

     
     
     
    virtual unsigned int getClassID() const = 0;                           
    virtual ~IObjectTemplate();                                            
    virtual void templateInitialize() = 0;                                 
    virtual bool writeBinary(io::IStream*) const;                          
    virtual bool readBinary(io::IStream*);                                 
    virtual void        setName(const std::string&) = 0;                   
    virtual const std::string& getName() const = 0;                        
    virtual const std::string& getCreator() const = 0;                     
    virtual void        setCreator(const std::string&) = 0;                
    virtual const std::string& getModifiedByUser() const = 0;              
    virtual void        setModifiedByUser(const std::string&) = 0;         
    virtual void        setId(unsigned int) = 0;                           
    virtual unsigned int getId() const = 0;                                
    virtual unsigned int getFlags() const = 0;                             
    virtual unsigned int updateFlags(unsigned int set, unsigned int clear) = 0;  
    virtual void* queryImplementation(unsigned int classId) = 0;           
    virtual IObject* createObject() const = 0;                             
    virtual void  setComponent(unsigned int classId, IBase* component) = 0;  
    virtual IObjectTemplateComponent* queryComponent(unsigned int) = 0;    
    virtual IObjectTemplateComponent* getComponentFromClassID(unsigned int) const = 0;  
    virtual void objectCreated(IObject*) = 0;                              
    virtual void objectDestroyed(IObject*) = 0;                            
    virtual void preCache() const = 0;                                     
    virtual void  setCullRadiusScale(float) = 0;                           
    virtual float getCullRadiusScale() const = 0;                          
    virtual void setPhysicsComponent(IObject*) const = 0;                  
    virtual void removePhysicsComponent(IObject*) const = 0;               
    virtual void setPhysicsNodeComponent(IObject*) const = 0;              
    virtual void removePhysicsNodeComponent(IObject*) const = 0;           
    virtual void setResponsePhysicsComponent(IObject*) const = 0;          
    virtual void removeResponsePhysicsComponent(IObject*) const = 0;       
    virtual void setNetworkableInfo(const std::string&) = 0;               
    virtual const std::string& getNetworkableInfo() const = 0;             
    virtual void setCollisionMesh(const std::string&);                     
    virtual const std::string& getCollisionMesh() const;                   
    virtual const Vec3& getAnchor() const = 0;                             
    virtual void setAnchor(const Vec3&) = 0;                               
    virtual const Vec3& getAnchorOffset() const = 0;                       
    virtual void setAnchorOffset(const Vec3&) = 0;                         
    virtual Vec3 getAnchorPos() const = 0;                                 
    virtual void setIsOvergrowth(bool) = 0;                                
    virtual bool getIsOvergrowth() const = 0;                              
     
     
    virtual std::vector<std::pair<std::string, unsigned int> >* getMaterialVector() = 0;  
    virtual ComponentMap* getComponentMap();                               
    virtual void setMaterial(int) = 0;                                     
    virtual int  getMaterial() const = 0;                                  
    virtual void setSpecialMaterials(unsigned int) = 0;                    
    virtual unsigned int getSpecialMaterials() const = 0;                  

     
     
    WeakPtr<IObjectTemplate> getWeakPtr();                                 

    IObjectTemplate();                                                     

protected:
     
      void* m_weakRef;
};

 
 
 

}  
}  
}  

#endif  
