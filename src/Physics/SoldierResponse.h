#line 1 "Physics/SoldierResponse.h"
 
 
 
 

#ifndef PHYSICS_SOLDIERRESPONSE_H      
#define PHYSICS_SOLDIERRESPONSE_H

#include "PointResponsePhysics.h"

namespace dice {
namespace hfe {

class SoldierNetworkable;       
class SoldierSound;             
namespace ai { class AIObjectPhysical; }    

namespace ai { class AIObjectPhysical; }    

namespace world {

class SoldierResponsePhysics : public PointResponsePhysics
{
public:
    SoldierResponsePhysics();
    virtual ~SoldierResponsePhysics();

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  reset();                            
    virtual unsigned int getClassID() const;          
    virtual void  checkObjectVsObject(IObject*, IObject*, float, bool);
    virtual void  checkVsTerrain(float dt);           
    virtual void  impulseOn(const Vec3&, const Vec3&, const Vec3&, float, int, int);    
    virtual void  solveImpulse(IPhysicsNode*);
    virtual void  addFriction(IPhysicsNode*);
    virtual void  setCollisionChecked(unsigned int);  
    virtual unsigned int getCollisionChecked() const;
    virtual bool  getIsIntersectingTerrain(Vec3&) const;    
    virtual unsigned char getPermanentGrip() const;   
    virtual void  setPermanentGrip(unsigned char);
    virtual void  setSurfacePositionalSpeed(const Vec3&);   
    virtual const Vec3& getSurfacePositionalSpeed() const;
    virtual const Vec3& getPositionalAdjusts() const;       
    virtual bool  poseChangeTest(IObject*, IObject*, float);
    virtual bool  testIfValidTransformation(const Mat4&, bool);

     
    void checkIfCrushedByVehicle();
     
    float getSoldierHeight(int* countOut, float* stepOut);
     
     
     
     
    static void checkSoldierVsSoldier(IObject*, IObject*, float, float);
    void hitByMovingObject(const Vec3&);
     
    float checkSoldierVsMesh(IObject*, IObject*, float, float, bool);
     
     
    static void checkSoldierVsPoint(IObject*, IObject*, float);
     
    float internal_checkVsTerrain(float dt, float scale);
     
    void internalImpulseOn(const Vec3&, const Vec3&, float, int, int, bool);
    bool expandSoldierCollision(const Vec3&, const Vec3&, float, IObject*, float);    
    bool soldierPoseChangeCheckVsSoldier(const Vec3&, const Vec3&, float, IObject*, float);    
    bool soldierPoseChangeCheckVsMesh(const Vec3&, const Vec3&, float, IObject*, float);

protected:
     
    friend class dice::hfe::SoldierNetworkable;
    friend class dice::hfe::SoldierSound;
     
     
    friend class Soldier;
     
     
    friend class GenericFireArm;
     
     
    friend class SoldierDeviationComp;
     
     
    friend class dice::hfe::ai::AIObjectPhysical;

     
    friend class dice::hfe::ai::AIObjectPhysical;

     
      volatile int     m_refCount;                   
     
     
     
      Vec3    m_positionalAdjusts1;         
      Vec3    m_positionalAdjusts2;         
      Vec3    m_surfacePositionalSpeed;     
      Vec3    m_positionalAdjusts3;         
      Vec3    m_feetContactNormal;          
      int     m_contactCount;               
      float   m_averageFriction;            
      float   m_averageElasticity;          
      float   m_averageResistance;          
     
      unsigned char m_frictionFlags;        
      unsigned char m_permanentGrip;        
      int     m_dwordE4;                    
      unsigned int m_collisionChecked2;     
      Vec3    m_intersectingTerrainPoint;   
      bool    m_isIntersectingTerrain;      
      bool    m_byteF9;                     
      bool    m_byteFA;                     
                                                      
      bool    m_isFloating;                 
};

}  
}  
}  

#endif  
