/* RECON: partial */ #line 1 "Geom/DecalSystem/DecalObjectAccess.h"
 
 
 
#ifndef BF2_GEOM_DECALSYSTEM_DECALOBJECTACCESS_H
#define BF2_GEOM_DECALSYSTEM_DECALOBJECTACCESS_H

#include "../../Math/Mat4.h"

#if defined(_MSC_VER) && defined(_M_IX86)
#define BF2_DECAL_OBJECT_CALL __thiscall
#else
#define BF2_DECAL_OBJECT_CALL
#endif

namespace dice { namespace hfe { namespace geom { namespace decal_object {

template<class Function>
inline Function slot(void* object, unsigned int peIndex, unsigned int elfIndex)
/* RECON: unverified */ {
     
     
#if defined(_MSC_VER)
    const unsigned int index = peIndex;
#else
    const unsigned int index = elfIndex;
#endif
    return ((Function)((*static_cast<void***>(object))[index]));
}

 
 
 
 
 
inline unsigned int add(void* object, const Mat4* transform, void* decalTemplate,
                        float scale, void* collisionMesh, void* collisionFaceInfo)
/* RECON: unverified */ {
    typedef unsigned int (BF2_DECAL_OBJECT_CALL* Function)(
        void*, const Mat4*, void*, float, void*, void*);
    return slot<Function>(object, 6, 7)(
        object, transform, decalTemplate, scale, collisionMesh, collisionFaceInfo);
}

 
 
inline void remove(void* object, unsigned int decalId)
/* RECON: unverified */ {
    typedef void (BF2_DECAL_OBJECT_CALL* Function)(void*, unsigned int);
    slot<Function>(object, 7, 8)(object, decalId);
}

 
 
inline void clear(void* object)
/* RECON: unverified */ {
    typedef void (BF2_DECAL_OBJECT_CALL* Function)(void*);
    slot<Function>(object, 5, 6)(object);
}

 
 
 
 
 
 
 
inline void release(void* object)
/* RECON: unverified */ {
    typedef void (BF2_DECAL_OBJECT_CALL* Function)(void*);
    slot<Function>(object, 10, 11)(object);
}

} } } }
#undef BF2_DECAL_OBJECT_CALL
#endif
