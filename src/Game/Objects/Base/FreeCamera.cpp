/* RECON: partial 33:1796 */ #line 1 "Game/Objects/Base/FreeCamera.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 

#include "FreeCamera.h"
#include "DeathCameraArithmetic.h"

#include <cstdlib>
#include "../../../Core/Debug.h"         
#include "../../../Core/Ids.h"
#include "../../IGame.h"                         
#include "../../GameServer/ServerInfo.h"         
#include "../../IGameLogic.h"                    
#include "../../../Math/Mat4.h"                  
#include "../../../Math/Quat.h"                  
#include "../../../Physics/HeightmapCluster.h"   
#include "../../../Physics/IPhysicsNode.h"       
#include "../../../Core/SettingsRepostitory.h"   
#include "../../Utility/Vars.h"                  
#include <cmath>                                 
#include "../../../IO/Input/PlayerInput.h"       
#include "../../../Scene/Object/ObjectUtil.h"   
#include "../../../Scene/Object/PlayerManager.h"    
#include "../../IGame.h"                        
#include "../../IGameLogic.h"                   
#include "../../GameLogic/Player.h"             
#include "../IObject.h"
#include "../ObjectLayoutAccess.h"      
#include "../../../Platform/X87Compat.h"
#if !DEDICATED
#include "../../Main/Game.h"
#include "../../../Platform/X87Compat.h"
#if defined(_MSC_VER) && !defined(_M_IX86) \
    && !defined(BF2_TEST_SOFT_EXTENDED) && !defined(BF2X87_CLIENT_EXACT_EXTENDED)
 
#ifndef BF2X87_CLIENT_FLOAT
#error "MSVC x64 clients must select binary32 arithmetic"
#else


#endif
#endif
#endif

