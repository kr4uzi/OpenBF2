#line 1 "Scene/Object/QuadTreeCuller.h"
 

#ifndef SCENE_OBJECT_QUADTREECULLER_H
#define SCENE_OBJECT_QUADTREECULLER_H

#include <list>
#include <vector>

#include "ICuller.h"
#include "../../Math/Frustum.h"    

namespace dice {
namespace hfe {
namespace world {

class QuadTreeCuller : public ICuller
{
public:
    QuadTreeCuller();
    static IBase* create(unsigned int iid, IBase* outer);

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual unsigned int getClassID() const;
    virtual CullerObject* createObject(const Vec3& position, float radius, IObject* object);
    virtual int getNumberOfObjects();
    virtual void initQuadTree(const Vec3& centre, float childOffset,
                              float minimumWidth, float width);
    virtual void destroyObject(CullerObject* object);
    virtual CullerObject* updateObject(CullerObject* object,
                                       const Vec3& position, float radius);
    virtual void optimize();
    virtual void clear();
    virtual void getAllObjects(std::vector<IObject*>& out);

    virtual void getObjects(const Vec3& from, const Vec3& to,
                            std::vector<std::pair<float, IObject*> >& out);
    virtual void getObjects(const Vec3& centre, float radius,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Vec3& minimum, const Vec3& maximum,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Frustum& frustum, std::vector<IObject*>& visible,
                            std::vector<IObject*>& allVisible, ObjectPredicator* predicator);
    virtual void clearGetObjects();
    virtual void appendGetObjects(const Vec3& centre, float radius,
                                  std::vector<IObject*>& out,
                                  ObjectPredicator* predicator);
    virtual ~QuadTreeCuller();

private:
    struct ObjectHolder;

    struct Node
    {
        Node();

        unsigned int count;                      
        Node* parent;                             
        Node* children[4];                        
        Vec3 position;                            
        float radius;                             
        std::list<ObjectHolder*> objects;         
    };

    struct NodeObject
    {
        Node* node;
        std::list<ObjectHolder*>::iterator iterator;
    };

    struct ObjectHolder : public CullerObject
    {
        ObjectHolder(QuadTreeCuller* owner, const Vec3& p, float r, IObject* o);

        Vec3 position;                            
        IObject* object;                          
        float radius;                             
         
         
        unsigned int generation;                  
        std::vector<NodeObject> nodes;            
    };

    void initNode(Node* node, const Vec3& centre, float childOffset,
                  float minimumWidth, float width);
    unsigned int insertObject(Node* node);
    void freeNode(Node* node);
    void getPosAndRadiusObjects(Node* node);
    void getBoxObjects(Node* node);
    void getDirectionObjects(Node* node);
     
     
     
    void getFrustumObjects(Node* node);
    void getFrustumVisibleObjects(Node* node);
    void getFrustumAllVisibleObjects(Node* node);
    void getAllObjects(Node* node);                    

     
     
     
    void collectWhollyInside(ObjectHolder* holder, IObject* object);

     
    volatile int m_refCount;                            
    int m_numberOfObjects;                     
    bool m_initialized;

     
    ObjectHolder* m_insertingObject;           
    const Vec3* m_queryOrigin;                 
    float m_queryRadius;                      
    std::vector<IObject*>* m_queryOut;         
    ObjectPredicator* m_queryPredicator;       
    unsigned int m_queryGeneration;            
    Node* m_root;                             

     
     
     
    std::vector<IObject*>* m_queryAllVisible;    
    const Frustum*         m_queryFrustum;       
                                                 
    Plane3                 m_queryPlanes[6];     
    int                    m_queryPlaneCount;    

     
     
    Vec3 m_directionStart;
    Vec3 m_boxMinimum;
    Vec3 m_directionEnd;
    Vec3 m_boxMaximum;
    Vec3 m_directionNormalized;               
     
     
    Vec3 m_horizontalDirectionNormalized;
    Vec3 m_horizontalCentre;
    float m_horizontalHalfLength;             
    std::vector<std::pair<float, IObject*> >* m_directionOut;  
};

}  
}  
}  

#endif  
