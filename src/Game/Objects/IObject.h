/* RECON: partial */ #line 1 "Game/Objects/IObject.h"
 
 
 

#ifndef GAME_OBJECTS_IOBJECT_H      
#define GAME_OBJECTS_IOBJECT_H

#include <string>
#include <vector>        

#include "../../Core/IPersistant.h"
#include "../../Core/WeakPtr.h"
#include "../../Math/Mat4.h"
#include "../../Math/Vec3.h"
#include "IObjectComponent.h"    

namespace dice {
namespace hfe {
struct LocalBoundingBox;
namespace io { class INetworkable; class PlayerInput; }
namespace geom { class IGeometry; }
namespace hud { class BF2HudManager; class HudVehicleInformation; class HudAmmo; class HudMessages; }
class DistributedLightRenderer;
class BF2FrameInterpolator;          
namespace world {

class IPlayerControlObject;    

 
class Object;
class SimpleObject;
class CullerObject;
class CollisionFaceInfo;
class IObject;
class IObjectTemplate;
class IPlayer;

#include "enumfwd/UpdateFreqencyType.h"


#include "enumfwd/ObjectLodType.h"


namespace object_detail { struct LayoutAccess; }

 
 
void setChildPartGeometries(IObject*, geom::IGeometry*);
void setChildPartCollisionMeshes(const IObjectTemplate*, IObject*, const std::string&);

 
 
 
class IObject : public IPersistant
{
public:
     
     
    virtual unsigned int getClassID() const = 0;                          
    virtual ~IObject();                                                   
    virtual WeakPtr<IObject> getWeakPtr();                                
    virtual void init() = 0;                                              
    virtual void disableCachedObject();                                   
    virtual void enableCachedObject();                                    
    virtual unsigned int getObjectCacheID() const;                        
    virtual void setObjectCacheID(unsigned int);                          
    virtual void destroy(bool force) = 0;                                 
     
    virtual void forceDestroy();                                          
    virtual bool isObjectDestroyed() = 0;                                 
    virtual void setObjectInDestroyList(bool) = 0;                        
    virtual bool getObjectInDestroyList() const = 0;                      
    virtual void setGridCullerObject(CullerObject*);                      
    virtual CullerObject* getGridCullerObject() const;                    
    virtual void setLatencyCullerObject(CullerObject*);                   
    virtual CullerObject* getLatencyCullerObject() const;                 
     