namespace dice {
namespace hfe {
namespace world {

 
 
FreeCamera::FreeCamera(const FreeCameraTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_refCount(1)                       
    , m_weapons()                         
    , m_primWeaponIcons()                 
    , m_secWeaponIcons()                  
    , m_vehicleIcon()                     
    , m_occupingPlayer()                  
    , m_isActive(false)                   
    , m_ownCameras()                      
    , m_playerControlObjs()               
    , m_pcoPosIds()                       
    , m_viewMode(1)                       
    , _float194(-1.0f)                    
    , m_viewModeToggleArmed(true)                      
    , m_followedPlayerId(-1)              
    , m_traceObjectId(0xFFFFFFFFu)        
    , _bool1F0(true)                      
    , m_cameraSpeedThreshold(1.0f)                     
    , _bool204(false)                     
    , m_cameraSpeed(1.0f)                     
    , m_soundFilter()                     
    , _dword250(0)
    , _dword254(0)
    , _float258(0.0f)                     
    , _dword25C(0)
    , _float26C(1.0f)                     
    , _float27C(2.0f)                     
    , m_traceObject()                     
    , m_clampToGround(true)                      
/* RECON: different 33:28339 33:62280 */ {
     
     

    for (int i = 0; i < 3; ++i)
    {
        m_nameTagOffset[i] = 0.0f;        
        _vec1F4[i]         = 0.0f;        
        _vec260[i]         = 0.0f;        
        _vec270[i]         = 0.0f;        
        _vec280[i]         = 0.0f;        
    }

     
     
    for (int i = 0; i < 16; ++i)
    {
        _mat1AC[i]          = 0.0f;
        m_transformation[i] = 0.0f;
    }
    _mat1AC[0] = _mat1AC[5] = _mat1AC[10] = _mat1AC[15] = 1.0f;
    m_transformation[0] = m_transformation[5] = 1.0f;
    m_transformation[10] = m_transformation[15] = 1.0f;

     
    updateFlags(8u, 0x800u);

     
    _dword250 = 0;
    _dword254 = 0;
    _float258 = 1.0f;
    _vec260[0] = 0.0f;
    _vec260[1] = 0.0f;
    _vec260[2] = 0.0f;
    setTraceObject(0);                               
}

 
 
 
void FreeCamera::init()
{
    Bundle::init();

    object_detail::LayoutAccess::createdOnLoad(this) = true;    

    m_ownCameras.insert(std::make_pair(0,
        static_cast<ICameraObject*>(queryInterface(IID_ICameraObject))));

    m_playerControlObjs.insert(std::make_pair(0,
        static_cast<IPlayerControlObject*>(queryInterface(IID_IPlayerControlObject))));
}

 
void FreeCamera::destroy(bool force)
{
    if (isObjectDestroyed())
        return;

    gameLogic->removePco(this);
    SimpleObject::destroy(force);
}

bool FreeCamera::enter(IPlayer* player, int& seat)
{
    if (m_occupingPlayer.get())
        return false;
    if (!enter(player))
        return false;
    seat = getInputId();
    return true;
}

bool FreeCamera::exit(IPlayer*  )
{
    if (!m_occupingPlayer.get())
        return false;
    exit();
    return true;
}

 
bool FreeCamera::enter(IPlayer* player)
{
    if (player)
    {
        updateFlags(0x800u, 0u);
        m_occupingPlayer = player->getWeakPtr();
        player->setVehicle(this, getPcoId());
        updateFlags(0x800u, 0u);
        return true;
    }
    return false;
}

 
 
void FreeCamera::exit()
{
    if (!m_occupingPlayer.get())
        return;

    m_occupingPlayer.get()->setVehicle(0, -1);
    m_viewMode = 0;
    updateFlags(0u, 0x800u);
}

 
void FreeCamera::exitPlayer()
/* RECON: different 33:49340 */ {
    setTraceObject(0);                               

    exit();                                                  
}

 
 
void FreeCamera::handleUpdate(float deltaTime, unsigned int  )
{
    if (!game->queryInterface(IID_IGameServer))
        return;
    if (m_viewMode != 6)
        return;

    if (_float194 != -1.0f)
        _float194 = _float194 + deltaTime;

    IPlayer* player = (m_followedPlayerId != -1)
        ? playerManager->getPlayerFromId(m_followedPlayerId) : 0;
    if (!player)
        return;

    if (!player->getVehicle())                        
        return;

    IObject* vehicle = player->getVehicle();
    setAbsolutePosition(vehicle->getAbsolutePosition());
}

 
 
void FreeCamera::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                   float deltaTime, unsigned int flags)
/* RECON: different 33:21239 */ {
    if (object_detail::LayoutAccess::parent(this))                      
        return;

     
     

    IBase* gameServer = static_cast<IBase*>(game->queryInterface(IID_IGameServer));

    bool toggleRequested = false;
    if (gameServer && serverInfo->m_block.allowFreeCam && m_viewModeToggleArmed)    
    {
        if ((input.mappingFlags & (1ULL << io::PIAction)) &&
            input.inputs[io::PIAction] > 0.5f)
            toggleRequested = true;
    }

    if (toggleRequested)
    {
        int mode = m_viewMode;                                           

        if (mode == 1)
        {
             
            world::IObject* followed = m_traceObject.get();             
            if (!followed)
            {
                followNextPlayer(false);
                if (m_followedPlayerId == -1)                            
                    return;
                mode = m_viewMode;                                       
            }
        }

        if (mode == 6)
        {
             
            setAbsoluteTransformation(*reinterpret_cast<const Mat4*>(m_transformation));   
            mode = m_viewMode;                                           
        }

        m_viewModeToggleArmed = false;
        setViewMode(static_cast<CameraViewMode>(5 * (mode != 6) + 1), 0, false);    
        return;
    }

    const bool inTrace = (m_viewMode == 6);
    m_viewModeToggleArmed = true;

    if (!inTrace)
    {
        handlePlayerInputDefault(player, input, deltaTime, flags);
        return;
    }
    if (gameServer)                                                      
        handlePlayerInputCVMTrace(player, input, deltaTime, flags);
}

 
 
void FreeCamera::initNetworkableComp()
/* RECON: different 33:52935 */ {
    const IObjectTemplate* t = getTemplate();
    if (!t)
        return;
    if (t->getNetworkableInfo() != "")
        setNetworkableComp(this, CID_FreeCameraNetworkable);
}

void FreeCamera::resetTraceCamera()
{
    m_followedPlayerId = -1;
    m_traceObjectId = 0xFFFFFFFFu;
    _bool1F0 = true;
    Vec3& offset = *reinterpret_cast<Vec3*>(_vec260);
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    _dword25C = 0;
    _float194 = 0.0f;
}

namespace {

inline IPlayerControlObject* findPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

}

void FreeCamera::resetCameraView(bool update)
{
    if (!update)
        return;

    IPlayerControlObject* pco = findPlayerControlObject(this);

    if (pco)
    {
        IPlayer* player = pco->getOccupingPlayer();
        if (player)
        {
            player->setFov(0.0f, 0.0f);
            return;
        }


        Debug(DEBUGTYPE_6, "Game/Objects/Base/FreeCamera.cpp", 760, "")
            << "tl: Wanted to update fov for camera " << this
            << " but no occupying player found";
    }
    else
    {

        Debug(DEBUGTYPE_6, "Game/Objects/Base/FreeCamera.cpp", 765, "")
            << "tl: Wanted to update fov for camera " << this
            << " but no pco found.";
    }
}

 
 
 
 
bool FreeCamera::setViewMode(CameraViewMode mode, IObject* object, bool  )
/* RECON: different 33:40212 */ {
    if (static_cast<int>(mode) != 6)
    {
        m_viewMode = 1;
        resetCameraView(true);
        return true;
    }

    m_viewMode = 6;
    resetTraceCamera();

    IObject* traceObject = object ? object : m_traceObject.get();
    if (traceObject)
    {
        *reinterpret_cast<Mat4*>(_mat1AC) = traceObject->getAbsoluteTransformation();

        m_traceObject = traceObject->getWeakPtr();
        setTraceObject(traceObject);                 

        setAbsoluteTransformation(traceObject->getAbsoluteTransformation());

        const float radius = getRootParent(traceObject)->getVisualBoundingRadius() * 3.0f;
        _float27C = radius > 3.0f ? radius : 3.0f;

        const Vec3& position = getAbsolutePosition();
        _vec270[0] = position.x;
        _vec270[1] = position.y;
        _vec270[2] = position.z;

        const Mat4& transform = getAbsoluteTransformation();
        _dword250 = transform.m[8];
        _dword254 = transform.m[9];
        _float258 = transform.m[10];

        *reinterpret_cast<Mat4*>(m_transformation) = getTransformationDeath(0.0f);
    }
    else
    {
        followNextPlayer(false);
        if (m_followedPlayerId == -1)
            m_viewMode = 1;
    }

    resetCameraView(true);
    return true;
}

 
 
float FreeCamera::getActiveFOV() const
{
    const FreeCameraTemplate* t = static_cast<const FreeCameraTemplate*>(m_template);
    return (m_viewMode == 1) ? t->m_activeFoV : t->m_defaultFoV;
}

 
 

FreeCamera::~FreeCamera()
/* RECON: unverified */ {
}
void FreeCamera::addRef()
{
    ++m_refCount;
}
int FreeCamera::getRef()
{
    return m_refCount;
}
int FreeCamera::release()
{
    int left = m_refCount; --left; m_refCount = left;
    if (left == 0 && this != 0)
        delete this;                                  
    return left;
}
void* FreeCamera::queryInterface(unsigned int iid) const
/* RECON: different 33:55779 */ {
    FreeCamera* self = const_cast<FreeCamera*>(this);

    if (iid == IID_IBase || iid == IID_IObject)
        return static_cast<IObject*>(self);
    if (iid == IID_ICameraObject)
        return static_cast<ICameraObject*>(self);
    if (iid == IID_IEntryPointObject)
        return static_cast<IEntryPointObject*>(self);
    if (iid == IID_IPlayerControlObject)
        return static_cast<IPlayerControlObject*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}
void FreeCamera::setInterpolatedMode(bool) {}                          
CameraViewMode FreeCamera::getViewMode() const
{
    return static_cast<CameraViewMode>(m_viewMode);    
}
bool FreeCamera::isActive() const                     { return m_isActive; }             
void FreeCamera::setIsActive(bool active)             { m_isActive = active; }
void FreeCamera::setCameraId(int) {}                                   
int  FreeCamera::getCameraId() { return 0; }
IPlayer* FreeCamera::getPlayer() const
{
    return m_occupingPlayer.get();
}
void FreeCamera::onEnter(IObject*) {}                                  
void FreeCamera::onExit() {}                                           
void FreeCamera::updateCameraView(bool flag)
{
    this->resetCameraView(flag);
}
void FreeCamera::prevViewMode() {}                                     
IPlayer* FreeCamera::getOccupingPlayer() const
{
    return m_occupingPlayer.get();
}
bool FreeCamera::isOccupied() const { return true; }
int  FreeCamera::getPcoId() const { return 0; }                        
void FreeCamera::setPcoId(int) {}                                      
std::map<int, ICameraObject*>* FreeCamera::getCameras()    { return &m_ownCameras; }     
std::map<int, ICameraObject*>* FreeCamera::getOwnCameras() { return &m_ownCameras; }     
void FreeCamera::nextCamera() {}                                       
ICameraObject* FreeCamera::getActiveCamera()
{
    return static_cast<ICameraObject*>(this);          
}
void FreeCamera::setActiveCamera(int) {}                               
std::map<int, IPlayerControlObject*>* FreeCamera::getPcos() { return &m_playerControlObjs; }
const std::vector<int>* FreeCamera::getPcoPosId()     { return &m_pcoPosIds; }           
void FreeCamera::addWeapon(IObject*) {}                                
void* FreeCamera::getWeapons()                        { return &m_weapons; }             
void* FreeCamera::getWeapons(int)                     { return &m_weapons; }             
IObject* FreeCamera::getActiveWeapon(int) const { return 0; }
void FreeCamera::setActiveWeapon(IObject*, int) {}                     
std::list<std::string>* FreeCamera::getPrimWeaponIcons() { return &m_primWeaponIcons; }  
std::list<std::string>* FreeCamera::getSecWeaponIcons()  { return &m_secWeaponIcons; }   
void FreeCamera::toggleOnWeaponLock(IObject*) {}                       
std::string FreeCamera::getVehicleIcon()              { return m_vehicleIcon; }
void FreeCamera::addPlayerInputObject(IObject*) {}                     
void FreeCamera::removePlayerInputObject(IObject*) {}                  
int  FreeCamera::getSubPos() { return 0; }
int  FreeCamera::getSonarPos() { return 0; }
int  FreeCamera::getArtPos() { return 0; }
void FreeCamera::setTraceObjectId(unsigned int id)    { m_traceObjectId = id; }          
float FreeCamera::getSprintFactor() /* RECON: unverified */ { return 0.0f; }
unsigned int FreeCamera::getTraceObjectId()           { return m_traceObjectId; }
void FreeCamera::setExternCameraTrans(Mat4) {}                         
Mat4* FreeCamera::getExternCameraTrans() { return 0; }

 
 
void FreeCamera::setTeam(int) {}                                       

 
int  FreeCamera::getTeam() { return 0; }

 
 
void FreeCamera::setDefaultTeam(int) {}                                

 
bool FreeCamera::getToggleMouseLook() { return false; }

 
void FreeCamera::setTimeToLiveUnused(float) {}                         
void FreeCamera::setObjectSpawnerId(int) {}                            
int FreeCamera::getObjectSpawnerId() const { return -1; }
void FreeCamera::setObjectSpawnerHolding(bool) {}                      

 

bool FreeCamera::getObjectSpawnerHolding() const { return false; }

const Vec3& FreeCamera::getNameTagOffset()
{
    return *reinterpret_cast<const Vec3*>(m_nameTagOffset);
}
const Vec3& FreeCamera::getRidingWithOffset()
{
    return *reinterpret_cast<const Vec3*>(m_nameTagOffset);
}
float FreeCamera::getRidingWithDistMod()
{
    return m_nameTagOffset[0];
}
void FreeCamera::setMenuVisibleForTeam(unsigned char) {}               

unsigned char FreeCamera::getMenuVisibleForTeam() { return 0; }
int  FreeCamera::getPcoId() { return 0; }                              
IPlayerControlObject* FreeCamera::getLinkedPlayerControlObject()
{
    return static_cast<IPlayerControlObject*>(this);   
}
void FreeCamera::addVehicleMod(VehicleMod) {}                          
void FreeCamera::removeVehicleMod(VehicleMod) {}                       
int  FreeCamera::getVehicleMod(VehicleMod) { return 0; }
const std::string& FreeCamera::getSoundFilter() const { return m_soundFilter; }          
void FreeCamera::handleExplosion(float) {}                             
float FreeCamera::getShakeFactor() const { return 0.0f; }

 
 
bool FreeCamera::getIsSprinting() const { return false; }

 
 
bool FreeCamera::getIsSprintingPossible() const { return false; }

float FreeCamera::getSprintStamina() const { return 0.0f; }

 
void FreeCamera::setSprintStamina(float) {}                            

void FreeCamera::setSprintStaminaDissipationFactor(float) {}           

bool FreeCamera::getIsUnderwater() const { return false; }

 
float FreeCamera::getNormalizedUnderwaterTime() const { return 1.0f; }

float FreeCamera::getListenerObstruction() const { return 0.0f; }

 
 
void FreeCamera::setListenerObstruction(float) {}                      

 
 
const Vec3& FreeCamera::getStaticSunDirection() const    { return Vec3::getIdentity(); }

 
 
 
void FreeCamera::setTraceObject(IObject* object)
/* RECON: unverified */ {
    m_traceObject = object ? object->getWeakPtr() : WeakPtr<IObject>();
}

 
const Vec3& FreeCamera::getStaticSunColor() const        { return Vec3::getIdentity(); }

 
 
const Vec3& FreeCamera::getStaticSunDamageColor() const  { return Vec3::getIdentity(); }

 
 
const Vec3& FreeCamera::getStaticSunAmbientColor() const { return Vec3::getIdentity(); }


 
 
bool FreeCamera::allowCameraModeCycle() { return false; }


 
 
extern IBase* heightmapCluster;

namespace {

 
}

}
}
}

