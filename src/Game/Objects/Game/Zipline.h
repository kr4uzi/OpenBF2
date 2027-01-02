#line 1 "Game/Objects/Game/Zipline.h"
 
 

#ifndef GAME_OBJECTS_GAME_ZIPLINE_H      
#define GAME_OBJECTS_GAME_ZIPLINE_H

#include <list>
#include <map>

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
class ServerConnection;
class ServerGameLogic;
namespace world {

class ISoldier;
class ZiplineTemplate;
class ZiplineRope;
class ZiplineContainer;

 
 
 
class Zipline : public SimpleObject
{
public:
    explicit Zipline(const ZiplineTemplate* objectTemplate);
    virtual ~Zipline();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void init();
    virtual void destroy(bool force);                       
    virtual void handleVisualUpdate(float deltaTime, float interpolation);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);

    void  attachSoldier(ISoldier* soldier);
    bool  detachSoldier(ISoldier* soldier);
    float getCurrentState(ISoldier* soldier);
    void  setCurrentState(ISoldier* soldier, float state);

     
    float getEntryRadius() const;
    float getCollisionStartRadius() const;
    void  destroyZipline();                               
    void  updateTimeOut(float deltaTime);
    float getZiplineHeight();
    float getAbsoluteTop();
    float getAbsoluteBottom();
    void  recalcBounds();
    float findStartPos(float lowerBound);

     
     
    Vec3 getNewSoldierPosition(const Vec3& start, const Vec3& fallback);
    bool wireBoxCheckForCollision(const Vec3& position, const float& radius,
                                  const float& up);

    static const Vec3 positionsToCheck[24]; // [CHOSEN, not recovered] const, count, access and place chosen
    friend class ZiplineTemplate;
     
     
    friend class ZiplineContainer;
    friend class ::dice::hfe::ServerGameLogic;  
     
     
    friend class ::dice::hfe::ServerConnection;

protected:
     
     
     
     
     
      volatile int   m_refCount;                     
     
     
     
      std::list<ISoldier*> m_soldiers;
      std::list<ISoldier*>::iterator m_soldierIterator;
      const ZiplineTemplate* m_template;    
      ZiplineRope* m_rope;                  
      int   m_networkableId;                
      bool  m_boundsDirty;                  
      char  _pad151[3];
      float m_ziplineHeight;                
      int   _dword158;                      
      float m_absoluteTop;                  
      float m_absoluteBottom;               
     
      Vec3 m_startPoint;              
                                                      
      Vec3 m_endPoint;                
                                                      
      bool  _byte17C;                       
      bool  _byte17D;                       
      char  _pad17E[2];
      int   _dword180;                      
      float m_timeout;                      
      int   m_riderCount;                   
      bool  _byte18C;                       
      char  _pad18D[3];
};

 
 
extern std::map<int, Zipline*> ziplineMap;

}  
}  
}  

#endif  
