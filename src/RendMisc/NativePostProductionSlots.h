/* RECON: partial */ #line 1 "RendMisc/NativePostProductionSlots.h"
 
 
#ifndef BF2_NATIVEPOSTPRODUCTIONSLOTS_H
#define BF2_NATIVEPOSTPRODUCTIONSLOTS_H
#include "../Math/Vec3.h"
namespace dice { namespace hfe { namespace dx9rend { namespace native_post {
inline unsigned slot(unsigned peOrdinal) /* RECON: unverified */ { return peOrdinal; }
struct Calls
{
    void setFrequency(float);
    void setRoll(float);
    void setNoise(float);
    void setFilter(float);
    void setFog(const Vec4*);
    void setBlend(float);
    void setGlow(float);
    void setBlur(float);
    void setEnabled(bool);
    void setCapture(bool);
};
} } } }
#endif