namespace {

float* const g_cameraSlowSpeed   = dice::hfe::Vars::getFloat("cam-slow",   0.1f);
float* const g_cameraNormalSpeed = dice::hfe::Vars::getFloat("cam-normal", 1.0f);
float* const g_cameraFastSpeed   = dice::hfe::Vars::getFloat("cam-fast",  10.0f);
float* const g_freecamStiffness  = dice::hfe::Vars::getFloat("cam-stiffness", 1.5f);
float* const g_interpolateAttachObject =
    dice::hfe::Vars::getFloat("cam-interpolate-attachobject", 1.2f);
float* const g_deathCamTerrainOffset =
    dice::hfe::Vars::getFloat("deathcam-terrainoffset", 0.8f);

}

namespace dice {
namespace hfe {
namespace world {

namespace {

inline bool inputPressed(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    return (input.mappingFlags & (1ULL << index)) != 0 && input.inputs[index] > 0.5f;
}

 
 
inline float inputAxis(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    return (input.mappingFlags & (1ULL << index)) ? input.inputs[index] : 0.0f;
}

 
inline const Mat4& liveTransform(IObject* object)
/* RECON: unverified */ {
    return object->getParent() ? object->getRelativeTransformation()      
                               : object->getAbsoluteTransformation();     
}

inline void storeTransform(IObject* object, const Mat4& m)
/* RECON: unverified */ {
    if (object->getParent())
        object->setRelativeTransformation(m);                             
    else
        object->setAbsoluteTransformation(m);                             
}

 
struct MatrixRow
{
    float x, y, z, w;

