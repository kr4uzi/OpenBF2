/* RECON: partial */ #line 1 "Physics/Bsp.h"
 
 
 
 
 

#ifndef PHYSICS_BSP_H      
#define PHYSICS_BSP_H

#include <vector>

#include "../Math/LocalBoundingBox.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace io { class IStream; }

namespace world {

struct CollisionFace;                             
class  BspV8;
struct Bsp;

 
bool rayIntersectsBoundingBox(const Vec3& origin, const Vec3& inverseDirection,
                               const LocalBoundingBox& bounds);

 
 
struct BspNode
{
    struct Face                                   
    {
        int            lastQueryStamp;            
        Vec3           normal;                    
        unsigned short material;                  
        unsigned short v0, v1, v2;                
    };

    struct SplitPlane
    {
        Vec3 point;                               
        Vec3 normal;                              
    };

    struct Context
    {
        const std::vector<Vec3>* vertices;         
        Vec3 origin;                              
        Vec3 end;                                 
        Vec3 inverseDirection;                    
        unsigned char unused28[4];                 
        bool backFaces;                           
        bool noFacingFilter;                      
        bool firstHit;                            
        Vec3 closestPoint;                        
        float closestAlong;                       
        float closestPlaneDistance;               
    };

    int      faceCount;                           
    Face**   faces;                               
    Vec3     planePoint;                          
    Vec3     planeNormal;                         
    BspNode* childNode1;                          
    BspNode* childNode2;                          

    static const Vec3 axis[3];

    BspNode();                                    
    void destroy();                               
    void addFace(Face* face);                     

     
    bool getCollidingFaces(bool frontFaces) const;    
                                                      
    bool getCollidingFacesInsideCapsule() const;
    bool getCollidingFacesInsideSphere() const;
    bool getAllFaces(bool frontFaces) const;
    void printInfo(int depth);                        
     
     
    bool load(io::IStream* stream, Face**& faceLists, Face*& faceRecords, BspNode*& nodes);
    bool save(io::IStream* stream, const Bsp& bsp) const;
    void autoSplit(const LocalBoundingBox& bounds, Bsp& bsp);
    bool findSplitPlane(const LocalBoundingBox& bounds, Bsp& bsp);
    void createChildNodesFromSplitPlane(Bsp& bsp);
    static void splitBoundingBox(LocalBoundingBox* left, LocalBoundingBox* right,
                                 const LocalBoundingBox& bounds, const SplitPlane& plane);
    void autoAddSplitPlane(const std::vector<Vec3>& vertices, const Vec3& minimum,
                           const Vec3& maximum, const Vec3& normal, float step, Bsp& bsp);
    const Face* getClosestFace(Context& context, const LocalBoundingBox& bounds) const;
};

 
 
struct Bsp
{
    unsigned char m_flag0;                        
                                                  
    BspNode  bspNode;                             
    int      m_numFaces;                          
                                                  
    int      m_numNodes;                          
    void*    m_pool34;                            
    void*    m_pool38;                            
    int      m_faceListSlots;                     
    float    m_minSplitSize;                      
    int      m_minSplitFaces;                     
    const std::vector<Vec3>* m_buildVertices;     
    int      m_totalFaceRefs;                     
    BspV8*   bspV8;                               

    Bsp();
    ~Bsp();
    void destroy();                               

     
     
    bool load(io::IStream* stream, const std::vector<Vec3>* vertices,
              const std::vector<CollisionFace>* faces);
     
     
    bool build(const std::vector<Vec3>* vertices, const std::vector<CollisionFace>* faces, int a4);
    bool save(io::IStream* stream) const;         

     
     
     
     
     
    bool getCollidingFaces(std::vector<const BspNode::Face*>& out, const Vec3& p0, const Vec3& p1,
                           bool frontFaces) const;
     
     
    bool getCollidingFacesInsideCapsule(std::vector<const BspNode::Face*>& out, const Vec3& p0,
                                        const Vec3& p1, float radius) const;
     
     
     
    const BspNode::Face* getClosestFace(Vec3* outPoint, float* outT, float* outPlaneDist,
                                        const Vec3& p0, const Vec3& dir,
                                        const LocalBoundingBox& box, const std::vector<Vec3>& verts,
                                        bool noFacingFilter, bool backFaces, bool firstHit) const;

     
    int getFaceIndex(const BspNode::Face* face) const;
     
     
    unsigned int findFaceIndex(const BspNode::Face* face) const;
    int  getApproxBspSize() const;                
    void printInfo();                             

     
    BspNode* allocateNewBspNode(std::vector<BspNode::Face*>& faces);
    BspNode::Face** allocateNewFaceList(int count);

    static int m_totalCheckedFaces;
    static std::vector<const BspNode::Face*>* m_argFaces;
    static const Vec3* m_argPosition;
    static Vec3 m_argDirection;
    static const Vec3* m_argPositionAndDirection;
    static float m_argRadius;
                                                  
                                                  
};

 
 
 
class BspV8
{
public:
    struct Node                                   
    {
        float        split;
        unsigned int flags;
        unsigned int child[2];
    };

     
     
    struct SearchContext
    {
        int   collectAll;                         
                                                  
        bool  done;                               
        Vec3  origin;                             
        Vec3  dir;                                
        float epsilon;                            
        float radius;                             
        bool  backFaces;                          
                                                  
                                                  
        bool  noFacingFilter;                     
                                                  
                                                  
        bool  firstHit;                           
                                                  
        std::vector<const BspNode::Face*>* result;    
        const BspNode::Face* closestFace;         
        Vec3  closestPoint;                       
        float closestT;                           
        float closestPlaneDist;                   
    };

    BspV8();
    ~BspV8();

     
     
     
     
     
     
     
    bool load(io::IStream* stream, const std::vector<Vec3>* vertices,
              const std::vector<CollisionFace>* faces);
     
     
     
    bool build(const std::vector<Vec3>* vertices, const std::vector<CollisionFace>* faces, int a4);
    bool save(io::IStream* stream) const;         

     
     
     
    void copyFaces(const std::vector<CollisionFace>* faces);

     
     
     
     
     
    bool getCollidingFaces(std::vector<const BspNode::Face*>& out, const Vec3& p0, const Vec3& p1,
                           float radius, bool backFaces) const;
     
     
     
    const BspNode::Face* getClosestFace(Vec3* outPoint, float* outT, float* outPlaneDist,
                                        const Vec3& p0, const Vec3& dir,
                                        bool noFacingFilter, bool backFaces, bool firstHit) const;

    const std::vector<BspNode::Face>& getFaces() const /* RECON: unverified */ { return m_faces; }
    const BspNode::Face* getFaceVector() const;

private:
     
    void getCollidingFaces(const Node& node, float tMin, float tMax, SearchContext* ctx) const;
    bool getSphereCollidingFaces(const Node& node, SearchContext* ctx) const;
    bool copyCollidingFaces(SearchContext* ctx, unsigned int start, unsigned int count) const;
    void findClosestFace(const Node& node, unsigned int side, SearchContext* ctx, // [CHOSEN, not recovered] void inferred from unset return register
                         unsigned int start, unsigned int count) const; // [CHOSEN, not recovered] continuation of inferred void declaration

    mutable std::vector<BspNode::Face> m_faces;   
    Vec3                         m_min;           
    Vec3                         m_max;           
    std::vector<Node>            m_nodes;         
    std::vector<unsigned short>  m_faceIndices;   
    const std::vector<Vec3>*     m_vertices;      
    mutable int                  m_queryCounter;  
};

}  
}  
}  

#endif  
