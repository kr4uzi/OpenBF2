/* RECON: partial 33:1137 */ #line 1 "Game/DemoRecorder/DemoSpectatorCamera.cpp"
#include <iostream>
#line 1
#include "DemoSpectatorCamera.h"
#include "../../Platform/X87Compat.h"
#include "../../Core/Debug.h"
#include "DemoRecorder.h"
#include "../IGame.h"
#include "../SingletonServer.h"
#include "../Utility/Vars.h"
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../Objects/ICameraObject.h"
#include "../Objects/Base/FreeCamera.h"
#include "../../Core/Ids.h"
#include "../../Core/System.h"
#include "../../IO/Console/Console.h"
#include "../../IO/Stream/IStream.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

#include <cmath>
#include <cstring>
#include <string>

namespace dice { namespace hfe {
const std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Gamma", "Hotel", "India",
    "Juliet", "Kilo", "Lima", "Mike", "November", "Oscar", "Papa", "Quebec", "Romeo",
    "Sierra", "Tango", "Uniform", "Victor", "Whiskey", "Xray", "Yankee", "Zulu"
};
} }

namespace {
float* g_freeCamSpeed      = dice::hfe::Vars::getFloat("demo-fspeed", 100.0f);
int*   g_useOffset         = dice::hfe::Vars::getInt("demo-cam-offset", 1);
float* g_offsetSpeed       = dice::hfe::Vars::getFloat("demo-cam-offset-speed", 1.0f);
float* g_offsetMinDistance = dice::hfe::Vars::getFloat("demo-cam-offset-min", 0.2f);
float* g_offsetSlowFactor  = dice::hfe::Vars::getFloat("demo-cam-offset-slow", 0.8f);
float* g_mouseWheelFactor  = dice::hfe::Vars::getFloat("demo-cam-mouse-wheel-scale", 0.85f);
int*   g_360capture        = dice::hfe::Vars::getInt("demo-cam-360-capture", 0);
float* g_360captureAngle   = dice::hfe::Vars::getFloat("demo-cam-360-capture-move", 0.0f);

const int g_slomoRatios[9] = { 0, 100, 5, 25, 50, 75, 150, 300, 1000 };

float g_maxPositionSq = 1.0e10f;
}

namespace dice {
namespace hfe {
static inline float mappedInput(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    if ((input.mappingFlags >> (static_cast<unsigned int>(index) & 0x3Fu)) & 1ULL)
        return input.inputs[index];
    return 0.0f;
}

static inline float clampValue(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}
} }

namespace { using dice::hfe::Vec3; }

template <class T> static T lerp(T a, T b, float t);

template <> float lerp<float>(float a, float b, float t)
/* RECON: unverified */ {
    using namespace bf2x87;
    const Real right = mul(wide(t), wide(b));
    return store(add(right, mul(sub(wide(1.0f), wide(t)), wide(a))));
}

template <> Vec3 lerp<dice::hfe::Vec3>(Vec3 a, Vec3 b, float t)
/* RECON: unverified */ {
    using namespace bf2x87;
    const Real weight = wide(t), s = sub(wide(1.0f), weight);
    Vec3 result(store(add(mul(s, wide(a.x)), mul(weight, wide(b.x)))),
                   store(add(mul(s, wide(a.y)), mul(weight, wide(b.y)))),
                   store(add(mul(s, wide(a.z)), mul(weight, wide(b.z)))));

    return result;
}

namespace dice { namespace hfe {
static inline void setIdentity(Mat4& m)
/* RECON: unverified */ {
    float* row = m.m;
    for (int i = 3; i != -1; --i, row += 4)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
    }
    m.m[15] = 1.0f;
    m.m[10] = 1.0f;
    m.m[5]  = 1.0f;
    m.m[0]  = 1.0f;
}

static inline void setIdentity(Quat& q) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 0.0f;
    q.w = 1.0f;
}

static inline void setRow(float* dst, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    dst[3] = w;
}

static inline void copyRow(float* dst, const float* src)
/* RECON: unverified */ {
    const float x = src[0];
    const float y = src[1];
    const float z = src[2];
    const float w = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    dst[3] = w;
}

static inline void copyMatrix(Mat4& dst, const Mat4& src)
/* RECON: unverified */ {
    copyRow(&dst.m[0], &src.m[0]);
    copyRow(&dst.m[4], &src.m[4]);
    copyRow(&dst.m[8], &src.m[8]);
    copyRow(&dst.m[12], &src.m[12]);
}

