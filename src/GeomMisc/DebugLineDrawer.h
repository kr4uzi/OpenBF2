#line 1 "GeomMisc/DebugLineDrawer.h"
 
#ifndef BF2_GEOMMISC_DEBUGLINEDRAWER_H
#define BF2_GEOMMISC_DEBUGLINEDRAWER_H

#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include <vector>

struct D3DXVECTOR3;

namespace dice { namespace hfe { namespace geom {

 
 
class IDebugLineDrawer : public IBase
{
public:
    virtual void drawD3dxLine(const std::vector<D3DXVECTOR3>& points,
                             unsigned int colour, float width) = 0;              
    virtual void drawD3dxLine(unsigned int count, const D3DXVECTOR3* points,
                             unsigned int colour, float width) = 0;              
    virtual void drawD3dxLine(float x0, float y0, float z0, float x1, float y1,
                             float z1, unsigned int colour, float width) = 0;     
     
    virtual void drawThinLine(float x0, float y0, float z0, float x1, float y1,
                              float z1, unsigned int colour,
                              unsigned int depthValue) = 0;                      
    virtual void drawRibbon(const std::vector<D3DXVECTOR3>& points,
                            unsigned int colour, float width, bool depth) = 0;   
    virtual void drawLine(const std::vector<Vec3>& points, unsigned int colour,
                          float width, bool depth) = 0;                           
    virtual void drawTriangle(const Vec3& a, const Vec3& b, const Vec3& c,
                              unsigned int colour, bool depth) = 0;              
     
    virtual void drawTriangles(const std::vector<Vec3>& points,
                               const std::vector<unsigned int>& colours,
                               bool depth) = 0;                                  
    virtual void drawMesh(Vec3* points, unsigned int* indices, int triangleCount,
                          unsigned int* colours, bool depth) = 0;                
    virtual void drawLineList(const std::vector<Vec3>& points,
                              const std::vector<unsigned int>& colours,
                              float width, bool depth) = 0;                       
     
     
    virtual void* destroy(unsigned int flags) = 0;                                 
    virtual void drawScreenLine(float x0, float y0, float x1, float y1,
                                unsigned int colour, float width) = 0;           
};

extern const unsigned int CID_DebugLineDrawer;
IBase* createDebugLineDrawer(unsigned int iid, IBase* outer);

} } }
#endif