    virtual bool setComponent(unsigned int classId, IBase*) = 0;          
    virtual IBase* queryComponent(unsigned int classId,
                                  unsigned int iid) = 0;                  
    virtual void updateFlags(unsigned int set,
                             unsigned int clear) = 0;                     
    virtual const std::string& getName() const = 0;                       
    virtual void setName(const std::string&) = 0;                         
    virtual const Vec3& getAbsolutePosition() const = 0;                  
    virtual void setAbsolutePosition(const Vec3&) = 0;                    
    virtual const Vec3& getAbsolutePositionSecondary() const = 0;         
    virtual void setAbsolutePositionSecondary(const Vec3&) = 0;          
    virtual const Vec3& getRotationSecondary() = 0;                       
    virtual void setRotationSecondary(const Vec3&) = 0;                  
    virtual const Mat4& getAbsoluteTransformation() const = 0;            
    virtual const Mat4& getInvAbsoluteTransformation() const = 0;         
    virtual void setAbsoluteTransformation(const Mat4&) = 0;             
    virtual const Mat4& getVisualAbsoluteTransformation() const = 0;      
    virtual float getVisualBoundingRadius() const = 0;                    
    virtual float getPhysicBoundingRadius() const = 0;                    
    virtual float getBoundingRadiusModifier() const = 0;                  
    virtual LocalBoundingBox* getFullBoundingBox() = 0;                   
    virtual LocalBoundingBox* getMineBoundingBox() = 0;                   
    virtual void handleVisualUpdate(float, float) = 0;                    
    virtual void handleFrameUpdate(float) = 0;                            
    virtual void handleUpdate(float, unsigned int) = 0;                   
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&,
                                 const Vec3&, int, int,
                                 CollisionFaceInfo*, CollisionFaceInfo*) = 0;  
    virtual void updateGeometry() = 0;                                    
    virtual int getUpdateFrequency() const = 0;                           
    virtual UpdateFreqencyType getUpdateFrequencyType() const = 0;        
    virtual void setUpdateFrequencyType(UpdateFreqencyType) = 0;          
    virtual int getGeometryPart() const;                                  
    virtual bool hasCollisionLod(int) const;                              
    virtual int getMaterial() const = 0;                                 
    virtual void SetActiveLod(ObjectLodType);                             
    virtual io::INetworkable* getNetworkable() const;                    
     
     
    virtual void* getDecalObject() const;                                
    virtual const Vec3& getRelativePosition() const = 0;                 
    virtual void setRelativePosition(const Vec3&) = 0;                   
    virtual const Mat4& getRelativeTransformation() const = 0;           
    virtual void setRelativeTransformation(const Mat4&) = 0;             
    virtual IObject* getChild() const = 0;                               
    virtual void addChild(IObject*) = 0;                                 
    virtual void removeChild(IObject*) = 0;                              
    virtual void resetCachedRootParents() = 0;                           
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&,
                                   float, unsigned int) = 0;              
    virtual void handleMessage(TemplateMessage, IPlayer*, bool) = 0;      
    virtual char getInputId() const = 0;                                 
    virtual void setInputId(char) = 0;                                   
    virtual char getChildId() const = 0;                                 
    virtual void setChildId(char) = 0;                                   
    virtual unsigned char getAlpha() = 0;                                
    virtual unsigned char getLayer() = 0;                                
    virtual void setLayer(unsigned char) = 0;                             
    virtual unsigned char getGroup() = 0;                                
    virtual void setGroup(unsigned char) = 0;                             
    virtual void setIsOvergrowth(bool) = 0;                               
    virtual bool getIsOvergrowth() = 0;                                  
    virtual void setNotInAI(bool) = 0;                                   
    virtual bool getNotInAI() const = 0;                                 
    virtual void setLightSourceMask(int) = 0;                             
    virtual int getLightSourceMask() const = 0;                           
    virtual bool getDisableChildren() = 0;                                
    virtual void setDisableChildren(bool) = 0;                            
    virtual std::string getArmorInfo();                                   
    virtual bool isCreatedByLocalPlayer() const;                          
    virtual void internal_assignNewObjectID();                            
    virtual void destroyObject();                                         
    virtual void addSibling(IObject*) = 0;                                
    virtual void removeSibling(IObject*) = 0;                             
    virtual void setParent(IObject*) = 0;                                 

     
     
    const IObjectTemplate* getTemplate() const /* RECON: unverified */ { return m_template; }
     
     
    void* getAIComponent() const /* RECON: unverified */ { return m_aiObject; }
    unsigned int getObjectId() const /* RECON: unverified */ { return m_objectId; }
    unsigned int getFlags() const /* RECON: unverified */ { return m_flags; }
    bool isDisabled() const /* RECON: unverified */ { return (m_flags & 1u) != 0; }
    IObject* getParent() const /* RECON: unverified */ { return m_parent; }
#if !DEDICATED
    const Mat4& getTransformation() const;
    void setTransformation(const Mat4& transform);
#endif
    IObject* getSibling() const /* RECON: unverified */ { return m_sibling; }
     
     
    IObjectComponent* getArmorComponent() const /* RECON: unverified */ { return m_armorComponent; }
     
    IObjectComponent* getVehicleHudComponent() const /* RECON: unverified */ { return m_vehicleHudComponent; }
     
     
     
    IObjectComponent* getStrategicObjectComponent() const
    /* RECON: unverified */ { return m_strategicObjectComponent; }

    static bool useForceDestroy;

     
     
    
#ifndef ENUMDEF_ObjectFlags
#define ENUMDEF_ObjectFlags
enum ObjectFlags
    {
        OFNone              = 0u,
         
        OFIsDisabled        = 1u <<  0,
         
         
        OFIsVisible         = 1u <<  1,
         
         
        OFHasMobilePhysics  = 1u <<  3,
         
         
         
        OFParentHasMobilePhysics = 1u << 4,
         
         
        OFIsInObjectCache   = 1u <<  5,
         
         
        OFHasCollision      = 1u <<  8,
         
         
        OFIsAlive           = 1u <<  9,
         
         
        OFHasGrid           = 1u << 10,
         