static inline const DemoConfig& getDemoConfig(const DemoRecorder* recorder)
/* RECON: unverified */ {
    return recorder->demoConfig;
}

DemoSpectatorCamera::DemoSpectatorCamera(DemoRecorder* owner)
    : m_owner(owner),
      m_keyLatches(new KeyLatches),
      m_currentPlayerId(-1),
      m_mode(Mode_FreeFlying),
      m_playbackMode(false),
      m_eof(false)
/* RECON: different 33:14561 33:45215 */ {
    float* matrix = m_matrix.m;
    float* row = matrix;
    for (int i = 3; i != -1; --i, row += 4)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
    }
    matrix[15] = 1.0f;
    matrix[10] = 1.0f;
    matrix[5]  = 1.0f;
    matrix[0]  = 1.0f;
    m_yaw             = 0.0f;
    m_pitch           = 0.0f;
    m_numUpdates      = 0;
    m_maxUpdates      = 4;
    m_updates         = new CameraUpdate[m_maxUpdates];
    m_playbackStream  = 0;
    m_recordStream    = 0;
    m_double74        = -1.0;
    m_spareUpdate     = new CameraUpdate;
    m_followDistance  = 2.0f;
    m_ticks           = 0;
    m_tickOffset      = 0;
    m_float84         = 0.0f;
    m_float88         = 0.0f;
    m_heightOffset    = 0.0f;
    m_inputPrimed     = false;
    m_tickOffsetSet   = false;
    m_visualTime      = 0.0f;
    std::memset(m_keyLatches, 0, sizeof(KeyLatches));
}

DemoSpectatorCamera::~DemoSpectatorCamera()
{
    delete m_spareUpdate;
    delete[] m_updates;
    delete m_keyLatches;
    if (m_freeCamera.get())
        m_freeCamera.get()->destroy(true);
}

void DemoSpectatorCamera::setPlaybackMode(bool playback)
{
    m_playbackMode = playback;
} 

void DemoSpectatorCamera::setPlaybackStream(io::IStream* stream)
{
    m_playbackStream = stream;
    m_eof            = false;
} 

bool DemoSpectatorCamera::getEOF() const
{
    return m_playbackMode && m_eof;
} 

void DemoSpectatorCamera::setRecordStream(io::IStream* stream)
{
    m_recordStream = stream;
} 

world::IPlayer* DemoSpectatorCamera::getCurrentPlayer()
{
    if (m_currentPlayerId < 0)
        return 0;
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_currentPlayerId);
    if (!player)
        m_currentPlayerId = -1;
    return player;
} 

int DemoSpectatorCamera::getCurrentDemoPlayerId()
{
    return m_currentPlayerId;
} 

void DemoSpectatorCamera::demoVisualUpdate(float time)
{
    m_visualTime = time;
    if (m_playbackMode)
        return;
    if (!ensureCamerasCreated())
        return;

    if (m_mode == Mode_FreeFlying && getFreeCamera())
    {
        getFreeCamera()->handleFrameUpdate(time);
        getFreeCamera()->handleUpdate(time, 0);
    }

    INametagManager* nametags = SingletonServer::m_iNametagManager;
    if (nametags)
        nametags->setSpectatedPlayer(getCurrentPlayer());
} 

world::FreeCamera* DemoSpectatorCamera::getFreeCamera()
{
    return static_cast<world::FreeCamera*>(m_freeCamera.get());
} 

bool DemoSpectatorCamera::getIsFreeFlying()
{
    return m_mode == Mode_FreeFlying;
} 

DemoSpectatorCamera::Mode DemoSpectatorCamera::intToMode(int value)
{
    switch (value)
    {
    case 0:  return Mode_FreeFlying;
    case 1:  return Mode_FollowPlayer;
    default:
        if (assertionsEnabled)
            Debug(DebugTypeAssert, __FILE__, __LINE__, "0") // BF2_r.exe line 751
                << "bad mode (" << value
                << ") in camera stream";
        return Mode_FreeFlying;
    }
} 

bool DemoSpectatorCamera::checkSingleKey(const io::PlayerInput& input, io::PlayerInputMap key,
                                         bool& latch)
/* RECON: different 33:56946 */ {
    if (static_cast<int>(key) > 63)
        return false;

    bool pressed = input.isPressed(key);
    if (pressed)
    {
        if (!latch)
        {
            latch = true;
            return true;
        }
    }
    else
    {
        latch = false;
    }
    return false;
} 

