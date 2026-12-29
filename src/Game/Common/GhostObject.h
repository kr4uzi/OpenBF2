/* RECON: partial */ #line 1 "Game/Common/GhostObject.h"
 
 
 
 

#ifndef GAME_COMMON_GHOSTOBJECT_H              
#define GAME_COMMON_GHOSTOBJECT_H

#include <cstddef>                             

namespace dice {
namespace hfe {

namespace io { struct NetworkableDescriptor; }    

class GhostObject
{
public:
     
      unsigned short m_ghostId;           
      unsigned short m_word02;            
      int            m_ghostableState;    
      unsigned short m_networkableId;     
      unsigned short m_word0A;            

     
     
     
      int            m_stateMask[12];

     
     
      io::NetworkableDescriptor* m_descriptor;

     
     
      bool           m_isStaticGhost;
      unsigned char  m_pad41[3];

      float          m_priority;          
                                                    
                                                    
                                                    
      float          m_accumulatedPriority;
      int            m_dword4C;           
     
     
     
      bool           m_ghostablePending;
     
     
      unsigned char  m_byte51;
      unsigned char  m_pad52[2];

      void setAllStateChanges()
      /* RECON: unverified */ {
          int* const m = m_stateMask;
          m[0] = -1;
          m[1] = -1;
          m[2] = -1;
          m[3] = -1;
          m[4] = -1;
          m[5] = -1;
          m[6] = -1;
          m[7] = -1;
          m[8] = -1;
          m[9] = -1;
          m[10] = -1;
          m[11] = -1;
      }

      bool hasStateChanges() const
      /* RECON: unverified */ {
          const int* const m = m_stateMask;
          return (m[0] | m[1] | m[2] | m[3] | m[4] | m[5]
                | m[6] | m[7] | m[8] | m[9] | m[10] | m[11]) != 0;
      }
};

 
 
#if defined(_WIN64) || defined(__LP64__)
 
 










#else
    typedef char GhostObjectLayoutCheck[
        (sizeof(GhostObject) == 0x54                            &&
         offsetof(GhostObject, m_ghostId)         == 0x00       &&
         offsetof(GhostObject, m_ghostableState)  == 0x04       &&
         offsetof(GhostObject, m_networkableId)   == 0x08       &&
         offsetof(GhostObject, m_stateMask)       == 0x0C       &&
         offsetof(GhostObject, m_descriptor)      == 0x3C       &&
         offsetof(GhostObject, m_isStaticGhost)   == 0x40       &&
         offsetof(GhostObject, m_ghostablePending) == 0x50      &&
         offsetof(GhostObject, m_priority)        == 0x44       &&
         offsetof(GhostObject, m_accumulatedPriority) == 0x48) ? 1 : -1];
#endif




 
 
struct GhostLessComp
{
    bool operator()(const GhostObject* a, const GhostObject* b) const
    /* RECON: unverified */ {
        return a->m_accumulatedPriority < b->m_accumulatedPriority;
    }
};

}  
}  

#endif  
