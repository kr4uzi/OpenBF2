/* RECON: partial */ #line 1 "Physics/BspBuilder.h"
 
 
#ifndef PHYSICS_BSPBUILDER_H
#define PHYSICS_BSPBUILDER_H

#include <vector>
#include "../Math/Vec3.h"

namespace dice { namespace hfe { namespace world {
struct CollisionFace;

struct AABB
{
    Vec3 mins, maxs;
    AABB() /* RECON: unverified */ { clear(&mins.x); clear(&maxs.x); }  // [CHOSEN, not recovered] clearing through float pointer guessed
    AABB(const AABB& other)  // [CHOSEN, not recovered] added copy constructor, form from copy listing
        : mins((&other.mins.x)[0], (&other.mins.x)[1], (&other.mins.x)[2]),  // [CHOSEN, not recovered] reads through float pointer chosen by trial
          maxs((&other.mins.x)[3], (&other.mins.x)[4], (&other.mins.x)[5]) /* RECON: unverified */ {}  // [CHOSEN, not recovered] reads through float pointer chosen by trial
    static void clear(float* v) /* RECON: unverified */ { v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; }
    void fitPointSet(const Vec3* points, unsigned int count);
};

struct BspBuilderFace
{
    const CollisionFace* face;                   
    AABB bounds;                                 
    unsigned int index;                          
    AABB clippedBounds;                          
    bool clippedAway;                            
    Vec3 normal;                                 
    BspBuilderFace() /* RECON: unverified */ {}
};

struct BspBuilderNode
{
    AABB bounds;                                 
    std::vector<BspBuilderFace*> faces;           
    BspBuilderNode* children[2];                  
    int axis;                                    
    float split;                                 
    BspBuilderNode()
    /* RECON: unverified */ {
        children[0] = children[1] = 0;
        axis = -1;
        split = 0.0f;
    }
};

 
 
bool clipPolyToPlane(Vec3* output, unsigned int* count, const Vec3* input,
                     unsigned int inputCount, float plane, int axis, bool positiveSide);
 
bool clipTriToAABB(Vec3* output, unsigned int* count, const Vec3* triangle,
                   const Vec3& minimum, const Vec3& maximum);
 
bool getMinimalTriAABBInAABB(AABB* output, const Vec3* triangle, const AABB& bounds);

struct BspSimpleNode
{
    float split;
    int axis;
    unsigned int children[2];
    unsigned int faceCount[2];
    const unsigned int* faceIndices[2];
};

class BspBuilder
{
public:
    BspBuilder(const std::vector<Vec3>& vertices, const std::vector<CollisionFace>& faces, int mode);
    ~BspBuilder();
    const Vec3& getMins() const;
    const Vec3& getMaxs() const;
    const std::vector<BspSimpleNode>& getNodes() const;
    unsigned int getNumFaceReferences() const;

private:
    void build(BspBuilderNode& node, unsigned int depth);
    void build2(BspBuilderNode& node, unsigned int depth);
    unsigned int classifyFace(const BspBuilderFace& face, const BspBuilderNode& node,
                              float split, int axis);
    unsigned int buildSimpleNode(BspBuilderNode& node);
    void partition(const std::vector<BspBuilderFace*>& faces, const AABB& parent,
                   const AABB& left, std::vector<BspBuilderFace*>& leftFaces,
                   const AABB& right, std::vector<BspBuilderFace*>& rightFaces,
                   int axis, float split, std::vector<BspBuilderFace*>& coplanar);
    float computeCost(const AABB& bounds, unsigned int count);
    void createLeaf(const BspBuilderNode& node, unsigned int depth);
    void deleteNode(BspBuilderNode* node);

    const std::vector<Vec3>& m_vertices;          
    BspBuilderFace* m_faces;                      
    BspBuilderNode* m_root;                       
    std::vector<BspSimpleNode> m_nodes;            
    std::vector<unsigned int> m_faceReferences;  
    unsigned int m_maxDepth;                      
    float m_minImprovement;                       
    unsigned int m_maxLeafSize;                   
    unsigned int m_smallNodeSize;                 
    unsigned int m_leafThreshold;                 
    float m_epsilon;                              
    float m_coplanarEpsilon;                      
     
    struct Statistics
    {
        unsigned int minimum, maximum, total, count;
        Statistics() : maximum(0), total(0), count(0) /* RECON: unverified */ {}
    };

    Statistics m_faceStatistics;
    Statistics m_depthStatistics;
    unsigned int m_leafCount, m_emptyLeaves, m_numFaceReferences;  
     
     
};
} } }
#endif
