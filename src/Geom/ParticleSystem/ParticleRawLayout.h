/* RECON: partial */ #line 1 "Geom/ParticleSystem/ParticleRawLayout.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#ifndef BF2_GEOM_PARTICLESYSTEM_PARTICLERAWLAYOUT_H
#define BF2_GEOM_PARTICLESYSTEM_PARTICLERAWLAYOUT_H

#include <string.h>

namespace dice {
namespace hfe {
namespace geom {

 
template<class T> inline T& psmRawField(void* object, unsigned int nativeOffset)
/* RECON: unverified */ {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + nativeOffset);
}

 
const unsigned int kPsmNoField = 0xFFFFFFFFu;

 
const unsigned int kPsmPointerSize = sizeof(void*);

 
 
 
const unsigned int kPsmInstanceListA = 0x24;    
const unsigned int kPsmInstanceListB = 0x14;    

#if defined(_M_IX86)

inline unsigned int psmInstanceOffset(unsigned int retail, unsigned int) /* RECON: unverified */ { return retail; }
 
#define PSM_INSTANCE_DATA(retailSize) ((retailSize) - 4u)

#else

const unsigned int kPsmInstanceTail = 0x240;    
const unsigned int kPsmInstanceSize = kPsmInstanceTail + 0x38;

inline unsigned int psmInstanceOffset(unsigned int retail, unsigned int list)
/* RECON: unverified */ {
    if (retail - 4u < 4u)
        return kPsmInstanceTail + (retail - 4u);     
    switch (retail)
    {
    case 0x0C:  return kPsmInstanceTail + 0x08;
    case 0x10:  return kPsmInstanceTail + 0x10;
    case 0x2C:  return kPsmInstanceTail + 0x20;
    case 0x30:  return kPsmInstanceTail + 0x28;
    case 0x230: return kPsmInstanceTail + 0x30;
    }
    return retail == list ? kPsmInstanceTail + 0x18 : retail;
}
#define PSM_INSTANCE_DATA(retailSize) (kPsmInstanceSize - 8u)

#endif

 
template<class T> inline T& psmInstanceA(void* instance, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(instance, psmInstanceOffset(retail, kPsmInstanceListA)); }
template<class T> inline T& psmInstanceB(void* instance, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(instance, psmInstanceOffset(retail, kPsmInstanceListB)); }
template<class T> inline T& psmInstance(void* instance, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(instance, psmInstanceOffset(retail, kPsmNoField)); }
template<class T> inline const T& psmConstInstanceB(const void* instance, unsigned int retail)
/* RECON: unverified */ { return psmInstanceB<T>(const_cast<void*>(instance), retail); }

 
 
 
 
 
 
 

#if defined(_M_IX86)

inline unsigned int psmDescriptorOffset(unsigned int retail, unsigned int, unsigned int,
                                        unsigned int, unsigned int, unsigned int)
/* RECON: unverified */ {
    return retail;
}
 
#define PSM_DESCRIPTOR_SIZE(retailSize) (retailSize)
const unsigned int kPsmDescriptorStringSpan = 28;

#else

const unsigned int kPsmDescriptorTail = 0x2A8;    

inline unsigned int psmDescriptorOffset(unsigned int retail, unsigned int string0,
                                        unsigned int string1, unsigned int pointer0,
                                        unsigned int pointer1, unsigned int pointer2)
/* RECON: unverified */ {
    if (retail - 4u < 4u)
        return kPsmDescriptorTail + (retail - 4u);   
    if (retail == string0)  return kPsmDescriptorTail + 0x08;
    if (retail == string1)  return kPsmDescriptorTail + 0x28;
    if (retail == pointer0) return kPsmDescriptorTail + 0x48;
    if (retail == pointer1) return kPsmDescriptorTail + 0x50;
    if (retail == pointer2) return kPsmDescriptorTail + 0x58;
    return retail;
}
#define PSM_DESCRIPTOR_SIZE(retailSize) (kPsmDescriptorTail + 0x60u)
const unsigned int kPsmDescriptorStringSpan = 32;

#endif

inline unsigned int psmDescriptor0Offset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, 0x224, 0x240, 0x25C, 0x260, 0x2A0); }
inline unsigned int psmDescriptor1Offset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, 0x070, 0x1F4, 0x08C, 0x210, kPsmNoField); }
inline unsigned int psmDescriptor2Offset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, 0x1E4, 0x200, 0x21C, kPsmNoField, kPsmNoField); }
inline unsigned int psmDescriptor3Offset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, 0x06C, 0x16C, 0x088, kPsmNoField, kPsmNoField); }
inline unsigned int psmDescriptor4Offset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, 0x218, 0x234, 0x250, 0x254, kPsmNoField); }
 
