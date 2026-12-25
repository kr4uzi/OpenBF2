/* RECON: partial */ #line 1 "Scene/Object/BinTreeCuller.h"
 

#ifndef SCENE_OBJECT_BINTREECULLER_H
#define SCENE_OBJECT_BINTREECULLER_H

#include "ICuller.h"
#include "../../Math/Frustum.h"    
#include <string>

namespace dice {
namespace hfe {
namespace io { class INonlinearStream; }
namespace world {

class IObjectTemplate;

class BinTreeCuller : public ICuller
{
public:
    BinTreeCuller();
    static IBase* create(unsigned int iid, IBase* outer);

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual unsigned int getClassID() const;
    virtual CullerObject* createObject(const Vec3& position, float radius, IObject* object);
     
    virtual void initQuadTree(const Vec3&, float, float, float);
    virtual void destroyObject(CullerObject* object);
    virtual CullerObject* updateObject(CullerObject* object, const Vec3& position, float radius);
    virtual void optimize();
    virtual void clear();
    virtual void getAllObjects(std::vector<IObject*>& out);

#if defined(_WIN32)
    virtual void getObjects(const Frustum& frustum, std::vector<IObject*>& visible,
                            std::vector<IObject*>& allVisible, ObjectPredicator* predicator);
    virtual void getObjects(const Vec3& minimum, const Vec3& maximum,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Vec3& centre, float radius,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Vec3& from, const Vec3& to,
                            std::vector<std::pair<float, IObject*> >& out);
#else
    virtual void getObjects(const Vec3& from, const Vec3& to,
                            std::vector<std::pair<float, IObject*> >& out);
    virtual void getObjects(const Vec3& centre, float radius,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Vec3& minimum, const Vec3& maximum,
                            std::vector<IObject*>& out, ObjectPredicator* predicator);
    virtual void getObjects(const Frustum& frustum, std::vector<IObject*>& visible,
                            std::vector<IObject*>& allVisible, ObjectPredicator* predicator);
#endif

    virtual void clearGetObjects();
    virtual void appendGetObjects(const Vec3& centre, float radius,
                                  std::vector<IObject*>& out,
                                  ObjectPredicator* predicator);
    virtual ~BinTreeCuller();

     
     
    int save(const std::string& filename);
    int load(const std::string& filename);

private:
     
     
    struct Node : public CullerObject
    {
        explicit Node(BinTreeCuller* owner);

        bool isInternal() const /* RECON: unverified */ { return left != 0; }
        bool updateNodePosAndRadius();
        void propagateWeightAndMaxDepth();

        Node* left;                          
        Node* right;                         
        Node* parent;                        
        Vec3  position;                      
        float radius;                        
        union
        {
            IObject* object;                 
            struct
            {
                unsigned short weight;       
                unsigned short maxDepth;     
            } metrics;
        } payload;
    };

    void insertNode(Node* start, Node* node);
    void insertNode(Node* node);
    void removeNode(Node* node);
    void updateNodePosAndRadius(Node* node);
    void clear(Node* node);
    void getAllObjects(Node* node);
     
    void getAllObjects(Node* node, int depth);
    void getObjectsByOriginAndRadius(Node* node);
    void getObjectsInBoxByStartAndEndPos(Node* node);
    void getDirectionObjects(Node* node);
     
     
     
    void getObjectsByFrustum(Node* node);
    void getObjectsByFrustumNonPred(Node* node);
    void getAllObjectsNonPred(Node* node);
     
    void calcWeightsAndMaxDepths(Node* node);
    void balanceTree(Node* node, int depth);

    void saveObject(io::INonlinearStream* stream, IObject* object);
    void saveTree(io::INonlinearStream* stream, Node* node, int& index);
     
    unsigned int loadObject(io::INonlinearStream* stream, const IObjectTemplate* objectTemplate);
    void loadTree(io::INonlinearStream* stream, Node* node, std::vector<IObject*>* objects,
                  std::vector<Node*>* nodes);

    friend struct CullerTraversalFixture;  

    static unsigned short nodeWeight(const Node* node);
    static unsigned short nodeMaxDepth(const Node* node);

    Vec3& directionMidpoint() /* RECON: unverified */ { return m_queryOrigin; }
    Vec3& boxMinimum() /* RECON: unverified */ { return m_directionStart; }
    Vec3& boxMaximum() /* RECON: unverified */ { return m_directionEnd; }

    volatile int   m_refCount;                          
    Node* m_root;                              
    bool  m_locked;                            

     
     
    std::vector<IObject*>* m_queryOut;           
    ObjectPredicator*      m_queryPredicator;   
     
    Vec3                   m_queryOrigin;
    float                  m_queryRadius;      

     
     
    Frustum                m_queryFrustum;       
    std::vector<IObject*>* m_queryAllVisible;    
     
     
     
    Vec3 m_directionStart;
     
    Vec3 m_directionEnd;
    Vec3 m_direction;                         
    Vec3 m_directionOverLengthSquared;        
     
    std::vector<std::pair<float, IObject*> >* m_directionOut;  

     
     
     
    int m_traversalChild[256];                   
    Node* m_traversalNode[256];                 
};

}  
}  
}  

#endif  
