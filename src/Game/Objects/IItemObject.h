/* RECON: partial */ #line 1 "Game/Objects/IItemObject.h"
 
 

#ifndef GAME_OBJECTS_IITEMOBJECT_H      
#define GAME_OBJECTS_IITEMOBJECT_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;

class IItemObject : public IBase
{
public:
    virtual void handlePickup(IPlayer* player, IObject* item) = 0;     
    virtual void handleDrop(IPlayer* player, IObject* item) = 0;       
    virtual void setOwnerId(int ownerId) = 0;                          
    virtual int  getOwnerId() = 0;                                     
    virtual void setItemType(int type) = 0;                            
    virtual int  getItemType() const = 0;                              
     
    virtual bool enableItem() = 0;                                     
    virtual void disableItem() = 0;                                    
    virtual int  getItemIndex() = 0;                                   
    virtual bool isReadyToUse() = 0;                                   
    virtual int  getRank() const = 0;                                  
protected:
    ~IItemObject() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
