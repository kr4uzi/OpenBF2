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

class DestroyableObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~DestroyableObjectNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          DestroyableObjectNetworkable();
          virtual io::UpdateInterval getAverageUpdateDeltaTime() const;
          virtual void  predict(float);

    struct BaseLine
    {
          float time;
          bool  byte04;
          int   hitPoints;
          Vec3  lastHitDirection;
    };
      int       m_refCount;
      BaseLine* m_baselines;

    static io::RegistredNetworkStats m_stats;
};

class DestroyableWindowsBundleNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~DestroyableWindowsBundleNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          DestroyableWindowsBundleNetworkable();
          static IBase* create(unsigned int iid, IBase* outer);
          virtual void predict(float);

    struct BaseLine
    {
          float time;
          bool  byte04;
          unsigned int paneState;
    };
      int             m_refCount;
      BaseLine*       m_baselines;
      world::DestroyableWindowsBundle* m_bundle;
    static io::RegistredNetworkStats m_stats;
};

class EngineNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~EngineNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          EngineNetworkable();

    struct Record
    {
          float         time;
          bool          byte04;
          unsigned char pad05;
          unsigned char byte06;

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
          unsigned char aboveThreshold;
          unsigned char isNegative;
          float         excessRpm;
          unsigned char differentialNegative;

          float         field1E4;
    };
      int             m_refCount;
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
{ public: virtual ~FreeCameraNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);
};

class GenericProjectileNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~GenericProjectileNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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
      int     m_refCount;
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
{ public: virtual ~ItemNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          ItemNetworkable();

    struct Record
    {
          float time;
          bool  byte04;
          Vec3  position;
          Quat  rotation;
          int   ownerId;
          int   itemType;
          bool  enabled;
          int   team;
    };
      int     m_refCount;
      Record* m_records;
          virtual void predict(float);
    static io::RegistredNetworkStats m_stats;
};

class KitNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~KitNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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

      int       m_refCount;
      BaseLine* m_baselines;
};

class OverheadCameraNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~OverheadCameraNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          OverheadCameraNetworkable();

    struct Record
    {
          float time;
          bool  byte04;
          int   pad08;
          Vec3  position;
          float panX;
          float panZ;
          int   defaultTeam;
          bool  enabled;
    };
      int     m_refCount;
      Record* m_records;
          virtual bool getBaseLine(io::BaseLineData&);
          virtual void predict(float);
          bool findEmbracingIndices(float time, unsigned int* lo,
                                    unsigned int* hi) const;

    static io::RegistredNetworkStats m_stats;
};

typedef char check_sizeof_OverheadCameraNetworkable__Record_____0x28[(sizeof(OverheadCameraNetworkable::Record) == 0x28) ? 1 : -1];

typedef char check_sizeof_OverheadCameraNetworkable_____0x58[(sizeof(OverheadCameraNetworkable) == 0x58) ? 1 : -1];

class PlayerControlObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~PlayerControlObjectNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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
    };
      int     m_refCount;
      Record* m_records;
          virtual unsigned int getGhostStateMask() const;
          virtual void predict(float);

    static io::RegistredNetworkStats m_stats;
};

typedef char check_sizeof_PlayerControlObjectNetworkable__Record_____0x24[(sizeof(PlayerControlObjectNetworkable::Record) == 0x24) ? 1 : -1];

typedef char check_sizeof_PlayerControlObjectNetworkable_____0x58[(sizeof(PlayerControlObjectNetworkable) == 0x58) ? 1 : -1];

class RotationalBundleNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~RotationalBundleNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          RotationalBundleNetworkable();

    struct Record
    {
          float time;
          bool  byte04;
          float speed[3];
          float rotation[3];
          float excessInput;

          float tail24[3];
    };
      int     m_refCount;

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
{ public: virtual ~SimpleObjectNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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
          int   supplyB0;
          int   pcoB4;
          int   isDucking;
    };

      int     m_refCount;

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
{ public: virtual ~SoldierNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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

      int     m_refCount;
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
{ public: virtual ~SpringNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          SpringNetworkable();

    struct BaseLine
    {
          float time;
          bool  byte04;
          int   pad08;
          Vec3  position;
          Vec3  springVector;
          float trailing;
    };
      int       m_refCount;
      bool      m_flag54;

      BaseLine* m_baselines;
          virtual void reset();
          virtual unsigned int getGhostStateMask() const;
          virtual void predict(float);

          static void printSpringInfo(world::PhysicsSpring*);
          void dumpState(int);

    static io::RegistredNetworkStats m_stats;

    static int globalUseSpringFix;
};

class TargetObjectNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~TargetObjectNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
          static IBase* create(unsigned int iid, IBase* outer);
          TargetObjectNetworkable();

    struct BaseLine
    {
          float         time;
          bool          byte04;
          Vec3          position;
          unsigned char targetActive;
          unsigned char targetPlayerId;
    };
      int             m_refCount;
      BaseLine*       m_baselines;
      world::TargetObject* m_targetObject;
          virtual void predict(float);

    static io::RegistredNetworkStats m_stats;
};

typedef char check_sizeof_TargetObjectNetworkable__BaseLine_____0x18[(sizeof(TargetObjectNetworkable::BaseLine) == 0x18) ? 1 : -1];

typedef char check_sizeof_TargetObjectNetworkable_____0x5C[(sizeof(TargetObjectNetworkable) == 0x5C) ? 1 : -1];

class TriggerableTargetNetworkable : public io::NetworkableBase, public io::NetworkableObjectBase
{ public: virtual ~TriggerableTargetNetworkable(); virtual void addRef(); virtual int getRef(); virtual int release(); virtual void* queryInterface(unsigned int) const; virtual bool init(void*); virtual void updateStateMask(unsigned int* stateMask); virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*, unsigned int, int); virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive, io::BaseLineData*, int); virtual unsigned int getMinimumBitSize() const;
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
      int     m_refCount;
      Record* m_records;
          virtual unsigned int getGhostStateMask() const;
          virtual void predict(float);
};

}
}

#endif
