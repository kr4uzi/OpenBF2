/* RECON: partial */ #line 1 "Game/Objects/Fx/WheelEffectBundleTemplate.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_WHEELEFFECTBUNDLETEMPLATE_H      
#define GAME_OBJECTS_FX_WHEELEFFECTBUNDLETEMPLATE_H

#include "EffectProperties.h"
#include "../Base/SimpleObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class WheelEffectBundleTemplate : public SimpleObjectTemplate, public EffectProperties
{
public:
    WheelEffectBundleTemplate();                               

    virtual unsigned int getClassID() const;
    virtual ~WheelEffectBundleTemplate() /* RECON: different 33:43957 33:59976 */ {}
    virtual void templateInitialize();                         
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
    virtual bool makeScript(io::IStream*);                     

    virtual void setEmitDirectionZFromSpeedDof(bool);          
    virtual bool getEmitDirectionZFromSpeedDof() const;        

    bool m_emitDirectionZFromSpeedDof;
};

}  
}  
}  

#endif
