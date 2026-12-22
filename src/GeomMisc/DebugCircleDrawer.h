#line 1 "GeomMisc/DebugCircleDrawer.h"
 
#ifndef BF2_GEOMMISC_DEBUGCIRCLEDRAWER_H
#define BF2_GEOMMISC_DEBUGCIRCLEDRAWER_H

#include "../Core/IBase.h"
#include "../Math/Vec3.h"

namespace dice { namespace hfe { namespace geom {

 
 
class IDebugCircleDrawer : public IBase
{
public:
    virtual void drawCircle(const Vec3& normal, const Vec3& centre, float radius,
                            unsigned int colour, bool terrain,
                            unsigned int vertexCount) = 0;  
    virtual void drawArc(const Vec3& normal, const Vec3& reference, const Vec3& centre,
                         float radius, unsigned int colour, bool terrain,
                         unsigned int vertexCount, float startDegrees,
                         float sweepDegrees) = 0;  
     
     
    virtual void* destroy(unsigned int flags) = 0;  
};

extern const unsigned int CID_DebugCircleDrawer;
IBase* __fastcall createDebugCircleDrawer(unsigned int iid, IBase* outer);

} } }
#endif
