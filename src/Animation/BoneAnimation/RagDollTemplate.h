#line 1 "Animation/BoneAnimation/RagDollTemplate.h"
 
 
 
 
 

#ifndef ANIMATION_BONEANIMATION_RAGDOLLTEMPLATE_H      
#define ANIMATION_BONEANIMATION_RAGDOLLTEMPLATE_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../Math/Vec3.h"      
#include "../../Math/Mat4.h"      
#include "RagDoll.h"              
#if DEDICATED && !defined(_MSC_VER)
#include "../../Platform/X87Compat.h"
#endif

namespace dice {
namespace anim {

class Skeleton;           

 
#if DEDICATED && !defined(_MSC_VER)
typedef float RagDollBoneDistance;
#else
typedef float RagDollBoneDistance;
#endif

class RagDollTemplate
{
public:
     
    struct BoneMapping                        
    {
        int m_bone;
        int m_partA;                          
        int m_partB;
    };
    struct Constraint                         
    {
        int   m_a;                            
        int   m_b;
        float m_length;                       
    };
    struct AngleConstraint
    {
        int   m_a, m_b, m_c;
        float m_distAB, m_distBC;
        float m_distAC;                       
    };
    struct DihedralAngleConstraint
    {
        int   m_a, m_b, m_c, m_d;
        float m_distAB, m_distBC, m_distCD;
        float m_targetAD;                     
    };
    struct DistanceLessThanConstraint         
    {
        int   m_a, m_b;
        float m_minDistance;
    };

     
    static void init();
    static void shutdown();
    static void autoInit();                   

    RagDollTemplate();
     
    ~RagDollTemplate();
     
    RagDoll* makeInstance(const hfe::Mat4& transform, const hfe::Vec3& velocity, Skeleton& skeleton);
    void removeInstance(RagDoll* ragDoll);
    void updateInstances(bool sortFromViewer, const hfe::Vec3& viewerPos, const hfe::Vec3& viewerDir,
                         float dt);           

     
     
    void  addForce(int bone, const hfe::Vec3& force);
    RagDollBoneDistance getBoneDistance(int boneA, int boneB);
    void  lockBone(int fromBone, int toBone);
    void  addParticle(int bone, float mass);
    std::list<Constraint>::iterator findConstraint(int particleA, int particleB);
    int   findParticleIndex(int bone);
    int   findBoneIndex(int particleIndex);
    void  addAngularConstraint(int a, int b, int c, float angleDeg);
    void  addDihedralAngleConstraint(int a, int b, int c, int d, float angleDeg);
    void  addDistanceLessThanConstraint(int a, int b, float minDistance);
    void  toSkeleton(int bone, int partA, int partB);
    void  addDistanceConstraint(int a, int b);
    void  addCapsuleCollision(int a, int b);
    void  addJointConstraint(int a, int b);
    void  removeConstraint(int a, int b);
     
     
    void  writeConstraints();
    void  skeleton(const std::string& name);
    void  setParticleCollisionCriteria(float minImpact, float debounce);

     
     
      bool  m_drawConstraints;                  
      bool  m_active;                           
      bool  m_resetRequested;                   
      float m_gravity;                          
      std::vector<BoneMapping>       m_boneMappings;
      std::vector<RagDoll::Particle> m_particles;       
      std::vector<std::pair<int, int> > m_bones;        
      std::vector<bool> m_lockedBones;          
      std::vector<int>  m_linkModes;            
      std::vector<int>  m_vector4C;             
      std::list<Constraint> m_distanceConstraints;
      std::list<Constraint> m_capsuleConstraints;       
      std::list<Constraint> m_jointConstraints;         
      std::list<AngleConstraint> m_angularConstraints;
      std::list<DihedralAngleConstraint> m_dihedralAngleConstraints;
      std::list<DistanceLessThanConstraint> m_distanceLessThanConstraints;
      Skeleton* m_skeleton;                     
      RagDoll*  m_lastInstance;                 
      float m_particleCollisionCriteria1;       
      float m_particleCollisionCriteria2;       

private:
     
     
     
      unsigned int m_unaccessed80;

     
     
     
    std::map<RagDoll*, bool> myInstances;

public:
      int m_particleIndexes[128];               
};

 
extern RagDollTemplate* g_ragDollTemplate;

}  
}  

#endif  
