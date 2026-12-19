/* RECON: partial 33:1137 */ #include "DemoSpectatorCamera.h"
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

namespace dice {
namespace hfe {
static float* g_freeCamSpeed      = Vars::getFloat("demo-fspeed", 100.0f);
static int*   g_useOffset         = Vars::getInt("demo-cam-offset", 1);
static float* g_offsetSpeed       = Vars::getFloat("demo-cam-offset-speed", 1.0f);
static float* g_offsetMinDistance = Vars::getFloat("demo-cam-offset-min", 0.2f);
static float* g_offsetSlowFactor  = Vars::getFloat("demo-cam-offset-slow", 0.8f);
static float* g_mouseWheelFactor  = Vars::getFloat("demo-cam-mouse-wheel-scale", 0.85f);
static int*   g_360capture        = Vars::getInt("demo-cam-360-capture", 0);
static float* g_360captureAngle   = Vars::getFloat("demo-cam-360-capture-move", 0.0f);

static const int g_slomoRatios[9] = { 0, 100, 5, 25, 50, 75, 150, 300, 1000 };

static inline float mappedInput(const io::PlayerInput& input, io::PlayerInputMap index)
{
    if ((input.mappingFlags >> (static_cast<unsigned int>(index) & 0x3Fu)) & 1ULL)
        return input.inputs[index];
    return 0.0f;
}
} }

namespace { using dice::hfe::Vec3; }

template <class T> static T lerp(T a, T b, float t);

template <> float lerp<float>(float a, float b, float t)
{
    using namespace bf2x87;
    const Real right = mul(wide(t), wide(b));
    return store(add(right, mul(sub(wide(1.0f), wide(t)), wide(a))));
}

template <> Vec3 lerp<dice::hfe::Vec3>(Vec3 a, Vec3 b, float t)
{
    using namespace bf2x87;
    const Real weight = wide(t), s = sub(wide(1.0f), weight);
    Vec3 result(store(add(mul(s, wide(a.x)), mul(weight, wide(b.x)))),
                   store(add(mul(s, wide(a.y)), mul(weight, wide(b.y)))),
                   store(add(mul(s, wide(a.z)), mul(weight, wide(b.z)))));

    return result;
}

