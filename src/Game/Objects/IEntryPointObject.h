/* RECON: partial */ #line 1 "Game/Objects/IEntryPointObject.h"
 
 

#ifndef GAME_OBJECTS_IENTRYPOINTOBJECT_H      
#define GAME_OBJECTS_IENTRYPOINTOBJECT_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IPlayer;
class IPlayerControlObject;

class IEntryPointObject : public IBase
{
public:
    virtual bool enter(IPlayer* player, int& seat) = 0;                     
    virtual bool exit(IPlayer* player) = 0;                                 
    virtual IPlayer* getPlayer() const = 0;                                 
    virtual IPlayerControlObject* getLinkedPlayerControlObject() = 0;       

protected:
    ~IEntryPointObject() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
