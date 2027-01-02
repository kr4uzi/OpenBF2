/* RECON: partial 33:1808 */ #line 1 "Game/Objects/Game/OverheadCamera.cpp"
 

#include "OverheadCamera.h"

#include <iostream>

#include "../../../Core/Ids.h"
#include "../../IGameLogic.h"                      
#include "../../IGame.h"                           
#include "../../../Physics/HeightmapCluster.h"     
#include "../../../Physics/Heightmap.h"            
#include "../../../Scene/Object/ObjectUtil.h"      
#include "../../../IO/Input/PlayerInput.h"          
#include "../../GameEvents/CommanderCamEvent.h"    
#include "../../Utility/Vars.h"                     

float* g_overheadCameraAcceleration = // [CHOSEN, not recovered] external linkage and place in file guessed
    dice::hfe::Vars::getFloat("overheadCamera-acceleration", 250.0f); // [CHOSEN, not recovered] variable name and default guessed

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                    
                                                   

 
 
 
bool OverheadCamera::m_enabled = true;


 

 
 
 
OverheadCamera::OverheadCamera(const OverheadCameraTemplate* objectTemplate)
    : Bundle(objectTemplate),
      m_refCount(1),
      _str158(""),
      m_cameraId(0),
      m_isActive(false),
      _float184(-1.0f),
      _bool188(true),
      _vec18C(),
      _dword198(-1),
      m_transformation(),
      m_traceObjectId(static_cast<unsigned int>(-1)),
      _bool1E0(true),
      _vec1E4(),
      _float1F0(1.0f),
      _bool1F4(false),
      m_speedScale(1.0f),
      m_panState(),
      _str208(""),
      m_defaultTeam(0)
{
    m_viewMode = 3;

    Object::updateFlags(0x808, 0);
}

 
 
void OverheadCamera::init()
{
    Bundle::init();
    m_cameras.insert(std::make_pair(0,
        static_cast<ICameraObject*>(queryInterface(world::IID_ICameraObject))));
    pan(0.0f, 0.0f, 0.001f);
}

namespace {
inline void clampValue(float& value, float low, float high) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ {
    value = low > value ? low : (value > high ? high : value); // [CHOSEN, not recovered] form chosen from branch order
}

inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ {
    row[0] = x; // [CHOSEN, not recovered] body of invented helper
    row[1] = y; // [CHOSEN, not recovered] body of invented helper
    row[2] = z; // [CHOSEN, not recovered] body of invented helper
    row[3] = w; // [CHOSEN, not recovered] body of invented helper
}

struct PanMatrix // [CHOSEN, not recovered] stands for missing Mat4 constructor
{
    PanMatrix(const Vec3& right, const Vec3& up, const Vec3& front, const Vec3& position) // [CHOSEN, not recovered] signature guessed from four copied vectors
    /* RECON: unverified */ {
        setRow(&row[0].x, right.x, right.y, right.z, 0.0f); // [CHOSEN, not recovered] helper call in helper type
        setRow(&row[1].x, up.x, up.y, up.z, 0.0f); // [CHOSEN, not recovered] helper call in helper type
        setRow(&row[2].x, front.x, front.y, front.z, 0.0f); // [CHOSEN, not recovered] helper call in helper type
        setRow(&row[3].x, position.x, position.y, position.z, 1.0f); // [CHOSEN, not recovered] helper call in helper type
    }

    Vec4 row[4]; // [CHOSEN, not recovered] rows as zero-initialised Vec4
};
}

void OverheadCamera::pan(float dx, float dz, float dt) // [CHOSEN, not recovered] place in file chosen for register state
{
    if (gameLogic && !gameLogic->isServer())
        return;

    const OverheadCameraTemplate* templ = static_cast<const OverheadCameraTemplate*>(m_template);
    IObject* root = const_cast<IObject*>(getRootParent(this));
    Vec3 position(root->getAbsolutePosition());

    if (dt >= 0.0f)
    {
        position.x += dx * dt;
        position.z += dz * dt;
    }
    else
    {
        reinterpret_cast<Vec3*>(&m_panState)->set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] cast, member is probably a Vec3
    }

    int dimX = 0;
    int dimZ = 0;
    IHeightmap* heightmap = static_cast<IHeightmapCluster*>(heightmapCluster)->getPrimaryHeightmap();
    if (heightmap)
    {
        heightmap->getSize(dimX, dimZ);
        const float limX = static_cast<float>(dimX) - 80.0f; // [CHOSEN, not recovered] constant value not proven by listing
        clampValue(position.x, -limX, limX); // [CHOSEN, not recovered] helper call, name guessed
        const float limZ = static_cast<float>(dimZ) - 80.0f; // [CHOSEN, not recovered] constant value not proven by listing
        clampValue(position.z, -limZ, limZ); // [CHOSEN, not recovered] helper call, name guessed

#if DEDICATED && !defined(_MSC_VER)
        position.y = static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(position);
        position.y += static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
            Vec3(position.x, 0.0f, position.z + 2.0f)); // [CHOSEN, not recovered] constant value not proven by listing
        position.y += static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
            Vec3(position.x, 0.0f, position.z - 2.0f)); // [CHOSEN, not recovered] constant value not proven by listing
        position.y += static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
            Vec3(position.x + 2.0f, 0.0f, position.z)); // [CHOSEN, not recovered] constant value not proven by listing
        position.y += static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
            Vec3(position.x - 2.0f, 0.0f, position.z)); // [CHOSEN, not recovered] constant value not proven by listing
        position.y /= 5.0f; // [CHOSEN, not recovered] constant and division form not proven
