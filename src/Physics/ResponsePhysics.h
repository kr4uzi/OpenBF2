#line 1 "Physics/ResponsePhysics.h"
 
 
 
 

#ifndef PHYSICS_RESPONSEPHYSICS_H      
#define PHYSICS_RESPONSEPHYSICS_H

#include <vector>

#include "PointResponsePhysics.h"

namespace dice {
namespace hfe {
namespace world {

class EngineTemplate;
class IObjectTemplate;

class ResponsePhysics : public PointResponsePhysics
{
    friend class PhysicsNode;                         
public:
     
    struct Contact
    {
          Vec3  position;           
          Vec3  normal;             
          Vec3  negativeSpeed;      
          float normalSpeed;        
          float elasticity;         
          float friction;           
    };

     
     
     
    struct EffectRecord
    {
          int   active;                     
          int   id0;                        
          int   id1;                        
          void* sound;                      
          float speedSq;                    
          float timer;                      
          Vec3  position;                   
          Vec3  normal;                     
          Vec3  direction;                  
    };

    ResponsePhysics();
    virtual ~ResponsePhysics();                       

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  reset();
    virtual unsigned int getClassID() const;          
    virtual void  checkObjectVsObject(IObject*, IObject*, float, bool);
    virtual void  checkVsTerrain(float);
    virtual void  impulseOn(const Vec3&, const Vec3&, const Vec3&, float, int, int);
    virtual void  solveImpulse(IPhysicsNode*);
    virtual void  addFriction(IPhysicsNode*);
    virtual void  setCollisionChecked(unsigned int);  
    virtual bool  getIsIntersectingTerrain(Vec3&) const;    
    virtual unsigned char getPermanentGrip() const;   
    virtual void  setPermanentGrip(unsigned char);
    virtual const Vec3& getPositionalAdjusts() const;       
    virtual void  updateEffect(float dt);

     
    void computeFriction(Vec3*, float*, float*, const EngineTemplate*, const Vec3&, float,
                         const Vec3&, const Vec3&, bool);
    void addFrictionNew(IPhysicsNode*);
    void addEffect(int, int, Vec3, float, const Vec3&, const Vec3&);
    void playCollisionEffect(const Vec3&, const IObjectTemplate*, const Vec3&, const Vec3&);    
    bool getShouldTestDeathMaterial();                              
                                                                    
                                                                    

protected:
     
      int     m_refCount;                  
      Vec3    m_positionalAdjusts;         
      Vec3    m_rootPositionalAdjusts;     
      Vec3    m_speedAdjusts;              
      Vec3    m_averageNormal;             
      Vec3    m_averageSpeed;              
      Vec3    m_averagePosition;           
      int     m_contactCount;              
      float   m_averageFriction;           
      float   m_averageElasticity;         
      float   m_averageResistance;         
      unsigned char m_grip;                
      unsigned char m_permanentGrip;       
      int     m_dwordF0;                   
      int*    m_sharedF4;                  
                                                      
                                                      
      Vec3    m_intersectingTerrainPoint;  
      bool    m_isIntersectingTerrain;     
      int     m_shouldTestDeathMaterial;   
      float   m_peakAdjustSq;              
      int     m_pushLevel;                 
      float   m_hardPush;                  
                                                      
      std::vector<Contact> m_contacts;     
      EffectRecord m_effect0;              
      EffectRecord m_effect1;
};

}  
}  
}  

#endif  
