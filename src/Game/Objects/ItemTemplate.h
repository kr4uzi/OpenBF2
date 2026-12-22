/* RECON: partial */ #line 1 "Game/Objects/ItemTemplate.h"
 
 

#ifndef GAME_OBJECTS_ITEMTEMPLATE_H      
#define GAME_OBJECTS_ITEMTEMPLATE_H

#include "Base/BundleTemplate.h"
#include "IItemTemplate.h"
#include "Item.h"

namespace dice {
namespace hfe {
namespace world {

class ItemTemplate : public BundleTemplate, public IItemTemplate
{
public:
    ItemTemplate();

     
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual unsigned int getClassID() const;                
    virtual void* queryImplementation(unsigned int cid);    
     
     
    virtual IObject* createObject() const /* RECON: unverified */ { return new Item(this); }

    virtual void setItemIndex(int itemIndex);
    virtual int getItemIndex() const;
    virtual void setItemType(int itemType);
    virtual int getItemType() const;

     
    virtual void setRank(int rank);
    virtual int getRank() const;
    virtual void setTeam(int team);
    virtual int getTeam();
    virtual void setTeamChange(bool enabled);
    virtual bool getTeamChange();

     
    friend class Item;

protected:
     
     
      int   m_refCount3;

      int   m_itemIndex;
      int   m_itemType;
      int   m_team;
      int   m_rank;                           

      bool  m_teamChange;
      bool  _byte195;                         
      bool  _byte196;
      bool  _byte197;
};

}  
}  
}  

#endif  
