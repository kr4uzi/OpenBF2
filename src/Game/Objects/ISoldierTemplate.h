/* RECON: partial */ #line 1 "Game/Objects/ISoldierTemplate.h"
 
#ifndef GAME_OBJECTS_ISOLDIERTEMPLATE_H
#define GAME_OBJECTS_ISOLDIERTEMPLATE_H

#include "../../Core/IBase.h"

namespace dice { namespace hfe { namespace world {

 
 
class ISoldierTemplate : public IBase
{
public:
    virtual int getInventorySize() = 0;

protected:
    ~ISoldierTemplate() /* RECON: unverified */ {}
};

} } }

#endif
