#line 1 "Game/Objects/ItemContainerTemplate.h"
 
 

#ifndef GAME_OBJECTS_ITEMCONTAINERTEMPLATE_H      
#define GAME_OBJECTS_ITEMCONTAINERTEMPLATE_H

#include "Base/BundleTemplate.h"
#include "IItemTemplate.h"

#include <list>

namespace dice {
namespace hfe {
namespace world {

class ItemContainerTemplate : public BundleTemplate, public IItemTemplate
{
public:
    ItemContainerTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual ~ItemContainerTemplate();
    virtual void* queryImplementation(unsigned int classId);
    virtual IObject* createObject() const;
    virtual void setItemIndex(int itemIndex);
    virtual int getItemIndex() const;
    virtual void setItemType(int itemType);
    virtual int getItemType() const;

    void setIndex(int index);
    void replaceItem(const std::string& item);

     
    friend class Kit;
    friend class KitTemplate;  
    friend struct GameTemplateConsoleAccess;   

protected:
     
     
      volatile int   m_refCount3;
      int   m_index;
      int   m_itemIndex;
      int   m_itemType;
      int   m_unlockLevel;                    
      std::list<std::string> m_items;          
};

}  
}  
}  

#endif  
