/* RECON: partial */ #line 1 "Game/Objects/Game/Ladder.h"
 
 

#ifndef GAME_OBJECTS_GAME_LADDER_H      
#define GAME_OBJECTS_GAME_LADDER_H

#include <map>

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
namespace world {

class LadderTemplate;
class LadderContainer;
class PlayerControlObject;
class ISoldier;

 
 

#ifndef ENUMDEF_LadderExitType
#define ENUMDEF_LadderExitType
enum LadderExitType
{
    LadderExitNone   = 0,
    LadderExitTop    = 1,
    LadderExitBottom = 2,
    LadderExitSide   = 3
};
#endif


 
 
class Ladder : public SimpleObject
{
public:
    explicit Ladder(const LadderTemplate* objectTemplate);    
    virtual ~Ladder();                                

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

    virtual bool  handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                  int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void  initNetworkableComp();              

     
    float getLadderHeight();                          
    float getAbsoluteTop();                           
    float getAbsoluteBottom();                        
    float getAbsoluteBottomReal();                    
    void  recalcBounds();                             

     
    void  attachSoldier(ISoldier* soldier);
    void  detachSoldier(ISoldier* soldier);
    float getCurrentState(ISoldier* soldier);         
    void  setCurrentState(ISoldier* soldier, float state);    
    LadderExitType checkLimits(const Mat4& transform, bool climbingUp, bool climbingDown);
    Vec3  snapSoldierPosToLadder(const Vec3& position);       
    int   checkCollision(const Mat4& transform, LadderContainer* container);

    int   getLadderId() const                        /* RECON: unverified */ { return m_ladderId; }

     
     
    static int globalLadderId;
    static std::map<int, Ladder*> m_ladders;

protected:
    friend class PlayerControlObject;                  
     
      volatile int   m_refCount;                     
      const LadderTemplate* m_template;     
      int   m_ladderId;                     
                                                      
      bool  m_boundsDirty;                  
                                                      
      char  _pad145[3];
      float m_ladderHeight;                 
      int   _dword14C;                      
                                                      
      float m_absoluteTop;                  
      float m_absoluteBottom;               
      float m_absoluteBottomReal;           
};

 
 
 
 
#define ladderMap Ladder::m_ladders

 
 
 
 
namespace ladder_detail {
extern float* ladderOffsetTop;
extern float* ladderSoldierStartGetoff;
extern float* ladderTopExitOffset;
extern float* ladderExitOffset;
extern float* ladderBottomMarginal;
extern float* ladderStepSize;
extern float* ladderSkidSpeedMod;
extern float* ladderClimbSpeedMod;
extern float* ladderEndCameraOffset;
extern float* ladderWaterLimit;
extern float* ladderGetoffSpeedMod;
extern float* ladderSoldierDist;
extern float* ladderDownAngleLimit;
extern float* ladderDownRayMag;
extern float* ladderDownRayMagSkid;
extern float* ladderUpRayMagSkid;
extern float* ladderGetoffRayMin;
extern int*   ladderRayDebug;
extern int*   ladderRayDebug2;
}

}  
}  
}  

#endif  
