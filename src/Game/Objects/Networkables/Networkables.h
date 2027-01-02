/* RECON: partial */ #line 1 "Game/Objects/Networkables/Networkables.h"
 
 

#ifndef IO_NETWORK_NETWORKABLES_H      
#define IO_NETWORK_NETWORKABLES_H

#include "../../../IO/Network/NetworkableBase.h"

#include "../../../Math/Vec3.h"       
#include "../../../Math/Quat.h"       
#include "../../../IO/Network/INetworkableObject.h"    
#include "../../../IO/Network/NetworkStats.h"          

namespace dice {
namespace hfe {

namespace world { class IObject; class OverheadCamera; class PhysicsSpring; class TargetObject;
                  class Soldier;
                  class GenericProjectile;
                  class DestroyableWindowsBundle; }


 
 
 
#define BF2_NETWORKABLE_CONTRACT(cls)                                                       \
    virtual ~cls();                                                                         \
    virtual void  addRef();                                                                 \
    virtual int   getRef();                                                                 \
    virtual int   release();                                                                \
    virtual void* queryInterface(unsigned int) const;                                       \
    virtual bool  init(void*);                                                              \
    virtual void  updateStateMask(unsigned int* stateMask);                                 \
    virtual bool  getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int);       \
    virtual void  setNetUpdate(io::BitStream&, float updateTime, bool ghostActive,          \
                               io::BaseLineData*, int);                                     \
    virtual unsigned int getMinimumBitSize() const

 
 
 
 

 

 
class DestroyableObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(DestroyableObjectNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          DestroyableObjectNetworkable();
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void  predict(float);                              

     
    struct BaseLine
    {
          BaseLine() : time(0.0f), byte04(false) /* RECON: unverified */ {}
          float time;                          
          bool  byte04;                        
          int   hitPoints;                     
          Vec3  lastHitDirection;              
    };
      volatile int       m_refCount;
      BaseLine* m_baselines;                   

    static io::RegistredNetworkStats m_stats;            
};                                                       

 
class DestroyableWindowsBundleNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(DestroyableWindowsBundleNetworkable);
          DestroyableWindowsBundleNetworkable();
          static IBase* create(unsigned int iid, IBase* outer);
          virtual void predict(float);                               

     
     
    struct BaseLine
    {
          float time;                          
          bool  byte04;
          unsigned int paneState;              
    };
      volatile int             m_refCount;
      BaseLine*       m_baselines;             
      world::DestroyableWindowsBundle* m_bundle;
    static io::RegistredNetworkStats m_stats;
};

 
class EngineNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(EngineNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          EngineNetworkable();

     
     
    struct Record
    {
          float         time;              
          bool          byte04;
          unsigned char pad05;             
          bool          byte06;            
                                                     
          unsigned char pad07;             
          int           currentGear;       
          int           dword0C;           
          float         throttle;          
          float         angularRate;       
          float         forwardSpeed;      
          float         lateralSpeed;      
          float         field1C4;          
          float         field1D4;          
          float         field1D8;          
          bool          aboveThreshold;
          bool          isNegative;
          float         excessRpm;
          bool          differentialNegative;
         
          float         field1E4;          
    };
      volatile int             m_refCount;
      int             m_dword54;           
                                                     
      world::IObject* m_engine;            
      Record*         m_records;           
          virtual void reset();
          virtual unsigned int getGhostStateMask() const;            
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);                               
          void dumpState(int);                                       

    static io::RegistredNetworkStats m_stats;        
};

