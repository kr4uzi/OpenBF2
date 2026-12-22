#line 1 "Animation/BoneAnimation/RagDoll.h"
 
 
 
 

#ifndef ANIMATION_BONEANIMATION_RAGDOLL_H      
#define ANIMATION_BONEANIMATION_RAGDOLL_H

#include <vector>

#include "../../Math/Vec3.h"
#include "../../Math/Mat4.h"

namespace dice {

namespace hfe {
    namespace io { class BitStream; }
    namespace world { class IObject; }
}

namespace anim {

class RagDollTemplate;
class Skeleton;

class RagDoll
{
public:

     

    struct Particle
    {
        Particle();
        Particle(const hfe::Vec3& position, int bone, float mass, float size);

          hfe::Vec3 m_position;
          hfe::Vec3 m_oldPosition;       
          hfe::Vec3 m_acceleration;      
          hfe::Vec3 m_lastMove;          
          hfe::Vec3 m_netPosition;       
          hfe::Vec3 m_force;             
          int   m_bone;                  
          float m_mass;                  
          float m_size;                  
          bool  m_netControlled;         
          bool  m_collided;              
          bool  m_byte56;                
          bool  m_byte57;
    };

     
     
    struct ParticleCollision
    {
        float m_strength;
        int   m_material;
    };

    explicit RagDoll(RagDollTemplate& templ);
    ~RagDoll();

     
    void wakeUp();
     
     
     
     
    void addForce(int bone, const hfe::Vec3& force);
     
     
    const hfe::Vec3& getParticleSpeed(int bone);
     
     
    const ParticleCollision* getParticleCollision();

    void verlet(float dt);
    void accumulateForces();
    void addHitImpact(Particle& particle, const hfe::Vec3& normal, int material);
    void checkCapsuleConstraints();
    void getCollidingObjects();
    static void restoreCollidingObjects();
    void checkCollisionCapsulesAgainstObjects();
    void checkCollisionConstraints();
    void checkDistanceConstraints();
    void checkDistanceLessThanConstraints();
     
    void drawDebugLine(const hfe::Vec3& from, const hfe::Vec3& to,
                       const hfe::Vec4& colour);
    void checkAngularConstraints();
    void checkLegAngularConstraints();
    void checkDihedralAngleConstraints();
    void satisfyConstraints();
     
    void drawConstraints();
    hfe::Vec3 getForward();
    hfe::Vec3 getRight();
    hfe::Vec3 getUp();
     
     
    void reset(const hfe::Mat4& transform, const hfe::Vec3& velocity);
     
     
    const hfe::Vec3& update(float dt);
    void setIsClient(bool isClient);
    static void skipCurrentState(hfe::io::BitStream* stream);
    void writeCurrentState(hfe::io::BitStream* stream);
    void readCurrentState(hfe::io::BitStream* stream);
     
    Particle& getCenter();
    void applyOnSkeleton();
     
    hfe::Vec3 getLowestVisiblePosition();

     
    static std::vector<hfe::world::IObject*> m_objects;

     
      bool  m_byte00;                  
      std::vector<Particle> m_particles;    
      RagDollTemplate* m_template;
      Skeleton* m_skeleton;            
      bool  m_forceApplied;            
      bool  m_awake;                   
      bool  m_byte1A;                  
      bool  m_byte1B;                  
      hfe::Vec3 m_position;            
      hfe::Vec3 m_vec28;               
      float m_sleepTimer;              
      ParticleCollision m_particleCollision;    
      bool  m_hasCollision;            
      bool  m_byte41;                  
      bool  m_byte42;
      bool  m_byte43;
      float m_collisionTimer;          
      float m_stepAccumulator;         
      float m_gravityOverTime;         
      float m_gravityTime;             
      int   m_updateMode;              
      float m_clientTimer;             
      bool  m_exited;                  
      bool  m_isClient;
      bool  m_firstNetState;           
      bool  m_settled;                 
};

}  
}  

#endif  
