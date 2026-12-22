#ifndef CORE_IDS_H
#define CORE_IDS_H

namespace dice {
namespace hfe {

extern const unsigned int IID_IBase;

namespace io {

extern const unsigned int IID_IStream;
extern const unsigned int IID_INonlinearStream;
extern const unsigned int IID_IMemMapStream;
extern const unsigned int IID_IMemStream;
extern const unsigned int IID_IAsyncStream;
extern const unsigned int IID_IAsyncResult;

} // namespace io
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
const unsigned int IID_ISoldier = 50391;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
const unsigned int IID_IGameClient = 120002;
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
const unsigned int IID_IGameServer = 120001;
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
const unsigned int IID_IPlayerControlObject = 50373;
const unsigned int IID_IPlayerControlObjectTemplate = 50372;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
const unsigned int CID_FreeCameraTemplate = 38027;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace io {
extern const unsigned int IID_IConsoleSaveable;
} // namespace io
} // namespace hfe
} // namespace dice

namespace dice {
namespace hfe {
namespace world {
extern const unsigned int CID_RadioGLCompTemplate;
extern const unsigned int IID_IObjectComponent;
extern const unsigned int IID_IObjectTemplateComponent;
extern const unsigned int IID_IRadioGLCompTemplate;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
extern const unsigned int CID_AbilityGLCompTemplate;
extern const unsigned int IID_IAbilityGLCompTemplate;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
const unsigned int CID_OverheadCameraTemplate = 38028;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
extern const unsigned int CID_LandingGearTemplate;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
extern const unsigned int CID_ObjectTemplate;
extern const unsigned int CID_SpriteParticleTemplate;
extern const unsigned int IID_IObjectTemplate;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
extern const unsigned int IID_IPhysicsNodeManager;
} // namespace world
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace io {
const unsigned int IID_INetworkableObject = 1475851474u;
} // namespace io
} // namespace hfe
} // namespace dice


namespace dice {
namespace hfe {
namespace world {
extern const unsigned int CID_AnimationCompTemplate;
extern const unsigned int CID_ThrownAnimationCompTemplate;
extern const unsigned int IID_IWeaponAnimationComp;
extern const unsigned int IID_IWeaponComp;
extern const unsigned int IID_IWeaponCompTemplate;
} // namespace world
} // namespace hfe
} // namespace dice

#endif
