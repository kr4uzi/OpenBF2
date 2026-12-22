/* RECON: partial 33:1808 */ #line 1 "Game/Objects/Game/OverheadCamera.cpp"
 

#include "OverheadCamera.h"

#include "../../../Core/Ids.h"
#include "../../IGameLogic.h"                      
#include "../../IGame.h"                           
#include "../../../Physics/HeightmapCluster.h"     
#include "../../../Physics/Heightmap.h"            
#include "../../../Scene/Object/ObjectUtil.h"      
#include "../../../IO/Input/PlayerInput.h"          
#include "../../GameEvents/CommanderCamEvent.h"    
#include "../../Utility/Vars.h"                     

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                    
                                                   

 
 
 
bool OverheadCamera::m_enabled = true;

namespace {
float* const g_overheadCameraAcceleration =
    hfe::Vars::getFloat("overheadCamera-acceleration", 250.0f);
}


 

 
 
 
OverheadCamera::OverheadCamera(const OverheadCameraTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: different 33:28204 33:65139 */ {
    m_refCount = 1;                               
     
     
    m_isActive = false;                           
    m_cameraId = 0;                               
     
    for (unsigned int i = 0; i < sizeof(m_unaccessed160); ++i) m_unaccessed160[i] = 0;
    _float184 = -1.0f;                            
    _bool188 = true;                              
    _dword18C = 0;
    _float190[0] = 0.0f; _float190[1] = 0.0f;
    _dword198 = -1;
    m_transformation = Mat4::getIdentity();       
    m_traceObjectId = static_cast<unsigned int>(-1);    
    _bool1E0 = true;
    _dword1E4 = 0; _dword1E8 = 0; _dword1EC = 0;
    _float1F0 = 1.0f;
    _bool1F4 = false;
    m_speedScale = 1.0f;                          
    m_panState[0] = m_panState[1] = m_panState[2] = 0.0f;    
    m_defaultTeam = 0;                            
    m_viewMode = 3;                               

    Object::updateFlags(0x808, 0);
}

 
 
OverheadCamera::~OverheadCamera() /* RECON: different 33:32539 33:55206 */ {}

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

 
void OverheadCamera::init()
{
    Bundle::init();
    m_cameras.insert(std::make_pair(0,
        static_cast<ICameraObject*>(queryInterface(world::IID_ICameraObject))));
    pan(0.0f, 0.0f, 0.001f);
}

 
void OverheadCamera::destroy(bool force)
{
    if (!isObjectDestroyed())
        SimpleObject::destroy(force);
}

 
void OverheadCamera::initNetworkableComp()
/* RECON: different 33:16838 */ {
    const OverheadCameraTemplate* templ = static_cast<const OverheadCameraTemplate*>(m_template);
    if (templ && templ->getNetworkableInfo().compare("") != 0)
        setNetworkableComp(this, CID_OverheadCameraNetworkable);
}

 
void OverheadCamera::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                       float a, unsigned int b)
/* RECON: different 33:64922 */ {
    if ((!gameLogic || gameLogic->isServer()) && !getParent())
        handlePlayerInputDefault(player, input, a, b);
}

 
 
void OverheadCamera::handlePlayerInputDefault(IPlayer*, const io::PlayerInput& input,
                                              float deltaTime, unsigned int)
/* RECON: different 33:55857 */ {
    if ((gameLogic && !gameLogic->isServer())
        || (!m_enabled && gameLogic->getGameStatus() != GameStatus_Paused))
        return;

    float yaw = 0.0f;
    if ((input.mappingFlags & (1ULL << io::PIYaw)) != 0)
        yaw = input.inputs[io::PIYaw];
    if (yaw < -1.0f)
        yaw = -1.0f;
    else if (yaw > 1.0f)
        yaw = 1.0f;

    float throttle = 0.0f;
    if ((input.mappingFlags & (1ULL << io::PIThrottle)) != 0)
        throttle = input.inputs[io::PIThrottle];
    if (throttle < -1.0f)
        throttle = -1.0f;
    else if (throttle > 1.0f)
        throttle = 1.0f;

    const float maxSpeed = getMaxSpeed();
    const float accelerationStep = deltaTime * *g_overheadCameraAcceleration;

    if (yaw == 0.0f)
    {
        if (m_panState[0] > 0.0f)
        {
            m_panState[0] -= accelerationStep;
            if (m_panState[0] <= 0.0f)
                m_panState[0] = 0.0f;
        }
        else if (m_panState[0] < 0.0f)
        {
            m_panState[0] += accelerationStep;
            if (m_panState[0] > 0.0f)
                m_panState[0] = 0.0f;
        }
    }
    else
    {
        m_panState[0] += yaw * accelerationStep;
        if (m_panState[0] < -maxSpeed)
            m_panState[0] = -maxSpeed;
        else if (m_panState[0] > maxSpeed)
            m_panState[0] = maxSpeed;
    }

    m_panState[1] = 0.0f;

    if (throttle == 0.0f)
    {
        if (m_panState[2] > 0.0f)
        {
            m_panState[2] -= accelerationStep;
            if (m_panState[2] <= 0.0f)
                m_panState[2] = 0.0f;
        }
        else if (m_panState[2] < 0.0f)
        {
            m_panState[2] += accelerationStep;
            if (m_panState[2] > 0.0f)
                m_panState[2] = 0.0f;
        }
    }
    else
    {
        m_panState[2] += throttle * accelerationStep;
        if (m_panState[2] < -maxSpeed)
            m_panState[2] = -maxSpeed;
        else if (m_panState[2] > maxSpeed)
            m_panState[2] = maxSpeed;
    }

    if (m_panState[0] != 0.0f || m_panState[2] != 0.0f)
        pan(m_panState[0], m_panState[2], deltaTime);
}

 
 