#else
        IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster); // [CHOSEN, not recovered] non-dedicated side rewritten without listing
        float sum;
        sum  = cluster->getHeightInWorldCoords(Vec3(position.x, 0.0f, position.z + 2.0f)); // [CHOSEN, not recovered] constant value not proven by listing
        sum += cluster->getHeightInWorldCoords(Vec3(position.x, 0.0f, position.z - 2.0f)); // [CHOSEN, not recovered] constant value not proven by listing
        sum += cluster->getHeightInWorldCoords(Vec3(position.x + 2.0f, 0.0f, position.z)); // [CHOSEN, not recovered] constant value not proven by listing
        sum += cluster->getHeightInWorldCoords(Vec3(position.x - 2.0f, 0.0f, position.z)); // [CHOSEN, not recovered] constant value not proven by listing
        sum += cluster->getHeightInWorldCoords(Vec3(position.x, 0.0f, position.z));
        position.y = sum / 5.0f; // [CHOSEN, not recovered] constant value not proven by listing
#endif

        const float height = position.y; // [CHOSEN, not recovered] value kept over call, name guessed
        const float waterLevel =
            static_cast<IHeightmapCluster*>(heightmapCluster)->getWaterLevelInWorldCoords(position);
        position.y = waterLevel > height ? waterLevel : height; // [CHOSEN, not recovered] form chosen from branch order
        position.y += templ->m_height;
    }

    PanMatrix m(Vec3(1.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f), Vec3(0.0f, -1.0f, 0.0f), position); // [CHOSEN, not recovered] helper type instead of Mat4 constructor
    root->setAbsoluteTransformation(reinterpret_cast<const Mat4&>(m)); // [CHOSEN, not recovered] cast needed by helper type
}

void OverheadCamera::destroy(bool force)
{
    if (!isObjectDestroyed())
        SimpleObject::destroy(force);
}
void OverheadCamera::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                       float a, unsigned int b)
{
    if ((!gameLogic || gameLogic->isServer()) && !getParent())
        handlePlayerInputDefault(player, input, a, b);
}


float OverheadCamera::getMaxSpeed() const // [CHOSEN, not recovered] moved here, original address directly before caller
{ return static_cast<const OverheadCameraTemplate*>(m_template)->m_speed * m_speedScale; }

namespace {
inline float clampedValue(float value, float low, float high) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ {
    return low > value ? low : (value > high ? high : value); // [CHOSEN, not recovered] form chosen from branch order
}
}

void OverheadCamera::handlePlayerInputDefault(IPlayer*, const io::PlayerInput& input,
                                              float deltaTime, unsigned int)