inline unsigned int psmDescriptorCommonOffset(unsigned int retail)
/* RECON: unverified */ { return psmDescriptorOffset(retail, kPsmNoField, kPsmNoField, kPsmNoField, kPsmNoField, kPsmNoField); }

 
 
 
 
#if defined(_M_IX86)
typedef unsigned int PsmFloatArg;
inline unsigned int psmFloatArgBits(PsmFloatArg value) /* RECON: unverified */ { return value; }
inline PsmFloatArg psmFloatArgFromBits(unsigned int bits) /* RECON: unverified */ { return bits; }
inline unsigned int psmBoolArg(unsigned int value) /* RECON: unverified */ { return value; }
#define PSM_VEC3_PARAMS unsigned a, unsigned b, unsigned c
#define PSM_VEC3_X a
#define PSM_VEC3_Y b
#define PSM_VEC3_Z c
#else
typedef float PsmFloatArg;
inline unsigned int psmFloatArgBits(PsmFloatArg value)
/* RECON: unverified */ {
    unsigned int bits;
    
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}
inline PsmFloatArg psmFloatArgFromBits(unsigned int bits)
/* RECON: unverified */ {
    float value;
    ::memcpy(&value, &bits, sizeof(value));
    return value;
}
inline unsigned int psmBoolArg(unsigned int value) /* RECON: unverified */ { return value & 0xFFu; }
#define PSM_VEC3_PARAMS const unsigned int* vec3
#define PSM_VEC3_X vec3[0]
#define PSM_VEC3_Y vec3[1]
#define PSM_VEC3_Z vec3[2]
#endif

template<class T> inline T& psmDescriptor0(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptor0Offset(retail)); }
template<class T> inline T& psmDescriptor1(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptor1Offset(retail)); }
template<class T> inline T& psmDescriptor2(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptor2Offset(retail)); }
template<class T> inline T& psmDescriptor3(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptor3Offset(retail)); }
template<class T> inline T& psmDescriptor4(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptor4Offset(retail)); }
template<class T> inline T& psmDescriptor(void* d, unsigned int retail) /* RECON: unverified */ { return psmRawField<T>(d, psmDescriptorCommonOffset(retail)); }

 
 
 
#if defined(_M_IX86)
inline unsigned int psmRecordStride(unsigned int type)
/* RECON: unverified */ {
    static const unsigned int strides[5] = { 148, 192, 168, 176, 200 };
    return strides[type];
}
inline unsigned int psmRecordLinkOffset(unsigned int) /* RECON: unverified */ { return 0; }
inline unsigned int psmRecordPointerOffset(unsigned int type)
/* RECON: unverified */ {
    static const unsigned int offsets[5] = { 0x5C, kPsmNoField, kPsmNoField, 0xAC, 0x58 };
    return offsets[type];
}
#else
inline unsigned int psmRecordStride(unsigned int type)
/* RECON: unverified */ {
    static const unsigned int strides[5] = { 168, 200, 176, 192, 216 };
    return strides[type];
}
inline unsigned int psmRecordLinkOffset(unsigned int type)
/* RECON: unverified */ {
    static const unsigned int offsets[5] = { 152, 192, 168, 176, 200 };
    return offsets[type];
}
inline unsigned int psmRecordPointerOffset(unsigned int type)
/* RECON: unverified */ {
    static const unsigned int offsets[5] = { 160, kPsmNoField, kPsmNoField, 184, 208 };
    return offsets[type];
}
#endif

inline void*& psmRecordLink(void* record, unsigned int type)
/* RECON: unverified */ { return psmRawField<void*>(record, psmRecordLinkOffset(type)); }
template<class T> inline T& psmRecordPointer(void* record, unsigned int type)
/* RECON: unverified */ { return psmRawField<T>(record, psmRecordPointerOffset(type)); }

 
struct PsmDrawGroup
{
    unsigned char* instance;    
    int            last;        
    unsigned int   count;       
};
#if defined(_M_IX86)

#endif

#if defined(_M_IX86)

inline unsigned int psmSpriteRendererOffset(unsigned int retail) /* RECON: unverified */ { return retail; }
inline unsigned int psmMeshRendererOffset(unsigned int retail)   /* RECON: unverified */ { return retail; }
inline unsigned int psmTrailRendererOffset(unsigned int retail)  /* RECON: unverified */ { return retail; }
inline unsigned int psmNsaRendererOffset(unsigned int retail)    /* RECON: unverified */ { return retail; }
const unsigned int kPsmSpriteRendererSize = 0x5E18;
const unsigned int kPsmMeshRendererSize   = 0x1D90;
const unsigned int kPsmTrailRendererSize  = 0x0914;
const unsigned int kPsmNsaRendererSize    = 0x05A0;