    void set(float newX, float newY, float newZ, float newW)
    /* RECON: unverified */ {
        x = newX;
        y = newY;
        z = newZ;
        w = newW;
    }
};

inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

inline void copyRows(Mat4& out, const Mat4& in) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    setRow(&out.m[0], in.m[0], in.m[1], in.m[2], in.m[3]);
    setRow(&out.m[4], in.m[4], in.m[5], in.m[6], in.m[7]);
    setRow(&out.m[8], in.m[8], in.m[9], in.m[10], in.m[11]);
    setRow(&out.m[12], in.m[12], in.m[13], in.m[14], in.m[15]);
}

void normaliseIfNeeded(float& x, float& y, float& z)
/* RECON: unverified */ {
    const float len2 = x * x + y * y + z * z;
    if (fabsf(len2 - 1.0f) < 1.192092896e-07f)
        return;                                    
    if (fabsf(len2) < 1.192092896e-07f)
    {
        x = 0.0f; y = 0.0f; z = 0.0f;
        return;
    }
    const float inv = 1.0f / sqrtf(len2);
    x *= inv; y *= inv; z *= inv;
}

}  

 
 
void FreeCamera::handlePlayerInputCVMTrace(IPlayer*  , const io::PlayerInput& input,
                                           float  , unsigned int  )
/* RECON: different 33:11661 */ {
    bool pressed = false;
    if ((input.mappingFlags >> io::PIToggleCameraMode) & 1ULL)
        pressed = input.inputs[io::PIToggleCameraMode] > 0.5f;

    if (pressed)
    {
        if (m_viewModeToggleArmed)                               
        {
            followNextPlayer(false);

            if (m_followedPlayerId != -1)                        
                _float194 = 10.0f;                               

            m_viewModeToggleArmed = false;
        }
    }
    else
    {
        m_viewModeToggleArmed = true;
    }
}


 
 
 
void FreeCamera::handlePlayerInputDefault(IPlayer*  , const io::PlayerInput& input,
                                          float deltaTime, unsigned int  )
/* RECON: different 33:31504 */ {
    IBase* gameServer = static_cast<IBase*>(game->queryInterface(IID_IGameServer));

    if ((!serverInfo->m_block.allowFreeCam && !game->isPlayingDemo()) ||
        (gameLogic->getGameStatus() != 1 &&
         (!gameServer || gameLogic->getGameStatus() != 4)))
        return;

    const float lookY   = inputAxis(input, io::PIMouseLookY);
    const float lookX   = inputAxis(input, io::PIMouseLookX);
    const float strafe  = inputAxis(input, io::PIYaw);
    const float forward = inputAxis(input, io::PIThrottle);

    IObject* root = getRootParent(this);

     
    if (inputPressed(input, io::PISprint))
        m_cameraSpeed = *g_cameraSlowSpeed;
    else if (inputPressed(input, io::PIAltSprint))
        m_cameraSpeed = *g_cameraFastSpeed;
    else if (m_cameraSpeed > m_cameraSpeedThreshold && forward > 0.0f)
        m_cameraSpeed = *g_cameraFastSpeed;
    else
        m_cameraSpeed = *g_cameraNormalSpeed;

    const float step = m_cameraSpeed * 20.0f * deltaTime;

     
    {
        Vec3 pos = root->getAbsolutePosition();                       
        const Mat4& t = liveTransform(root);
        const float d = strafe * step;
        pos.x += t.m[0] * d;  pos.y += t.m[1] * d;  pos.z += t.m[2] * d;
        root->setAbsolutePosition(pos);                               
    }

     
    {
        Vec3 pos = root->getAbsolutePosition();
        const Mat4& t = liveTransform(root);
        const float d = forward * step;
        pos.x += t.m[8] * d;  pos.y += t.m[9] * d;  pos.z += t.m[10] * d;
        root->setAbsolutePosition(pos);
    }

     
    {
        const float degrees = lookX * deltaTime * 100.0f;
        Mat4 t = liveTransform(root);
        if (fabsf(degrees) > 1.192092896e-07f)
        {
            Mat4 rot;
            for (int i = 0; i < 16; ++i) rot.m[i] = 0.0f;
            rot.m[0] = 1.0f; rot.m[5] = 1.0f; rot.m[10] = 1.0f; rot.m[15] = 1.0f;
            setRotateAboutLine(rot, degrees, *reinterpret_cast<const Vec3*>(&t.m[4]));    
            const Mat4 was = t;
            t.rotMult(was, rot);
        }
        storeTransform(root, t);
    }
    {
        const float degrees = lookY * deltaTime * 100.0f;
        Mat4 t = liveTransform(root);
        if (fabsf(degrees) > 1.192092896e-07f)
        {
            Mat4 rot;
            for (int i = 0; i < 16; ++i) rot.m[i] = 0.0f;
            rot.m[0] = 1.0f; rot.m[5] = 1.0f; rot.m[10] = 1.0f; rot.m[15] = 1.0f;
            setRotateAboutLine(rot, degrees, *reinterpret_cast<const Vec3*>(&t.m[0]));    
            const Mat4 was = t;
            t.rotMult(was, rot);
        }
        storeTransform(root, t);
    }

     
    {
        Vec3 pos = root->getAbsolutePosition();
        if (inputPressed(input, io::PILie))
            pos.y += step;
        else if (inputPressed(input, io::PICrouch))
            pos.y -= step;
        root->setAbsolutePosition(pos);
    }

     
    {
        Mat4 t = liveTransform(root);
        float rx = t.m[0], ry = 0.0f, rz = t.m[2];       
        normaliseIfNeeded(rx, ry, rz);
        t.m[0] = rx;  t.m[1] = ry;  t.m[2] = rz;
        storeTransform(root, t);
    }
    {
        Mat4 t = liveTransform(root);
         
        float ux = t.m[2] * t.m[9]  - t.m[1] * t.m[10];
        float uy = t.m[0] * t.m[10] - t.m[2] * t.m[8];
        float uz = t.m[1] * t.m[8]  - t.m[0] * t.m[9];
        normaliseIfNeeded(ux, uy, uz);
        t.m[4] = ux;  t.m[5] = uy;  t.m[6] = uz;
        storeTransform(root, t);
    }
    {
        Mat4 t = liveTransform(root);
         
        float fx = t.m[6] * t.m[1] - t.m[5] * t.m[2];
        float fy = t.m[4] * t.m[2] - t.m[6] * t.m[0];
        float fz = t.m[5] * t.m[0] - t.m[4] * t.m[1];
        normaliseIfNeeded(fx, fy, fz);
        t.m[8] = fx;  t.m[9] = fy;  t.m[10] = fz;
        storeTransform(root, t);
    }

     
    const bool developer = settings->boolGet(std::string("GSDeveloper"), false);
    if (!developer && m_clampToGround && heightmapCluster)
    {
        Vec3 pos = root->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
         
        const float ground = ((reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                ->getHeightInWorldCoords(pos.x, pos.z))+((0.2f)));
        if (((ground)>((pos.y))))
#else
        const float ground = static_cast<float>(
            reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                ->getHeightInWorldCoords(pos.x, pos.z) + 0.2f);       
        if (ground > pos.y)
#endif
        {
#if DEDICATED && !defined(_MSC_VER)
            pos.y = ((float)(ground));  
#else
            pos.y = ground;
#endif
            root->setAbsolutePosition(pos);
        }
    }
}

 
 
 
const Mat4& FreeCamera::getTransformation(float deltaTime)
{
#if !DEDICATED
     
     
    if (!isDedicated() && ((deltaTime)<=(0.0f)))
        return *reinterpret_cast<const Mat4*>(m_transformation);
#endif
    Mat4* result;
    if (m_viewMode == 6)
    {
        if (m_followedPlayerId != -1)
        {
            result = reinterpret_cast<Mat4*>(m_transformation);
            copyRows(*result, getTransformationFollowPlayer(deltaTime));
        }
        else
        {
            result = reinterpret_cast<Mat4*>(m_transformation);
            copyRows(*result, getTransformationDeath(deltaTime));
        }
    }
    else
    {
        result = reinterpret_cast<Mat4*>(m_transformation);
        copyRows(*result, getAbsoluteTransformation());
    }
    return *result;
}

 
 
 
 
IObject* FreeCamera::getTraceObject()
{
    IPlayerControlObject* pco = findPlayerControlObject(this);

    IPlayer* occupant = 0;
    if (pco)
        occupant = pco->getOccupingPlayer();

    const int tracePlayerId = occupant->getTracePlayerId();              
    IPlayer* tracePlayer = playerManager->getPlayerFromId(tracePlayerId);
    if (tracePlayer && tracePlayer->getIsAlive())
        return tracePlayer->getVehicle();
    return 0;
}

 
 
 
 
 
 
const Mat4& FreeCamera::getTransformationDeath(float deltaTime)
/* RECON: different 33:16750 */ {
    const bool first =
        _vec260[0] * _vec260[0] + _vec260[1] * _vec260[1] + _vec260[2] * _vec260[2]
        <= 0.0f;

     
    if (m_traceObject.get() && !(m_traceObject.get()->getFlags() & 1u))
    {
        const Vec3& position = m_traceObject.get()->getAbsolutePosition();
        _vec270[0] = position.x;
        _vec270[1] = position.y;
        _vec270[2] = position.z;
    }

    Quat wanted;
    wanted.x = -_dword250;
    wanted.y = -_dword254 + 0.3f;
    wanted.z = -_float258;
    wanted.w = 1.0f;
    normaliseIfNeeded(wanted.x, wanted.y, wanted.z);

    IObject* traceObject = getTraceObject();
    if (traceObject && _dword25C > _float27C * 0.8f)
    {
        const Vec3& position = traceObject->getAbsolutePosition();
        _dword250 = position.x - _vec270[0];
        _dword254 = position.y - _vec270[1];
        _dword254 = 0.0f;
        _float258 = position.z - _vec270[2];
        normaliseIfNeeded(_dword250, _dword254, _float258);
    }

    float turn = deltaTime * *g_freecamStiffness;
    if (turn > 1.0f)
        turn = 1.0f;
    if (turn < 0.0f)
        turn = 0.0f;

    if (first)
    {
        _vec260[0] = -_dword250 * 0.1f;
        _vec260[1] = -_dword254 * 0.1f;
        _vec260[2] = -_float258 * 0.1f;
         
        _dword25C = 0.5f;
        _vec280[0] = _vec270[0];
        _vec280[1] = _vec270[1];
        _vec280[2] = _vec270[2];
    }
    else
    {
        Quat current;
        current.x = _vec260[0];
        current.y = _vec260[1];
        current.z = _vec260[2];
        current.w = _float26C;

        Quat blended;
        blended.slerp(current, wanted, turn);
        normaliseIfNeeded(blended.x, blended.y, blended.z);
        _vec260[0] = blended.x;
        _vec260[1] = blended.y;
        _vec260[2] = blended.z;
        _float26C = blended.w;
    }

    float attach = deltaTime * *g_interpolateAttachObject;
    if (attach > 1.0f)
        attach = 1.0f;                                                     
    _vec280[0] += (_vec270[0] - _vec280[0]) * attach;
    _vec280[1] += (_vec270[1] - _vec280[1]) * attach;
    _vec280[2] += (_vec270[2] - _vec280[2]) * attach;

    _dword25C = _float27C * turn + _dword25C * (1.0f - turn);

    Vec3 eye;
    eye.x = _vec280[0] + _vec260[0] * _dword25C;
    eye.y = _vec280[1] + _vec260[1] * _dword25C;
    eye.z = _vec280[2] + _vec260[2] * _dword25C;

    const float ground = static_cast<float>(
        reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
            ->getHeightInWorldCoords(eye.x, eye.z) + *g_deathCamTerrainOffset);
    if (ground > eye.y)
        eye.y = ground;

    Vec3 target;
    target.x = _vec270[0];
    target.y = _vec270[1];
    target.z = _vec270[2];
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;

    Mat4& output = *reinterpret_cast<Mat4*>(m_transformation);
    calcLookAtMatrix(output, eye, target, up);
    return output;
}

 
 
 
 
 
namespace {

struct CameraRows // [CHOSEN, not recovered] name invented; zeroed rows are proven
{
    Vec4 rows[4];