class FreeCameraNetworkable : public io::NetworkableBase
{ public: BF2_NETWORKABLE_CONTRACT(FreeCameraNetworkable);
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);
};

 
class GenericProjectileNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(GenericProjectileNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          GenericProjectileNetworkable();                            

     
    struct Record
    {
          float         time;              
          bool          byte04;
          Vec3          position;          
          Quat          rotation;          
          unsigned char detonate;          
          int           field1C4;          
          Vec3          vector1CC;         
          Vec3          predictVelocity;   
          int           hitPointsCeil;     
          unsigned char hasTargetNetworkable;
          int           targetNetworkableId;    
    };
      volatile int     m_refCount;
      Record* m_records;                   
     
      float   m_predictTime;               
          virtual void reset();                                      
          virtual void setGhostActive(bool);                         
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void predict(float);                               
           
           
           
          world::GenericProjectile* createInterpolationProxy(world::GenericProjectile*);

           
          bool findEmbracingIndices(float t, unsigned int* lo, unsigned int* hi) const;

    static io::RegistredNetworkStats m_stats;        
};                                                   

 
class ItemNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(ItemNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);
          ItemNetworkable();

     
     
    struct Record
    {
          static void setIdentity(Quat& q)
          /* RECON: unverified */ {
              q.y = 0.0f;
              q.z = 0.0f;
              q.w = 1.0f;
              q.x = 0.0f;
          }

          Record() : time(0.0f), byte04(false)
          /* RECON: unverified */ {
              setIdentity(rotation);
              rotation.y = 0.0f;
              rotation.z = 0.0f;
          }

          float time;                      
          bool  byte04;
          Vec3  position;                  
          Quat  rotation;                 
          int   ownerId;                   
          int   itemType;                  
          bool  enabled;                   
          int   team;                      
    };
      volatile int     m_refCount;
      Record* m_records;                   
          virtual void predict(float);                               
    static io::RegistredNetworkStats m_stats;          
};

 
class KitNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(KitNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          KitNetworkable();
          virtual void addedToManager();                             
          virtual void removedFromManager();                         
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void predict(float);                               

     
     
     
    struct BaseLine
    {
          float         time;
          unsigned char pad04[36];             
    };

    static io::RegistredNetworkStats m_stats;            

      volatile int       m_refCount;                    
      BaseLine* m_baselines;                   
};

 
class OverheadCameraNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(OverheadCameraNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);
          OverheadCameraNetworkable();

     
    struct Record
    {
          Record() : time(0.0f), byte04(false) /* RECON: unverified */ {}

          float time;                      
          bool  byte04;                    
          int   pad08;                     
          Vec3  position;                  
          float panX;                      
          float panZ;                      
          int   defaultTeam;                
          bool  enabled;                    
    };
      volatile int     m_refCount;
      Record* m_records;                   
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);
          bool findEmbracingIndices(float time, unsigned int* lo,
                                    unsigned int* hi) const;

    static io::RegistredNetworkStats m_stats;        
};

#if defined(_M_IX86) || defined(__i386__)




#endif

 
class PlayerControlObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(PlayerControlObjectNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          PlayerControlObjectNetworkable();

     
    struct Record
    {
          float time;                      
          bool  byte04;
          int   weaponIndex[3];            
          char  _gap14[0x0C];              
         
         
         
          bool  isDucking;                 
          char  _pad21[3];

          Record() : time(0.0f), byte04(false) /* RECON: unverified */ {}
    };
      volatile int     m_refCount;
      Record* m_records;                   
          virtual unsigned int getGhostStateMask() const;
          virtual void predict(float);                               

    static io::RegistredNetworkStats m_stats;        
};

#if defined(_M_IX86) || defined(__i386__)




#endif

 
class RotationalBundleNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(RotationalBundleNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          RotationalBundleNetworkable();

     
     
    struct Record
    {
          static void clearVector(float* v)
          /* RECON: unverified */ {
              v[0] = 0.0f;
              v[1] = 0.0f;
              v[2] = 0.0f;
          }

          Record() : time(0.0f), byte04(false)
          /* RECON: unverified */ {
              clearVector(speed);
              clearVector(rotation);
              clearVector(tail24);
          }

          Vec3& getSpeed()    /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(speed); }
          Vec3& getRotation() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(rotation); }

          float time;
          bool  byte04;
          float speed[3];
          float rotation[3];               
          float excessInput;               
         
          float tail24[3];                 
    };
      volatile int     m_refCount;
     
      unsigned int m_localStateMask;
      Record* m_records;                   
          virtual void reset();
          virtual unsigned int getGhostStateMask() const;            
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);                               

           
          bool findEmbracingIndices(float t, unsigned int* lo, unsigned int* hi) const;

    static io::RegistredNetworkStats m_stats;        
};

 
class SimpleObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(SimpleObjectNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          SimpleObjectNetworkable();

     
     
    struct UPDATE                                    
    {
        UPDATE();                                    

          float time;                      
          bool  byte04;
          float exactTime;                 
                                                     
          Vec3  position;                  
          Quat  rotation;                  
          Quat  quat28;                    
                                                     
          Vec3  vec38;                     
                                                     
          Vec3  vec44;                     
          Vec3  vec50;                     
          Vec3  vec5C;                     
          Vec3  vec68;                     
          Vec3  vec74;                     
          Vec3  vec80;                     
          Vec3  vec8C;                     
          int   hitPoints;                 
          bool  byte9C;                    
          unsigned char replicationState;  
          int   weaponIndex[3];            
          int   parachuteAC;               
          bool  supplyB0;
          int   pcoB4;                     
          bool  isDucking;
    };

      volatile int     m_refCount;
     
     
      float   m_predictTime;               
      UPDATE* m_records;                   
          virtual void reset();
          virtual unsigned int getGhostStateMask() const;            
          virtual bool getBaseLine(io::BaseLineData&);
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void predict(float);                               

           
           
          bool findEmbracingIndices(float t, unsigned int* lo, unsigned int* hi) const;
          void printInfo();                                          

    static io::RegistredNetworkStats m_stats;        
};

 
 
class SoldierNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase    
{ public: BF2_NETWORKABLE_CONTRACT(SoldierNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          SoldierNetworkable();

     
    struct UPDATE                                    
    {
        UPDATE();                                    

          float time;                      
                                                     
          unsigned char used;              
          Vec3  absoluteTrans;             
          Vec3  positionalSpeed;           
          Vec3  positionalAcceleration;    
          Vec3  positionalFriction;        
          Vec3  localLinearSpeed;          
          float facingDegrees;             
          float lookLeftRightAngle;        
          float pendingTurn;               
                                                     
          float lookUpDownAngle;           
          int   pose;                      
          int   requestedPose;             
          int   hitPoints;                 
          int   lastDamageType;            
          float smoothedForward;           
          float smoothedStrafe;            
          int   itemIndex;                 
          int   poseInputLatch;            
          float currentAbility;            
          float sprintStamina;             
          unsigned char isSprinting;       
          unsigned char isSkyDiving;       
          unsigned char isSwimming;        
          unsigned char weaponStowed;      
          int   weaponZoom;                
          int   weaponState;               
          unsigned int ladderId;           
          float ladderState;               
          unsigned int ziplineId;          
          float ziplineState;              
          unsigned char responseByteFA;    
         
         
          int   ammoStatus;                
    };

      volatile int     m_refCount;
      UPDATE* m_updates;                   
          virtual void reset();                                      
                                                                     
          virtual unsigned int getGhostStateMask() const;
          virtual bool getBaseLine(io::BaseLineData&);               
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void predict(float);                               
          virtual void setOwnerID(int);                              

           
           
          UPDATE* getUpdate(unsigned int slot);
          UPDATE* getUpdateAndMarkUsed(unsigned int slot);
          bool    getIsUpdateValid(unsigned int slot);               
           
          bool    findEmbracingIndices(float t, unsigned int* lo, unsigned int* hi) const;
           
          void    setSoldierStateHACK();
           
           
          void    setPredictedState(world::Soldier* soldier, const UPDATE* update1,
                                    const UPDATE* update2, float fraction);

    static io::RegistredNetworkStats m_stats;        
};

 
class SpringNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(SpringNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);      
          SpringNetworkable();

     
    struct BaseLine
    {
          BaseLine() : time(0.0f), byte04(false) /* RECON: unverified */ {}
          float time;                      
          bool  byte04;
          int   pad08;                     
          Vec3  position;                  
          Vec3  springVector;              
          float trailing;                  
    };
      volatile int       m_refCount;
      bool      m_flag54;                  
                                                     
                                                     
      BaseLine* m_baselines;               
          virtual void reset();
          virtual unsigned int getGhostStateMask() const;            
          virtual void predict(float);                               

          static void printSpringInfo(world::PhysicsSpring*);        
          void dumpState(int);                                       

    static io::RegistredNetworkStats m_stats;        
     
    static bool globalUseSpringFix; // [CHOSEN, not recovered] byte test suggests boolean flag
};

 
class TargetObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(TargetObjectNetworkable);
          static IBase* create(unsigned int iid, IBase* outer);
          TargetObjectNetworkable();

     
    struct BaseLine
    {
          BaseLine() : time(0.0f), byte04(false) /* RECON: unverified */ {}
          float         time;              
          bool          byte04;
          Vec3          position;          
          unsigned char targetActive;      
          unsigned char targetPlayerId;    
    };
      volatile int             m_refCount;
      BaseLine*       m_baselines;         
      world::TargetObject* m_targetObject;
          virtual void predict(float);                               

    static io::RegistredNetworkStats m_stats;        
};

#if defined(_M_IX86) || defined(__i386__)




#endif

 
class TriggerableTargetNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: BF2_NETWORKABLE_CONTRACT(TriggerableTargetNetworkable);
          TriggerableTargetNetworkable();
          static IBase* create(unsigned int iid, IBase* outer);
          bool getIsUpdateValid(unsigned int slot);
          static io::RegistredNetworkStats m_stats;

     
    struct UPDATE
    {
        UPDATE();                                     
          float time;                      
          unsigned char used;              
          float position[3];               
          float rotation[3];               
          int   field14C;                  
          int   field154;                  
    };
    typedef UPDATE Record;
    Record* getUpdate(unsigned int slot);
    Record* getUpdateAndMarkUsed(unsigned int slot);
      volatile int     m_refCount;
      Record* m_records;                   
          virtual unsigned int getGhostStateMask() const;
          virtual void predict(float);                               
};

}  
}  

#endif  
