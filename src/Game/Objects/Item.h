#line 1 "Game/Objects/Item.h"
 
 

#ifndef GAME_OBJECTS_ITEM_H      
#define GAME_OBJECTS_ITEM_H

#include "Base/Bundle.h"
#include "IItemObject.h"

namespace dice {
namespace hfe {
namespace world {

class ItemTemplate;
class IPlayer;

class Item : public Bundle, public IItemObject
{
public:
     
     
    explicit Item(const ItemTemplate* objectTemplate);
     
     
    virtual ~Item();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;     

     
    virtual void  initNetworkableComp();                      

     
    virtual void handlePickup(IPlayer* player, IObject* obj);
    virtual void handleDrop(IPlayer* player, IObject* obj);
    virtual void setOwnerId(int ownerId);
    virtual int  getOwnerId();
    virtual void setItemType(int type);
    virtual int  getItemType() const;
     
     
     
    virtual bool enableItem();
    virtual void disableItem();                                  
                                                                 
    virtual bool isEnabled();
    virtual void setTeam(int team);
    virtual int  getTeam();
    virtual int  getItemIndex();                                 
    virtual int  getRank() const;                                
    virtual bool isReadyToUse();                                 

protected:
     
     
    const ItemTemplate* itemTemplate() const;

     
     
     
      volatile int  m_itemRefCount;                
      int  m_ownerId;                     
      int  m_itemType;                    
      bool m_isEnabled;                   
      int  m_team;                        
};

}  
}  
}  

#endif  
