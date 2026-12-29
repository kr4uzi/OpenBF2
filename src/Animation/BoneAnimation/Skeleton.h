/* RECON: partial */ #line 1 "Animation/BoneAnimation/Skeleton.h"
 


#ifndef ANIMATION_BONEANIMATION_SKELETON_H      
#define ANIMATION_BONEANIMATION_SKELETON_H

#include <cstddef>
#include <string>
#include <vector>

#include "../../Math/Mat4.h"
#include "../../Math/Vec3.h"

namespace dice {
 
 
namespace hfe { namespace io { class IStream; } struct Quat; }
namespace anim {

class BoneAnimation;

struct MatrixRow
{
    float x, y, z, w;

    MatrixRow() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) /* RECON: unverified */ {}

    void set(float newX, float newY, float newZ, float newW)
    /* RECON: unverified */ {
        float* values = &x;
        values[0] = newX;
        values[1] = newY;
        values[2] = newZ;
        values[3] = newW;
    }

    static void* operator new[](std::size_t, void* place) /* RECON: unverified */ { return place; }
};

class Skeleton
{
public:
     
    struct IkHandle
    {
          hfe::Vec3 m_target;
          hfe::Mat4 m_transform;
          int       m_boneIndex;
          int       m_effectorBoneIndex;

          IkHandle()
          /* RECON: unverified */ {
              m_target.x = 0.0f;
              m_target.y = 0.0f;
              m_target.z = 0.0f;
              MatrixRow* rows = new (m_transform.m) MatrixRow[4];
              rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f;
          }
    };


     

    struct ApplyStage
    {
          float m_weight;           
          BoneAnimation* m_animA;
          float m_timeA;
          float m_blend;            
          float m_weightFactor;     
          BoneAnimation* m_animB;   
          float m_timeB;
    };


     

    struct Bone
    {
        Bone();
        ~Bone();

          hfe::Mat4 m_transform;                      
                                                                
          hfe::Mat4* m_override;                      
         
         
          char  m_ikHandleIndex;                      
         
         
          bool  m_transformEnabled;                   
    };


     

    struct BoneTemplate
    {
        BoneTemplate();

          int   m_index;                              
                                                                
          short m_nameId;                             
                                                                
                                                                
          short m_parentIndex;                        
          int   m_depth;                              
                                                                
         
         
         
          hfe::Vec3 m_collisionOffset;                
          float m_float18;                            
          float m_float1C;                            
          int   m_dword20;                            
    /* RECON: placeholder declaration */ public: ~BoneTemplate(); };

    Skeleton();                                                 

     
     
     
    Skeleton(const std::string& name, bool* loaded, hfe::io::IStream* stream);
    ~Skeleton();
     
     
    Skeleton& operator=(Skeleton& other);
     
     
    void transform(const hfe::Mat4* parent, int maxDepth);

     
    void transformUsedBones(const hfe::Mat4* parent, const std::vector<int>& usedBones);

     
    void calculateRelativeTransforms(const hfe::Mat4& transformation);

     
     
    void setRelativeBoneTransform(int boneIndex, const hfe::Quat& rotation,
                                  const hfe::Vec3* position, float weight);

     
     
     
    short getBoneIndex(short nameId) const;
    void setSkeletonCollisionBone(short nameId, int material, const hfe::Vec3& offset,
                                  float radius, float length);
    void setSkeletonCollisionBone(const std::string& name, int material,
                                  const hfe::Vec3& offset, float radius, float length);

     
     
    void executeAnimations();

     
     
     
    void buildApplyAnimationData(bool clearQueue);
    void applyBlendedAnimationStage(const ApplyStage& stage);
    void applySimpleAnimationStage(const ApplyStage& stage);
     
     
     
    void applyAnimation(BoneAnimation* animation, float time, float weight,
                        float weightFactor);
    void applyAnimations(BoneAnimation* animationA, BoneAnimation* animationB,
                         float timeA, float timeB, float blend, float weight,
                         float weightFactor);
    void calculateTransformed(int boneIndex, BoneAnimation* animation, float time,
                              hfe::Quat& outRotation, hfe::Vec3& outPosition);
     
    void getCollisionBoneTransform(hfe::Mat4* out, const hfe::Mat4& transformation,
                                   int boneIndex, const Bone& bone) const;

     
    bool checkRayVsSkeleton(hfe::Vec3* hitPosition, hfe::Vec3* hitNormal,
                            int* hitPart, int* hitBone, float* fraction,
                            const hfe::Vec3& start, const hfe::Vec3& end,
                            const hfe::Mat4& transformation);
     
    void clearAllIk();
     
     
     
    int applyIkSolver(const IkHandle& handle);
     
    void applyIk(int boneIndex, int effectorBoneIndex, const hfe::Vec3& target,
                 const hfe::Mat4& transform);

     
     
     
     
    void removeAllPostAbsoluteBoneTransforms();
     
    void addHitPoint(int boneIndex, const hfe::Vec3& position);
    void debugDrawBlendInfo();
     
    void debugDraw(const hfe::Mat4& transformation) const;
     
    void debugDrawCollisionBones(const hfe::Mat4& transformation) const;
    static void initMemory();
    static void closeMemory();


     
     
     
     

      float m_float00;                                
     
     
      Bone* m_bones;
     
      BoneTemplate* m_boneTemplates;
     
     
      bool  m_hasLoadedArrays;
     
     
     
     
      hfe::Mat4* m_transforms;
      int   m_boneCount;                              
     
     
     
      std::vector<IkHandle> m_ikHandles;
      std::vector<int> m_vector24;                    
                                                                
      std::vector<ApplyStage> m_pendingStages;
      bool  m_byte3C;                                 
};

}  
}  

#endif  