void DemoSpectatorCamera::handlePlayerInput(const io::PlayerInput& input, float deltaTime)
/* RECON: different 33:51066 */ {
    if (!ensureCamerasCreated())
        return;

    if (!m_inputPrimed)
    {
        if (!m_playbackMode && m_recordStream)
            game->setSimulationRate(0);
        m_inputPrimed = true;
        return;
    }

    if (checkSingleKey(input, io::PIAltFire, m_keyLatches->latched[0]))
        nextCamera();

    if (checkSingleKey(input, io::PIAction, m_keyLatches->latched[1]))
    {
        if (mappedInput(input, io::PISprint) != 0.0f)
            previousPlayer();
        else
            nextPlayer();
    }

    if (checkSingleKey(input, io::PIReload, m_keyLatches->latched[2]))
    {
        if (m_recordStream)
            m_owner->stopCameraRecording();
        io::mainConsole->executeLine(std::string("renderer.stopRenderMovie\n"),
                                     io::Console::ignoredString_, false, false, false, false, false);
    }

    for (int i = 0; i <= 8; ++i)
    {
        if (checkSingleKey(input, static_cast<io::PlayerInputMap>(io::PIWeaponSelect1 + i),
                           m_keyLatches->latched[3 + i]))
            game->setSimulationRate(g_slomoRatios[i]);
    }

    if (m_mode == Mode_FreeFlying && getFreeCamera())
        getFreeCamera()->handlePlayerInput(0, input, deltaTime, 0);
    else
        handleFollowInput(input, deltaTime);
} 

bool DemoSpectatorCamera::nextCamera()
{
    nextMode();
    return true;
} 

bool DemoSpectatorCamera::nextPlayer()
{
    setMode(Mode_FollowPlayer);
    updateSpectateTarget(1);
    return true;
} 

bool DemoSpectatorCamera::previousPlayer()
{
    setMode(Mode_FollowPlayer);
    updateSpectateTarget(-1);
    return true;
} 

void DemoSpectatorCamera::updateSpectateTarget(int direction)
/* RECON: different 33:61726 */ {
    struct candidate_t
    {
        int step;
        int id;

        candidate_t(int dir, int start)
            : step(dir), id(start)
        {
            if (step < -1)
                step = -1;
            if (step > 1)
                step = 1;
            if (step != 0)
                advance();
            else
                step = 1;
        }

        void advance()
        {
            id = (id + step + 256) % 256;
        }
    };

    candidate_t candidate(direction, getCurrentPlayer() ? m_currentPlayerId : 0);
    for (int i = 0; i < 256; ++i, candidate.advance())
    {
        world::IPlayer* player = world::playerManager->getPlayerFromId(candidate.id);
        if (player && player->getIsAlive() && player->getVehicle())
        {
            m_currentPlayerId = candidate.id;
            break;
        }
    }

    if (!getCurrentPlayer())
        setMode(Mode_FreeFlying);
} 

void DemoSpectatorCamera::handleFollowInput(const io::PlayerInput& input, float deltaTime)
/* RECON: different 33:17990 */ {
    if (*g_360capture)
    {
        if (*g_360captureAngle != 0.0f)
        {
            m_yaw += *g_360captureAngle;
            Vars::set(std::string("demo-cam-360-capture-move"), std::string("0"));
        }
        return;
    }

    const float lookY    = mappedInput(input, io::PIMouseLookY);
    const float lookX    = mappedInput(input, io::PIMouseLookX);
    const float throttle = mappedInput(input, io::PIThrottle);
    const float lie      = mappedInput(input, io::PILie);
    const float crouch   = mappedInput(input, io::PICrouch);

    m_followDistance += -throttle * (1.0f - mappedInput(input, io::PISprint) * *g_offsetSlowFactor)
                        * *g_offsetSpeed * deltaTime;
    m_pitch          += lookY * deltaTime * *g_freeCamSpeed;
    m_yaw            += lookX * deltaTime * *g_freeCamSpeed;
    m_heightOffset   += (lie - crouch) * 0.5f * *g_offsetSpeed * deltaTime;

    if (m_heightOffset < -10.0f)
        m_heightOffset = -10.0f;
    if (m_heightOffset > 10.0f)
        m_heightOffset = 10.0f;

    m_pitch = clampValue(m_pitch, -89.0f, 89.0f);

    if (mappedInput(input, io::PINextItem) != 0.0f)
        m_followDistance *= *g_mouseWheelFactor;
    else if (mappedInput(input, io::PIPrevItem) != 0.0f)
        m_followDistance = m_followDistance / *g_mouseWheelFactor;

    m_followDistance = clampValue(m_followDistance, *g_offsetMinDistance, 1000.0f);
} 