/* RECON: unverified 33:55857 */ {
    if ((gameLogic && !gameLogic->isServer())
        || (!m_enabled && gameLogic->getGameStatus() != GameStatus_Paused))
        return;

    const float yaw = clampedValue(input.getValue(io::PIYaw), -1.0f, 1.0f); // [CHOSEN, not recovered] helper call, name guessed
    const float throttle = clampedValue(input.getValue(io::PIThrottle), -1.0f, 1.0f); // [CHOSEN, not recovered] helper call, name guessed

    const float maxSpeed = getMaxSpeed();

    if (yaw != 0.0f)
    {
        m_panState[0] += yaw * deltaTime * *g_overheadCameraAcceleration;
        clampValue(m_panState[0], -maxSpeed, maxSpeed); // [CHOSEN, not recovered] helper call, name guessed
    }
    else if (m_panState[0] > 0.0f)
    {
        const float speed = m_panState[0] - deltaTime * *g_overheadCameraAcceleration; // [CHOSEN, not recovered] local and name guessed
        m_panState[0] = speed > 0.0f ? speed : 0.0f; // [CHOSEN, not recovered] form chosen from conditional move
    }
    else if (m_panState[0] < 0.0f)
    {
        const float speed = m_panState[0] + deltaTime * *g_overheadCameraAcceleration; // [CHOSEN, not recovered] local and name guessed
        m_panState[0] = speed > 0.0f ? 0.0f : speed; // [CHOSEN, not recovered] form chosen from conditional move
    }

    m_panState[1] = 0.0f;

    if (throttle != 0.0f)
    {
        m_panState[2] += throttle * deltaTime * *g_overheadCameraAcceleration;
        clampValue(m_panState[2], -maxSpeed, maxSpeed); // [CHOSEN, not recovered] helper call, name guessed
    }
    else if (m_panState[2] > 0.0f)
    {
        const float speed = m_panState[2] - deltaTime * *g_overheadCameraAcceleration; // [CHOSEN, not recovered] local and name guessed
        m_panState[2] = speed > 0.0f ? speed : 0.0f; // [CHOSEN, not recovered] form chosen from conditional move
    }
    else if (m_panState[2] < 0.0f)
    {
        const float speed = m_panState[2] + deltaTime * *g_overheadCameraAcceleration; // [CHOSEN, not recovered] local and name guessed
        m_panState[2] = speed > 0.0f ? 0.0f : speed; // [CHOSEN, not recovered] form chosen from conditional move
    }

    if (m_panState[0] != 0.0f || m_panState[2] != 0.0f)
        pan(m_panState[0], m_panState[2], deltaTime);
}

 
void OverheadCamera::initNetworkableComp()
/* RECON: different 33:16838 */ {
    const OverheadCameraTemplate* templ = static_cast<const OverheadCameraTemplate*>(m_template);
    if (templ && templ->getNetworkableInfo().compare("") != 0)
        setNetworkableComp(this, CID_OverheadCameraNetworkable);
}

 
void OverheadCamera::addRef()  { ++m_refCount; }

 
int  OverheadCamera::getRef()  { return m_refCount; }

 
int  OverheadCamera::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
void* OverheadCamera::queryInterface(unsigned int iid) const
/* RECON: different 33:16009 */ {
    if (iid == IID_IBase || iid == world::IID_IObject)
        return const_cast<OverheadCamera*>(this);
    if (iid == world::IID_ICameraObject)
        return static_cast<ICameraObject*>(const_cast<OverheadCamera*>(this));    
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<OverheadCamera*>(this));    
    return 0;
}

 
 
 
 
bool OverheadCamera::requestNewPosition(const Vec3& pos)
/* RECON: different 33:67243 */ {
     
     
    if (game->queryInterface(IID_IGameServer))
    {
        forceSetPosition(pos);                          
    }
    else if (game)
    {
        game->sendGameEvent(-1, new CommanderCamEvent(pos));
    }
    return true;
}