#else

 
inline unsigned int psmDrawGroupOffset(unsigned int relative)
/* RECON: unverified */ {
    const unsigned int field = relative % 12u;
    return (relative / 12u) * sizeof(PsmDrawGroup) + (field < 4u ? field : field + 4u);
}

 
 
 
 
inline unsigned int psmSpriteRendererOffset(unsigned int retail)
/* RECON: unverified */ {
    const unsigned int tail = 0x5E18;
    if (retail - 0x20u < 0x1800u)   return tail + 0x8C0 + psmDrawGroupOffset(retail - 0x20u);
    if (retail - 0x182Cu < 0x400u)  return tail + 0x0C0 + 2u * (retail - 0x182Cu);
    if (retail - 0x1DD4u < 0x38u)   return tail + 0x048 + 2u * (retail - 0x1DD4u);
    switch (retail)
    {
    case 0x0008: return tail + 0x00;
    case 0x0018: return tail + 0x18;
    case 0x001C: return tail + 0x20;
    case 0x1DC0: return tail + 0x28;
    case 0x1DC8: return tail + 0x30;
    case 0x1DCC: return tail + 0x38;
    case 0x1DD0: return tail + 0x40;
    case 0x1E0C: return tail + 0xB8;
    }
    return retail;
}
const unsigned int kPsmSpriteRendererSize = 0x5E18 + 0x28C0;

 
 
inline unsigned int psmMeshRendererOffset(unsigned int retail)
/* RECON: unverified */ {
    const unsigned int tail = 0x1D90;
    if (retail - 0x08u < 0x1800u)   return tail + 0x0020 + psmDrawGroupOffset(retail - 0x08u);
    if (retail - 0x1814u < 0x400u)  return tail + 0x2020 + 2u * (retail - 0x1814u);
    switch (retail)
    {
    case 0x0004: return tail + 0x00;
    case 0x1D80: return tail + 0x08;
    }
    return retail;
}
const unsigned int kPsmMeshRendererSize = 0x1D90 + 0x2820;

 
 
 
 
inline unsigned int psmTrailRendererOffset(unsigned int retail)
/* RECON: unverified */ {
    const unsigned int tail = 0x918;
    if (retail - 4u < 4u)           return tail + 0x000 + (retail - 4u);
    if (retail - 0x1Cu < 0x300u)    return tail + 0x100 + psmDrawGroupOffset(retail - 0x1Cu);
    if (retail - 0x8B8u < 0x10u)    return tail + 0x030 + 2u * (retail - 0x8B8u);
    if (retail - 0x8C8u < 0x10u)    return tail + 0x050 + 2u * (retail - 0x8C8u);
    if (retail - 0x8DCu < 0x34u)    return tail + 0x078 + 2u * (retail - 0x8DCu);
    switch (retail)
    {
    case 0x008: return tail + 0x08;
    case 0x018: return tail + 0x20;
    case 0x8B4: return tail + 0x28;
    case 0x8D8: return tail + 0x70;
    case 0x910: return tail + 0xE0;
    }
    return retail;
}
const unsigned int kPsmTrailRendererSize = 0x918 + 0x500;

 
 
 
inline unsigned int psmNsaRendererOffset(unsigned int retail)
/* RECON: unverified */ {
    const unsigned int tail = 0x5A0;
    if (retail - 0x20u < 0x400u)    return tail + 0x020 + 2u * (retail - 0x20u);
    if (retail - 0x570u < 0x2Cu)    return tail + 0x840 + 2u * (retail - 0x570u);
    switch (retail)
    {
    case 0x00C: return tail + 0x000;
    case 0x01C: return tail + 0x018;
    case 0x55C: return tail + 0x820;
    case 0x564: return tail + 0x828;
    case 0x568: return tail + 0x830;
    case 0x56C: return tail + 0x838;
    case 0x59C: return tail + 0x898;
    }
    return retail;
}
const unsigned int kPsmNsaRendererSize = 0x5A0 + 0x8A0;

#endif

template<class T> inline T& psmSpriteField(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(renderer, psmSpriteRendererOffset(retail)); }
template<class T> inline T& psmMeshField(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(renderer, psmMeshRendererOffset(retail)); }
template<class T> inline T& psmTrailField(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(renderer, psmTrailRendererOffset(retail)); }
template<class T> inline T& psmNsaField(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return psmRawField<T>(renderer, psmNsaRendererOffset(retail)); }

 
inline PsmDrawGroup* psmSpriteGroups(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return &psmSpriteField<PsmDrawGroup>(renderer, retail); }
inline PsmDrawGroup* psmMeshGroups(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return &psmMeshField<PsmDrawGroup>(renderer, retail); }
inline PsmDrawGroup* psmTrailGroups(unsigned char* renderer, unsigned int retail)
/* RECON: unverified */ { return &psmTrailField<PsmDrawGroup>(renderer, retail); }

}  
}  
}  

#endif  
