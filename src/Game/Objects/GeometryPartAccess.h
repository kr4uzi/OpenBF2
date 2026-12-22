/* RECON: partial */ #line 1 "Game/Objects/GeometryPartAccess.h"
 
 
 
 
#ifndef BF2_GAME_OBJECTS_GEOMETRYPARTACCESS_H
#define BF2_GAME_OBJECTS_GEOMETRYPARTACCESS_H

#include "../../Math/Mat4.h"
#include <cstring>
#include <string>
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../Geom/NativeGeometrySlots.h"
#endif
#if defined(_MSC_VER) && defined(_M_IX86)
#define BF2_GEOMETRY_PART_CALL __thiscall
#else
#define BF2_GEOMETRY_PART_CALL
#endif

namespace dice { namespace hfe { namespace world { namespace geometry_part {

template<class Function> inline Function slot(void* geometry, unsigned int pe, unsigned int elf)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int offset = pe;
#elif defined(BF2_STATIC_PLUGINS)
     
    const unsigned int offset = 4 * geom::native_geometry::slot(pe, elf);
#else
    const unsigned int offset = elf;
#endif
     
     
    return ((Function)((*static_cast<void***>(geometry))[offset / 4]));
}

inline int count(void* geometry)
/* RECON: unverified */ {
    typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*);
    return slot<Function>(geometry, 0x5C, 0x60)(geometry);  
}

inline void setTransform(void* geometry, const Mat4* transform, int part)
/* RECON: unverified */ {
    typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, const Mat4*, int);
     
     
    slot<Function>(geometry, 0x4C, 0x54)(geometry, transform, part);
}

inline int getLod(void* geometry)
/* RECON: unverified */ {
    typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*);
    return slot<Function>(geometry, 0x7C, 0x80)(geometry);
}

inline int getLodCount(void* geometry)
/* RECON: unverified */ {
    typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*);
    return slot<Function>(geometry, 0x80, 0x84)(geometry);
}

inline void setLod(void* geometry, int lod)
/* RECON: unverified */ {
    typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int);
    slot<Function>(geometry, 0x78, 0x7C)(geometry, lod);
}

inline void* getTemplate(void* geometry)
/* RECON: unverified */ {
    typedef void* (BF2_GEOMETRY_PART_CALL* Function)(void*);
    return slot<Function>(geometry, 0x38, 0x3C)(geometry);
}

 
 
 
 
 
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
#define BF2_GEOMETRY_OP(pe, elf, name) slot<Function>(geometry, 4 * geom::native_geometry::name, 4 * geom::native_geometry::name)
#else
#define BF2_GEOMETRY_OP(pe, elf, name) slot<Function>(geometry, pe, elf)
#endif
inline float getBoundingRadius(void* geometry)
/* RECON: unverified */ { typedef float (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0x44, 0x48, GetBoundingRadius)(geometry); }
inline void setFov(void* geometry, float fov)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, float); BF2_GEOMETRY_OP(0x10, 0x10, SetFov)(geometry, fov); }
inline float getFov(void* geometry)
/* RECON: unverified */ { typedef float (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0x14, 0x14, GetFov)(geometry); }
inline void setGeometryTransform(void* geometry, const Mat4* transform)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, const Mat4*); BF2_GEOMETRY_OP(0x50, 0x50, SetGeometryTransform)(geometry, transform); }
inline void setBoneTransforms(void* geometry, const Mat4* transforms, int count)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, const Mat4*, int); BF2_GEOMETRY_OP(0x54, 0x58, SetBoneTransforms)(geometry, transforms, count); }
 