bool OverheadCamera::forceSetPosition(const Vec3& pos)
/* RECON: different 33:19555 */ {
    if (gameLogic && !gameLogic->isServer())
        return false;
    IObject* root = const_cast<IObject*>(getRootParent(this));
    Vec3 position(pos);
    root->setAbsolutePosition(position);
    pan(0.0f, 0.0f, -1.0f);
    return true;
}
#if DEDICATED && !defined(_MSC_VER)
float OverheadCamera::getMaxSpeedExtended() const
/* RECON: unverified */ {
     
    return (((m_speedScale))*((static_cast<const OverheadCameraTemplate*>(m_template)->m_speed)));
}
#endif

 
const Mat4& OverheadCamera::getTransformation(float) { return getAbsoluteTransformation(); }
bool OverheadCamera::setViewMode(CameraViewMode, IObject*, bool) { return true; }
float OverheadCamera::getActiveFOV() const
{
    const OverheadCameraTemplate* t = static_cast<const OverheadCameraTemplate*>(m_template);
    return t ? t->m_activeFOV : 2.3f;
}
void OverheadCamera::setInterpolatedMode(bool) {}
CameraViewMode OverheadCamera::getViewMode() const { return static_cast<CameraViewMode>(m_viewMode); }
bool OverheadCamera::isActive() const { return m_isActive; }
void OverheadCamera::setIsActive(bool active) { m_isActive = active; }
void OverheadCamera::setCameraId(int id) { m_cameraId = id; }
int  OverheadCamera::getCameraId() { return m_cameraId; }
void OverheadCamera::resetCameraView(bool) {}
void OverheadCamera::updateCameraView(bool b) { resetCameraView(b); }    
void OverheadCamera::prevViewMode() {}
std::map<int, ICameraObject*>* OverheadCamera::getCameras()    { return &m_cameras; }
std::map<int, ICameraObject*>* OverheadCamera::getOwnCameras() { return &m_cameras; }
void OverheadCamera::nextCamera() {}
ICameraObject* OverheadCamera::getActiveCamera()
{ return static_cast<ICameraObject*>(this); }                         
void OverheadCamera::setActiveCamera(int) {}
void OverheadCamera::setTraceObjectId(unsigned int id) { m_traceObjectId = id; }
unsigned int OverheadCamera::getTraceObjectId() { return m_traceObjectId; }
void OverheadCamera::setExternCameraTrans(Mat4) {}
Mat4* OverheadCamera::getExternCameraTrans() { return 0; }
void OverheadCamera::setTeam(int team)        { m_defaultTeam = team; }    
int  OverheadCamera::getTeam()        { return m_defaultTeam; }
void OverheadCamera::setDefaultTeam(int team) { m_defaultTeam = team; }    
int  OverheadCamera::getDefaultTeam() { return m_defaultTeam; }
bool OverheadCamera::getToggleMouseLook() { return false; }
void OverheadCamera::setMenuVisibleForTeam(unsigned char) {}
unsigned char OverheadCamera::getMenuVisibleForTeam() { return 0; }
int  OverheadCamera::getPcoId() { return 0; }
void OverheadCamera::handleExplosion(float) {}
float OverheadCamera::getShakeFactor() const { return 0.0f; }
bool OverheadCamera::getIsUnderwater() const { return false; }
float OverheadCamera::getNormalizedUnderwaterTime() const { return 1.0f; }
const Vec3& OverheadCamera::getStaticSunDirection() const    { return Vec3::getIdentity(); }
const Vec3& OverheadCamera::getStaticSunColor() const        { return Vec3::getIdentity(); }
const Vec3& OverheadCamera::getStaticSunDamageColor() const  { return Vec3::getIdentity(); }
const Vec3& OverheadCamera::getStaticSunAmbientColor() const { return Vec3::getIdentity(); }
bool OverheadCamera::isOverheadCamera() const { return true; }

 
 

}  
}  
}  
/* RECON: missing 33:12913 _ZThn8_N4dice3hfe5world22OverheadCameraTemplate6addRefEv */
/* RECON: missing 33:13586 dice::hfe::world::OverheadCameraTemplate::getClassID */
/* RECON: missing 33:13604 dice::hfe::world::OverheadCameraTemplate::createObject */
/* RECON: missing 33:15341 _ZThn48_N4dice3hfe5world22OverheadCameraTemplate6addRefEv */
/* RECON: missing 33:18966 _ZThn356_N4dice3hfe5world22OverheadCameraTemplate6addRefEv */
/* RECON: missing 33:23935 _ZThn356_NK4dice3hfe5world22OverheadCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:27421 dice::hfe::world::OverheadCameraTemplate::~OverheadCameraTemplate */
/* RECON: missing 33:27714 dice::hfe::world::OverheadCameraTemplate::getRef */
/* RECON: missing 33:36751 _ZThn48_N4dice3hfe5world22OverheadCameraTemplate7releaseEv */
/* RECON: missing 33:37203 _ZThn8_N4dice3hfe5world22OverheadCameraTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:38687 dice::hfe::world::OverheadCameraTemplate::addRef */
/* RECON: missing 33:38864 _ZThn48_N4dice3hfe5world22OverheadCameraTemplate6getRefEv */
/* RECON: missing 33:41254 _ZThn356_N4dice3hfe5world22OverheadCameraTemplate6getRefEv */
/* RECON: missing 33:45859 dice::hfe::world::OverheadCameraTemplate::queryInterface */
/* RECON: missing 33:48721 _ZThn48_NK4dice3hfe5world22OverheadCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:48768 _ZThn8_N4dice3hfe5world22OverheadCameraTemplate7releaseEv */
/* RECON: missing 33:58423 dice::hfe::world::OverheadCameraTemplate::release */
/* RECON: missing 33:59137 dice::hfe::world::OverheadCameraTemplate::~OverheadCameraTemplate */
/* RECON: missing 33:59870 _ZThn8_N4dice3hfe5world22OverheadCameraTemplate6getRefEv */
/* RECON: missing 33:60529 _ZThn8_NK4dice3hfe5world22OverheadCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:64796 _ZThn356_N4dice3hfe5world22OverheadCameraTemplate7releaseEv */
/* RECON: missing 33:66046 dice::hfe::world::OverheadCameraTemplate::queryImplementation */
