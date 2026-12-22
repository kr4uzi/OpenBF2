#line 1 "GeomMisc/DebugRenderer.h"
 
#ifndef BF2_GEOMMISC_DEBUGRENDERER_H
#define BF2_GEOMMISC_DEBUGRENDERER_H
 
 
 
#if !DEDICATED
#include "../../RendDX9Abi/HfeAbi.h"
#endif
#include "../Core/IBase.h"
#include "../Math/Mat4.h"
#include "../Math/Frustum.h"
#include <string>
namespace dice { namespace hfe { namespace geom {
class IDebugRenderer : public IBase
{
public:
    virtual void flush() = 0;  
    virtual void queueGeometry(unsigned int classId, const Mat4& transform,
                               const std::string& technique) = 0;  
    virtual void* acquireGeometry(unsigned int classId) = 0;  
    virtual void clear() = 0;  
    virtual IBase* createGraph() = 0;  
    virtual void* destroy(unsigned int flags) = 0;  
    virtual void queueFrustum(const Frustum& frustum, unsigned int colour,
                               unsigned char projector) = 0;  
};
extern IBase* g_DebugRenderer;
IBase* createDebugRenderer(unsigned int iid, IBase* outer);
IBase* createDebugTextDrawer(unsigned int iid, IBase* outer);
void debugTextDrawerFlush(IBase* drawer);
 
void debugRendererQueueBounds(const float* bounds);
 
void debugBoxMeshSetColour(void* geometry, const Vec4& colour);
void debugBoxMeshSetDimensions(void* geometry, const Vec3& dimensions);
} } }
#endif
