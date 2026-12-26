#line 1 "Game/Objects/Fx/AirDraftEffectBundleTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_FX_AIRDRAFTEFFECTBUNDLETEMPLATE_H      
#define GAME_OBJECTS_FX_AIRDRAFTEFFECTBUNDLETEMPLATE_H

#include <string>
#include "EffectProperties.h"
#include "../Base/SimpleObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class AirDraftEffectBundleTemplate : public SimpleObjectTemplate, public EffectProperties
{
public:
    AirDraftEffectBundleTemplate();                            

    virtual unsigned int getClassID() const;                   
    virtual ~AirDraftEffectBundleTemplate();                   
    virtual void templateInitialize();                         
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
    virtual bool makeScript(io::IStream*);                     

    std::string   m_string2C0;                                 
    float         m_field2C4;                                  
    float         m_field2C8;                                  
    float         m_field2CC;                                  
    unsigned char m_byte2D0;                                   
};

}  
}  
}  

#endif
