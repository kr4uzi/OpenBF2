/* RECON: partial */ #line 1 "Geom/GeometryInstanceData.h"
 
 
 
 
#ifndef BF2_GEOM_GEOMETRYINSTANCEDATA_H
#define BF2_GEOM_GEOMETRYINSTANCEDATA_H

#include <cstddef>
#if defined(_MSC_VER) && !defined(_WIN64)
#include <string>
#else
#include <string>
#endif

namespace dice { namespace hfe { namespace geom {

struct GeometryInstanceData
{
    explicit GeometryInstanceData(void* const* table)
        : m_vptr(table), m_dword20(0), m_dword24(0), m_float28(1.0f), m_float2C(1.0f) /* RECON: unverified */ {}

    void* const* m_vptr;
#if defined(_MSC_VER) && !defined(_WIN64)
    std::string m_name;
#else
    std::string m_name;
#endif
    union { unsigned int m_dword20; unsigned int m_drawFrame; };
    union { unsigned int m_dword24; unsigned int m_visibleFrame; };
    float m_float28;  
    float m_float2C;  

#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
     
     
     
    static const unsigned nativeOpacitySlot = 61;
#endif
     
    void setOpacity(float value)
    /* RECON: unverified */ {
#ifdef _MSC_VER
        typedef void (__thiscall* Function)(void*, float);
        ((Function)(m_vptr[61]))(this, value);
#else
        typedef void (*Function)(void*, float);
#if defined(BF2_STATIC_PLUGINS)
        ((Function)(m_vptr[nativeOpacitySlot]))(this, value);
#else
        ((Function)(m_vptr[62]))(this, value);
#endif
#endif
    }
};




} } }
#endif
