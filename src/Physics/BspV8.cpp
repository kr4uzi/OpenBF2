/* RECON: partial 33:3708 */ #line 1 "Physics/BspV8.cpp"
 
 
#include <iostream>
#include "Bsp.h"
#include "BspBuilder.h"

#include <cmath>
#include <cstring>
#include <float.h>

#include "../IO/Stream/IStream.h"
#include "../Math/Intersect.h"
#include "CollisionGeometry.h"
#include "GeomUtil.h"
#include "../Platform/X87Compat.h"

namespace dice {
namespace hfe {
class Vars
{
public:
    static int getInt(const char* name, int defaultValue);
};

namespace world {

namespace {
inline void readBytes(io::IStream* s, void* dst, unsigned int n) /* RECON: unverified */ { s->read(dst, n); }
int g_displayStats = Vars::getInt("phy-bsp-stats", 0);
#if DEDICATED && !defined(_MSC_VER)
float queryRoot(float value)
/* RECON: unverified */ {
    const float root = sqrtf(value);
    return ((root)!=(root)) ? (::sqrtf(((float)(value)))) : root;
}
#endif
}  

 
 
BspV8::BspV8()
    : m_vertices(0), m_queryCounter(0)
/* RECON: different 33:43634 33:46101 */ {
    m_min.x = m_min.y = m_min.z = 0.0f;
    m_max.x = m_max.y = m_max.z = 0.0f;
}

 
BspV8::~BspV8()
{
}

 
void BspV8::copyFaces(const std::vector<CollisionFace>* faces)
/* RECON: different 33:41402 */ {
    const unsigned int n = static_cast<unsigned int>(faces->size());
    BspNode::Face blank;
    blank.lastQueryStamp = 0;
    blank.normal.x = blank.normal.y = blank.normal.z = 0.0f;
    blank.material = 0;
    blank.v0 = blank.v1 = blank.v2 = 0;
    m_faces.resize(n, blank);                     
                                                  
    const Vec3* verts = m_vertices->empty() ? 0 : &(*m_vertices)[0];
#if DEDICATED && !defined(_MSC_VER)
    for (unsigned int i = 0; i < faces->size(); ++i)
#else
    for (unsigned int i = 0; i < n; ++i)
#endif
    {
        const CollisionFace& src = (*faces)[i];
        BspNode::Face& f = m_faces[i];
        f.v0 = static_cast<unsigned short>(src.v0);
        f.v1 = static_cast<unsigned short>(src.v1);
        f.v2 = static_cast<unsigned short>(src.v2);
        f.material = src.material;

        const Vec3& a = verts[f.v0];
        const Vec3& b = verts[f.v1];
        const Vec3& c = verts[f.v2];
         
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        const float e1x=(((c.x))-((b.x))),e1y=(((c.y))-((b.y))),
            e1z=(((c.z))-((b.z)));
        const Vec3 e1(((float)(e1x)),((float)(e1y)),((float)(e1z)));
        const float e2x=(((b.x))-((a.x))),e2y=(((b.y))-((a.y))),
            e2z=(((b.z))-((a.z)));
        const Vec3 e2(((float)(e2x)),((float)(e2y)),((float)(e2z)));
        f.normal.x=((float)(((((e1y)*(e2z)))-(((e1z)*(e2y))))));
        const float ny=(((((e2.x))*((e1.z))))-((((e2.z))*((e1.x)))));
        f.normal.y=((float)(ny));
        const float nz=(((((e2.y))*((e1.x))))-((((e2.x))*((e1.y)))));
        f.normal.z=((float)(nz));
        const float square=((((((ny)*(ny)))+((((f.normal.x))*((f.normal.x))))))+(((nz)*(nz))));
        if (!(((std::fabs(((float)(((square)-((1))))))))<((FLT_EPSILON)))) {
            if (((fabsf(square))<((FLT_EPSILON)))) f.normal.x = f.normal.y = f.normal.z = 0.0f;
            else {
                const float inverse=(((1))/(queryRoot(square)));
                f.normal.x=((float)((((f.normal.x))*(inverse))));
                f.normal.y=((float)((((f.normal.y))*(inverse))));
                f.normal.z=((float)(((inverse)*((f.normal.z)))));
            }
        }
#else
        const float e1x = c.x - b.x, e1y = c.y - b.y, e1z = c.z - b.z;
        const float e2x = b.x - a.x, e2y = b.y - a.y, e2z = b.z - a.z;
        f.normal.x = e1y * e2z - e1z * e2y;
        f.normal.y = e2x * e1z - e2z * e1x;
        f.normal.z = e2y * e1x - e2x * e1y;
        const float len2 = f.normal.y * f.normal.y + f.normal.x * f.normal.x + f.normal.z * f.normal.z;
        if (fabsf(len2 - 1.0f) >= 1.1920929e-7f)              
        {
            if (fabsf(len2) >= 1.1920929e-7f)
            {
                const float inv = 1.0f / sqrtf(len2);
                f.normal.x *= inv;
                f.normal.y *= inv;
                f.normal.z *= inv;
            }
            else
            {
                f.normal.x = f.normal.y = f.normal.z = 0.0f;   
            }
        }
#endif
        f.lastQueryStamp = 0;
    }
}

 
bool BspV8::load(io::IStream* stream, const std::vector<Vec3>* vertices,
                 const std::vector<CollisionFace>* faces)
/* RECON: different 33:67084 */ {
    m_vertices = vertices;
    copyFaces(faces);

    readBytes(stream, &m_min, 12);
    readBytes(stream, &m_max, 12);

    unsigned int count = 0;
    readBytes(stream, &count, 4);
    Node blank;
    memset(&blank, 0, sizeof(blank));
    m_nodes.resize(count, blank);
    if (count)
        readBytes(stream, &m_nodes[0], count * sizeof(Node));    

    readBytes(stream, &count, 4);
    m_faceIndices.resize(count, 0);
    if (count)
        readBytes(stream, &m_faceIndices[0], count * 2);         
    return true;
}

 
bool BspV8::save(io::IStream* stream) const
/* RECON: different 33:15527 */ {
    stream->write(&m_min, 12);
    stream->write(&m_max, 12);
    const unsigned int nodeCount = static_cast<unsigned int>(m_nodes.size());
    stream->write(&nodeCount, 4);
    stream->write(&m_nodes[0], static_cast<unsigned int>(m_nodes.size()) * 16);
    const unsigned int indexCount = static_cast<unsigned int>(m_faceIndices.size());
    stream->write(&indexCount, 4);
    stream->write(&m_faceIndices[0], static_cast<unsigned int>(m_faceIndices.size()) * 2);
    return true;
}

 
 
bool BspV8::build(const std::vector<Vec3>* vertices, const std::vector<CollisionFace>* faces, int mode)
/* RECON: different 33:30354 */ {
    BspBuilder builder(*vertices, *faces, mode);
    m_vertices = vertices;
    copyFaces(faces);
    m_min = builder.getMins();
    m_max = builder.getMaxs();
    const std::vector<BspSimpleNode>& nodes = builder.getNodes();
    if (nodes.empty()) return false;
    const Node blank = {};
    m_nodes.resize(nodes.size(), blank);
     
    m_faceIndices.reserve(builder.getNumFaceReferences());
    for (unsigned int i = 0; i < nodes.size(); ++i)
    {
        m_nodes[i].split = nodes[i].split;
        m_nodes[i].flags = static_cast<unsigned int>(nodes[i].axis) & 3;
        for (unsigned int side = 0; side < 2; ++side)
        {
            if (nodes[i].children[side]) m_nodes[i].child[side] = nodes[i].children[side];
            else
            {
                m_nodes[i].flags |= nodes[i].faceCount[side] << (16 + 8 * side);
                m_nodes[i].flags |= 4u << side;
                m_nodes[i].child[side] = static_cast<unsigned int>(m_faceIndices.size());
                for (unsigned int j = 0; j < nodes[i].faceCount[side]; ++j)
                    m_faceIndices.push_back(static_cast<unsigned short>(nodes[i].faceIndices[side][j]));
            }
        }
    }
    return true;
}

 
bool BspV8::getCollidingFaces(std::vector<const BspNode::Face*>& out, const Vec3& p0,
                              const Vec3& p1, float radius, bool backFaces) const
/* RECON: different 33:35353 */ {
    ++m_queryCounter;                             
    if (!m_nodes.empty())
    {
        SearchContext ctx;
        ctx.collectAll = 1;
        ctx.done = false;
        ctx.origin = p0;
        ctx.dir.x = p1.x - p0.x;
        ctx.dir.y = p1.y - p0.y;
        ctx.dir.z = p1.z - p0.z;
        ctx.radius = radius;
        ctx.backFaces = backFaces;
        ctx.noFacingFilter = false;
        ctx.firstHit = false;
        ctx.result = &out;
        ctx.closestFace = 0;                      
        ctx.closestPoint.x = ctx.closestPoint.y = ctx.closestPoint.z = 0.0f;
        ctx.closestT = 0.0f;
        ctx.closestPlaneDist = 0.0f;

#if DEDICATED && !defined(_MSC_VER)
         
        
        const float dx=(((p1.x))-((p0.x))),dy=(((p1.y))-((p0.y))),
            dz=(((p1.z))-((p0.z)));
        const float len2=((((((dy)*(dy)))+(((dx)*(dx)))))+(((dz)*(dz))));
        const bool sphereQuery=!((len2)>((1.4210855e-14f)));
#else
        const float len2 = ctx.dir.z * ctx.dir.z + ctx.dir.y * ctx.dir.y + ctx.dir.x * ctx.dir.x;
        const bool sphereQuery=len2 <= 1.4210855e-14f;
#endif
        if (sphereQuery)                        
        {
            ctx.noFacingFilter = true;
            ctx.epsilon = 0.001f;
            if (sphereIntersectsAABB(p0, radius, m_min, m_max))
                getSphereCollidingFaces(m_nodes[0], &ctx);
        }
        else                                      
        {
#if DEDICATED && !defined(_MSC_VER)
            ctx.epsilon=((float)((((0.000099999997f))/(queryRoot(len2)))));
#else
            ctx.epsilon = 0.000099999997f / sqrtf(len2);         
#endif
            float tMin, tMax;
            if (rayRadiusIntersectsAABB(p0, ctx.dir, radius, m_min, m_max, tMin, tMax))
                getCollidingFaces(m_nodes[0], tMin, tMax, &ctx);
        }
    }
    return !out.empty();
}

 
 
 
bool BspV8::getCollidingFaces(const Node& node, float tMin, float tMax, SearchContext* ctx) const
/* RECON: different 33:46650 */ {
    bool result = false;
    const unsigned int flags = node.flags;
    const int axis = static_cast<int>(flags & 3);

#if DEDICATED && !defined(_MSC_VER)
     
     
    
    float t0=(((tMin))-((ctx->epsilon)));
    if (!((t0)>((0)))) t0=(0);
    float t1=(((ctx->epsilon))+((tMax)));
    if (((t1)>((1)))) t1=(1);
    if (((t0)>=(t1))) return result;
#else
    float t0 = tMin - ctx->epsilon;  if (t0 <= 0.0f) t0 = 0.0f;
    float t1 = ctx->epsilon + tMax;  if (t1 >  1.0f) t1 = 1.0f;
    if (!(t0 < t1))
        return result;
#endif

    const float* dir = &ctx->dir.x;
    const float* org = &ctx->origin.x;
    float p[3], seg[3];
#if DEDICATED && !defined(_MSC_VER)
    const float interval=((t1)-(t0));
#endif
    for (int i = 0; i < 3; ++i)
    {
#if DEDICATED && !defined(_MSC_VER)
        p[i]=((float)((((((dir[i]))*(t0)))+((org[i])))));
        seg[i]=((float)((((dir[i]))*(interval))));
#else
        p[i]   = dir[i] * t0 + org[i];
        seg[i] = dir[i] * (t1 - t0);
#endif
    }
    const float split = node.split;
    const unsigned int near = (p[axis] >= split) ? 1u : 0u;

     
    if (flags & (4u << near))
    {
        const unsigned int count = (flags >> (8 * near + 16)) & 0xFF;
        result = ctx->collectAll
               ? copyCollidingFaces(ctx, node.child[near], count)
               : findClosestFace(node, near, ctx, node.child[near], count);
    }
    else
    {
        result = getCollidingFaces(m_nodes[node.child[near]], tMin, tMax, ctx);
    }

    if (ctx->done)
        return result;

     
#if DEDICATED && !defined(_MSC_VER)
     
     
    float tSplit=(tMin);
    if (near==0) {
        const float plane=(((node.split))-((ctx->radius)));
        if (((plane)>((p[axis])))) {
            if ((((0))>=((dir[axis])))) return result;
            if (((((plane)-((p[axis]))))>((seg[axis])))) return result;
            tSplit=((((plane)-((org[axis]))))/((dir[axis])));
        }
    } else {
        const float plane=(((ctx->radius))+((node.split)));
        if ((((p[axis]))>=(plane))) {
            if ((((dir[axis]))>=((0)))) return result;
            if ((((seg[axis]))>=(((plane)-((p[axis])))))) return result;
            tSplit=((((plane)-((org[axis]))))/((dir[axis])));
        }
    }
#else
    float tSplit = tMin;
    if (near == 0)
    {
        const float plane = split - ctx->radius;
        if (plane > p[axis])                      
        {
            if (dir[axis] <= 0.0f)  return result;           
            if (plane - p[axis] > seg[axis]) return result;  
            tSplit = (plane - org[axis]) / dir[axis];
        }
    }
    else
    {
        const float plane = ctx->radius + split;
        if (!(p[axis] < plane))                   
        {
            if (!(dir[axis] < 0.0f)) return result;
            if (!(seg[axis] < plane - p[axis])) return result;
            tSplit = (plane - org[axis]) / dir[axis];
        }
    }
#endif

    const unsigned int far = 1u - near;
    if (node.flags & (4u << far))
    {
        const unsigned int count = (node.flags >> (8 * far + 16)) & 0xFF;
        result = ctx->collectAll
               ? copyCollidingFaces(ctx, node.child[far], count)
               : findClosestFace(node, far, ctx, node.child[far], count);
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
        result = getCollidingFaces(m_nodes[node.child[far]],((float)(tSplit)),tMax,ctx);
#else
        result = getCollidingFaces(m_nodes[node.child[far]], tSplit, tMax, ctx);
#endif
    }
    return result;
}

 
bool BspV8::getSphereCollidingFaces(const Node& node, SearchContext* ctx) const
/* RECON: different 33:58283 */ {
    bool result = false;
    const unsigned int flags = node.flags;
    const int axis = static_cast<int>(flags & 3);
    const float c = (&ctx->origin.x)[axis];
    const float split = node.split;
    const unsigned int near = (c >= split) ? 1u : 0u;

    if (flags & (4u << near))
        result = copyCollidingFaces(ctx, node.child[near], (flags >> (8 * near + 16)) & 0xFF);
    else
        result = getSphereCollidingFaces(m_nodes[node.child[near]], ctx);

#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const bool overlapsFar=near ? !(((c))>((((ctx->radius))+((node.split)))))
                               : !(((((node.split))-((ctx->radius))))>((c)));
#else
    const bool overlapsFar = near ? (c <= ctx->radius + split) : (split - ctx->radius <= c);
#endif
    if (overlapsFar)
    {
        const unsigned int far = 1u - near;
        if (node.flags & (4u << far))
            result = copyCollidingFaces(ctx, node.child[far], (node.flags >> (8 * far + 16)) & 0xFF);
        else
            result = getSphereCollidingFaces(m_nodes[node.child[far]], ctx);
    }
    return result;
}

 
 
bool BspV8::copyCollidingFaces(SearchContext* ctx, unsigned int start, unsigned int count) const
/* RECON: different 33:14869 */ {
    bool pushed = false;
    for (unsigned int i = start; i < start + count; ++i)
    {
        BspNode::Face& f = m_faces[m_faceIndices[i]];              
        if (f.lastQueryStamp == m_queryCounter)
            continue;
#if DEDICATED && !defined(_MSC_VER)
         
        
        const bool facing=ctx->noFacingFilter || ((((((((((ctx->dir.x))*((f.normal.x))))+((((ctx->dir.y))*((f.normal.y))))))+((((ctx->dir.z))*((f.normal.z))))))>=((0)))==ctx->backFaces);
        if (facing)
#else
        if (ctx->noFacingFilter
            || ((ctx->dir.x * f.normal.x + ctx->dir.y * f.normal.y + ctx->dir.z * f.normal.z >= 0.0f)
                == ctx->backFaces))
#endif
        {
            ctx->result->push_back(&f);
            pushed = true;
        }
        f.lastQueryStamp = m_queryCounter;
    }
    return pushed;
}

 
const BspNode::Face* BspV8::getClosestFace(Vec3* outPoint, float* outT, float* outPlaneDist,
                                           const Vec3& p0, const Vec3& dir,
                                           bool noFacingFilter, bool backFaces, bool firstHit) const
/* RECON: different 33:43565 */ {
    if (m_nodes.empty())
        return 0;

    SearchContext ctx;
    ctx.collectAll = 0;
    ctx.done = false;
    ctx.origin = p0;
    ctx.dir = dir;
    ctx.radius = 0.0f;
    ctx.backFaces = backFaces;
    ctx.noFacingFilter = noFacingFilter;
    ctx.firstHit = firstHit;
    ctx.result = 0;
    ctx.closestFace = 0;
    ctx.closestPoint.x = ctx.closestPoint.y = ctx.closestPoint.z = 0.0f;
    ctx.closestT = FLT_MAX;
    ctx.closestPlaneDist = 0.0f;

#if DEDICATED && !defined(_MSC_VER)
     
    
    const float len2=(((((((dir.x))*((dir.x))))+((((dir.y))*((dir.y))))))+((((dir.z))*((dir.z)))));
    if (((len2)<=((1.4210855e-14f)))) return 0;
    ctx.epsilon=((float)((((0.000099999997f))/(queryRoot(len2)))));
#else
    const float len2 = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
    if (len2 <= 1.4210855e-14f)
        return 0;
    ctx.epsilon = 0.000099999997f / sqrtf(len2);
#endif

    float tMin = 0.0f, tMax = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
    const bool intersects=rayRadiusIntersectsAABB(ctx.origin,ctx.dir,ctx.radius,m_min,m_max,tMin,tMax);
#else
    const bool intersects=rayIntersectsAABB(p0, dir, m_min, m_max, tMin, tMax);
#endif
    if (intersects)
    {
         
#if DEDICATED && !defined(_MSC_VER)
        float a=tMin;
        if (0.0f>a) a=0.0f; else if (a>1.0f) a=1.0f;
#else
        float a = 0.0f;
        if (tMin >= 0.0f) { a = tMin; if (tMin > 1.0f) a = 1.0f; }
#endif
        float b = tMax;
        if (tMax < 0.0f) b = 0.0f; else if (b > 1.0f) b = 1.0f;
        getCollidingFaces(m_nodes[0], a, b, &ctx);
    }

    if (ctx.closestFace)
    {
        if (outPoint)     *outPoint     = ctx.closestPoint;
        if (outT)         *outT         = ctx.closestT;
        if (outPlaneDist) *outPlaneDist = ctx.closestPlaneDist;
    }
    return ctx.closestFace;
}

 
 
 
bool BspV8::findClosestFace(const Node& node, unsigned int side, SearchContext* ctx,
                            unsigned int start, unsigned int count) const
/* RECON: different 33:63066 */ {
    bool result = false;
    const int axis = static_cast<int>(node.flags & 3);
    Vec3 end;
    end.x = ctx->origin.x + ctx->dir.x;
    end.y = ctx->origin.y + ctx->dir.y;
    end.z = ctx->origin.z + ctx->dir.z;
    Vec3 hit;
    hit.x = hit.y = hit.z = 0.0f;
    const Vec3* verts = m_vertices->empty() ? 0 : &(*m_vertices)[0];

    for (unsigned int i = start; i < start + count; ++i)
    {
        const BspNode::Face& f = m_faces[m_faceIndices[i]];
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        const float facing=(((((((f.normal.x))*((ctx->dir.x))))+((((f.normal.y))*((ctx->dir.y))))))+((((f.normal.z))*((ctx->dir.z)))));
        if (!ctx->noFacingFilter && ctx->backFaces!=((facing)>=((0))))
            continue;
#else
        if (!ctx->noFacingFilter)
        {
            const float dot = f.normal.y * ctx->dir.y + ctx->dir.x * f.normal.x + f.normal.z * ctx->dir.z;
            if (ctx->backFaces != (dot >= 0.0f))
                continue;
        }
#endif
        Vec3 n = f.normal;
        if (ctx->backFaces) { n.x = -n.x; n.y = -n.y; n.z = -n.z; }

        float along = 0.0f, planeDist = 0.0f;
        result = checkFaceAndEdgeCollision(verts[f.v0], verts[f.v1], verts[f.v2], n,
                                           ctx->origin, end, hit, planeDist, along,
                                           ctx->noFacingFilter, 0.0f);
        if (!result)
            continue;
        if (!(ctx->closestT > along))
            continue;

         
#if DEDICATED && !defined(_MSC_VER)
         
         
        const float h = (&hit.x)[axis];
        const float split = node.split;
        const double epsilon = 0.0001;
        const bool onSide=side ? ((h)>(((split)-(epsilon))))
                              : ((((split)+(epsilon)))>(h));
#else
        const double h = (&hit.x)[axis];
        const bool onSide = side ? (h > static_cast<double>(node.split) - 0.0001)
                                 : (static_cast<double>(node.split) + 0.0001 > h);
#endif
        if (!onSide)
            continue;

        ctx->closestFace      = &f;
        ctx->closestT         = along;
        ctx->closestPlaneDist = planeDist;
        ctx->closestPoint     = hit;
        if (ctx->firstHit)
        {
            ctx->done = true;
            return result;
        }
    }
    return result;
}

}  
}  
}  
