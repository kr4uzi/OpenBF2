/* RECON: partial */ #line 1 "Game/Objects/IPostProcessComp.h"
 
 
#ifndef GAME_OBJECTS_IPOSTPROCESSCOMP_H
#define GAME_OBJECTS_IPOSTPROCESSCOMP_H
#include "IObjectComponent.h"
namespace dice { namespace hfe { namespace world {
 
 
 
struct PostProcessInfo {
    float tvInterference, tvDistortionRoll, tvDistortionFreq, tvDistortionScale;
};
class IPostProcessComp : public IObjectComponent {
public:
    virtual PostProcessInfo* getInfo() = 0;  
    virtual ~IPostProcessComp() /* RECON: unverified */ {}          
};
} } }
#endif