bool DemoSpectatorCamera::ensureCamerasCreated()
/* RECON: different 33:50764 */ {
    if (!getFreeCamera())
    {
        world::IObjectTemplate* objectTemplate = world::objectTemplateManager->getTemplate(
            std::string("MultiPlayerFreeCamera"), world::CID_FreeCameraTemplate);
        if (objectTemplate)
        {
            m_freeCamera = objectTemplate->createObject()->getWeakPtr();
            if (getFreeCamera())
            {
                getFreeCamera()->updateFlags(0, 0x3800);
                Mat4 transform;
                setIdentity(transform);
                transform.m[13] = 75.0f;
                getFreeCamera()->setAbsoluteTransformation(transform);
            }
        }
    }
    return getFreeCamera() != 0;
} 

void DemoSpectatorCamera::setMode(Mode mode)
/* RECON: different 33:15168 */ {
    m_mode = mode;
    if (mode == Mode_FreeFlying)
    {
        if (world::FreeCamera* freeCamera = getFreeCamera())
            freeCamera->setAbsoluteTransformation(m_matrix);
    }
} 

void DemoSpectatorCamera::nextMode()
{
    if (m_mode == Mode_FreeFlying)
    {
        setMode(Mode_FollowPlayer);
        updateSpectateTarget(0);
        if (!getCurrentPlayer())
            setMode(Mode_FreeFlying);
    }
    else
    {
        setMode(Mode_FreeFlying);
    }
} 

void DemoSpectatorCamera::getPlaybackMatrixAndFOV(Mat4* matrix, float* fov, float time)
/* RECON: different 33:39467 */ {
    if (fov)
        *fov = 1.0f;
    if (!matrix)
        return;

    if (m_playbackMode)
        calcCameraFromUpdates(time);
    else if (getFreeCamera())
    {
        if (m_mode != Mode_FreeFlying)
            updateLookAtMatrix();
        else
            copyMatrix(m_matrix, getFreeCamera()->getTransformation(m_visualTime));
    }

    copyMatrix(*matrix, m_matrix);
} 

void DemoSpectatorCamera::updateLookAtMatrix()
/* RECON: different 33:50520 */ {
    world::IPlayer* player = getCurrentPlayer();
    if (!player)
        return;
    world::IObject* vehicle = player->getVehicle();
    if (!vehicle)
        return;

    world::IObject* root = world::getRootParent(vehicle);
    const float radius = root->getVisualBoundingRadius();
    const float yaw    = fmodf(m_yaw, 360.0f); // [CHOSEN, not recovered] fmodf call is guessed
    const float pitch  = fmodf(m_pitch, 360.0f); // [CHOSEN, not recovered] fmodf call is guessed

    const Vec3& position = root->getAbsolutePosition();
    Vec3 target(position.x, position.y, position.z);
    target.y += m_heightOffset;

    Vec3 offset( *g_useOffset ? m_followDistance : radius, 0.0f, 0.0f );

    const Mat4& identity = Mat4::getIdentity();
    Mat4 rotation;
    float* matrix = rotation.m;
    float* row = matrix;
    for (int i = 3; i != -1; --i, row += 4)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
    }
    setRow(matrix,      identity.m[0],  identity.m[1],  identity.m[2],  identity.m[3]);
    setRow(matrix + 4,  identity.m[4],  identity.m[5],  identity.m[6],  identity.m[7]);
    setRow(matrix + 8,  identity.m[8],  identity.m[9],  identity.m[10], identity.m[11]);
    setRow(matrix + 12, identity.m[12], identity.m[13], identity.m[14], identity.m[15]);
    {
        const Vec3 angles( yaw, 0.0f, pitch );
        setRotationZXY(rotation, -pitch, -angles.y, -yaw);
    }

    const float* m = rotation.m;
    const Vec3 up( 0.0f, 1.0f, 0.0f );
    const float x = m[0] * offset.x + m[4] * offset.y + m[8]  * offset.z + m[12] + target.x;
    const float y = m[1] * offset.x + m[5] * offset.y + m[9]  * offset.z + m[13] + target.y;
    const float z = m[2] * offset.x + m[6] * offset.y + m[10] * offset.z + m[14] + target.z;
    offset.x = x;
    offset.y = y;
    offset.z = z;
    calcLookAtMatrix(m_matrix, offset, target, up);
} 