namespace dice { namespace hfe {
static inline void setIdentity(Mat4& m)
{
    for (int i = 0; i < 16; ++i)
        m.m[i] = 0.0f;
    m.m[15] = 1.0f;
    m.m[10] = 1.0f;
    m.m[5]  = 1.0f;
    m.m[0]  = 1.0f;
}

DemoSpectatorCamera::DemoSpectatorCamera(DemoRecorder* owner)
{
    m_owner           = owner;
    m_keyLatches      = new KeyLatches;
    m_currentPlayerId = -1;
    m_mode            = Mode_FreeFlying;
    m_playbackMode    = false;
    m_eof             = false;
    setIdentity(m_matrix);
    m_yaw             = 0.0f;
    m_pitch           = 0.0f;
    m_numUpdates      = 0;
    m_maxUpdates      = 4;
    m_updates         = new CameraUpdate[4];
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
/* recon:slot_33_60521 */ {
    m_playbackMode = playback;
} /* end:slot_33_60521 */

void DemoSpectatorCamera::setPlaybackStream(io::IStream* stream)
/* recon:slot_33_67843 */ {
    m_playbackStream = stream;
    m_eof            = false;
} /* end:slot_33_67843 */

bool DemoSpectatorCamera::getEOF() const
/* recon:slot_33_26453 */ {
    return m_playbackMode && m_eof;
} /* end:slot_33_26453 */

void DemoSpectatorCamera::setRecordStream(io::IStream* stream)
/* recon:slot_33_62374 */ {
    m_recordStream = stream;
} /* end:slot_33_62374 */

world::IPlayer* DemoSpectatorCamera::getCurrentPlayer()
/* RECON: unverified 33:21958 */ /* recon:slot_33_21958 */ {
    if (m_currentPlayerId < 0)
        return 0;
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_currentPlayerId);
    if (!player)
        m_currentPlayerId = -1;
    return player;
} /* end:slot_33_21958 */

int DemoSpectatorCamera::getCurrentDemoPlayerId()
/* recon:slot_33_45210 */ {
    return m_currentPlayerId;
} /* end:slot_33_45210 */

world::FreeCamera* DemoSpectatorCamera::getFreeCamera()
/* recon:slot_33_16719 */ {
    return static_cast<world::FreeCamera*>(m_freeCamera.get());
} /* end:slot_33_16719 */

bool DemoSpectatorCamera::getIsFreeFlying()
/* recon:slot_33_52579 */ {
    return m_mode == Mode_FreeFlying;
} /* end:slot_33_52579 */

DemoSpectatorCamera::Mode DemoSpectatorCamera::intToMode(int value)
/* recon:slot_33_49840 */ {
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
} /* end:slot_33_49840 */

bool DemoSpectatorCamera::checkSingleKey(const io::PlayerInput& input, io::PlayerInputMap key,
                                         bool& latch)
/* RECON: different 33:56946 */ /* recon:slot_33_56946 */ {
    bool pressed = false;
    if (static_cast<int>(key) <= 63
        && ((input.mappingFlags >> (static_cast<unsigned int>(key) & 0x3Fu)) & 1ULL))
        pressed = input.inputs[key] > 0.5f;

    if (pressed)
    {
        if (!latch)
        {
            latch = true;
            return true;
        }
        return false;
    }
    latch = false;
    return false;
} /* end:slot_33_56946 */

void DemoSpectatorCamera::handlePlayerInput(const io::PlayerInput& input, float deltaTime)
/* RECON: different 33:51066 */ /* recon:slot_33_51066 */ {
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
        if (mappedInput(input, io::PISprint) == 0.0f)
            nextPlayer();
        else
            previousPlayer();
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
} /* end:slot_33_51066 */

bool DemoSpectatorCamera::nextCamera()
/* recon:slot_33_45924 */ {
    nextMode();
    return true;
} /* end:slot_33_45924 */

bool DemoSpectatorCamera::nextPlayer()
/* recon:slot_33_24258 */ {
    setMode(Mode_FollowPlayer);
    updateSpectateTarget(1);
    return true;
} /* end:slot_33_24258 */

bool DemoSpectatorCamera::previousPlayer()
/* recon:slot_33_36061 */ {
    setMode(Mode_FollowPlayer);
    updateSpectateTarget(-1);
    return true;
} /* end:slot_33_36061 */

void DemoSpectatorCamera::updateSpectateTarget(int direction)
/* RECON: different 33:61726 */ /* recon:slot_33_61726 */ {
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
    for (int i = 0; i < 256; ++i)
    {
        world::IPlayer* player = world::playerManager->getPlayerFromId(candidate.id);
        if (player && player->getIsAlive() && player->getVehicle())
        {
            m_currentPlayerId = candidate.id;
            break;
        }
        candidate.advance();
    }

    if (!getCurrentPlayer())
        setMode(Mode_FreeFlying);
} /* end:slot_33_61726 */

void DemoSpectatorCamera::handleFollowInput(const io::PlayerInput& input, float deltaTime)
/* RECON: different 33:17990 */ /* recon:slot_33_17990 */ {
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
    const float sprint   = mappedInput(input, io::PISprint);

    m_followDistance += -throttle * (1.0f - sprint * *g_offsetSlowFactor) * *g_offsetSpeed * deltaTime;
    m_pitch          += lookY * deltaTime * *g_freeCamSpeed;
    m_yaw            += lookX * deltaTime * *g_freeCamSpeed;
    m_heightOffset   += (lie - crouch) * 0.5f * *g_offsetSpeed * deltaTime;

    if (m_heightOffset < -10.0f)
        m_heightOffset = -10.0f;
    if (m_heightOffset > 10.0f)
        m_heightOffset = 10.0f;

    if (m_pitch < -89.0f)
        m_pitch = -89.0f;
    else if (m_pitch > 89.0f)
        m_pitch = 89.0f;

    if (mappedInput(input, io::PINextItem) != 0.0f)
        m_followDistance = *g_mouseWheelFactor * m_followDistance;
    else if (mappedInput(input, io::PIPrevItem) != 0.0f)
        m_followDistance = m_followDistance / *g_mouseWheelFactor;

    const float minDistance = *g_offsetMinDistance;
    if (m_followDistance < minDistance)
        m_followDistance = minDistance;
    else if (m_followDistance > 1000.0f)
        m_followDistance = 1000.0f;
} /* end:slot_33_17990 */

bool DemoSpectatorCamera::ensureCamerasCreated()
/* RECON: different 33:50764 */ /* recon:slot_33_50764 */ {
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
} /* end:slot_33_50764 */

void DemoSpectatorCamera::setMode(Mode mode)
/* RECON: different 33:15168 */ /* recon:slot_33_15168 */ {
    m_mode = mode;
    if (mode == Mode_FreeFlying)
    {
        if (world::FreeCamera* freeCamera = getFreeCamera())
            freeCamera->setAbsoluteTransformation(m_matrix);
    }
} /* end:slot_33_15168 */

void DemoSpectatorCamera::nextMode()
/* recon:slot_33_15942 */ {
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
} /* end:slot_33_15942 */

void DemoSpectatorCamera::demoVisualUpdate(float time)
/* RECON: different 33:16975 */ /* recon:slot_33_16975 */ {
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
} /* end:slot_33_16975 */

void DemoSpectatorCamera::getPlaybackMatrixAndFOV(Mat4* matrix, float* fov, float time)
/* RECON: different 33:39467 */ /* recon:slot_33_39467 */ {
    if (fov)
        *fov = 1.0f;
    if (!matrix)
        return;

    if (m_playbackMode)
        calcCameraFromUpdates(time);
    else if (!getFreeCamera() || m_mode != Mode_FreeFlying)
        updateLookAtMatrix();
    else
        m_matrix = getFreeCamera()->getTransformation(m_visualTime);

    *matrix = m_matrix;
} /* end:slot_33_39467 */

void DemoSpectatorCamera::updateLookAtMatrix()
/* RECON: different 33:50520 */ /* recon:slot_33_50520 */ {
    world::IPlayer* player = getCurrentPlayer();
    if (!player)
        return;
    world::IObject* vehicle = player->getVehicle();
    if (!vehicle)
        return;

    world::IObject* root = world::getRootParent(vehicle);
    const float radius = root->getVisualBoundingRadius();
    const float yaw    = std::fmod(m_yaw, 360.0f);
    const float pitch  = std::fmod(m_pitch, 360.0f);

    const Vec3& rootPosition = root->getAbsolutePosition();
    const Vec3 target( rootPosition.x, rootPosition.y + m_heightOffset, rootPosition.z );

    Vec3 offset;
    offset.x = *g_useOffset ? m_followDistance : radius;
    offset.y = 0.0f;
    offset.z = 0.0f;

    Mat4 rotation = Mat4::getIdentity();
    const Vec3 angles( yaw, 0.0f, pitch );
    setRotationZXY(rotation, -angles.z, -angles.y, -angles.x);

    const float* m = rotation.m;
    const Vec3 eye(
        offset.x * m[0] + offset.y * m[4] + offset.z * m[8]  + m[12] + target.x,
        offset.x * m[1] + offset.y * m[5] + offset.z * m[9]  + m[13] + target.y,
        offset.x * m[2] + offset.y * m[6] + offset.z * m[10] + m[14] + target.z
    );
    const Vec3 up( 0.0f, 1.0f, 0.0f );
    calcLookAtMatrix(m_matrix, eye, target, up);
} /* end:slot_33_50520 */

void DemoSpectatorCamera::updateTicks(int ticks)
/* RECON: different 33:22888 */ /* recon:slot_33_22888 */ {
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
        update.mode = Mode_FreeFlying;
        world::IObject* vehicle = localPlayer->getVehicle();
        if (!vehicle)
        {
            const Vec3 parked( 0.0f, 100.0f, 0.0f );
            update.position = parked;
            update.rotation.fromMat(Mat4::getIdentity());
        }
        else
        {
            world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
                vehicle->queryInterface(world::IID_IPlayerControlObject));
            if (pco)
            {
                world::ICameraObject* camera = pco->getActiveCamera();
                if (camera)
                {
                    const Mat4 transform = camera->getTransformation(m_visualTime);
                    update.position.x = transform.m[12];
                    update.position.y = transform.m[13];
                    update.position.z = transform.m[14];
                    update.rotation.fromMat(transform);
                }
            }
        }
    }
    else
    {
        update.playerId       = getCurrentPlayer() ? getCurrentPlayer()->getId() : -1;
        update.yaw            = m_yaw;
        update.pitch          = m_pitch;
        update.followDistance = m_followDistance;
        update.heightOffset   = m_heightOffset;
        update.mode           = m_mode;
        update.position.x     = m_matrix.m[12];
        update.position.y     = m_matrix.m[13];
        update.position.z     = m_matrix.m[14];
        update.rotation.fromMat(m_matrix);
    }

