/* RECON: partial */ #line 1 "Game/Objects/Networkables/FreeCameraNetworkable.h"
 
 
 

#ifndef GAME_OBJECTS_NETWORKABLES_FREECAMERANETWORKABLE_H      
#define GAME_OBJECTS_NETWORKABLES_FREECAMERANETWORKABLE_H

#include "../../../IO/Network/NetworkableBase.h"
#include "../../../IO/Network/INetworkableObject.h"
#include "../../../IO/Network/NetworkStats.h"
#include "../../../Math/Quat.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace world { class FreeCamera; class IObject; }

class FreeCameraNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{
public:
     
     
     
    static IBase* create(unsigned int iid, IBase* outer);
    FreeCameraNetworkable();
    virtual ~FreeCameraNetworkable();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

     
    virtual bool  init(void* object);
    virtual void  updateStateMask(unsigned int* stateMask);
    virtual bool  getNetUpdate(io::BitStream& stream, io::BaseLineData* baseline,
                               unsigned int stateMask, int precision);
    virtual void  setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                               io::BaseLineData* baseline, int precision);
    virtual bool  getBaseLine(io::BaseLineData& baseline);

     
    virtual void  predict(float time);

     
    bool findEmbracingIndices(float time, unsigned int* lo, unsigned int* hi) const;

     
    struct Record
    {
        Record() : time(0.0f), byte04(false)
        /* RECON: unverified */ {
            setZero(position);
            setZero(velocity);
            setIdentity(rotation);
            rotation.x = 0.0f;
            rotation.y = 0.0f;
            rotation.z = 0.0f;
        }

        static void setZero(float* v)
        /* RECON: unverified */ {
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
        }

        static void setIdentity(Quat& q)
        /* RECON: unverified */ {
            float* v = &q.x;
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
            v[3] = 1.0f;
        }

          float time;
          bool  byte04;
          int   dword08;                
          float position[3];
          float velocity[3];
          Quat  rotation;               
          int   followedPlayerId;
    };

    static io::RegistredNetworkStats m_stats;         

protected:
     
      int     m_refCount;                   
      Record* m_records;                    
};



#if defined(_M_IX86) || defined(__i386__)


#endif

}  
}  

#endif  
