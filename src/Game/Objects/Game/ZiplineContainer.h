#line 1 "Game/Objects/Game/ZiplineContainer.h"
 
 

#ifndef GAME_OBJECTS_GAME_ZIPLINECONTAINER_H
#define GAME_OBJECTS_GAME_ZIPLINECONTAINER_H

#include "PlayerControlObject.h"
#if !DEDICATED
#include "../../../Sound/ObjectSoundNode.h"
#endif

namespace dice {
namespace hfe {
class ISound;
namespace world {

class Zipline;
class ZiplineContainerTemplate;
class ISoldier;

class ZiplineContainer : public PlayerControlObject
{
public:
    explicit ZiplineContainer(const ZiplineContainerTemplate* objectTemplate);
    virtual ~ZiplineContainer();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual io::INetworkable* getNetworkable() const;
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);

     
    virtual bool enter(IPlayer* player);
    virtual void exit();
    virtual bool getExitPosition(Vec3& out);
    virtual bool isAllowedToExit();
    virtual Vec3* getExitRotation();

     
     
    virtual bool _enter(IPlayer* player);
    virtual void _exit();
    virtual void addForce(float force);
    virtual void setExitPosition(Vec3 position);
    virtual bool applyCameraAnimation(const Mat4& input, Mat4& output);
    virtual bool allowEnterOtherVehicle();

    bool CheckObjectCollision(ISoldier* soldier);
    bool CheckTerrainCollision(ISoldier* soldier);
    void updateZiplineAnimation(float deltaTime);
    void drawDebugline(Vec3& start, Vec3& end, float width, Vec4 colour);
    Vec3 _getExitPosition();
    IObject* getCamera();

private:

    friend class Zipline;

     
     
      int      m_refCount2;
      Zipline* m_zipline;
      float    m_action;                   
      float    m_use;                      
      float    m_throttle;                 
      int      _dword3D0;                  
      float    m_positionRefreshTimer;     
      Vec3     m_motion;                   
      Vec3     _vec3E4;                    
      Vec3     _vec3F0;                    
      Vec3     m_exitRotation;
      Vec3     m_exitPosition;
      Vec3     m_traversalStart;
      Vec3     m_traversalEnd;
      Vec3     m_lastSoldierPosition;      
      Vec3     m_accumulatedSlopeMotion;
#if !DEDICATED
     
    ObjectSoundNode m_soundNode;                     
    ISound* m_usedSound;                             
#endif
      float    m_slopeSpeed;
      float    m_force;                    
      bool     _byte44C;                   
};

}  
}  
}  

#endif  