void DemoSpectatorCamera::updateTicks(int ticks)
/* RECON: different 33:22888 */ {
    if (m_owner->isOpenForPlayback() && !m_owner->tickResynced)
        return;

    m_ticks = ticks;
    if (ticks == 0 || !m_recordStream)
        return;

    CameraUpdate update;
    update.tick = static_cast<unsigned int>(WorldPref::getTickCount());

    world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();
    if (localPlayer && game->queryInterface(IID_IGameServer))
    {
        world::IObject* vehicle = localPlayer->getVehicle();
        update.mode = Mode_FreeFlying;
        if (vehicle)
        {
            world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
                vehicle->queryInterface(world::IID_IPlayerControlObject));
            if (pco)
            {
                world::ICameraObject* camera = pco->getActiveCamera();
                if (camera)
                {
                    const Mat4& source = camera->getTransformation(m_visualTime);
                    Mat4 transform;
                    float* matrix = transform.m;
                    float* row = matrix;
                    for (int i = 3; i != -1; --i, row += 4)
                    {
                        row[0] = 0.0f;
                        row[1] = 0.0f;
                        row[2] = 0.0f;
                        row[3] = 0.0f;
                    }
                    setRow(matrix,      source.m[0],  source.m[1],  source.m[2],  source.m[3]);
                    setRow(matrix + 4,  source.m[4],  source.m[5],  source.m[6],  source.m[7]);
                    setRow(matrix + 8,  source.m[8],  source.m[9],  source.m[10], source.m[11]);
                    setRow(matrix + 12, source.m[12], source.m[13], source.m[14], source.m[15]);
                    update.position = transform.getTranslation();
                    update.rotation.fromMat(transform);
                }
            }
        }
        else
        {
            const Vec3 parked( 0.0f, 100.0f, 0.0f );
            CameraUpdate::copyVector(update.position, parked);
            update.rotation.fromMat(Mat4::getIdentity());
        }
    }
    else
    {
        update.playerId       = getCurrentPlayer() ? getCurrentPlayer()->getId() : -1;
        update.yaw            = m_yaw;
        const Mat4& matrix    = m_matrix;
        update.pitch          = m_pitch;
        update.followDistance = m_followDistance;
        update.heightOffset   = m_heightOffset;
        update.mode           = m_mode;
        CameraUpdate::copyVector(update.position, m_matrix.getTranslation());
        update.rotation.fromMat(matrix);
    }

    for (int i = 1; i < m_maxUpdates; ++i)
        m_updates[i - 1] = m_updates[i];
    m_updates[m_maxUpdates - 1] = update;

    update.position.set(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < m_maxUpdates; ++i)
    {
        const Vec3& position = m_updates[i].position;
        update.position.x += position.x;
        update.position.y += position.y;
        update.position.z += position.z;
    }
    const float scale = 1.0f / static_cast<float>(m_maxUpdates);
    update.position.x *= scale;
    update.position.y *= scale;
    update.position.z *= scale;

    const Quat& rotation0 = m_updates[0].rotation;
    const Quat& rotation1 = m_updates[1].rotation;
    const Quat& rotation2 = m_updates[2].rotation;
    const Quat& rotation3 = m_updates[3].rotation;
    Quat first;
    setIdentity(first);
    Quat second;
    setIdentity(second);
    first.slerp(rotation0, rotation1, 0.5f);
    second.slerp(first, rotation2, 0.5f);
    update.rotation.slerp(second, rotation3, 0.5f);

    for (int i = 0; i < ticks; ++i)
    {
        update.writeToStream(m_recordStream);
        ++update.tick;
    }
} 

