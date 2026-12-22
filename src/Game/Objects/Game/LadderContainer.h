#line 1 "Game/Objects/Game/LadderContainer.h"
 
 

#ifndef GAME_OBJECTS_GAME_LADDERCONTAINER_H      
#define GAME_OBJECTS_GAME_LADDERCONTAINER_H

#include "PlayerControlObject.h"
#include "Ladder.h"                          

namespace dice {
namespace hfe {
namespace world {

class LadderContainerTemplate;

class LadderContainer : public PlayerControlObject
{
public:
    explicit LadderContainer(const LadderContainerTemplate* objectTemplate);   
    virtual ~LadderContainer();                       

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 
                                                      

     
    virtual void handleVisualUpdate(float, float);    
    virtual void handleUpdate(float, unsigned int);   
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual io::INetworkable* getNetworkable() const; 
                                                      
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);    
    virtual void initNetworkableComp();               

     
    virtual bool enter(IPlayer*);                     
    virtual void exit();                              
    virtual bool getExitPosition(Vec3&);              
    virtual bool isAllowedToExit();                   
    virtual int  getTeam();                           
    virtual Vec3* getExitRotation();                  

     
    virtual bool _enter(IPlayer*);                     
    virtual void _exit();
    virtual void addForce(float force);                
    virtual bool applyCameraAnimation(const Mat4&, Mat4&);    
    virtual bool allowEnterOtherVehicle();             

     
    static Vec3 _getExitPosition(Ladder*, const Vec3&, LadderExitType);  
    void updateClimbAnimation(float);
    IObject* getCamera();                             
    bool isGettingOff();                              
    bool canSoldierExit();

private:
    friend class Ladder;
    friend class PlayerControlObject;                 
     
      int   m_refCount2;                    
      Ladder* m_ladder;                     
                                                      
                                                      
      float m_action;                       
      float m_throttle;                     
      int   _dword3CC;                      
      int   _dword3D0;                      
      int   _dword3D4;                      
      LadderExitType m_exitType;            
      int   _dword3DC;                      
      int   _dword3E0;                      
      int   _dword3E4;                      
      Vec3  m_exitRotation;                 
      float m_force;                        
      bool  m_skidding;
      bool  m_climbingUp;
      bool  m_climbingDown;
      bool  m_justExited;
};

}  
}  
}  

#endif  
