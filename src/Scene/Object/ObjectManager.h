/* RECON: partial */ #line 1 "Scene/Object/ObjectManager.h"
 
 
 

#ifndef SCENE_OBJECT_OBJECTMANAGER_H      
#define SCENE_OBJECT_OBJECTMANAGER_H

#include <list>
#include "../../Core/Hash.h"         
#include <map>
#include <string>
#include <vector>

#include "../../Core/WeakPtr.h"

 

 
 
 
 
 
#include "../../Game/Objects/IObject.h"
#include "../../Math/Vec3.h"    
#include "../../Math/Mat4.h"    

namespace dice {
namespace hfe {

 
class Frustum;
struct LocalBoundingBox;

namespace world {

 
 
 
 

#include "enumfwd/UpdateFreqencyType.h"


class CullerObject;           
class IObjectTemplate;
class ObjectCache;            
class ObjectPredicator;       
class ICuller;                
                              
class ObjectGrid;             

 
 
void addChildObjects(IObject* object, std::vector<IObject*>& out, ObjectPredicator* predicator);

 
class ObjectManager  
{
public:
     
    virtual void  addRef();                                                      
    virtual int   getRef();                                                      
    virtual int   release();                                                     
    virtual void* queryInterface(unsigned int iid) const;                        

     
    virtual IObject* createObject(const IObjectTemplate* templ, unsigned int id,
                                  const Mat4* transform);                        
    virtual void  destroyObject(IObject* object);                                

     
    virtual void  setDrawStats(int level);                                       
    virtual int   getDrawStats() const;                                          

     
    virtual void  initGrid(const Vec2& min, const Vec2& max, int cells,
                           const Vec3& origin);                                  
    virtual IObject* getObjectFromNameHash(const std::string& name);             

     
     
     
     
    virtual void  updateObjects(float deltaTime, UpdateFreqencyType type,
                                unsigned int frame);                             
    virtual void  handleFrameUpdates(float deltaTime);                           
     
    virtual IObject* getObjectFromGrid(unsigned int id);                         
     
    virtual std::map<unsigned int, IObject*>& getAllObjectsFromGrid();           
    virtual const std::map<unsigned int, IObject*>&
                  getAllRegisteredGamePlayObjects() const;                       
     
#if defined(_WIN32)
     
     
     
