/* RECON: partial */ #line 1 "Game/Objects/Fx/WheelEffectBundle.cpp"
 

#include "WheelEffectBundleTemplate.h"
#include "WheelEffectBundle.h"                       
#include "../../../IO/Stream/IStream.h"
#include "../../Main/Game.h"                         
#include <sstream>

#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace world {

 
 
WheelEffectBundleTemplate::WheelEffectBundleTemplate()
{
    m_emitDirectionZFromSpeedDof = 1;
}

 
 
WheelEffectBundleTemplate::~WheelEffectBundleTemplate()
/* RECON: different 33:43957 33:59976 */ {
}

unsigned int WheelEffectBundleTemplate::getClassID() const
{
    return CID_WheelEffectBundleTemplate;
}

 
void WheelEffectBundleTemplate::templateInitialize()
{
}

 
void* WheelEffectBundleTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:46597 */ {
    if (classId == CID_WheelEffectBundleTemplate ||
        classId == CID_SimpleObjectTemplate ||
        classId == CID_ObjectTemplate)
        return this;
    return 0;
}

 
 
IObject* WheelEffectBundleTemplate::createObject() const
{
    if (isDedicated())
        return 0;
    return new WheelEffectBundle(this);
}

void WheelEffectBundleTemplate::setEmitDirectionZFromSpeedDof(bool v)
{
    m_emitDirectionZFromSpeedDof = v;
}

bool WheelEffectBundleTemplate::getEmitDirectionZFromSpeedDof() const
/* RECON: different 33:40790 */ {
    return m_emitDirectionZFromSpeedDof != 0;
}

 
 
bool WheelEffectBundleTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:52335 */ {
    if (!SimpleObjectTemplate::makeScript(stream))
        return false;
    if (!EffectProperties::makeScript(stream))
        return false;
    std::ostringstream out;
    out << "ObjectTemplate.emitDirectionZFromSpeedDof " << m_emitDirectionZFromSpeedDof << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  
