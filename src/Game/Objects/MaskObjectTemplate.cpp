/* RECON: partial */ #line 1 "Game/Objects/Game/MaskObject.cpp"
 
#include "MaskObjectTemplate.h"
#include "Game/MaskObject.h"
#include "../../Core/Ids.h"
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "../../Platform/X87Compat.h"
#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace dice {
namespace hfe {
namespace world {

#if !DEDICATED
 
void MaskObjectTemplate::setMaskOffset(Vec3 value)
/* RECON: unverified */ { std::memcpy(&m_maskOffset, &value, sizeof(value)); }
 
Vec3 MaskObjectTemplate::getMaskOffset() const
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float z = (m_maskOffset.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (m_maskOffset.y);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float x = (m_maskOffset.x);
    Vec3 result;
    result.x = ((float)(x)); result.y = ((float)(y)); result.z = ((float)(z));
    return result;
}
#endif

 
MaskObjectTemplate::MaskObjectTemplate()
    : AnimatedBundleTemplate(), m_maskType(MOTNoMask), m_maskOffset(0.0f, -1.55f, 0.08f)
{
}

 
MaskObjectTemplate::~MaskObjectTemplate()
/* RECON: different 33:12168 33:32739 */ {
}


unsigned int MaskObjectTemplate::getClassID() const
{
    return CID_MaskObjectTemplate;
}

 
void* MaskObjectTemplate::queryImplementation(unsigned int classId)
{
    void* result;
    if (classId == CID_MaskObjectTemplate)
        result = this;
    else if (classId == CID_AnimatedBundleTemplate)
        result = this;
    else
        result = BundleTemplate::queryImplementation(classId);
    return result;
}

 
IObject* MaskObjectTemplate::createObject() const
{
    return new MaskObject(this);
}

 
bool MaskObjectTemplate::makeScript(io::IStream*)
/* RECON: different 33:10770 */ {
     
     
     
#if defined(_MSC_VER)
    __debugbreak();
    return false;
#else
    std::abort();
#endif
}


void MaskObjectTemplate::setMaskType(MaskObjectType type)
{
    m_maskType = type;
}

MaskObjectType MaskObjectTemplate::getMaskType() const
{
    return m_maskType;
}

}  
}  
}  
