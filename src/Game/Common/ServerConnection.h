/* RECON: partial */ #line 1 "Game/Common/ServerConnection.h"
 
 
 

#ifndef GAME_COMMON_SERVERCONNECTION_H        
#define GAME_COMMON_SERVERCONNECTION_H

#include "ClientConnection.h"
#include "../../Math/Mat4.h"                    
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace io { struct NetworkableDescriptor; }    
                                                  
namespace world { class IObject; class IPlayer; }

class ServerConnection : public ClientConnection
{
public:
    explicit ServerConnection(ConnectionDemoMode demoMode);
    virtual ~ServerConnection();

     
    virtual bool getIsRecordingConnection() const;                

     
    void addStaticGhosts();
    void getAllObjects();
    void getSpecialCommanderObjects(int team);
    void updateGhostManager(float dt);
    void updateGhostable(world::IObject* object, bool add);

     
     
     
     
    bool  updatePlayerControlObject(int frameCount);
     
     
     
     
    float calculateObjectPriority(io::NetworkableDescriptor* descriptor, float fovThreshold,
                                  world::IPlayer* player, Mat4& viewTransform,
                                  const Vec3& viewerVelocity, float range, float rangeSq,
                                  bool rawOnly);
     
    void  getRelevantObjects(Mat4& viewTransform, float range);
    void  getRelevantEnemyObjects(const Vec3& centre, float radius);
     
    void  addScopableGhost(io::NetworkableDescriptor* descriptor, float range);
    void  clientSendPlayerDatabase();
    void  clientSendDatabase();                                   

public:
      int m_dword17C;         
      int m_loadUnload;       
      int m_gameId;           
};

 
 
struct ScopeTimeSort
{
    bool operator()(const ServerConnection* a, const ServerConnection* b) const
    /* RECON: unverified */ {
        return a->m_timer20 < b->m_timer20;
    }
};

}  
}  

#endif  