    explicit CameraRows(const Mat4& in) // [CHOSEN, not recovered] form of the row copy
    /* RECON: unverified */ {
        setRow(&rows[0].x, in.m[0], in.m[1], in.m[2], in.m[3]); // [CHOSEN, not recovered] call of an invented helper
        setRow(&rows[1].x, in.m[4], in.m[5], in.m[6], in.m[7]); // [CHOSEN, not recovered] call of an invented helper
        setRow(&rows[2].x, in.m[8], in.m[9], in.m[10], in.m[11]); // [CHOSEN, not recovered] call of an invented helper
        setRow(&rows[3].x, in.m[12], in.m[13], in.m[14], in.m[15]); // [CHOSEN, not recovered] call of an invented helper
    }

    Vec3& right() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(&rows[0]); } // [CHOSEN, not recovered] invented row accessor
    Vec3& up() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(&rows[1]); } // [CHOSEN, not recovered] invented row accessor
    Vec3& forward() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(&rows[2]); } // [CHOSEN, not recovered] invented row accessor
    Vec3& position() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(&rows[3]); } // [CHOSEN, not recovered] invented row accessor
};

inline Vec3 operator-(const Vec3& v) // [CHOSEN, not recovered] helper form; vector temporaries are proven
/* RECON: unverified */ {
    return Vec3(-v.x, -v.y, -v.z);
}