    for (int i = 1; i < m_maxUpdates; ++i)
        m_updates[i - 1] = m_updates[i];
    m_updates[m_maxUpdates - 1] = update;

    Vec3 sum( 0.0f, 0.0f, 0.0f );
    for (int i = 0; i < m_maxUpdates; ++i)
    {
        sum.x += m_updates[i].position.x;
        sum.y += m_updates[i].position.y;
        sum.z += m_updates[i].position.z;
    }
    const float scale = 1.0f / static_cast<float>(m_maxUpdates);
    update.position.x = sum.x * scale;
    update.position.y = sum.y * scale;
    update.position.z = sum.z * scale;

    Quat first  = { 0.0f, 0.0f, 0.0f, 1.0f };
    Quat second = { 0.0f, 0.0f, 0.0f, 1.0f };
    first.slerp(m_updates[0].rotation, m_updates[1].rotation, 0.5f);
    second.slerp(first, m_updates[2].rotation, 0.5f);
    update.rotation.slerp(second, m_updates[3].rotation, 0.5f);

    for (int i = 0; i < ticks; ++i)
    {
        update.writeToStream(m_recordStream);
        ++update.tick;
    }
} /* end:slot_33_22888 */

bool DemoSpectatorCamera::readCameraUpdates()
/* RECON: different 33:22969 */ /* recon:slot_33_22969 */ {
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
        if (!m_tickOffsetSet && !m_owner->demoConfig.syncCameraAndDemo)
            m_tickOffset = static_cast<int>(now - m_updates[index].tick);
        m_tickOffsetSet = true;

        m_updates[index].tick += m_tickOffset;
        if (m_updates[index].tick < now)
            --k;
        else
            ++m_numUpdates;
    }
    return m_numUpdates == m_maxUpdates;
} /* end:slot_33_22969 */

void DemoSpectatorCamera::calcCameraFromUpdates(float time)
/* RECON: different 33:15929 */ /* recon:slot_33_15929 */ {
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
} /* end:slot_33_15929 */

CameraUpdate::CameraUpdate()
{
    mode       = DemoSpectatorCamera::Mode_FreeFlying;
    tick       = 0;
    playerId   = -1;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
}

void CameraUpdate::writeToStream(io::IStream* stream) const
/* RECON: different 33:54506 */ /* recon:slot_33_54506 */ {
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
} /* end:slot_33_54506 */

void CameraUpdate::readFromStream(io::IStream* stream)
/* RECON: different 33:40311 */ /* recon:slot_33_40311 */ {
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
        if (position.x * position.x + position.y * position.y + position.z * position.z > 1.0e10f)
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
} /* end:slot_33_40311 */
}
}
