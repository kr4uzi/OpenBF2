/* RECON: partial */ #line 1 "Game/Objects/IItemContainerObject.h"
 
 

#ifndef GAME_OBJECTS_IITEMCONTAINEROBJECT_H      
#define GAME_OBJECTS_IITEMCONTAINEROBJECT_H

#include <string>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;

class IItemContainerObject : public IBase
{
public:
    virtual bool addItem(IObject* item, int index) = 0;               
    virtual IObject* getItem(int index) = 0;                          
     
    virtual IObject* removeItem(int index) = 0;                       
    virtual IObject* removeItem(IObject* item) = 0;                   
     
    virtual int  getItemContainerType() const = 0;                    
    virtual void handlePickupOnItem(IPlayer* player, IObject* item) = 0;    
    virtual void handleDropOnItem(IPlayer* player, IObject* item) = 0;      
protected:
    ~IItemContainerObject() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
