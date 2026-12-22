/* RECON: partial */ #line 1 "Game/Objects/IItemTemplate.h"
 
 

#ifndef GAME_OBJECTS_IITEMTEMPLATE_H
#define GAME_OBJECTS_IITEMTEMPLATE_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

 
 
class IItemTemplate : public IBase
{
public:
    virtual void setItemIndex(int) = 0;
    virtual int getItemIndex() const = 0;
    virtual void setItemType(int) = 0;
    virtual int getItemType() const = 0;

protected:
    ~IItemTemplate() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
