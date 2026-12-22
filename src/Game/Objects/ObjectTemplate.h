#line 1 "Game/Objects/ObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_OBJECTTEMPLATE_H      
#define GAME_OBJECTS_OBJECTTEMPLATE_H

#include <map>
#include <string>
#include <vector>

#include "../../Math/Vec3.h"
#include "../../Core/IBase.h"
#include "../../Core/SmartPtr.h"
#include "IObject.h"
#include "IObjectTemplate.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {

 
 
 
 

namespace world {

class IObjectTemplateComponent;

 
class ObjectTemplate : public IObjectTemplate, public io::IConsoleSaveable
{
public:
     
    typedef std::map<unsigned int, SmartPtr<IObjectTemplateComponent> > ComponentMap;

     
    virtual unsigned int getClassID() const;                              
    virtual ~ObjectTemplate();                                            

    virtual void templateInitialize();                                    
     
    virtual bool writeBinary(io::IStream*) const;                         
    virtual bool readBinary(io::IStream*);                                

     
    virtual void        setName(const std::string&);                      
    virtual const std::string& getName() const;                           
    virtual const std::string& getCreator() const;                        
    virtual void        setCreator(const std::string&);                   

     
    virtual const std::string& getModifiedByUser() const;                 
    virtual void        setModifiedByUser(const std::string&);            
    virtual void        setId(unsigned int);                              
    virtual unsigned int getId() const;                                   

     
     
    virtual unsigned int getFlags() const;                                
     
     
    virtual unsigned int updateFlags(unsigned int set, unsigned int clear);  

    virtual void* queryImplementation(unsigned int classId);              

     
     
    virtual IObject* createObject() const = 0;                            
     
    virtual void  setComponent(unsigned int classId, IBase* component);   
    virtual IObjectTemplateComponent* queryComponent(unsigned int);       
     
    virtual IObjectTemplateComponent* getComponentFromClassID(unsigned int) const;  

     
     
    virtual void objectCreated(IObject*);                                 
    virtual void objectDestroyed(IObject*);                               
     
    virtual void preCache() const;                                        

    virtual void  setCullRadiusScale(float);                              
    virtual float getCullRadiusScale() const;                             

     
    virtual void setPhysicsComponent(IObject*) const;                     
    virtual void removePhysicsComponent(IObject*) const;                  
    virtual void setPhysicsNodeComponent(IObject*) const;                 
    virtual void removePhysicsNodeComponent(IObject*) const;              
    virtual void setResponsePhysicsComponent(IObject*) const;             
    virtual void removeResponsePhysicsComponent(IObject*) const;          

    virtual void setNetworkableInfo(const std::string&);                  
     
     
     
     
    virtual const std::string& getNetworkableInfo() const;                

     

     
    virtual const Vec3& getAnchor() const;                                
    virtual void setAnchor(const Vec3&);                                  
    virtual const Vec3& getAnchorOffset() const;                          
    virtual void setAnchorOffset(const Vec3&);                            
    virtual Vec3 getAnchorPos() const;                                    

    virtual void setIsOvergrowth(bool);                                   
    virtual bool getIsOvergrowth() const;                                 

     
    static void setIsPreCaching(bool);
    static bool getIsPreCaching();

     
    virtual std::vector<std::pair<std::string, unsigned int> >* getMaterialVector();  
    virtual ComponentMap* getComponentMap();                              

    virtual void setMaterial(int);                                        
    virtual int  getMaterial() const;                                     
    virtual void setSpecialMaterials(unsigned int);                       
     
     
     
    virtual unsigned int getSpecialMaterials() const;                     

     
    virtual bool makeScript(io::IStream*);                                

     
    virtual void setGameLogicComponents(IObject*);                        
    virtual void removeGameLogicComponents(IObject*) const;               
    virtual void setHudComponents(IObject*);                              
    virtual void removeHudComponents(IObject*) const;                     

    ObjectTemplate();

protected:
     
     
      std::string  m_templateName;
      std::string  m_networkableInfo;         
      unsigned int m_templateId;
      unsigned int m_flags;
     
     
      ComponentMap m_componentMap;
      float        m_cullRadiusScale;
      unsigned int m_specialMaterials;
};

}  
}  
}  

#endif  
