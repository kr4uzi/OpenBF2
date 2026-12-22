#line 1 "Game/Objects/Game/EntryPoint.h"
 
 

#ifndef GAME_OBJECTS_GAME_ENTRYPOINT_H      
#define GAME_OBJECTS_GAME_ENTRYPOINT_H

#include "../Base/SimpleObject.h"
#include "../IEntryPointObject.h"

namespace dice {
namespace hfe {
namespace world {

class EntryPointTemplate;
class IPlayerControlObject;

class EntryPoint : public SimpleObject, public IEntryPointObject      
{
public:
    explicit EntryPoint(const EntryPointTemplate* objectTemplate);
    virtual ~EntryPoint();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void init();
    virtual void handleUpdate(float, unsigned int);

     
    virtual bool enter(IPlayer* player, int& seat);
    virtual bool exit(IPlayer* player);
    virtual IPlayer* getPlayer() const;                               
    virtual IPlayerControlObject* getLinkedPlayerControlObject();

protected:
      volatile int                   m_refCount;
      IPlayerControlObject* m_linkedPlayerControlObject;
};

 
 
 
class IPlayer;

IPlayerControlObject* BFfindEntryPoint(const Vec3& position, float radius, int team,
                                       IPlayer* player, bool useEntryPointRadius,
                                       bool acceptAiOccupied, bool requireLineOfSight);

}  
}  
}  

#endif  
