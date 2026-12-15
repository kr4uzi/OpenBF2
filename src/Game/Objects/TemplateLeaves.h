#ifndef GAME_OBJECTS_TEMPLATELEAVES_H
#define GAME_OBJECTS_TEMPLATELEAVES_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class DynamicBundleTemplate : public BundleTemplate
{
public:
    DynamicBundleTemplate();
    virtual unsigned int getClassID() const;
    virtual ~DynamicBundleTemplate();
    virtual void* queryImplementation(unsigned int classId);
    virtual IObject* createObject() const;
    virtual void templateInitialize();
    virtual bool makeScript(io::IStream*);

    float respawnDelay;
};

}
}
}

#endif
