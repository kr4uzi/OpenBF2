/* RECON: partial */ #line 1 "Game/Objects/Networkables/ControlPointNetworkable.h"
 
 

#ifndef GAME_OBJECTS_NETWORKABLES_CONTROLPOINTNETWORKABLE_H      
#define GAME_OBJECTS_NETWORKABLES_CONTROLPOINTNETWORKABLE_H

#include "../../../IO/Network/NetworkableBase.h"
#include "../../../IO/Network/INetworkableObject.h"
#include "../../../IO/Network/NetworkStats.h"

namespace dice {
namespace hfe {

namespace world { class ControlPoint; class IObject; }

class ControlPointNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{
public:
     
     
    static IBase* create(unsigned int iid, IBase* outer);
    ControlPointNetworkable();
    virtual ~ControlPointNetworkable();

     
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
    virtual unsigned int getMinimumBitSize() const;   
    virtual io::UpdateInterval getAverageUpdateDeltaTime() const;  

     
    virtual void  predict(float);                     

     
    struct BaseLine
    {
        BaseLine() : time(0.0f), byte04(false) /* RECON: unverified */ {}

          float time;                       
          bool  byte04;                     
          int   team;
          bool  bool158;
          float takeOverCounter;
          float takeOverChangePerSecond;
          bool  allowCaptureByTeam1;
          bool  allowCaptureByTeam2;
          int   flagTeam;
          int   capturingState;
    };

    static io::RegistredNetworkStats m_stats;         

protected:
     
      volatile int                  m_refCount;      
      BaseLine*            m_baselines;     
      world::ControlPoint* m_controlPoint;  
                                                      
                                                      
};

}  
}  

#endif  
