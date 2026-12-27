/* RECON: partial 33:1454 */ #line 1 "Game/Objects/Game/PlayerControlObjectUtils.cpp"
#include <iostream>
#include "PlayerControlObjectUtils.h"
#include "../EngineTemplate.h"
#include "../IObject.h"
#include "../ObjectLayoutAccess.h"
#include "../../../Core/Ids.h"

namespace dice { namespace hfe { namespace world {
 
IObject* findHelicopterMainEngineObject(IObject* object)
/* RECON: different 33:63658 */ {
    while (object)
    {
        const IObjectTemplate* t = object_detail::LayoutAccess::objectTemplate(object);
        if (t && t->getClassID() == CID_EngineTemplate)
        {
            IEngineTemplate* engine = static_cast<IEngineTemplate*>(
                object_detail::LayoutAccess::objectTemplate(object)->queryInterface(0x8C230));
            if (engine->getEngineType() == 33)
                return object;
        }
        IObject* found = findHelicopterMainEngineObject(object_detail::LayoutAccess::sibling(object));
        if (found)
            return found;
        object = object->getChild();
    }
    return 0;
}
} } }
