#line 1 "Game/Objects/Game/GrapplingHookRope.h"
 
 

#ifndef GAME_OBJECTS_GAME_GRAPPLINGHOOKROPE_H
#define GAME_OBJECTS_GAME_GRAPPLINGHOOKROPE_H

#include <list>
#include <map>
#include <vector>

#include "../Base/SimpleObject.h"
#include "../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {

class GrapplingHookContainerCreateEvent;
class GrapplingHookContainerUpdateEvent;
class GrapplingHookContainerDetachEvent;
class GrapplingHookCreateEvent;
class GrapplingHookUpdateEvent;
class ServerConnection;
class ServerGameLogic;

namespace world {

class GrapplingHookRopeContainer;
class GrapplingHookRopeTemplate;
class IPlayer;
class ISoldier;
class RopeLink;
class Soldier;

 
#if DEDICATED && !defined(_MSC_VER)
typedef float RopeAngleScalar;
#else
typedef float RopeAngleScalar;
#endif

 
 
struct RopeParticle
{
    RopeParticle();

      Vec3 m_position;
      Vec3 m_previousPosition;           
      Vec3 m_force;                      
      float _state24;                    
      bool _byte28;                      
      bool m_eventFlag;                  
      char _pad2A[2];
};

class GrapplingHookRope : public SimpleObject
{
public:
    explicit GrapplingHookRope(const GrapplingHookRopeTemplate*);
    virtual ~GrapplingHookRope();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  init();
    virtual void  destroy(bool force);
    virtual void  handleVisualUpdate(float deltaTime, float interpolation);
    virtual void  handleFrameUpdate(float deltaTime);

    void initialize();
    void attachSoldier(Soldier* soldier, int segmentIndex, float entryAngle);
    void initContainer(GrapplingHookRopeContainer*, Soldier*, int, float);
    bool checkForEntry(IPlayer* player);
    bool detachSoldier(ISoldier* soldier);
    void setAwake();
    void destroyGrapplingHook();

private:
    friend class GrapplingHookRopeTemplate;

    void applyForces();
    void doPhysics();
    void constrainParticles();
    void handleHookCollision(int);
    void handleParticleCollision(std::vector<RopeParticle>::iterator, int);
    void handleLinkCollision();
    void setRopeLinksTransformations();
    void handleTimers(float);
    void hookRopeTo(RopeParticle* particle);
    void pullBackRope();                                                   
    void setClimbablePartsOfRope();
    int findUnclimbableIndexFromLink(std::vector<RopeLink*>::iterator, int direction);
    int findLinkIndexWithinHeightRange(std::vector<RopeLink*>::iterator, int direction,
                                       float height, float minimum, float maximum);
    RopeAngleScalar findAttachAngle(int segmentIndex);
    void throwRope();
    void dropRope();
    Vec3 getDismountPosition(const Vec3&, const Vec3&, const RopeLink&);
    bool wireBoxCheckForCollision(const Vec3&, const float&, const float&);

    static int globalGrapplingHookRopeId;             
    static float m_frameRate;                        
    static float m_kineticFriction;                  
    static float m_staticFriction;                   
    static Vec3 m_gravity;                           
    friend class GrapplingHookRopeContainer;
    friend class PlayerControlObject;
    friend class RopeLink;
    friend class ::dice::hfe::GrapplingHookContainerCreateEvent;
    friend class ::dice::hfe::GrapplingHookContainerUpdateEvent;
    friend class ::dice::hfe::GrapplingHookContainerDetachEvent;
    friend class ::dice::hfe::GrapplingHookCreateEvent;
    friend class ::dice::hfe::GrapplingHookUpdateEvent;
    friend class ::dice::hfe::ServerGameLogic;  
     
     
    friend class ::dice::hfe::ServerConnection;

      int m_refCount;
      std::list<ISoldier*> m_soldiers;
      std::list<ISoldier*>::iterator m_soldierIterator;
      const GrapplingHookRopeTemplate* m_ropeTemplate;
      int m_networkableId;
      std::vector<RopeParticle> m_particles;
      std::vector<RopeLink*> m_ropeLinks;

      float _float164;                           
      int _dword168;                             
      int _dword16C;                             
      int _dword170;                             
      float _float174;                           
      float _float178;                           
      float m_unusedLifetime;           
      int m_riderCount;                          
      Vec3 m_globalForce;               
      float m_deltaTime;                
      float m_frameAccumulator;                  
      int m_constraintIterations;                
      float _float19C;                           
      int   m_ownerPlayerId;
      float m_creationScalar;
      Vec3  m_creationPosition;
      Vec3  m_creationDirection;
      float _float1C0;                           
      RopeParticle* _particle1C4;                
      bool _byte1C8;                             
      unsigned char _pad1C9[3];
      float _float1CC;                           
      RopeParticle* m_hookParticle;              
      Vec3 m_hookPosition;                       
      int _dword1E0;                             
      float _float1E4;                           
      float _float1E8;                           
      float m_timeAwake;                
      bool m_awake;                              
      unsigned char _pad1F1[3];
      float m_hookedAwakeTime;          
      float _float1F8;                           
      float m_updateEventAccumulator;   
      float m_updateEventInterval;      
      bool _byte204;                             
      bool m_initialized;                        
      unsigned char _pad206[2];
      float _float208;                           
      bool _byte20C;                             
      bool _byte20D;                             
      unsigned char _pad20E[2];
};

 
extern std::map<int, GrapplingHookRope*> grapplingHookRopeMap;

}  
}  
}  

#endif  
