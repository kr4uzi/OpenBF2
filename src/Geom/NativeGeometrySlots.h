/* RECON: partial */ #line 1 "Geom/NativeGeometrySlots.h"
 
 
 
#ifndef BF2_GEOM_NATIVEGEOMETRYSLOTS_H
#define BF2_GEOM_NATIVEGEOMETRYSLOTS_H
namespace dice { namespace hfe { namespace geom { namespace native_geometry {
const unsigned SetFov = 4;                  
const unsigned GetFov = 5;                  
const unsigned GetShadowRecord = 10;         
const unsigned GetTemplate = 14;
const unsigned GetBoundingRadius = 17;      
const unsigned GetGeometryTransform = 18;   
const unsigned SetPartTransform = 19;
const unsigned SetGeometryTransform = 20;   
const unsigned SetBoneTransforms = 21;
const unsigned GatherUsedBones = 22;        
const unsigned GetPartCount = 23;
const unsigned SetExcludedPart = 24;        
const unsigned SetSubgeom = 27;             
const unsigned GetSubgeom = 28;
const unsigned GetSubgeomCount = 29;        
const unsigned SetLod = 30;
const unsigned GetLod = 31;
const unsigned GetLodCount = 32;
const unsigned SetUvTranslation = 36;       
const unsigned SetUvTransformation = 38;    
const unsigned SetOwnerObject = 39;         
const unsigned UpdateFlags = 48;            
const unsigned SetNextGeometry = 50;        
const unsigned GetNextGeometry = 51;        
const unsigned SetFirstPerson = 53;         
const unsigned SetLightSourceMask = 56;     
const unsigned GetLightSourceMask = 57;     
 
inline unsigned slot(unsigned pe, unsigned) /* RECON: unverified */ { return pe / 4; }
} } } }
#endif