bool DemoSpectatorCamera::readCameraUpdates()
{
    if (!m_playbackStream || !m_playbackStream->getAvailableBytes())
    {
        m_eof = true;
        return false;
    }

    const unsigned int now = static_cast<unsigned int>(WorldPref::getTickCount());

    for (int i = 0; m_numUpdates > 0 && i < m_maxUpdates; ++i)
    {
        if (m_updates[0].tick >= now)
            break;
        for (int j = 0; j < m_numUpdates - 1; ++j)
            m_updates[j] = m_updates[j + 1];
        --m_numUpdates;
    }

    const int toRead = m_maxUpdates - m_numUpdates;
    if (toRead == 0)
        return true;

    for (int k = 0; k < toRead; ++k)
    {
        const int index = m_maxUpdates - toRead + k;
        if (!m_playbackStream->getAvailableBytes())
            break;

        m_updates[index].readFromStream(m_playbackStream);
        if (!m_tickOffsetSet && !getDemoConfig(m_owner).syncCameraAndDemo)
            m_tickOffset = static_cast<int>(now - m_updates[index].tick);
        m_tickOffsetSet = true;

        m_updates[index].tick += m_tickOffset;
        if (m_updates[index].tick < now)
            --k;
        else
            ++m_numUpdates;
    }
    return m_numUpdates == m_maxUpdates;
} 

void DemoSpectatorCamera::calcCameraFromUpdates(float time)
/* RECON: different 33:15929 */ {
    if (!readCameraUpdates())
        return;

    const CameraUpdate* from = &m_updates[0];
    const CameraUpdate* to   = &m_updates[1];

    if (from->mode == Mode_FreeFlying)
    {
        Quat rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
        rotation.slerp(from->rotation, to->rotation, time);
        rotation.toMat(m_matrix);
        const Vec3 position = lerp<Vec3>(from->position, to->position, time);
        m_matrix.m[12] = position.x;
        m_matrix.m[13] = position.y;
        m_matrix.m[14] = position.z;
    }
    else
    {
        m_yaw             = lerp<float>(from->yaw, to->yaw, time);
        m_pitch           = lerp<float>(from->pitch, to->pitch, time);
        m_followDistance  = lerp<float>(from->followDistance, to->followDistance, time);
        m_heightOffset    = lerp<float>(from->heightOffset, to->heightOffset, time);
        m_currentPlayerId = from->playerId;
        updateLookAtMatrix();
    }
} 

CameraUpdate::CameraUpdate()
/* RECON: different 33:42263 33:66069 */ {
    rotation.w = 1.0f;
    mode       = DemoSpectatorCamera::Mode_FreeFlying;
    tick       = 0;
    playerId   = -1;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
}

void CameraUpdate::writeToStream(io::IStream* stream) const
/* RECON: different 33:54506 */ {
    stream->write(&tick, 4);
    stream->write(&mode, 4);
    if (mode == DemoSpectatorCamera::Mode_FreeFlying)
    {
        stream->write(&rotation.x, 4);
        stream->write(&rotation.y, 4);
        stream->write(&rotation.z, 4);
        stream->write(&rotation.w, 4);
        stream->write(&position.x, 4);
        stream->write(&position.y, 4);
        stream->write(&position.z, 4);
    }
    else
    {
        stream->write(&playerId, 4);
        stream->write(&yaw, 4);
        stream->write(&pitch, 4);
        stream->write(&followDistance, 4);
        stream->write(&heightOffset, 4);
    }
} 

void CameraUpdate::readFromStream(io::IStream* stream)
/* RECON: different 33:40311 */ {
    stream->read(&tick, 4);
    int rawMode;
    stream->read(&rawMode, 4);
    mode = DemoSpectatorCamera::intToMode(rawMode);
    if (mode == DemoSpectatorCamera::Mode_FreeFlying)
    {
        stream->read(&rotation.x, 4);
        stream->read(&rotation.y, 4);
        stream->read(&rotation.z, 4);
        stream->read(&rotation.w, 4);
        stream->read(&position.x, 4);
        stream->read(&position.y, 4);
        stream->read(&position.z, 4);
        if (position.x * position.x + position.y * position.y + position.z * position.z > g_maxPositionSq)
        {
            position.x = 0.0f;
            position.y = 0.0f;
            position.z = 0.0f;
        }
    }
    else
    {
        stream->read(&playerId, 4);
        stream->read(&yaw, 4);
        stream->read(&pitch, 4);
        stream->read(&followDistance, 4);
        stream->read(&heightOffset, 4);
    }
} 
}
}
/* RECON: missing 33:12351 _GLOBAL__N_Game_DemoRecorder_DemoSpectatorCamera.cppMpqGaa::lerp */
/* RECON: missing 33:58266 _GLOBAL__N_Game_DemoRecorder_DemoSpectatorCamera.cppMpqGaa::lerp */