inline Vec3 operator-(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper form; vector temporaries are proven
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline Vec3 operator+(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper form; vector temporaries are proven
/* RECON: unverified */ {
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

inline Vec3 operator*(const Vec3& v, float scale) // [CHOSEN, not recovered] helper form; vector temporaries are proven
/* RECON: unverified */ {
    return Vec3(v.x * scale, v.y * scale, v.z * scale);
}

inline Vec3& operator+=(Vec3& out, const Vec3& v) // [CHOSEN, not recovered] helper form and reference result
/* RECON: unverified */ {
    out.x += v.x;
    out.y += v.y;
    out.z += v.z;
    return out;
}

inline Vec3& operator-=(Vec3& out, const Vec3& v) // [CHOSEN, not recovered] helper form and reference result
/* RECON: unverified */ {
    out.x -= v.x;
    out.y -= v.y;
    out.z -= v.z;
    return out;
}

inline Vec3 operator-(const Vec3& a, const float* b) // [CHOSEN, not recovered] helper form; array read fits store order
/* RECON: unverified */ {
    return Vec3(a.x - b[0], a.y - b[1], a.z - b[2]);
}

inline Vec3 operator+(const Vec3& a, const float* b) // [CHOSEN, not recovered] helper form; array read fits store order
/* RECON: unverified */ {
    return Vec3(a.x + b[0], a.y + b[1], a.z + b[2]);
}

inline void assignVector(float* out, const Vec3& v) // [CHOSEN, not recovered] invented helper for member-wise assignment
/* RECON: unverified */ {
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}

inline void keepAboveGround(Vec3* position) // [CHOSEN, not recovered] invented helper; pointer argument guessed
/* RECON: unverified */ {
    const float ground = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
        ->getHeightInWorldCoords(position->x, position->z) + 1.0f;
    if (ground > position->y)
        position->y = ground;
}

inline bool isSame(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name guessed; epsilon test proven
/* RECON: unverified */ {
    return fabsf(a.x - b.x) <= 1.192092896e-07f
        && fabsf(a.y - b.y) <= 1.192092896e-07f
        && fabsf(a.z - b.z) <= 1.192092896e-07f;
}

inline bool isDifferent(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name guessed; negated result proven
/* RECON: unverified */ {
    return !isSame(a, b);
}

}

const Mat4& FreeCamera::getTransformationFollowPlayer(float  )
/* RECON: different 33:31729 */ {
    IPlayer* followedPlayer = playerManager->getPlayerFromId(m_followedPlayerId);
    if (followedPlayer && followedPlayer->getIsAlive())
    {
        ICameraObject* playerCamera = followedPlayer->getCamera();
        IObject* cameraObject = static_cast<IObject*>(playerCamera->queryInterface(IID_IObject));
        CameraRows camera(cameraObject->getAbsoluteTransformation()); // [CHOSEN, not recovered] invented type for the matrix copy

        IObject* root = getRootParent(followedPlayer->getVehicle());
        float distance =
            getRootParent(followedPlayer->getVehicle())->getPhysicBoundingRadius();

        IPlayerControlObject* pco = findPlayerControlObject(followedPlayer->getVehicle()); // [CHOSEN, not recovered] helper name guessed; loop is proven
        if (pco)
        {
            const Vec3 offset = pco->getRidingWithOffset();
            distance *= pco->getRidingWithDistMod();

            if (isDifferent(offset, Vec3(0.0f, 0.0f, 0.0f))) // [CHOSEN, not recovered] call of a helper with guessed name
            {
                camera.position() -= camera.forward() * offset.z; // [CHOSEN, not recovered] invented row accessors and vector operators
                camera.position() -= camera.right() * offset.x; // [CHOSEN, not recovered] invented row accessors and vector operators
                camera.position() += camera.up() * offset.y; // [CHOSEN, not recovered] invented row accessors and vector operators
            }
        }

        Vec3 correction = -camera.forward() * distance + camera.up() * distance * 0.3f // [CHOSEN, not recovered] invented accessors and operators; 0.3f unconfirmed
                        - _vec1F4; // [CHOSEN, not recovered] invented vector operator

        IPhysicsNode* physics =
            static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(root));
        if (physics)
            correction -= physics->getPositionalSpeed() * 0.6f; // [CHOSEN, not recovered] invented vector operators; 0.6f unconfirmed

        const float smoothing = 1.0f - expf(-0.06666667f);
        const Vec3 smoothed = correction * smoothing + _vec1F4; // [CHOSEN, not recovered] invented vector operators
        Vec3 eye = smoothed + camera.position(); // [CHOSEN, not recovered] invented row accessor and vector operator
        keepAboveGround(&eye); // [CHOSEN, not recovered] invented helper; the clamp itself is proven

        Mat4& output = *reinterpret_cast<Mat4*>(m_transformation);
        calcLookAtMatrix(output, eye, camera.position(), Vec3(0.0f, 1.0f, 0.0f)); // [CHOSEN, not recovered] invented row accessor in the call

        assignVector(_vec1F4, eye - camera.position()); // [CHOSEN, not recovered] invented helper for member-wise assignment
        return output;
    }
    return getAbsoluteTransformation();
}

 
 
void FreeCamera::followNextPlayer(bool  )
{
    const std::list<IPlayer*>& players = playerManager->getPlayers();
    int firstOtherId = -1;
    bool passedCurrent = false;
    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        IPlayer* player = *it;
         
#if defined(_WIN32)
        const int occupantTeam = m_occupingPlayer.get()->getTeam();
        const int candidateTeam = player->getTeam();
#else
        const int candidateTeam = player->getTeam();
        const int occupantTeam = m_occupingPlayer.get()->getTeam();
#endif
        if (candidateTeam != occupantTeam || !player->getIsAlive() || player->getIsAIPlayer())
            continue;

        const int candidateId = player->getId();
        if (candidateId == m_occupingPlayer.get()->getId())
            continue;
        if (player->getId() == m_followedPlayerId)
        {
            passedCurrent = true;
        }
        else
        {
            if (firstOtherId == -1)
                firstOtherId = player->getId();
            if (passedCurrent)
            {
                m_followedPlayerId = player->getId();
                return;
            }
        }
    }
    if (firstOtherId != -1)
        m_followedPlayerId = firstOtherId;
}

}  
}  
}  
/* RECON: missing 33:11290 _ZThn324_NK4dice3hfe5world10FreeCamera15getSprintFactorEv */
/* RECON: missing 33:11347 dice::hfe::world::IPlayerControlObject::setIsSprinting */
/* RECON: missing 33:12475 dice::hfe::world::IPlayerControlObject::setAmmoStatus */
/* RECON: missing 33:15700 _ZThn356_N4dice3hfe5world18FreeCameraTemplate7releaseEv */
/* RECON: missing 33:16202 _ZThn8_N4dice3hfe5world18FreeCameraTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:17267 dice::hfe::world::FreeCameraTemplate::getRef */
/* RECON: missing 33:20044 dice::hfe::world::FreeCameraTemplate::queryImplementation */
/* RECON: missing 33:23380 dice::hfe::Mat4::Mat4 */
/* RECON: missing 33:29412 dice::hfe::world::ICameraObject::getInsideDamageFrequency */
/* RECON: missing 33:30456 dice::hfe::world::IPlayerControlObject::getAmmoStatus */
/* RECON: missing 33:34731 dice::hfe::world::FreeCameraTemplate::queryInterface */
/* RECON: missing 33:36583 dice::hfe::world::FreeCamera::getSprintFactor */
/* RECON: missing 33:37263 dice::hfe::world::FreeCameraTemplate::createObject */
/* RECON: missing 33:37491 _ZThn48_NK4dice3hfe5world18FreeCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:38205 _ZThn48_N4dice3hfe5world18FreeCameraTemplate6addRefEv */
/* RECON: missing 33:38974 _ZThn8_NK4dice3hfe5world18FreeCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:39219 _ZThn356_N4dice3hfe5world18FreeCameraTemplate6addRefEv */
/* RECON: missing 33:41399 _ZThn356_NK4dice3hfe5world18FreeCameraTemplate14queryInterfaceEj */
/* RECON: missing 33:47480 dice::hfe::world::ICameraObject::getInsideDamageThreshold */
/* RECON: missing 33:50879 dice::hfe::world::FreeCameraTemplate::release */
/* RECON: missing 33:51464 dice::hfe::world::ICameraObject::getAllowDynamicLights */
/* RECON: missing 33:51556 _ZThn8_N4dice3hfe5world18FreeCameraTemplate6addRefEv */
/* RECON: missing 33:52293 _ZThn8_N4dice3hfe5world18FreeCameraTemplate6getRefEv */
/* RECON: missing 33:52587 _ZThn8_N4dice3hfe5world18FreeCameraTemplate7releaseEv */
/* RECON: missing 33:56458 _ZThn356_N4dice3hfe5world18FreeCameraTemplate6getRefEv */
/* RECON: missing 33:56665 _ZThn48_N4dice3hfe5world18FreeCameraTemplate7releaseEv */
/* RECON: missing 33:61158 dice::hfe::world::ICameraObject::getAllowDynamicSun */
/* RECON: missing 33:61240 dice::hfe::world::FreeCameraTemplate::getClassID */
/* RECON: missing 33:62472 dice::hfe::world::FreeCameraTemplate::addRef */
/* RECON: missing 33:63273 _ZThn48_N4dice3hfe5world18FreeCameraTemplate6getRefEv */
/* RECON: missing 33:64585 dice::hfe::world::FreeCameraTemplate::~FreeCameraTemplate */
/* RECON: missing 33:66427 dice::hfe::world::FreeCameraTemplate::~FreeCameraTemplate */
