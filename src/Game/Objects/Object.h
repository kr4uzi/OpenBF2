#line 1 "Game/Objects/Object.h"
 
 
 

#ifndef GAME_OBJECTS_OBJECT_H      
#define GAME_OBJECTS_OBJECT_H

#include <string>
#include <map>

#include "IObject.h"
#include "../../Core/SmartPtr.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../Math/Mat4.h"
#include "../../Math/LocalBoundingBox.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace io { class IStream; class PlayerInput; }
namespace world {

class CullerObject;
class CollisionFaceInfo;
class IPlayer;
class ObjectManager;

#ifndef ENUMDEF_UpdateFreqencyType
#define ENUMDEF_UpdateFreqencyType
enum UpdateFreqencyType { UpdateFreqencyType_UNRECOVERED = 0 };
#endif
    

#ifndef ENUMDEF_ObjectLodType
#define ENUMDEF_ObjectLodType
enum ObjectLodType { ObjectLodType_UNRECOVERED = 0 };
#endif


IObject* getRootParent(const IObject*);
void setBoundRadiusIsDirty(IObject*);

 
IObject* findObjectWithName(IObject* object, const std::string& name);

 
 
 
class Object : public IObject, public io::IConsoleSaveable
{
public:
    explicit Object(const IObjectTemplate* objectTemplate);
    static IBase* create(unsigned int iid, IBase* outer);

     
    virtual void  addRef();                                           
    virtual int   getRef();                                           
    virtual int   release();                                          
    virtual void* queryInterface(unsigned int) const;                 
    virtual unsigned int getClassID() const;                          
    virtual ~Object();                                                

     
    virtual void init();                                              
    virtual void disableCachedObject();                               
    virtual void enableCachedObject();                                
    virtual void setObjectCacheID(unsigned int);                      
    virtual void destroy(bool force);                                 
    virtual bool isObjectDestroyed();                                 
    virtual void setObjectInDestroyList(bool);                        
    virtual bool getObjectInDestroyList() const;                      

     
     
    virtual bool  setComponent(unsigned int classId, IBase*);         
     
    virtual IBase* queryComponent(unsigned int classId,
                                  unsigned int iid);                  
    virtual void updateFlags(unsigned int set,
                             unsigned int clear);                     

     
    virtual const std::string& getName() const;                       
    virtual void setName(const std::string&);                         

     
    virtual const Vec3& getAbsolutePosition() const;                  
    virtual void  setAbsolutePosition(const Vec3&);                   
    virtual const Vec3& getAbsolutePositionSecondary() const;         
    virtual void  setAbsolutePositionSecondary(const Vec3&);          
    virtual const Vec3& getRotationSecondary();                       
    virtual void  setRotationSecondary(const Vec3&);                  
    virtual const Mat4& getAbsoluteTransformation() const;            
    virtual const Mat4& getInvAbsoluteTransformation() const;         
    virtual void  setAbsoluteTransformation(const Mat4&);             
    virtual const Mat4& getVisualAbsoluteTransformation() const;      
    virtual const Vec3& getRelativePosition() const;                  
    virtual void  setRelativePosition(const Vec3&);                   
    virtual const Mat4& getRelativeTransformation() const;            
    virtual void  setRelativeTransformation(const Mat4&);             

     
    virtual float getVisualBoundingRadius() const;                    
    virtual float getPhysicBoundingRadius() const;                    
    virtual float getBoundingRadiusModifier() const;                  
    virtual LocalBoundingBox* getFullBoundingBox();                   
    virtual LocalBoundingBox* getMineBoundingBox();                   

     
    virtual void handleVisualUpdate(float, float);                    
    virtual void handleFrameUpdate(float);                            
    virtual void handleUpdate(float, unsigned int);                   
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*,
                                 CollisionFaceInfo*);                 
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&,
                                   float, unsigned int);              
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);      

     
    virtual void updateGeometry();                                    
    virtual int getUpdateFrequency() const;                           
    virtual UpdateFreqencyType getUpdateFrequencyType() const;        
    virtual void setUpdateFrequencyType(UpdateFreqencyType);          
    virtual int  getMaterial() const;                                 
     
    virtual void SetActiveLod(ObjectLodType);                         

     
    virtual IObject* getChild() const;                                
    virtual void addChild(IObject*);                                  
    virtual void removeChild(IObject*);                               
    virtual void resetCachedRootParents();                            
    virtual void addSibling(IObject*);                                
    virtual void removeSibling(IObject*);                             
    virtual void setParent(IObject*);                                 

     
     
    virtual char getInputId() const;                                  
    virtual void setInputId(char);                                    
    virtual char getChildId() const;                                  
    virtual void setChildId(char);                                    
    virtual unsigned char getAlpha();                                 
    virtual unsigned char getLayer();                                 
    virtual void setLayer(unsigned char);                             
    virtual unsigned char getGroup();                                 
    virtual void setGroup(unsigned char);                             
    virtual void setIsOvergrowth(bool);                               
    virtual bool getIsOvergrowth();                                   
     
     
    virtual void setNotInAI(bool);        
    virtual bool getNotInAI() const;                                  
    virtual void setLightSourceMask(int);                             
    virtual int  getLightSourceMask() const;                          
    virtual bool getDisableChildren();                                
    virtual void setDisableChildren(bool);                            
     
    virtual bool makeScript(io::IStream*);                            
    virtual char getLayerId() const;                                  
    virtual void setLayerId(char);                                    
    virtual void updateFlagsRecursive(unsigned int set,
                                      unsigned int clear);            
    virtual void initNetworkableComp();                               
    virtual void analyseNetworkableObject();                          

    static void internalDestroyObject(IObject*);
    static ObjectManager* mObjectManager;

protected:
    typedef std::map<unsigned int, SmartPtr<IBase> > BaseMap;
    typedef std::map<unsigned int, SmartPtr<IObjectComponent> > ComponentMap;

    volatile int m_refCount;                               
    Mat4 m_absoluteTransformation;                
    Mat4* m_invertedAbsoluteTransformation;       
    Mat4* m_relativeTransformation;               
    Vec3 m_absolutePositionSecondary;             
    Vec3 m_rotationSecondary;                     
    float m_visualBoundingRadius;                  
    float m_physicBoundingRadius;                  
    BaseMap m_bases;                               
    ComponentMap m_components;                    
    std::string m_name;                            
    int m_updateFrequency;                         
    UpdateFreqencyType m_updateFrequencyType;      
    unsigned int m_cacheFlags;                     
    LocalBoundingBox* m_fullBoundingBox;           
    LocalBoundingBox* m_mineBoundingBox;           
    signed char m_inputId;                         
    signed char m_childId;                         
    signed char m_layerId;                         
    unsigned char m_layer;                         
    unsigned char m_group;                         
    bool m_isObjectDestroyed;                      
    bool m_unknown126;                             
    bool m_isOvergrowth;                           
    bool m_notInAI;                                
    bool m_disableChildren;                        
    bool m_objectInDestroyList;                    

private:
    bool buildFullBoundingBox();
    bool buildMineBoundingBox();
};

}  
}  
}  

#endif  