    virtual void  getObjectsFromGrid(std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getObjectsFromGrid(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
    virtual void  getObjectsFromGrid(const Vec3& from, const Vec3& direction,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool testCollisionMesh,
                                     int collisionLod, bool firstHit);            
    virtual void  getNoCollisionObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getNoCollisionObjectsFromGrid(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
    virtual void  appendGetObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  clearGetObjectsFromGrid();                                     
    virtual void  getObjectsFromGridNoCullConst(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
     
     
    virtual void  getObjectsFromGridWithLatency(const Vec3& from, const Vec3& direction,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getObjectsFromGridWithLatency(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
#else
    virtual void  getObjectsFromGrid(std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getNoCollisionObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  appendGetObjectsFromGrid(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  clearGetObjectsFromGrid();                                     
    virtual void  getObjectsFromGrid(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
    virtual void  getObjectsFromGridNoCullConst(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
    virtual void  getNoCollisionObjectsFromGrid(const Frustum& frustum,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool b,
                                     float f1, float f2);                        
    virtual void  getObjectsFromGrid(const Vec3& from, const Vec3& direction,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred, bool testCollisionMesh,
                                     int collisionLod, bool firstHit);            
    virtual void  getObjectsFromGridWithLatency(const Vec3& from, const Vec3& direction,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
    virtual void  getObjectsFromGridWithLatency(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* pred);                    
#endif

     
     
    virtual bool  intersectLine(IObject*& hitObject, Vec3& hitPoint, Vec3& hitNormal,
                                int& hitPart, const Vec3& from, const Vec3& direction,
                                ObjectPredicator* pred, bool b1, bool b2, bool b3,
                                bool b4, unsigned int u);                        
     
    virtual bool  intersectPill(std::vector<Vec3>& hitPoints, std::vector<Vec3>& hitNormals,
                                const Vec3& from, const Vec3& direction, float radius,
                                ObjectPredicator* pred, bool b);                 
    virtual bool  intersectLineWithSpheres(IObject*& hitObject, Vec3& hitPoint,
                                Vec3& hitNormal, int& hitPart, const Vec3& from,
                                const Vec3& direction, ObjectPredicator* pred,
                                ObjectPredicator* pred2, float probabilityScale);  
     
    virtual bool raycast(const Vec3& from, const Vec3& direction, ObjectPredicator* pred,
                                ObjectPredicator* pred2, unsigned int* outPart);  

     
     
    virtual void  getStaticObjectsFromGridRend(const Frustum& frustum,
                                std::vector<IObject*>& out, LocalBoundingBox* box,
                                ObjectPredicator* pred, unsigned int u, bool b);  
    virtual void  getDynamicObjectsFromGridRend(const Frustum& frustum,
                                std::vector<IObject*>& out, LocalBoundingBox* box,
                                ObjectPredicator* pred, unsigned int u, bool b);  
    virtual void  getStaticObjectsFromGridRend(const Vec3& centre, float radius,
                                std::vector<IObject*>& out, LocalBoundingBox* box,
                                ObjectPredicator* pred, unsigned int u, bool b);  
    virtual void  getDynamicObjectsFromGridRend(const Vec3& centre, float radius,
                                std::vector<IObject*>& out, LocalBoundingBox* box,
                                ObjectPredicator* pred, unsigned int u, bool b);  
    virtual void  addChildrenRend(const std::vector<IObject*>& in,
                                std::vector<IObject*>& out, LocalBoundingBox* box,
                                ObjectPredicator* pred);                         
    virtual void  addChildrenRend(IObject* object, std::vector<IObject*>& out,
                                LocalBoundingBox* box, ObjectPredicator* pred);   

     
    virtual IObject* getActiveObject() const;                                    
    virtual void  setActiveObject(IObject* object);                              

     
    virtual void  destroyObjects();                                              

     
    virtual void  refreshTerrainSampling();                                      
    virtual void  refreshGridObject(IObject* object);                            
     
    virtual void  updateObjectsInGrid();                                         
                                                                                 
                                                                                 
    virtual std::vector<IObject*>& getObjectTempVector();                        
    virtual void  getObjectsInBoxFromGrid(const Vec3& min, const Vec3& max,
                                std::vector<IObject*>& out,
                                ObjectPredicator* pred);                         

     
    virtual IObject* getRegisteredObject(int id);                                
                                                                                 
                                                                                 
    virtual const std::map<unsigned int, IObject*>&
                  getAllRegisteredObjects() const;                               
                                                                                 
                                                                                 

     
    virtual void  setMinCullDistance(float d);                                   
    virtual float getMinCullDistance();                                          
    virtual void  setDistanceCullConst(float c);                                 
    virtual float getDistanceCullConst();                                        
    virtual void  setDistanceCullConstPCO(float c);                              
    virtual float getDistanceCullConstPCO();                                     

     
     
     
    virtual void  postMessage(IObject* to, TemplateMessage message, float delay);  
     
    void checkMessages(float deltaTime);
    virtual void  removeAllMessagesTo(IObject* to);                              

     
    virtual unsigned int getNewID();                                             
    virtual void  registerObject(IObject* object);                               
    virtual void  unregisterObject(IObject* object);                             
    virtual void  deleteAllRegisteredObjects();                                  

     
    virtual void  addObjectToNameHash(IObject* object);                          
    virtual void  removeObjectFromNameHash(IObject* object);                     

     
    virtual void  addObjectToUpdate(IObject* object);                            
    virtual void  removeObjectFromUpdate(IObject* object);                       
     
    virtual void  addObjectToFrameUpdate(IObject* object);                       
    virtual void  removeObjectFromFrameUpdate(IObject* object);                  

     
    virtual void  addObjectToGrid(IObject* object);                              
    virtual void  updateObjectInGrid(IObject* object);                           
    virtual void  removeObjectFromGrid(IObject* object);                         
    virtual void  getCameraInfo(Mat4* transform, float* f1, float* f2);          

     
     
    virtual void  setOverrideLineTestLod(int lod);                               
    virtual int   getOverrideLineTestLod();                                      

    virtual void  addObjectToDestroyList(IObject* object);                       

     

    virtual ~ObjectManager();                                                    

    virtual ObjectGrid* getObjectGrid();                                         

public:
     
     
    ObjectManager();

     
    float getObjectIntensity(IObject* object);
    void getSamplePoints(Vec3& direction, Vec3& origin, float distance, std::vector<Vec3>& out);

     
     
     
     
     
    static IBase* create(unsigned int iid, IBase* outer);

     
     
    void drawStats();
    void addObjectToCuller(IObject* object);
    void updateObjectInCuller(IObject* object);
    void removeObjectFromCuller(IObject* object);

private:
    void getObjectsFromGridByRadiusInternal(bool collisionObjects, bool latencyObjects,
                                            const Vec3& centre, float radius,
                                            std::vector<IObject*>& out,
                                            ObjectPredicator* predicator);

     
     
    void getObjectsFromGridRendInternal(const Frustum& frustum,
                                        std::vector<IObject*>& out,
                                        LocalBoundingBox* box,
                                        ObjectPredicator* predicator,
                                        unsigned int mode,
                                        bool staticObjects,
                                        bool useCollisionBoundsAndChildren);
    void getObjectsFromGridRendInternal(const Vec3& centre, float radius,
                                        std::vector<IObject*>& out,
                                        LocalBoundingBox* box,
                                        ObjectPredicator* predicator,
                                        unsigned int mode,
                                        bool staticObjects,
                                        bool useCollisionBoundsAndChildren);
    void getObjectsFromGridRendInternal(std::vector<IObject*>& out,
                                        LocalBoundingBox* box,
                                        ObjectPredicator* predicator,
                                        unsigned int mode,
                                        bool staticObjects,
                                        bool useCollisionBoundsAndChildren);

     
     
    struct CullPosition // [CHOSEN, not recovered] invented helper struct
    {
        float x, y, z;

        CullPosition() /* RECON: unverified */ {}
        CullPosition(float x_, float y_, float z_) : x(x_), y(y_), z(z_) /* RECON: unverified */ {}
    };

    struct CullConsts // [CHOSEN, not recovered] invented helper struct
    {
        CullConsts() /* RECON: unverified */ {}
        CullConsts(const CullConsts& other)
            : minCullDistance(other.minCullDistance)
            , radiusBias(other.radiusBias)
            , cullConstScale(other.cullConstScale)
            , distanceCullConst(other.distanceCullConst)
            , camera(other.camera.x, other.camera.y, other.camera.z)
            , fadeStep(other.fadeStep)
            , radiusThreshold(other.radiusThreshold)
        /* RECON: unverified */ {
        }

        float minCullDistance;
        float radiusBias;
        float cullConstScale;
        float distanceCullConst;
        CullPosition camera;
        float fadeStep;              
        float radiusThreshold;       
    };

     
    void setObjectCullConsts(IObject* object, CullConsts& consts, CullConsts& subConsts);

     
    void setCullFade(IObject* object, float radius, const CullConsts& consts);

     
    void getObjectsFromGridInternal(bool collisionObjects, const Frustum& frustum,
                                    std::vector<IObject*>& out,
                                    ObjectPredicator* predicator,
                                    bool frustumTestEachObject,
                                    float unused, float fadeStep);

    void getObjectsFromGridNoCullConstInternal(bool collisionObjects, const Frustum& frustum,
                                               std::vector<IObject*>& out,
                                               ObjectPredicator* predicator,
                                               bool frustumTestEachObject,
                                               float unused, float unusedFadeStep);

     
    void cullAndAddObjectHierarchy(IObject* object, std::vector<IObject*>& out,
                                   ObjectPredicator* predicator,
                                   const CullConsts& consts,
                                   const CullConsts& subConsts);

     
    volatile int          m_refCount;                                    
    ICuller*     m_quadTreeCuller;                              
    bool         m_gridCullerOptimized;                         
    ICuller*     m_gridCuller;                                  
    ICuller*     m_noCollisionGridCuller;                       
    ICuller*     m_noCollisionQuadTreeCuller;                   
    ICuller*     m_latencyCompensationCuller;                   
     
    Hash<std::string, IObject*, StringHashNoCaseHashFunc> m_nameHashes;    
    char         m_unknownAfterNameHashes[0x14];
    std::map<unsigned int, IObject*> m_updateObjects;
    char         m_unknownAfterUpdateObjects[
        0xc - sizeof(std::map<unsigned int, IObject*>)];
     
     
    bool         m_deletingAllObjects;                          
    std::map<unsigned int, IObject*> m_frameUpdateObjects;
    std::vector<std::pair<float, IObject*> > m_lineCandidates;
    bool         m_inFrameUpdate;
    std::vector<IObject*> m_frameUpdateAddList;                 
    std::vector<IObject*> m_frameUpdateRemoveList;              
    std::vector<WeakPtr<IObject> > m_objectsToUpdateInGrid;     
    char         m_unknownBeforeCurrentDestroyList[4];
    std::map<unsigned int, IObject*> m_allRegisteredObjects;
    char         m_unknownBeforeCurrentDestroyListEnd[
        0x18 - sizeof(std::map<unsigned int, IObject*>)];
    std::vector<IObject*>* m_currentDestroyList;
    char         m_unknownBeforeObjectTempVector[0x1c];
    std::vector<IObject*> m_objectTempVector;
    std::map<unsigned int, IObject*> m_objectsFromGrid;
    char m_unknownBeforeMessageTime[
        0x10 - sizeof(std::map<unsigned int, IObject*>)];

    struct Message
    {
        double time;
        WeakPtr<IObject> target;
        TemplateMessage message;
    };
    double m_lastMessageCheckTime;
    std::list<Message> m_messages;
    char m_unknownAfterObjectTempVector[
        0x20 - sizeof(double) - sizeof(std::list<Message>)];
    int          m_drawStats;                                   

     
    IObject*     m_activeObject;                                
    float        m_distanceCullConst;                           
    float        m_distanceCullConstPCO;                        
    float        m_minCullDistance;                             
    char         m_unknownAfterMinCullDistance[4]; // [CHOSEN, not recovered] gap before the override lod, meaning unknown
    unsigned int m_newId;
    int          m_overrideLineTestLod;
    char         m_unknownRegisteredObjectsSlot[
        sizeof(std::map<unsigned int, IObject*>) - sizeof(int)];
                                                                
                                                                
    std::map<unsigned int, IObject*> m_allRegisteredGamePlayObjects;   
                                                                
    char         m_unknownObjectsFromGridSlot[
        sizeof(std::map<unsigned int, IObject*>)];
                                                                
                                                                
    char         m_unknownUpdateObjectsSlot[
        sizeof(std::map<unsigned int, IObject*>)];
    bool                  m_isUpdatingObjects;                  
    std::vector<IObject*> m_removeFromUpdateList;               
     
     
     
    std::vector<IObject*> m_destroyLists[2];                    
    char                  m_unknownCurrentDestroyListSlot[4];
    int                   m_destroyListIndex;                   
     
     
     
    char m_unknownMessageSlot[sizeof(double) + sizeof(std::list<Message>)];
    unsigned int          m_clientUpdateTick;                   
    ObjectCache*          m_objectCache;                        
    char                  m_unknownObjectTempVectorSlot[12];
     
     
     
    char         m_unknownBeforeRendVisibleObjects[0xc]; // [CHOSEN, not recovered] keeps the offsets of the members below


    std::vector<IObject*> m_rendVisibleObjects;
    std::vector<IObject*> m_rendAllVisibleObjects;
     
};

 
 
extern ObjectManager* objectManager;

}  
}  
}  

#endif  
