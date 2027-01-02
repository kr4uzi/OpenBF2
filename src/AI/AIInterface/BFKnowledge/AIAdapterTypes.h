/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/AIAdapterTypes.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIADAPTERTYPES_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIADAPTERTYPES_H

 
 
#include "../../../Math/Vec3.h"           
#include "../../../Math/Mat4.h"
#include "../../../Math/Frustum.h"

namespace dice {
namespace hfe {

namespace world {
class IObject;
class IPlayer;
class IProjectileObject;
}  

 
 
 
 

#include "enumfwd/ChannelMessageType.h"


 

#ifndef ENUMFWD_KitType
#define ENUMFWD_KitType
enum KitType {};
#endif


namespace ai {

 
class IAIPlayer;               
class IAIObject;               

 
 
class AIObjectPredicate
{
public:
    virtual bool predicate(IAIObject* object) = 0;    
};

 
 
 
class DestroyableObject
{
public:
      DestroyableObject()  // [CHOSEN, not recovered] identity construction scoped to this record
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline constructor body chosen
          min[0] = 0.0f;  // [CHOSEN, not recovered] explicit zero for min array
          min[1] = 0.0f;  // [CHOSEN, not recovered] explicit zero for min array
          min[2] = 0.0f;  // [CHOSEN, not recovered] explicit zero for min array
          max[0] = 0.0f;  // [CHOSEN, not recovered] explicit zero for max array
          max[1] = 0.0f;  // [CHOSEN, not recovered] explicit zero for max array
          max[2] = 0.0f;  // [CHOSEN, not recovered] explicit zero for max array
          clearRows(transform.m);  // [CHOSEN, not recovered] model missing matrix row constructors
          transform.m[0] = transform.m[5] = transform.m[10] = transform.m[15] = 1.0f;  // [CHOSEN, not recovered] chained assignments for identity diagonal
      }  // [CHOSEN, not recovered] end of chosen default constructor

      DestroyableObject(const DestroyableObject& other)  // [CHOSEN, not recovered] copy construction scoped to this record
          : initiallyWalkable(other.initiallyWalkable)  // [CHOSEN, not recovered] initializer spelling follows field order
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline constructor body chosen
          copyCorner(min, other.min);  // [CHOSEN, not recovered] copy minimum through float pointers
          copyCorner(max, other.max);  // [CHOSEN, not recovered] copy maximum through float pointers
          float* const rows = transform.m;  // [CHOSEN, not recovered] share destination base across copy
          clearRows(rows);  // [CHOSEN, not recovered] model missing matrix row constructors
          setRows(rows, other.transform);  // [CHOSEN, not recovered] reuse chosen row copy
      }  // [CHOSEN, not recovered] end of chosen copy constructor

      void setTransform(const Mat4& value)  // [CHOSEN, not recovered] local substitute for matrix assignment
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline assignment body chosen
          setRows(transform.m, value);  // [CHOSEN, not recovered] delegate to chosen row copy
      }  // [CHOSEN, not recovered] end of chosen assignment

      bool initiallyWalkable;
      float min[3];  // [CHOSEN, not recovered] array type follows template corner
      float max[3];  // [CHOSEN, not recovered] array type follows template corner
      Mat4 transform;

private:  // [CHOSEN, not recovered] keep copy helpers internal
      static void copyCorner(float* data, const float* source)  // [CHOSEN, not recovered] copy grouped coordinates through float pointers
      /* RECON: unverified */ {  // [CHOSEN, not recovered] chosen corner helper body
          const float x = source[0], y = source[1], z = source[2];  // [CHOSEN, not recovered] group reads before destination stores
          data[0] = x;  // [CHOSEN, not recovered] store through chosen pointer
          data[1] = y;  // [CHOSEN, not recovered] store through chosen pointer
          data[2] = z;  // [CHOSEN, not recovered] store through chosen pointer
      }  // [CHOSEN, not recovered] end of chosen corner helper

      static void clearRows(float* row)  // [CHOSEN, not recovered] simulate four default row constructors
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline clearing body chosen
          for (int i = 3; i != -1; --i, row += 4)  // [CHOSEN, not recovered] countdown form follows row loop
              setRow(row, 0.0f, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] share row setter for clearing
      }  // [CHOSEN, not recovered] end of chosen clearing helper

      static void setRows(float* rows, const Mat4& value)  // [CHOSEN, not recovered] share grouped loads between copies
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline matrix copy body chosen
          setRow(&rows[0], value.m[0], value.m[1], value.m[2], value.m[3]);  // [CHOSEN, not recovered] first row follows RowMatrix form
          setRow(&rows[4], value.m[4], value.m[5], value.m[6], value.m[7]);  // [CHOSEN, not recovered] second row follows RowMatrix form
          setRow(&rows[8], value.m[8], value.m[9], value.m[10], value.m[11]);  // [CHOSEN, not recovered] third row follows RowMatrix form
          setRow(&rows[12], value.m[12], value.m[13], value.m[14], value.m[15]);  // [CHOSEN, not recovered] fourth row follows RowMatrix form
      }  // [CHOSEN, not recovered] end of chosen matrix copy

      static void setRow(float* row, float x, float y, float z, float w)  // [CHOSEN, not recovered] header version of file-local setter
      /* RECON: unverified */ {  // [CHOSEN, not recovered] inline copy body chosen
          row[0] = x;  // [CHOSEN, not recovered] first component from argument
          row[1] = y;  // [CHOSEN, not recovered] second component from argument
          row[2] = z;  // [CHOSEN, not recovered] third component from argument
          row[3] = w;  // [CHOSEN, not recovered] fourth component from argument
      }  // [CHOSEN, not recovered] end of chosen copy helper
};
class TargetData;              
class IWeapon;                 
class IKitTemplate;            
class IBFGraph;                

 

#ifndef ENUMFWD_AITextAlignmentX
#define ENUMFWD_AITextAlignmentX
enum AITextAlignmentX {};
#endif


#ifndef ENUMFWD_AITextAlignmentY
#define ENUMFWD_AITextAlignmentY
enum AITextAlignmentY {};
#endif


 

#ifndef ENUMFWD_AIRadioChannelType
#define ENUMFWD_AIRadioChannelType
enum AIRadioChannelType {};
#endif


 
 
template <class A, class B, class C> struct triple;

}  
}  
}  

#endif  
