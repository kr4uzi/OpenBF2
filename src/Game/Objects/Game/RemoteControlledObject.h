/* RECON: partial */ #line 1 "Game/Objects/Game/RemoteControlledObject.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_REMOTECONTROLLEDOBJECT_H      
#define GAME_OBJECTS_GAME_REMOTECONTROLLEDOBJECT_H

#include <list>

#include "../Base/Bundle.h"

namespace dice {
namespace hfe {
class GameLogic;
namespace world {

class RemoteControlledObjectTemplate;
class IWeaponObject;
class ArtilleryHandler;

 
 
 
void findWeapons(IObject* root, std::list<IObject*>& out);

class RemoteControlledObject : public Bundle
{
public:
    explicit RemoteControlledObject(const RemoteControlledObjectTemplate* objectTemplate);
    virtual ~RemoteControlledObject();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  init();
    virtual void  disableCachedObject();
    virtual void  enableCachedObject();
    virtual void  destroy(bool force);
    virtual void  handleMessage(TemplateMessage, IPlayer*, bool);

     
    virtual void  initMission(Vec3&);
    virtual int   updateMission(float);                                       
    virtual int   getStatus() const;                                         

     
    void addToGameLogic();
    void removeFromGameLogic();
    void setTeam(int team);
    int  getTeam() const;
    IObject* getOwner() const /* RECON: unverified */ { return m_owner; } // [CHOSEN, not recovered] added inline getter, name guessed
    IWeaponObject* getWeapon() const /* RECON: unverified */ { return m_weapon; } // [CHOSEN, not recovered] added inline getter, name guessed

protected:
    friend class ArtilleryHandler;
    friend class ::dice::hfe::GameLogic;
      volatile int   m_refCount;
      const RemoteControlledObjectTemplate* m_template;
      int   m_objectId;
      IObject* m_owner;
      IWeaponObject* m_weapon;
};

}  
}  
}  

#endif  