        OFHasUpdates        = 1u << 11,
         
        OFHasFrameUpdates   = 1u << 13,
         
        OFHasNameHash       = 1u << 14,
         
         
        OFHasDirtyTransform = 1u << 15,
         
        OFIsRootParent      = 1u << 24
    };
#endif


     
    static const unsigned int OF_RESERVED_MASK = 0x303C0000u;

protected:
    IObject();

    unsigned int m_flags;                        
    Mat4* m_interpolationTransformation;          
    IObject* m_cachedRootParent;                  
    unsigned int m_objectId;                      
    const IObjectTemplate* m_template;             
    unsigned int m_unknown18;                     
    CullerObject* m_gridCullerObject;              
    CullerObject* m_latencyCullerObject;           
    unsigned int m_objectCacheId;                  
    IObject* m_parent;                             
    IObject* m_sibling;                            
    IObject* m_child;                              
     
     
     
    void* m_aiObject;                              
    void* m_geometry;                              
    IObjectComponent* m_armorComponent;            
                                                   
                                                   
    void* m_collisionMesh;                         
    void* m_physicsNode;                           
    void* m_responsePhysics;                       
                                                   
    io::INetworkable* m_networkable;               
    IObjectComponent* m_postProcessComponent;      
    IObjectComponent* m_vehicleHudComponent;       
    IObjectComponent* m_helpHudComponent;          
    IObjectComponent* m_weaponHudComponent;        
    IObjectComponent* m_abilityHudComponent;       
    IObjectComponent* m_abilityGLComponent;        
    IObjectComponent* m_radioGLComponent;          
    IObjectComponent* m_warningHudComponent;       
    IObjectComponent* m_windAffector;              
    IObjectComponent* m_strategicObjectComponent;  
    bool m_createdOnLoad;                          
    bool m_gridRefreshQueued;                      
    WeakPtr<IObject>::Ctrl* m_weakControl;          

    friend struct object_detail::LayoutAccess;
    friend class Object;
    friend class SimpleObject;
     
    friend class hud::BF2HudManager;
    friend class hud::HudVehicleInformation;  
    friend class hud::HudAmmo;  
    friend class hud::HudMessages;  
     
    friend class hfe::DistributedLightRenderer;
     
     
    friend class Bundle;
    friend class DestroyableWindow;
    friend class DestroyableWindowsBundle;
     
     
    friend class SupplyObject;
    friend class SupplyDepot;  
     
    friend class ::dice::hfe::BF2FrameInterpolator;
    friend void setChildPartGeometries(IObject*, geom::IGeometry*);
    friend void setChildPartCollisionMeshes(const IObjectTemplate*, IObject*,
                                            const std::string&);
};

 

 
 
IObject* getRootParent(const IObject* object);

 
 
 
 
 
class ICollisionMesh;
bool     checkIfObjectIntersects(ICollisionMesh* mesh, const Mat4& transform, IObject* object);
bool     checkIfObjectIntersectsSoldier(IObject* object, IObject* soldier,
                                        bool extendToObjectHeight);
IObject* checkIfRayHitAnyObject(Vec3 from, Vec3 to, IObject* object, bool ignoreSoldiers);
 
 
 
bool     checkIfRayHitAnyObjectOrGround(const Vec3& from, const Vec3& to, const IObject* object,
                                        IObject*& hitObject, bool includeTerrain,
                                        bool terrainTwoSided, bool ignoreSoldiers,
                                        Vec3* hitPoint);

 
 
 
bool     isObjectCloseToGround(IObject* object, Vec3& outNormal, float margin);

 
 
 
class ObjectPredicator;
void     getChilds(IObject* object, std::vector<IObject*>& out, ObjectPredicator* include,
                   ObjectPredicator* stop);
IObject* findFirstMatchingChild(IObject* object, unsigned int classId);

 
 
 
 
IPlayerControlObject* findOwningPlayerControlObject(IObject* object);

}  

 
 
void enableObject(world::IObject* object, bool b = false);
void disableObject(world::IObject* object, bool b = false);

 
void enableGhosting(world::IObject* object, bool includePlayerControlObjects);
void disableGhosting(world::IObject* object, bool includePlayerControlObjects);

}  
}  

#endif  