inline void gatherUsedBones(void* geometry, void* intVector)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, void*); BF2_GEOMETRY_OP(0x58, 0x5C, GatherUsedBones)(geometry, intVector); }
inline void setExcludedPart(void* geometry, int part, bool enable)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int, bool); BF2_GEOMETRY_OP(0x60, 0x64, SetExcludedPart)(geometry, part, enable); }
inline void setSubgeom(void* geometry, int index)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int); BF2_GEOMETRY_OP(0x6C, 0x70, SetSubgeom)(geometry, index); }
inline int getSubgeom(void* geometry)
/* RECON: unverified */ { typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0x70, 0x74, GetSubgeom)(geometry); }
inline int getSubgeomCount(void* geometry)
/* RECON: unverified */ { typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0x74, 0x78, GetSubgeomCount)(geometry); }
inline void setUvTranslation(void* geometry, int index, float x, float y)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int, float, float); BF2_GEOMETRY_OP(0x90, 0x94, SetUvTranslation)(geometry, index, x, y); }
inline void setUvTransformation(void* geometry, int index, const Mat4* transform)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int, const Mat4*); BF2_GEOMETRY_OP(0x98, 0x9C, SetUvTransformation)(geometry, index, transform); }
inline void* setOwnerObject(void* geometry, void* object)
 
/* RECON: unverified */ { typedef void* (BF2_GEOMETRY_PART_CALL* Function)(void*, void*); return BF2_GEOMETRY_OP(0x9C, 0xA0, SetOwnerObject)(geometry, object); }
inline void updateFlags(void* geometry, unsigned int set, unsigned int clear)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, unsigned int, unsigned int); BF2_GEOMETRY_OP(0xC0, 0xC4, UpdateFlags)(geometry, set, clear); }
inline void* setNextGeometry(void* geometry, void* next)
/* RECON: unverified */ { typedef void* (BF2_GEOMETRY_PART_CALL* Function)(void*, void*); return BF2_GEOMETRY_OP(0xC8, 0xCC, SetNextGeometry)(geometry, next); }
inline void* getNextGeometry(void* geometry)
/* RECON: unverified */ { typedef void* (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0xCC, 0xD0, GetNextGeometry)(geometry); }
inline void setFirstPerson(void* geometry, unsigned int value)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, unsigned int); BF2_GEOMETRY_OP(0xD4, 0xD8, SetFirstPerson)(geometry, value); }
inline void setLightSourceMask(void* geometry, int mask)
/* RECON: unverified */ { typedef void (BF2_GEOMETRY_PART_CALL* Function)(void*, int); BF2_GEOMETRY_OP(0xE0, 0xE4, SetLightSourceMask)(geometry, mask); }
inline int getLightSourceMask(void* geometry)
/* RECON: unverified */ { typedef int (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_GEOMETRY_OP(0xE4, 0xE8, GetLightSourceMask)(geometry); }
#undef BF2_GEOMETRY_OP

#if defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS)
 
 
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
#define BF2_RENDERER_GEOMETRY_OP(pe, name) slot<Function>(geometry, 4 * geom::native_geometry::name, 4 * geom::native_geometry::name)
#else
#define BF2_RENDERER_GEOMETRY_OP(pe, name) slot<Function>(geometry, pe, pe)
#endif
 
 
inline void* getShadowRecord(void* geometry)
/* RECON: unverified */ { typedef void* (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_RENDERER_GEOMETRY_OP(0x28, GetShadowRecord)(geometry); }
 
inline const Mat4* getGeometryTransform(void* geometry)
/* RECON: unverified */ { typedef const Mat4* (BF2_GEOMETRY_PART_CALL* Function)(void*); return BF2_RENDERER_GEOMETRY_OP(0x48, GetGeometryTransform)(geometry); }
#undef BF2_RENDERER_GEOMETRY_OP
#endif

inline bool templateNameEquals(void* objectTemplate, const char* name)
/* RECON: unverified */ {
     
     
    typedef const std::string& (BF2_GEOMETRY_PART_CALL* Function)(void*);
    return slot<Function>(objectTemplate, 0x18, 0x18)(objectTemplate) == name;
}

} } } }
#undef BF2_GEOMETRY_PART_CALL
#endif