void OverheadCamera::pan(float dx, float dz, float dt)
/* RECON: different 33:15106 */ {
    if (gameLogic && !gameLogic->isServer())
        return;

    const OverheadCameraTemplate* templ = static_cast<const OverheadCameraTemplate*>(m_template);
    IObject* root = const_cast<IObject*>(getRootParent(this));
    const Vec3& rootPos = root->getAbsolutePosition();
    float x = rootPos.x, y = rootPos.y, z = rootPos.z;

    if (dt < 0.0f)
    {
        m_panState[0] = 0.0f;
        m_panState[1] = 0.0f;
        m_panState[2] = 0.0f;
    }
    else
    {
        x += dx * dt;
        z += dz * dt;
    }

    IHeightmapCluster* cluster = reinterpret_cast<IHeightmapCluster*>(heightmapCluster);
    IHeightmap* heightmap = cluster->getPrimaryHeightmap();          
    if (heightmap)                                                   
    {
        int dimX = 0, dimZ = 0;
        heightmap->getSize(dimX, dimZ);
        const float limX = static_cast<float>(dimX) - 80.0f;
        if (-limX > x)      x = -limX;
        else if (x > limX)  x = limX;
        const float limZ = static_cast<float>(dimZ) - 80.0f;
        if (-limZ > z)      z = -limZ;
        else if (z > limZ)  z = limZ;

        Vec3 probe;
#if DEDICATED && !defined(_MSC_VER)
         
         
        probe.x = x; probe.y = 0.0f; probe.z = z;
        float sum = ((float)(cluster->getHeightInWorldCoords(probe)));  
        probe.z = z + 2.0f;
        sum = ((float)(((cluster->getHeightInWorldCoords(probe))+((sum)))));  
        probe.z = z - 2.0f;
        sum = ((float)(((cluster->getHeightInWorldCoords(probe))+((sum)))));  
        probe.x = x + 2.0f; probe.z = z;
        sum = ((float)(((cluster->getHeightInWorldCoords(probe))+((sum)))));  
        probe.x = x - 2.0f;
        y = ((float)(((((cluster->getHeightInWorldCoords(probe))+((sum))))/((5.0f)))));  
#else
        float sum;
        probe.x = x; probe.y = 0.0f; probe.z = z + 2.0f;
        sum  = cluster->getHeightInWorldCoords(probe);
        probe.z = z - 2.0f;
        sum += cluster->getHeightInWorldCoords(probe);
        probe.x = x + 2.0f; probe.z = z;
        sum += cluster->getHeightInWorldCoords(probe);
        probe.x = x - 2.0f;
        sum += cluster->getHeightInWorldCoords(probe);
        probe.x = x;
        sum += cluster->getHeightInWorldCoords(probe);
        y = sum / 5.0f;
#endif

        probe.x = x; probe.y = 0.0f; probe.z = z;
        const float waterLevel = cluster->getWaterLevelInWorldCoords(probe);
        if (waterLevel > y)
            y = waterLevel;                                          
        y += templ->m_height;                                        
    }

    Mat4 m = Mat4::getIdentity();
    float* f = reinterpret_cast<float*>(&m);
     
     
    f[5] = 0.0f; f[6] = 1.0f;
    f[8] = 0.0f; f[9] = -1.0f; f[10] = 0.0f;                         
    f[12] = x; f[13] = y; f[14] = z; f[15] = 1.0f;
    root->setAbsoluteTransformation(m);
}

 
bool OverheadCamera::forceSetPosition(const Vec3& pos)
/* RECON: different 33:19555 */ {
    if (gameLogic && !gameLogic->isServer())
        return false;
    IObject* root = const_cast<IObject*>(getRootParent(this));
    root->setAbsolutePosition(pos);
    pan(0.0f, 0.0f, -1.0f);
    return true;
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

float OverheadCamera::getMaxSpeed() const
/* RECON: different 33:63589 */ { return m_speedScale * static_cast<const OverheadCameraTemplate*>(m_template)->m_speed; }
#if DEDICATED && !defined(_MSC_VER)
float OverheadCamera::getMaxSpeedExtended() const
/* RECON: unverified */ {
     
    return (((m_speedScale))*((static_cast<const OverheadCameraTemplate*>(m_template)->m_speed)));
}
#endif

 
const Mat4& OverheadCamera::getTransformation(float) { return getAbsoluteTransformation(); }
void OverheadCamera::setInterpolatedMode(bool) {}
bool OverheadCamera::setViewMode(CameraViewMode, IObject*, bool) { return true; }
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
void OverheadCamera::setDefaultTeam(int team) { m_defaultTeam = team; }    
int  OverheadCamera::getTeam()        { return m_defaultTeam; }
int  OverheadCamera::getDefaultTeam() { return m_defaultTeam; }
bool OverheadCamera::getToggleMouseLook() { return false; }
void OverheadCamera::setMenuVisibleForTeam(unsigned char) {}
unsigned char OverheadCamera::getMenuVisibleForTeam() { return 0; }
int  OverheadCamera::getPcoId() { return 0; }
void OverheadCamera::handleExplosion(float) {}
float OverheadCamera::getShakeFactor() const { return 0.0f; }
bool OverheadCamera::getIsUnderwater() const { return false; }
float OverheadCamera::getNormalizedUnderwaterTime() const /* RECON: different 33:31894 */ { return 0.0f; }
float OverheadCamera::getActiveFOV() const
{
    const OverheadCameraTemplate* t = static_cast<const OverheadCameraTemplate*>(m_template);
    return t ? t->m_activeFOV : 2.3f;
}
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
