/* RECON: partial 33:4459 */ #line 1 "AI/AIInterface/BFKnowledge/DebugRenderer.cpp"
 
 
 
 

#include "DebugRenderer.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../SingletonServer.h"      
#include "../../../Core/ClassManager.h"
#include "../../../Core/IBase.h"
#include "../../../GeomMisc/DebugCircleDrawer.h"
#include "../../../GeomMisc/DebugLineDrawer.h"
#include "../../../GeomMisc/DebugTextWriter.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

namespace {

 
inline geom::IDebugLineDrawer* lineDrawer()
/* RECON: unverified */ {
    return static_cast<geom::IDebugLineDrawer*>(RenderSingletonServer::m_debugLineDrawer);
}

 
inline geom::IDebugCircleDrawer* circleDrawer()
/* RECON: unverified */ {
    return static_cast<geom::IDebugCircleDrawer*>(RenderSingletonServer::m_debugCircleDrawer);
}

 
 
 
 
inline geom::IDebugTextWriter* textWriter()
/* RECON: unverified */ {
    return static_cast<geom::IDebugTextWriter*>(RenderSingletonServer::m_debugTextWriter);
}

}  

 
IDebugRenderer::IDebugRenderer()
/* RECON: different 33:25655 33:60234 */ {
    if (!BFSingletonServer::m_iDebugRenderer)
        classManager->registerSimpleSingleton(std::string("IDebugRenderer"), this);
}

 
IDebugRenderer::~IDebugRenderer()
/* RECON: unverified 33:41723 33:44343 33:64120 */ {
    if (BFSingletonServer::m_iDebugRenderer == this)
        classManager->unregisterSimpleSingleton(std::string("IDebugRenderer"));
}

DebugRenderer::DebugRenderer()
{
}

DebugRenderer::~DebugRenderer()
{
}

 
void DebugRenderer::drawAll()
{
}

 
void DebugRenderer::reset()
{
}

 
 
 
int DebugRenderer::drawLine(const std::vector<Vec3>& points, unsigned int colour, float width) const
/* RECON: different 33:49907 */ {
    lineDrawer()->drawRibbon(reinterpret_cast<const std::vector<D3DXVECTOR3>&>(points), colour, width, true);
}

 
 
 
int DebugRenderer::drawCircle(const Vec3& normal, const Vec3& centre, float radius, unsigned int colour, bool terrain, int segments) const
/* RECON: different 33:12639 */ {
    circleDrawer()->drawCircle(normal, centre, radius, colour, terrain, static_cast<unsigned int>(segments));
}

 
 
 
 
 
int DebugRenderer::drawScreenText(const Vec2& position, const std::vector<std::string>& lines, int size, unsigned int colour, AITextAlignmentX ax, AITextAlignmentY ay) const
/* RECON: different 33:36991 */ {
    textWriter()->queueGroupColoured(static_cast<int>(position.x), static_cast<int>(position.y), colour,
                                     lines, size, ax == 1, ay != 0);
    return 0;
}

 
 
int DebugRenderer::draw3dText(const Vec3& position, const std::vector<std::string>& lines, int size, unsigned int colour, AITextAlignmentX ax, AITextAlignmentY ay) const
/* RECON: different 33:24086 */ {
    textWriter()->queueWorldGroupColoured(position, colour, lines, size, ax == 1, ay != 0);
}

 
 
int DebugRenderer::drawTriangle(const std::vector<Vec3>& vertices, const std::vector<unsigned int>& colours, bool depth) const
/* RECON: different 33:52942 */ {
    lineDrawer()->drawTriangles(vertices, colours, depth);
}

 
 
int DebugRenderer::drawMesh(Vec3* vertices, unsigned int* indices, int count, unsigned int* colours, bool depth) const
/* RECON: different 33:36957 */ {
    lineDrawer()->drawMesh(vertices, indices, count, colours, depth);
}

}  
}  
}  
