/* RECON: partial 33:1738 */ #line 1 "Game/Objects/Base/Camera.cpp"
 
 
 
 
 
#include <iostream>
#include "Camera.h"
#include "../../ObjectPhaseArithmetic.h"
#include "../../../Platform/X87Compat.h"
#include "CameraShakeArithmetic.h"
#include "../GeometryPartAccess.h"    
#include "../../../Core/System.h"
#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"                  
#include "../../../Core/EventManager.h"           
#include "../../../Math/Mat4.h"
#include "../../../Math/PortableX87.h"
#include "../../GameServer/ServerInfo.h"          
#include "../../Main/Game.h"                     
#include "../../../Scene/Object/PlayerManager.h"  
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../IPlayer.h"
#include "../../../Scene/Object/ObjectManager.h"       
#include "../../../Scene/Object/ObjectPredicator.h"    
#include <cmath>
#include <vector>
#include "../ObjectLayoutAccess.h"       
#if !DEDICATED && defined(_MSC_VER)
#include "../../../Geom/GeometryInstanceData.h"   
#include "../IObjectTemplate.h"                   
#include <cstdio>
#include <cstdlib>
#endif

namespace dice {
namespace hfe {
namespace world {

 
void implicitEulerSpring(float& position, float& velocity, float dt, float stiffness,
                         float damping, float initialPosition, float initialVelocity)
/* RECON: different 33:58978 */ {
    const float stiffPos = stiffness * initialPosition;
    const float dampVel = damping * initialVelocity;
    const float coefficient = stiffness - dampVel;
    const float result = ((stiffPos - dampVel + dt * coefficient * initialVelocity) * dt) /
        (1.0f - (stiffPos - damping) * dt - dt * dt * coefficient);
    velocity = result;
    position = dt * (initialVelocity + result);
}

 
 
 
 
static const float& g_explosionShakeTime = 0.6f;

 
 
const float& g_vehicleShakeFrequency = 10.0f;     
const float& g_vehicleShakeDistance = 7.0f;       
const float& g_vehicleShakeAmplitude = 0.2f;      
const float& g_recoilAmplitude = 0.6f;            
const float& g_recoilSpeed = 1.0f;                
const float& g_explosionShakeAmplitude = 2.0f;    
const float& g_explosionShakeFrequency = 7.0f;    
const float& g_checkCloseVehicleFreq = 1.0f;      
const float& g_speedShakeAmp = 0.5f;              
const float& g_speedShakeFrequency = 40.0f;       

 
 
extern IBase* heightmapCluster;

 
 
 
namespace {
const float& s_chaseDistanceScale = 2.0f;
const float& s_chaseAccelerationScale = 0.0f;
 
const float& s_insideSurfaceClearance = 0.09f;

inline float cameraLengthSquared(const Vec3& v) // [CHOSEN, not recovered] invented helper
/* RECON: unverified */ {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline Vec3 cameraFrameDirection(Vec3 from, Vec3 to) // [CHOSEN, not recovered] helper name and argument order guessed
/* RECON: unverified */ {
    return Vec3(to.x - from.x, to.y - from.y, to.z - from.z); // [CHOSEN, not recovered] part of guessed helper
}

inline Vec3 cameraVectorDifference(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] invented helper, vector minus operator
/* RECON: unverified */ {
    const float* const p = &a.x; // [CHOSEN, not recovered] part of invented helper
    const float* const q = &b.x; // [CHOSEN, not recovered] part of invented helper
    return Vec3(p[0] - q[0], p[1] - q[1], p[2] - q[2]); // [CHOSEN, not recovered] part of invented helper
}

inline Vec3 cameraVectorSum(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] invented helper, vector plus operator
/* RECON: unverified */ {
    const float* const p = &a.x; // [CHOSEN, not recovered] part of invented helper
    const float* const q = &b.x; // [CHOSEN, not recovered] part of invented helper
    return Vec3(p[0] + q[0], p[1] + q[1], p[2] + q[2]); // [CHOSEN, not recovered] part of invented helper
}

inline Vec3 cameraVectorProduct(float scale, const Vec3& v) // [CHOSEN, not recovered] invented helper, scalar times vector operator
/* RECON: unverified */ {
    return Vec3(scale * v.x, scale * v.y, scale * v.z); // [CHOSEN, not recovered] part of invented helper
}

inline void cameraAddVector(Vec3& v, const Vec3& offset) // [CHOSEN, not recovered] invented helper, vector plus-assign operator
/* RECON: unverified */ {
    float* const to = &v.x; // [CHOSEN, not recovered] part of invented helper
    const float* const from = &offset.x; // [CHOSEN, not recovered] part of invented helper
    to[0] += from[0]; // [CHOSEN, not recovered] part of invented helper
    to[1] += from[1]; // [CHOSEN, not recovered] part of invented helper
    to[2] += from[2]; // [CHOSEN, not recovered] part of invented helper
}

inline Vec3 cameraScaledVector(const Vec3& v, float scale) // [CHOSEN, not recovered] invented helper
/* RECON: unverified */ {
    return Vec3(v.x * scale, v.y * scale, v.z * scale);
}

inline void cameraScaleVector(Vec3& v, float scale) // [CHOSEN, not recovered] invented helper
/* RECON: unverified */ {
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
}

inline void cameraSetVectorLength(Vec3& v, float length) // [CHOSEN, not recovered] invented helper
/* RECON: unverified */ {
    cameraScaleVector(v, length / sqrtf(cameraLengthSquared(v)));
}

 
 
inline void cameraNormalize(Vec3& v)
/* RECON: unverified */ {
    const float lengthSquared = cameraLengthSquared(v); // [CHOSEN, not recovered] branch layout of helper chosen
    if (fabsf(lengthSquared - 1.0f) < 1.1920929e-7f) // [CHOSEN, not recovered] tolerance value kept unproven
        return; // [CHOSEN, not recovered] branch layout of helper chosen
    if (fabsf(lengthSquared) < 1.1920929e-7f) // [CHOSEN, not recovered] tolerance value kept unproven
    {
        v.x = 0.0f; // [CHOSEN, not recovered] branch layout of helper chosen
        v.y = 0.0f; // [CHOSEN, not recovered] branch layout of helper chosen
        v.z = 0.0f; // [CHOSEN, not recovered] branch layout of helper chosen
    }
    else // [CHOSEN, not recovered] branch layout of helper chosen
    {
        const float inverseLength = 1.0f / sqrtf(lengthSquared); // [CHOSEN, not recovered] branch layout of helper chosen
        v.x *= inverseLength; // [CHOSEN, not recovered] branch layout of helper chosen
        v.y *= inverseLength; // [CHOSEN, not recovered] branch layout of helper chosen
        v.z *= inverseLength; // [CHOSEN, not recovered] branch layout of helper chosen
    }
}

inline Vec3 cameraTransformDirection(const Mat4& transform, const Vec3& value)
/* RECON: unverified */ {
    Vec3 result(
        transform.m[0] * value.x + transform.m[4] * value.y + transform.m[8]  * value.z,
        transform.m[1] * value.x + transform.m[5] * value.y + transform.m[9]  * value.z,
        transform.m[2] * value.x + transform.m[6] * value.y + transform.m[10] * value.z
    );
    return result;
}

inline Vec3 cameraTransformPoint(const Mat4& transform, const Vec3& value)
/* RECON: unverified */ {
    Vec3 result = cameraTransformDirection(transform, value);
    result.x += transform.m[12];
    result.y += transform.m[13];
    result.z += transform.m[14];
    return result;
}

inline IHeightmapCluster* cameraHeightmapCluster()
/* RECON: unverified */ {
    return static_cast<IHeightmapCluster*>(heightmapCluster);
}

struct CameraMatrixRow // [CHOSEN, not recovered] invented type for matrix rows
{
    float x, y, z, w; // [CHOSEN, not recovered] part of invented type

    void set(float x_, float y_, float z_, float w_) // [CHOSEN, not recovered] invented helper, row assignment
    /* RECON: unverified */ {
        x = x_; // [CHOSEN, not recovered] part of invented type
        y = y_; // [CHOSEN, not recovered] part of invented type
        z = z_; // [CHOSEN, not recovered] part of invented type
        w = w_; // [CHOSEN, not recovered] part of invented type
    }
};

inline void assignCameraMatrix(Mat4& dst, const Mat4& src) // [CHOSEN, not recovered] invented helper, matrix assignment by rows
/* RECON: unverified */ {
    reinterpret_cast<CameraMatrixRow*>(&dst.m[0])->set(src.m[0], src.m[1], src.m[2], src.m[3]); // [CHOSEN, not recovered] part of invented helper
    reinterpret_cast<CameraMatrixRow*>(&dst.m[4])->set(src.m[4], src.m[5], src.m[6], src.m[7]); // [CHOSEN, not recovered] part of invented helper
    reinterpret_cast<CameraMatrixRow*>(&dst.m[8])->set(src.m[8], src.m[9], src.m[10], src.m[11]); // [CHOSEN, not recovered] part of invented helper
    reinterpret_cast<CameraMatrixRow*>(&dst.m[12])->set(src.m[12], src.m[13], src.m[14], src.m[15]); // [CHOSEN, not recovered] part of invented helper
}

inline void setCameraVector(Vec3& v, float x, float y, float z) // [CHOSEN, not recovered] invented helper, vector set call
/* RECON: unverified */ {
    v.x = x; // [CHOSEN, not recovered] part of invented helper
    v.y = y; // [CHOSEN, not recovered] part of invented helper
    v.z = z; // [CHOSEN, not recovered] part of invented helper
}

inline void copyCameraMatrix(Mat4& dst, const Mat4& src) // [CHOSEN, not recovered] invented helper, matrix copy by vectors
/* RECON: unverified */ {
    *reinterpret_cast<Vec3*>(&dst.m[0]) = *reinterpret_cast<const Vec3*>(&src.m[0]); // [CHOSEN, not recovered] part of invented helper
    dst.m[3] = src.m[3]; // [CHOSEN, not recovered] part of invented helper
    *reinterpret_cast<Vec3*>(&dst.m[4]) = *reinterpret_cast<const Vec3*>(&src.m[4]); // [CHOSEN, not recovered] part of invented helper
    dst.m[7] = src.m[7]; // [CHOSEN, not recovered] part of invented helper
    *reinterpret_cast<Vec3*>(&dst.m[8]) = *reinterpret_cast<const Vec3*>(&src.m[8]); // [CHOSEN, not recovered] part of invented helper
    dst.m[11] = src.m[11]; // [CHOSEN, not recovered] part of invented helper
    *reinterpret_cast<Vec3*>(&dst.m[12]) = *reinterpret_cast<const Vec3*>(&src.m[12]); // [CHOSEN, not recovered] part of invented helper
    dst.m[15] = src.m[15]; // [CHOSEN, not recovered] part of invented helper
}

inline void clearCameraRows(float* m) // [CHOSEN, not recovered] invented helper, clears four rows
/* RECON: unverified */ {
    CameraMatrixRow* row = reinterpret_cast<CameraMatrixRow*>(m); // [CHOSEN, not recovered] part of invented helper
    for (int i = 3; i != -1; --i) // [CHOSEN, not recovered] counts like an array constructor
    {
        row->x = 0.0f; // [CHOSEN, not recovered] part of invented helper
        row->y = 0.0f; // [CHOSEN, not recovered] part of invented helper
        row->z = 0.0f; // [CHOSEN, not recovered] part of invented helper
        row->w = 0.0f; // [CHOSEN, not recovered] part of invented helper
        ++row; // [CHOSEN, not recovered] part of invented helper
    }
}

inline Mat4 makeCameraIdentity() // [CHOSEN, not recovered] invented helper, default matrix constructor
/* RECON: unverified */ {
    Mat4 result; // [CHOSEN, not recovered] part of invented helper
    float* const m = &result.m[0]; // [CHOSEN, not recovered] part of invented helper
    clearCameraRows(m); // [CHOSEN, not recovered] call of invented helper
    m[0] = m[5] = m[10] = m[15] = 1.0f; // [CHOSEN, not recovered] part of invented helper
    return result; // [CHOSEN, not recovered] part of invented helper
}

inline Quat makeCameraRotation() // [CHOSEN, not recovered] invented helper, default rotation constructor
/* RECON: unverified */ {
    Quat result; // [CHOSEN, not recovered] part of invented helper
    Quat& self = result; // [CHOSEN, not recovered] part of invented helper
    result.x = 0.0f; // [CHOSEN, not recovered] part of invented helper
    result.y = 0.0f; // [CHOSEN, not recovered] part of invented helper
    result.z = 0.0f; // [CHOSEN, not recovered] part of invented helper
    self.w = 1.0f; // [CHOSEN, not recovered] access through the reference is guessed
    return result; // [CHOSEN, not recovered] part of invented helper
}

inline Vec3 makeCameraVector(float x, float y, float z) // [CHOSEN, not recovered] invented helper, vector constructor
/* RECON: unverified */ {
    Vec3 result; // [CHOSEN, not recovered] part of invented helper
    float* const v = &result.x; // [CHOSEN, not recovered] part of invented helper
    v[0] = x; // [CHOSEN, not recovered] part of invented helper
    v[1] = y; // [CHOSEN, not recovered] part of invented helper
    v[2] = z; // [CHOSEN, not recovered] part of invented helper
    return result; // [CHOSEN, not recovered] part of invented helper
}

inline void copyCameraVector(Vec3& dst, const Vec3& src) // [CHOSEN, not recovered] invented helper, vector assignment
/* RECON: unverified */ {
    float* const to = &dst.x; // [CHOSEN, not recovered] part of invented helper
    const float* const from = &src.x; // [CHOSEN, not recovered] part of invented helper
    to[0] = from[0]; // [CHOSEN, not recovered] part of invented helper
    to[1] = from[1]; // [CHOSEN, not recovered] part of invented helper
    to[2] = from[2]; // [CHOSEN, not recovered] part of invented helper
}

inline void setCameraRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper, row assignment
/* RECON: unverified */ {
    row[0] = x; // [CHOSEN, not recovered] part of invented helper
    row[1] = y; // [CHOSEN, not recovered] part of invented helper
    row[2] = z; // [CHOSEN, not recovered] part of invented helper
    row[3] = w; // [CHOSEN, not recovered] part of invented helper
}

inline void copyCameraRows(float* dst, const float* src) // [CHOSEN, not recovered] invented helper, matrix assignment
/* RECON: unverified */ {
    setCameraRow(dst, src[0], src[1], src[2], src[3]); // [CHOSEN, not recovered] call of invented helper
    setCameraRow(dst + 4, src[4], src[5], src[6], src[7]); // [CHOSEN, not recovered] call of invented helper
    setCameraRow(dst + 8, src[8], src[9], src[10], src[11]); // [CHOSEN, not recovered] call of invented helper
    setCameraRow(dst + 12, src[12], src[13], src[14], src[15]); // [CHOSEN, not recovered] call of invented helper
}
}

inline CameraMatrix::CameraMatrix(const Mat4& source) // [CHOSEN, not recovered] invented type for row clearing
/* RECON: unverified */ {
    clearCameraRows(&m[0]); // [CHOSEN, not recovered] call of invented helper
    copyCameraRows(&m[0], &source.m[0]); // [CHOSEN, not recovered] call of invented helper
}

 
#if defined(_MSC_VER)
#  define BF2_VCALL __thiscall
#else
#  define BF2_VCALL
#endif

#if defined(_MSC_VER)
template <class Fn>
inline Fn vslot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}
#endif

typedef int  (BF2_VCALL* VFn_geomCount)(void*);
typedef void (BF2_VCALL* VFn_geomSet)(void*, int);

 
 
#if defined(_MSC_VER)
const unsigned int kGeomSetSubGeometrySlot   = 0x6C;
const unsigned int kGeomSubGeometryCountSlot = 0x74;
const unsigned int kGeomSetLodSlot           = 0x78;

inline int  geomSubGeometryCount(void* g)     /* RECON: unverified */ { return vslot<VFn_geomCount>(g, kGeomSubGeometryCountSlot)(g); }
inline void geomSetSubGeometry(void* g, int i)/* RECON: unverified */ { vslot<VFn_geomSet>(g, kGeomSetSubGeometrySlot)(g, i); }
inline void geomSetLod(void* g, int i)        /* RECON: unverified */ { vslot<VFn_geomSet>(g, kGeomSetLodSlot)(g, i); }
#else
 
inline int  geomSubGeometryCount(void* g)     /* RECON: unverified */ { return geometry_part::getSubgeomCount(g); }
inline void geomSetSubGeometry(void* g, int i)/* RECON: unverified */ { geometry_part::setSubgeom(g, i); }
inline void geomSetLod(void* g, int i)        /* RECON: unverified */ { geometry_part::setLod(g, i); }
#endif

#if !DEDICATED && defined(_MSC_VER)
 
 
 
namespace vehgeom
{
typedef float (BF2_VCALL* VFn_geomFloat)(void*);

bool enabled()
/* RECON: unverified */ {
    static const bool on = []() {
        const char* const value = std::getenv("BF2_TRACE_VEHICLE_GEOM");
        return value && value[0] == '1';
    }();
    return on;
}

unsigned int g_lines = 0;
bool budget() /* RECON: unverified */ { return g_lines++ < 400u; }

int   geomIndex(void* g) /* RECON: unverified */ { return vslot<VFn_geomCount>(g, 0x70)(g); }
int   lodIndex(void* g)  /* RECON: unverified */ { return vslot<VFn_geomCount>(g, 0x7C)(g); }
float geomFov(void* g)   /* RECON: unverified */ { return vslot<VFn_geomFloat>(g, 0x14)(g); }

const char* templateName(IObject* object)
/* RECON: unverified */ {
    return (object && object->getTemplate()) ? object->getTemplate()->getName().c_str() : "<none>";
}

struct RootState
{
    void* geometry;
    int geom, count, lod;
    float fov, baseOpacity, cullFade;
    unsigned int flags;
    int mode;
};

void sample(IObject* root, int mode, RootState& s)
/* RECON: unverified */ {
    s.geometry = object_detail::LayoutAccess::geometry(root);
    s.geom = s.count = s.lod = -2;
    s.fov = 0.0f;
    s.baseOpacity = s.cullFade = -1.0f;
    if (s.geometry)
    {
        s.geom = geomIndex(s.geometry);
        s.count = geomSubGeometryCount(s.geometry);
        s.lod = lodIndex(s.geometry);
        s.fov = geomFov(s.geometry);
        const ::dice::hfe::geom::GeometryInstanceData* const data =
            static_cast<const ::dice::hfe::geom::GeometryInstanceData*>(s.geometry);
        s.baseOpacity = data->m_float28;
        s.cullFade = data->m_float2C;
    }
    s.flags = root->getFlags();
    s.mode = mode;
}

bool differs(const RootState& a, const RootState& b)
/* RECON: unverified */ {
    return a.geometry != b.geometry || a.geom != b.geom || a.count != b.count || a.lod != b.lod
        || a.fov != b.fov || a.baseOpacity != b.baseOpacity || a.cullFade != b.cullFade
        || (a.flags & 3u) != (b.flags & 3u) || a.mode != b.mode;
}

void report(const char* which, IObject* root, const RootState& s)
/* RECON: unverified */ {
    if (!budget())
        return;
    std::fprintf(stderr,
        "[VEHGEOM-ROOT] %s root=%p template=%s geometry=%p geom=%d/%d lod=%d fov=%.3f "
        "baseOpacity=%.3f cullFade=%.3f disabled=%u visible=%u cameraMode=%d\n",
        which, static_cast<void*>(root), templateName(root), s.geometry, s.geom, s.count, s.lod,
        s.fov, s.baseOpacity, s.cullFade, s.flags & 1u, (s.flags >> 1) & 1u, s.mode);
    std::fflush(stderr);
}

void observeLocalVehicle(Camera* camera)
/* RECON: unverified */ {
    if (!enabled())
        return;
    IPlayer* const local = playerManager->getLocalHumanPlayer();
    if (!local || local->getCamera() != static_cast<ICameraObject*>(camera))
        return;
    IObject* const root = getRootParent(camera);
    if (!root)
        return;

    static WeakPtr<IObject> current;
    static WeakPtr<IObject> previous;
    static RootState currentState;
    static RootState previousState;
    static unsigned int currentSamples = 0;
    static unsigned int previousSamples = 0;

    if (current.get() != root)
    {
        previous = current;                  
        previousState = currentState;
        previousSamples = 0;
        current = root->getWeakPtr();
        currentSamples = 0;
        if (budget())
        {
            std::fprintf(stderr, "[VEHGEOM-ROOT] camera %s now under root=%p template=%s; left=%p %s\n",
                         templateName(static_cast<IObject*>(camera)), static_cast<void*>(root),
                         templateName(root),
                         static_cast<void*>(previous.get()), templateName(previous.get()));
            std::fflush(stderr);
        }
    }

    RootState state;
    sample(root, static_cast<int>(camera->getViewMode()), state);
    if (currentSamples++ < 8u || differs(state, currentState))
        report("current", root, state);
    currentState = state;

    if (IObject* const left = previous.get())
    {
        if (left != root)
        {
            RootState leftState;
            sample(left, -1, leftState);
            if (previousSamples++ < 8u || differs(leftState, previousState))
                report("left", left, leftState);
            previousState = leftState;
        }
    }
}
}  
#endif  


 
IPlayer* projectileOwner(void* projectile);                       

 
 
void toggleViewMode(ICameraObject* camera, bool forward);

inline IPlayerControlObject* findCameraPco(IObject* node)
/* RECON: unverified */ {
    while (node)
    {
        IPlayerControlObject* pco =
            static_cast<IPlayerControlObject*>(node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
        node = node->getParent();
    }
    return 0;
}

inline void assignCameraVector(Vec3& dst, const Vec3& src)
/* RECON: unverified */ {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

inline void readCameraVector(Vec3& v, const float& x, const float& y, const float& z) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    v.set(x, y, z);
}

inline bool cameraVectorsEqual(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return fabsf(a.x - b.x) <= 1.1920929e-7f
        && fabsf(a.y - b.y) <= 1.1920929e-7f
        && fabsf(a.z - b.z) <= 1.1920929e-7f;
}

 
Camera::Camera(const CameraTemplate* templ)
    : RotationalBundle(templ)
    , m_refCount(1)                                   
    , m_viewMode(1)                                   
    , m_float1BC(8.0f)
    , m_chaseRotation(makeCameraRotation()) // [CHOSEN, not recovered] invented helper for the store order
    , m_frameTime(0.0f)
    , m_recordingValid(false)
    , m_isActive(false)
    , m_pcoId(templ->getDefaultPcoId())               
    , m_traceAhead(0.0f, 0.0f, 0.0f)
    , m_traceOrigin(makeCameraVector(0.0f, 0.0f, 0.0f)) // [CHOSEN, not recovered] invented helper for the store order
    , m_vector200(0.0f, 0.0f, 0.0f) // [CHOSEN, not recovered] member name guessed
    , m_externCameraTrans(Mat4::getIdentity())
    , m_savedViewMode(8)
    , m_traceObjectId(0)
    , m_dword258(-1)
    , m_defaultTransformation(makeCameraIdentity()) // [CHOSEN, not recovered] invented helper for row clearing
    , m_cameraId(templ->getDefaultCameraId())
    , m_interpolatedMode(false)
    , m_explosionShakePeak(0.0f)


    , m_vector2B4(makeCameraVector(0.0f, 0.0f, 0.0f)) // [CHOSEN, not recovered] name guessed, invented helper
    , _byte2C0(false)
    , m_speedShakeTime(0.0f)
    , m_speedShakeRoll(0.0f)
    , m_unresolved2CC(0)
    , m_closeVehicles()
    , _vector2DC()
    , m_float2E8(0.0f) // [CHOSEN, not recovered] member name guessed
    , m_float2EC(0.0f) // [CHOSEN, not recovered] member name guessed

    , m_updateCameraRecoil(false)
    , m_recoilImpulseSpeed(0.0f)
    , m_recoilImpulseSize(0.0f)
    , m_explosionShakeTimeRemaining(0.0f)
    , m_explosionShakeMagnitude(1.0f)
    , m_closeVehicleShakePhaseX(0.0f)
    , m_closeVehicleShakePhaseY(0.0f)
    , m_cameraRecoilX(0.0f)
    , m_closeVehicleCheckTime(0.0f)
    , m_soldierShakeX(0.0f)
    , m_soldierShakeY(0.0f)
    , m_cameraRecoilY(0.0f)
    , m_soldierShakeRoll(0.0f)
    , m_soldierShakePitch(0.0f)
    , m_explosionShakeRoll(0.0f)
{
    setViewMode(static_cast<CameraViewMode>(1), 0, false);
    m_previousViewMode = 1;
    copyCameraVector(m_vector200, makeCameraVector(0.0f, 0.0f, -1.0f)); // [CHOSEN, not recovered] helpers stand for an assignment
    copyCameraVector(m_traceOrigin, makeCameraVector(0.0f, 0.0f, 0.0f)); // [CHOSEN, not recovered] helpers stand for an assignment
    copyCameraRows(&m_externCameraTrans.m[0], &Mat4::getIdentity().m[0]); // [CHOSEN, not recovered] helper stands for an assignment
    setCameraVector(*reinterpret_cast<Vec3*>(&m_chaseRotation), 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] helper stands for a set call
    m_chaseDistance = 0.0f;
    m_float25C = 1.0f;
}

 
 
 
void Camera::addRecoilImpulse(float speed, float size)
{
    if (m_viewMode == 1 || m_viewMode == 2)
    {
        m_updateCameraRecoil = true;
        m_recoilImpulseSpeed = speed;
        m_recoilImpulseSize = size;
        m_cameraRecoilX = 0.0f;
    }
}

 
 
 
 
 
void Camera::handleExplosion(float amount)
/* RECON: unverified 33:23439 */ {
    m_explosionShakeTimeRemaining = g_explosionShakeTime;
    m_explosionShakeMagnitude = amount;

    if (static_cast<const CameraTemplate*>(m_template)->getCameraShakeSensitivity() != 0.0f
        && amount > m_explosionShakePeak)
    {
        m_explosionShakePeak = amount;
        m_explosionShakeStartTime = g_system->getExactTime();
    }
}

namespace {
const float kTwoPi = 6.2831855f;    

 
 
class HeavyEnginePredicator : public ObjectFlagPredicator
{
public:
    explicit HeavyEnginePredicator(unsigned int flags) : ObjectFlagPredicator(flags) /* RECON: unverified */ {}
    bool predicate(IObject* object) /* RECON: unverified */ { return heavyEngine(object, 10000.0f); }    
    bool performCulling(IObject*) /* RECON: unverified */ { return true; }                              
protected:
    bool heavyEngine(IObject* object, float minimumMass)
    /* RECON: unverified */ {
        typedef object_detail::LayoutAccess L;
        IObject* const root = getRootParent(object);
        IPlayerControlObject* pco = 0;
        for (IObject* node = root; node; node = L::parent(node))
        {
            pco = static_cast<IPlayerControlObject*>(node->queryInterface(IID_IPlayerControlObject));
            if (pco)
                break;
        }
        IPhysicsNode* const physics = static_cast<IPhysicsNode*>(L::physicsNode(root));    
        if (!physics || !physics->getIsMobile())
            return false;
        if (!(physics->getMass() >= minimumMass))    
            return false;
        if (!pco || !pco->isOccupied())
            return false;
        return ObjectFlagPredicator::predicate(object);
    }
};

class HeavyEngineForcePredicator : public HeavyEnginePredicator
{
public:
    explicit HeavyEngineForcePredicator(unsigned int flags) : HeavyEnginePredicator(flags) /* RECON: unverified */ {}
    bool predicate(IObject* object) /* RECON: unverified */ { return heavyEngine(object, 2000.0f); }     
    bool performCulling(IObject*) /* RECON: unverified */ { return true; }                              
};
}  

 
 
 
void Camera::handleUpdate(float deltaTime, unsigned int flags)
/* RECON: different 33:10461 */ {
    if (flags & 4)
    {
        if (!getNetworkable())                                    
            return;
        RotationalBundle::handleUpdate(deltaTime, flags);
        return;
    }

    IPlayer* const local = playerManager->getLocalHumanPlayer();
    IPlayerControlObject* const pco = findCameraPco(this);

    if (pco && local && local == pco->getOccupingPlayer())
    {
        updateCameraRecoil(deltaTime);
        updateCameraShake(deltaTime);
    }

    m_frameTime += deltaTime;

    if (pco && local && local == pco->getOccupingPlayer())
    {
        if (m_closeVehicleCheckTime > 1.0f / g_checkCloseVehicleFreq)
        {
            updateCloseVehicleShake();
            m_closeVehicleCheckTime = 0.0f;
        }
        else
        {
            m_closeVehicleCheckTime += deltaTime;
        }
    }

    if (pco)
    {
        if (IPlayer* const occupant = pco->getOccupingPlayer())
        {
             
            if (occupant->getFreeCameraEnabled())
            {
                if (m_savedViewMode == 8)
                {
                    m_savedViewMode = getViewMode();
                    setViewMode(static_cast<CameraViewMode>(5), 0, false);
                }
            }
            else if (m_savedViewMode != 8)
            {
                setViewMode(static_cast<CameraViewMode>(m_savedViewMode), 0, false);
                m_savedViewMode = 8;
            }
        }
    }

    RotationalBundle::handleUpdate(deltaTime, flags);
}

 
void Camera::updateCameraRecoil(float deltaTime)
/* RECON: different 33:67191 */ {
    if (m_updateCameraRecoil)
    {
        m_cameraRecoilX = deltaTime * m_recoilImpulseSpeed * g_recoilSpeed + m_cameraRecoilX;
        if (m_cameraRecoilX > 1.0f)
        {
            m_updateCameraRecoil = false;
            m_cameraRecoilX = 0.0f;
        }
        const float argument = kTwoPi * m_cameraRecoilX;
        const float amplitude = m_recoilImpulseSize * g_recoilAmplitude;
        m_cameraRecoilY = sinf(argument) * amplitude;
    }
    else
    {
        m_cameraRecoilX = 0.0f;
        m_cameraRecoilY = 0.0f;
    }
}

 
 
void Camera::updateCameraShake(float deltaTime)
/* RECON: different 33:32334 */ {
    typedef object_detail::LayoutAccess L;
    IObject* const parent = L::parent(this);
    const CameraTemplate* const templ = static_cast<const CameraTemplate*>(m_template);

    IObject* const root = getRootParent(this);
    IPhysicsNode* const physics = static_cast<IPhysicsNode*>(L::physicsNode(root));
    if (physics && templ->getCameraShakeStartSpeed() > 0.0f)
    {
        const Vec3& velocity = physics->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
        const float speed = camera_shake_arithmetic::speed(velocity);
        if (((speed)>((templ->getCameraShakeStartSpeed()))))
#else
        const float speed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
        if (speed > templ->getCameraShakeStartSpeed())
#endif
        {
            m_speedShakeTime += deltaTime;
#if DEDICATED && !defined(_MSC_VER)
            const float amplitude = camera_shake_arithmetic::speedAmplitude(
                speed, templ->getCameraShakeStartSpeed(), templ->getCameraShakeMaxSpeed(), g_speedShakeAmp);
#else
            const float range = templ->getCameraShakeMaxSpeed() - templ->getCameraShakeStartSpeed();
            float scale = 1.0f;
            if (range > 0.0f)
            {
                scale = (speed - templ->getCameraShakeStartSpeed()) / range;
                if (0.0f > scale)
                    scale = 0.0f;
                else if (scale > 1.0f)
                    scale = 1.0f;
            }
#endif
#if !DEDICATED
             
            const double phase = std::fmod(static_cast<double>(((m_speedShakeTime)*(g_speedShakeFrequency))),
                                           static_cast<double>(kTwoPi));
            m_speedShakeRoll = bf2x87::sineProduct((phase), scale, g_speedShakeAmp);
#elif defined(_MSC_VER)
            const float amplitude = scale * g_speedShakeAmp;
#endif
#if DEDICATED && !defined(_MSC_VER)
             
            m_speedShakeRoll = ((float)(((sinf(fmodf(m_speedShakeTime * g_speedShakeFrequency, kTwoPi)))*((amplitude)))));
#elif DEDICATED
            m_speedShakeRoll = sinf(fmodf(m_speedShakeTime * g_speedShakeFrequency, kTwoPi)) * amplitude;
#endif
        }
        else
        {
            m_speedShakeRoll = 0.0f;
        }
    }

    const bool onFoot = parent && L::objectTemplate(parent)->getClassID() == CID_SoldierTemplate;
    if (onFoot && m_soldierShakeX > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        m_closeVehicleShakePhaseX = camera_shake_arithmetic::advancePhase(
            m_closeVehicleShakePhaseX, deltaTime, g_vehicleShakeFrequency);
#else
        m_closeVehicleShakePhaseX = deltaTime * g_vehicleShakeFrequency + m_closeVehicleShakePhaseX;
        if (m_closeVehicleShakePhaseX > 1.0f)
            m_closeVehicleShakePhaseX -= 1.0f;
#endif
#if DEDICATED && !defined(_MSC_VER)
         
        const float argument = kTwoPi * m_closeVehicleShakePhaseX;
        const float amplitude = m_soldierShakeX * g_vehicleShakeAmplitude;
        m_soldierShakeRoll = ((float)(((sinf(argument))*((amplitude)))));  
#elif !DEDICATED
         
        m_soldierShakeRoll = bf2x87::sineProduct(((kTwoPi)*(m_closeVehicleShakePhaseX)),
                                               g_vehicleShakeAmplitude, m_soldierShakeX);
#else
        m_soldierShakeRoll = sinf(kTwoPi * m_closeVehicleShakePhaseX) * (m_soldierShakeX * g_vehicleShakeAmplitude);
#endif
    }
    else
    {
        m_closeVehicleShakePhaseX = 0.0f;
        m_soldierShakeRoll = 0.0f;
    }

    const bool onFootY = parent && L::objectTemplate(parent)->getClassID() == CID_SoldierTemplate;
    if (onFootY && m_soldierShakeY > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        m_closeVehicleShakePhaseY = camera_shake_arithmetic::advancePhase(
            m_closeVehicleShakePhaseY, deltaTime, g_vehicleShakeFrequency);
#else
        m_closeVehicleShakePhaseY = deltaTime * g_vehicleShakeFrequency + m_closeVehicleShakePhaseY;
        if (m_closeVehicleShakePhaseY > 1.0f)
            m_closeVehicleShakePhaseY -= 1.0f;
#endif
#if DEDICATED && !defined(_MSC_VER)
         
        const float argument = kTwoPi * m_closeVehicleShakePhaseY;
        const float amplitude = m_soldierShakeY * g_vehicleShakeAmplitude;
        m_soldierShakePitch = ((float)(((sinf(argument))*((amplitude)))));  
#elif !DEDICATED
         
        m_soldierShakePitch = bf2x87::sineProduct(((kTwoPi)*(m_closeVehicleShakePhaseY)),
                                                g_vehicleShakeAmplitude, m_soldierShakeY);
#else
        m_soldierShakePitch = sinf(kTwoPi * m_closeVehicleShakePhaseY) * (m_soldierShakeY * g_vehicleShakeAmplitude);
#endif
    }
    else
    {
        m_closeVehicleShakePhaseY = 0.0f;
        m_soldierShakePitch = 0.0f;
    }

    if (m_explosionShakeTimeRemaining > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const camera_shake_arithmetic::ExplosionShake shake = camera_shake_arithmetic::explosionShake(
            m_explosionShakeTimeRemaining, deltaTime, g_explosionShakeTime, g_explosionShakeAmplitude,
            m_explosionShakeMagnitude, kTwoPi, g_explosionShakeFrequency);
        m_explosionShakeTimeRemaining = shake.remaining;
        m_explosionShakeRoll = ((float)(((sinf(shake.argument))*((shake.amplitude)))));
#else
        m_explosionShakeTimeRemaining -= deltaTime;
#if !DEDICATED
         
        const float progress = ((1.0f)-(((m_explosionShakeTimeRemaining)/(g_explosionShakeTime))));
        const float angle = ((((progress)*(g_explosionShakeFrequency)))*(kTwoPi));
        m_explosionShakeRoll = ((float)((((((((angle))*(((1.0f)-(progress)))))*(m_explosionShakeMagnitude)))*(g_explosionShakeAmplitude))));
#else
        const float progress = 1.0f - m_explosionShakeTimeRemaining / g_explosionShakeTime;
        const float amplitude = (1.0f - progress) * (g_explosionShakeAmplitude * m_explosionShakeMagnitude);
        m_explosionShakeRoll = sinf(progress * kTwoPi * g_explosionShakeFrequency) * amplitude;
#endif
#endif
    }
    else
    {
        m_explosionShakeTimeRemaining = 0.0f;
        m_explosionShakeRoll = 0.0f;
    }
}

 
 
 
void Camera::updateCloseVehicleShake()
/* RECON: different 33:56808 */ {
    m_soldierShakeX = 0.0f;
    m_soldierShakeY = 0.0f;
    if (static_cast<unsigned int>(m_viewMode - 1) > 1u)
        return;

    {
        HeavyEnginePredicator heavy(0x1000008);
        objectManager->getObjectsFromGrid(getAbsolutePosition(), g_vehicleShakeDistance, m_closeVehicles, &heavy);
        for (std::vector<IObject*>::iterator it = m_closeVehicles.begin(); it != m_closeVehicles.end(); ++it)
        {
            IObject* const vehicle = *it;
            if (getRootParent(this) == vehicle)
                continue;
            const Vec3& own = getAbsolutePosition();
            const Vec3& other = vehicle->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            const float strength=camera_shake_arithmetic::closeVehicleStrength(own,other,g_vehicleShakeDistance);
            if(((strength)>((m_soldierShakeX))))
                m_soldierShakeX=((float)(strength));  
#else
            const float dx = other.x - own.x, dy = other.y - own.y, dz = other.z - own.z;
            const float strength = (g_vehicleShakeDistance - sqrtf(dx * dx + dy * dy + dz * dz)) / g_vehicleShakeDistance;
            if (strength > m_soldierShakeX)
                m_soldierShakeX = strength;
#endif
        }
    }
    {
        HeavyEngineForcePredicator force(0x1000008);
        objectManager->getObjectsFromGrid(getAbsolutePosition(), g_vehicleShakeDistance, m_closeVehicles, &force);
        for (std::vector<IObject*>::iterator it = m_closeVehicles.begin(); it != m_closeVehicles.end(); ++it)
        {
            IObject* const vehicle = *it;
            if (getRootParent(this) == vehicle)
                continue;
            const Vec3& own = getAbsolutePosition();
            const Vec3& other = vehicle->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            const float strength=camera_shake_arithmetic::closeVehicleStrength(own,other,g_vehicleShakeDistance);
            if(((strength)>((m_soldierShakeY))))
                m_soldierShakeY=((float)(strength));  
#else
            const float dx = other.x - own.x, dy = other.y - own.y, dz = other.z - own.z;
            const float strength = (g_vehicleShakeDistance - sqrtf(dx * dx + dy * dy + dz * dz)) / g_vehicleShakeDistance;
            if (strength > m_soldierShakeY)
                m_soldierShakeY = strength;
#endif
        }
    }
}

 
 
void* Camera::queryInterface(unsigned int iid) const
/* RECON: different 33:59543 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<Camera*>(this);
    if (iid == IID_ICameraObject)
        return static_cast<ICameraObject*>(const_cast<Camera*>(this));
    return (iid == io::IID_IConsoleSaveable)
        ? static_cast<io::IConsoleSaveable*>(const_cast<Camera*>(this)) : 0;
}

 
void Camera::addRef() { ++m_refCount.value; } // [CHOSEN, not recovered] member of invented type
int Camera::getRef()  { return m_refCount.value; } // [CHOSEN, not recovered] member of invented type

 
 
int Camera::release()
{
    int now = m_refCount.value; // [CHOSEN, not recovered] member of invented type
    --now;
    m_refCount.value = now; // [CHOSEN, not recovered] member of invented type
    if (now == 0)
        delete this;
    return now;
}

void Camera::setCameraId(int id)          { m_cameraId = id; }
int  Camera::getCameraId()                { return m_cameraId; }
bool Camera::isActive() const             { return m_isActive; }
void Camera::setIsActive(bool active)     { m_isActive = active; }
void Camera::setInterpolatedMode(bool on) { m_interpolatedMode = on; }
void Camera::setTraceObjectId(unsigned int id) { m_traceObjectId = id; }
unsigned int Camera::getTraceObjectId()   { return m_traceObjectId; }

CameraViewMode Camera::getViewMode() const
{
    return static_cast<CameraViewMode>(m_viewMode);
}

 
bool Camera::getToggleMouseLook()
{
    return static_cast<const CameraTemplate*>(getTemplate())->getToggleMouseLook();    
}

 
 
bool Camera::getAllowDynamicLights() const
{
    if (m_viewMode == 1)                                                       
        return static_cast<const CameraTemplate*>(getTemplate())
                   ->getAllowInsideDynamicLights();                            
    return true;
}

bool Camera::getAllowDynamicSun() const
{
    if (m_viewMode == 1)                                                       
        return !static_cast<const CameraTemplate*>(getTemplate())
                    ->getAllowInsideStaticSun();                               
    return true;
}

 
 
const Vec3& Camera::getStaticSunDirection() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideStaticSunDirection();
}

const Vec3& Camera::getStaticSunColor() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideStaticSunColor();
}

const Vec3& Camera::getStaticSunDamageColor() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideStaticSunDamageColor();
}

float Camera::getInsideDamageFrequency() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideDamageFrequency();
}

float Camera::getInsideDamageThreshold() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideDamageThreshold();
}

const Vec3& Camera::getStaticSunAmbientColor() const
{
    return static_cast<const CameraTemplate*>(getTemplate())->getInsideStaticSunAmbientColor();
}

 
 
 
Mat4* Camera::getExternCameraTrans()
{
    return &m_externCameraTrans;                                               
}

 
void Camera::setExternCameraTrans(Mat4 transform)
/* RECON: different 33:16668 */ {
    assignCameraMatrix(m_externCameraTrans, transform); // [CHOSEN, not recovered] call of invented helper
}

 
void Camera::prevViewMode()
{
    setViewMode(static_cast<CameraViewMode>(m_previousViewMode), 0, false);
}

 
 
 
 
 
static inline IPlayerControlObject* findPlayerControlObject(IObject* node)
/* RECON: unverified */ {
    for (; node; node = node->getParent())
    {
        IPlayerControlObject* pco =
            static_cast<IPlayerControlObject*>(node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}
static int stub_55(int*) /* RECON: stub 33:60112 */ { int a[40]; stub_55(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_55(a); } return x+y+z; }
int Camera::getPcoId()
{
    if (m_pcoId == -1)
    {
        IPlayerControlObject* pco = findPlayerControlObject(this);
        if (pco)
            m_pcoId = pco->getPcoId();
        else
            m_pcoId = 0;
    }
    return m_pcoId;
}

 
 
void Camera::init()
{
    RotationalBundle::init();
    if (!getParent())
        return;
    m_rotatesContinuously = true;
    updateFlags(0u, 2048u);
}

 
 
 
 
bool Camera::setViewMode(CameraViewMode mode, IObject* object, bool force)
/* RECON: different 33:44356 */ {
    int m = static_cast<int>(mode);

     
    if (m_viewMode == m && !force)
        return true;

    const CameraTemplate* t = static_cast<const CameraTemplate*>(getTemplate());

    switch (m)
    {
    case 0:                                     
        m = 1;
         
    case 1:                                     
        if (!t->getCVMInside())
            return false;
        break;

    case 2:                                     
        if (!t->getCVMNose())
            return false;
        if (!serverInfo->m_block.allowNoseCam)
            return false;
        break;

    case 3:                                     
        if (!t->getCVMChase() || !serverInfo->m_block.allowExternalViews)
            return false;
        resetChaseCamera();
        break;

    case 4:                                     
        if (!t->getCVMFrontChase() || !serverInfo->m_block.allowExternalViews)
            return false;
        resetChaseCamera();
        break;

    case 5:                                     
        if (!t->getCVMFlyBy() || !serverInfo->m_block.allowExternalViews)
            return false;
        m_traceBuffer.clear();
        break;

    case 6:                                     
    {
        if (!t->getCVMTrace())
            return false;
         
        const Vec3& here = getAbsolutePosition();
        const Mat4& parentTrans = getParent()->getAbsoluteTransformation();      
        m_traceAhead.x = here.x + parentTrans.m[8]  * 20.0f;
        m_traceAhead.y = here.y + parentTrans.m[9]  * 20.0f;
        m_traceAhead.z = here.z + parentTrans.m[10] * 20.0f;
        const Vec3& again = getAbsolutePosition();       
        m_traceOrigin = again;
        m_traceBuffer.clear();
        break;
    }

    case 7:                                     
    {
        if (!t->getCVMExternTrace())
            return false;
         
        const float tx = m_externCameraTrans.m[12];
        const float ty = m_externCameraTrans.m[13];
        const float tz = m_externCameraTrans.m[14];
        if (fabsf(tx) <= 1.1920929e-7f && fabsf(ty) <= 1.1920929e-7f && fabsf(tz) <= 1.1920929e-7f)
            return false;
         
        m_traceAhead.x = tx + m_externCameraTrans.m[8]  * 20.0f;
        m_traceAhead.y = ty + m_externCameraTrans.m[9]  * 20.0f;
        m_traceAhead.z = tz + m_externCameraTrans.m[10] * 20.0f;
        break;
    }

    default:
        return false;                           
    }

     
    changeSubGeometry(static_cast<unsigned int>(m), -1);

    const int previous = m_viewMode;
    m_viewMode = m;
    m_previousViewMode = previous;                               

     
     
    IPlayerControlObject* pco = 0;
    for (IObject* node = this; node; node = node->getParent())
    {
        pco = static_cast<IPlayerControlObject*>(node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            break;
    }

    IPlayer* player = 0;
    if (pco)
    {
        player = pco->getOccupingPlayer();
    }
    else
    {
        IObject* root = getRootParent(this);
        void* projectile = root->queryInterface(IID_IProjectileObject);
        if (projectile)
            player = projectileOwner(projectile);                
        else
             
            Debug(DEBUGTYPE_6, "Game/Objects/Base/Camera.cpp", 1171, __FILE__)
                << "tl: Wanted to update fov for camera " << this
                << " but no pco, or root projectile, found";
    }

     
    if (player)
        player->setFov(0.0f, 0.0f);

     
    IObject* pcoObject = pco ? static_cast<IObject*>(pco->queryInterface(IID_IObject)) : 0;
    IPlayer* local = playerManager->getLocalHumanPlayer();
    if (pcoObject && local
        && (pcoObject == local->getVehicle() || pcoObject == local->getDefaultVehicle()))
    {
        pcoObject->handleMessage(static_cast<TemplateMessage>(28), local, false);    
        eventManager->postEvent(static_cast<EventCategory>(2), 31, this, 0.0f);
    }
    return true;
}

 
 
const Mat4& Camera::getTransformation(float deltaTime)
/* RECON: different 33:42699 */ {
#if !DEDICATED && defined(_MSC_VER)
    vehgeom::observeLocalVehicle(this);                        
#endif
    switch (m_viewMode)
    {
    case 1:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMInside(deltaTime)); // [CHOSEN, not recovered] call of invented helper
        break;
    case 2:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMNose(deltaTime)); // [CHOSEN, not recovered] call of invented helper
        break;
    case 3:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMChase(deltaTime, false)); // [CHOSEN, not recovered] call of invented helper
        break;
    case 4:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMChase(deltaTime, true)); // [CHOSEN, not recovered] call of invented helper
        break;
    case 5:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMFlyBy(deltaTime)); // [CHOSEN, not recovered] call of invented helper
        break;
    case 6:
        assignCameraMatrix(m_defaultTransformation, getTransformationCVMTrace(deltaTime)); // [CHOSEN, not recovered] call of invented helper
        break;
    default:
        assignCameraMatrix(m_defaultTransformation, getAbsoluteTransformation()); // [CHOSEN, not recovered] call of invented helper
        break;
    }

    return m_defaultTransformation;
}

 
 
 
 
 
const Mat4& Camera::getTransformationCVMInside(float)
/* RECON: different 33:66029 */ {
    assignCameraMatrix(m_defaultTransformation, getAbsoluteTransformation()); // [CHOSEN, not recovered] call of invented helper
    if (!isDedicated())
    {
        IObject* const parent = getParent();
        if (parent && parent->queryInterface(IID_IPlayerControlObject))
        {
            IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
                parent->queryInterface(IID_IPlayerControlObject));
            Mat4 animated = Mat4::getIdentity();
            if (pco->applyCameraAnimation(m_defaultTransformation, animated))
                m_defaultTransformation = animated;
        }

         
         
        const float roll = m_explosionShakeRoll + m_soldierShakeRoll
                         + m_cameraRecoilY + m_speedShakeRoll;
        if (fabsf(roll) > 1.1920929e-7f)
        {
            Mat4 rotation = Mat4::getIdentity();
            const Vec3& forward =
                *reinterpret_cast<const Vec3*>(&m_defaultTransformation.m[8]);
            setRotateAboutLine(rotation, roll, forward);
            const Mat4 previous = m_defaultTransformation;
            m_defaultTransformation.rotMult(previous, rotation);
        }

         
         
#if DEDICATED && !defined(_MSC_VER)
         
        const float ground = ((float)(cameraHeightmapCluster()->getHeightInWorldCoords(
            m_defaultTransformation.m[12], m_defaultTransformation.m[14])
            + s_insideSurfaceClearance));
#else
        const float ground = static_cast<float>(cameraHeightmapCluster()->getHeightInWorldCoords(
            m_defaultTransformation.m[12], m_defaultTransformation.m[14])
            + s_insideSurfaceClearance);
#endif
        if (ground > m_defaultTransformation.m[13])
            m_defaultTransformation.m[13] = ground;
        const float water = cameraHeightmapCluster()->getWaterLevelInWorldCoords(
            m_defaultTransformation.m[12], m_defaultTransformation.m[14]);
        if (fabsf(m_defaultTransformation.m[13] - water) < 0.025f)
            m_defaultTransformation.m[13] = water + s_insideSurfaceClearance;
    }
    return m_defaultTransformation;
}

 
 
 
 
const Mat4& Camera::getTransformationCVMNose(float)
/* RECON: different 33:33363 */ {
    Mat4 unusedIdentity = Mat4::getIdentity();                  
    (void)unusedIdentity;
    const CameraTemplate* cameraTemplate = static_cast<const CameraTemplate*>(getTemplate());
    Vec3 nosePosition = cameraTemplate->getNosePos();

    IObject* parent = getParent();
    if (parent)
        nosePosition = cameraTransformDirection(parent->getAbsoluteTransformation(), nosePosition);

    m_defaultTransformation = getAbsoluteTransformation();
    m_defaultTransformation.m[12] += nosePosition.x;
    m_defaultTransformation.m[13] += nosePosition.y;
    m_defaultTransformation.m[14] += nosePosition.z;
    return m_defaultTransformation;
}

 
 
 
const Mat4& Camera::getTransformationCVMChase(float deltaTime, bool frontChase)
/* RECON: different 33:46178 */ {
    const CameraTemplate* cameraTemplate = static_cast<const CameraTemplate*>(getTemplate());
    IObject* root = getRootParent(this);                          
    const Mat4& rootTransformation = root->getAbsoluteTransformation();

    Vec3 target(
        rootTransformation.m[12], rootTransformation.m[13], rootTransformation.m[14]
    );
    const Vec3 chaseOffset = cameraTemplate->getChaseOffset();
    if (sqrtf(cameraLengthSquared(chaseOffset)) != 0.0f)
        target = cameraTransformPoint(rootTransformation, chaseOffset);

    IObject* parent = getParent();
    bool soldierChild = parent
        && parent->getTemplate()->getClassID() == CID_SoldierTemplate;
    if (root->getTemplate()->getClassID() == CID_SoldierTemplate)
        soldierChild = false;

    float desiredDistance = cameraTemplate->getChaseDistance();
    if (desiredDistance == -1.0f || soldierChild)
    {
        float radius = root->getPhysicBoundingRadius();
        if (radius <= 2.0f)
            radius = 2.0f;
#if defined(_MSC_VER)
        else
             
             
             
            radius = root->getPhysicBoundingRadius();
#endif
        desiredDistance = radius * s_chaseDistanceScale;
    }

    const float chaseAngle = soldierChild ? 0.30000001f : cameraTemplate->getChaseAngle();
    const float directionSign = frontChase ? -1.0f : 1.0f;
    Vec3 desiredDirection(
        -rootTransformation.m[8]  * directionSign + rootTransformation.m[4] * chaseAngle,
        -rootTransformation.m[9]  * directionSign + rootTransformation.m[5] * chaseAngle,
        -rootTransformation.m[10] * directionSign + rootTransformation.m[6] * chaseAngle
    );
    cameraNormalize(desiredDirection);

    const Quat desiredRotation = {
        desiredDirection.x, desiredDirection.y, desiredDirection.z, 1.0f
    };
    float blend = deltaTime * cameraTemplate->getFollowStiffness();
#if defined(_MSC_VER)
     
     
    if (!(blend >= 0.0f))
        blend = 0.0f;
#else
    if (blend < 0.0f)
        blend = 0.0f;
#endif
    if (blend > 1.0f)
        blend = 1.0f;

    const Vec3 previousDirection(
        m_chaseRotation.x, m_chaseRotation.y, m_chaseRotation.z
    );
    if (!(cameraLengthSquared(previousDirection) <= 0.0f))  
    {
        Quat interpolated = {0.0f, 0.0f, 0.0f, 1.0f};
        interpolated.slerp(m_chaseRotation, desiredRotation, blend);
        Vec3 direction(interpolated.x, interpolated.y, interpolated.z);
        cameraNormalize(direction);
        interpolated.x = direction.x;
        interpolated.y = direction.y;
        interpolated.z = direction.z;
        m_chaseRotation = interpolated;
    }
    else
    {
        m_chaseRotation = desiredRotation;
    }

    if (!(m_chaseDistance <= 0.0f))                  
    {
        IPhysicsNode* physicsNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(root));
        if (physicsNode && s_chaseAccelerationScale != 0.0f)
        {
            const Vec3& acceleration = physicsNode->getPositionalAcceleration();
            desiredDistance -= (acceleration.x * rootTransformation.m[8]
                              + acceleration.y * rootTransformation.m[9]
                              + acceleration.z * rootTransformation.m[10])
                             * s_chaseAccelerationScale;
        }
        m_chaseDistance = m_chaseDistance * (1.0f - blend) + desiredDistance * blend;
    }
    else
    {
        m_chaseDistance = desiredDistance;
    }

    Vec3 eye(
        target.x + m_chaseRotation.x * m_chaseDistance,
        target.y + m_chaseRotation.y * m_chaseDistance,
        target.z + m_chaseRotation.z * m_chaseDistance
    );
    IHeightmapCluster* heightmap = cameraHeightmapCluster();   
#if DEDICATED && !defined(_MSC_VER)
    float minimumHeight = ((float)(heightmap->getHeightInWorldCoords(eye.x, eye.z) + 1.0f));  
#else
    float minimumHeight = static_cast<float>(heightmap->getHeightInWorldCoords(eye.x, eye.z) + 1.0f);
#endif
    const float waterHeight = heightmap->getWaterLevelInWorldCoords(eye.x, eye.z) + 1.0f;
    if (waterHeight > minimumHeight)
        minimumHeight = waterHeight;
    if (minimumHeight > eye.y)
        eye.y = minimumHeight;

    const Vec3 up(0.0f, 1.0f, 0.0f);
    calcLookAtMatrix(m_defaultTransformation, eye, target, up);
    return m_defaultTransformation;
}

 
 
const Mat4& Camera::getTransformationCVMTrace(float)
{
    IPlayerControlObject* pco = findPlayerControlObject(this); // [CHOSEN, not recovered] helper call form chosen
    IPlayer* occupant = 0;
    if (pco) // [CHOSEN, not recovered] form of occupant test chosen
        occupant = pco->getOccupingPlayer();

    IPlayer* tracePlayer = playerManager->getPlayerFromId(occupant->getTracePlayerId());
    IObject* traceObject = tracePlayer && tracePlayer->getIsAlive()
        ? tracePlayer->getVehicle() : 0;

    cameraAddVector(m_traceAhead, cameraVectorDifference(getAbsolutePosition(), m_traceOrigin)); // [CHOSEN, not recovered] calls of invented helpers

    if (traceObject
        && sqrtf(cameraLengthSquared(cameraVectorDifference( // [CHOSEN, not recovered] call of invented helper
               traceObject->getAbsolutePosition(), getAbsolutePosition()))) > 2.0f) // [CHOSEN, not recovered] distance value kept unproven
    {
        const Vec3& tracePosition = traceObject->getAbsolutePosition(); // [CHOSEN, not recovered] named local is guessed
        cameraAddVector(m_traceAhead, cameraVectorProduct( // [CHOSEN, not recovered] calls of invented helpers
            0.2f, cameraVectorDifference(tracePosition, m_traceAhead))); // [CHOSEN, not recovered] invented helper, factor kept unproven
    }
    else
    {
        Vec3 traceDirection = cameraVectorDifference(m_traceAhead, getAbsolutePosition()); // [CHOSEN, not recovered] call of invented helper
        cameraNormalize(traceDirection);

        const Vec3& forward =
            *reinterpret_cast<const Vec3*>(&getParent()->getAbsoluteTransformation().m[8]);
        const float alignment = forward.x * traceDirection.x
                              + forward.y * traceDirection.y
                              + forward.z * traceDirection.z;
        if (fabsf(alignment) > 0.89999998f) // [CHOSEN, not recovered] limit value kept unproven
        {
            copyCameraVector(m_traceAhead, cameraVectorSum(getAbsolutePosition(), vec3Scaled( // [CHOSEN, not recovered] calls of invented helpers
                *reinterpret_cast<const Vec3*>(&getParent()->getAbsoluteTransformation().m[8]),
                20.0f))); // [CHOSEN, not recovered] distance value kept unproven
        }
        else
        {
            const Vec3 lookPosition = cameraVectorSum(getAbsolutePosition(), vec3Scaled( // [CHOSEN, not recovered] local name guessed, invented helpers
                *reinterpret_cast<const Vec3*>(&getParent()->getAbsoluteTransformation().m[8]),
                20.0f)); // [CHOSEN, not recovered] distance value kept unproven
            cameraAddVector(m_traceAhead, cameraVectorProduct( // [CHOSEN, not recovered] calls of invented helpers
                0.1f, cameraVectorDifference(lookPosition, m_traceAhead))); // [CHOSEN, not recovered] invented helper, factor kept unproven
        }
    }

    const Vec3& up = // [CHOSEN, not recovered] named local reference is guessed
        *reinterpret_cast<const Vec3*>(&getParent()->getAbsoluteTransformation().m[4]);
    calcLookAtMatrix(m_defaultTransformation, getAbsolutePosition(), m_traceAhead, up);
    m_traceOrigin.set(m_defaultTransformation.m[12], m_defaultTransformation.m[13], // [CHOSEN, not recovered] form of set call chosen
                      m_defaultTransformation.m[14]);
    return m_defaultTransformation;
}

 
 
 
const Mat4& Camera::getTransformationCVMFlyBy(float)
/* RECON: different 33:20584 */ {
    if (!getParent() || !m_recordingValid)
        return m_defaultTransformation;

    IObject* root = getRootParent(this);                          
    const Mat4& rootTransformation = root->getAbsoluteTransformation();
    const float radius = root->getPhysicBoundingRadius();
    Vec3 motion(
        rootTransformation.m[8]  * (radius * 1.2f),
        rootTransformation.m[9]  * (radius * 1.2f),
        rootTransformation.m[10] * (radius * 1.2f)
    );

    const Vec3& cameraPosition = getAbsolutePosition();
    IPhysicsNode* physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));
    if (physicsNode)
    {
        const Vec3& speed = physicsNode->getPositionalSpeed();
        motion.x += speed.x * 0.30000001f;
        motion.y += speed.y * 0.30000001f;
        motion.z += speed.z * 0.30000001f;
    }

    const float scale = 0.40000001f * m_float1BC;
    Vec3 nextPosition(
        cameraPosition.x + motion.x * scale,
        cameraPosition.y + motion.y * scale,
        cameraPosition.z + motion.z * scale
    );

    IHeightmapCluster* heightmap = cameraHeightmapCluster();      
    const float waterHeight = heightmap->getWaterLevelInWorldCoords(
        nextPosition.x, nextPosition.z) + 1.0f;
    if (waterHeight > nextPosition.y)
        nextPosition.y = waterHeight;

    writeFrame(nextPosition, 60.0f * m_float1BC);
    viewFrame();

     
#if DEDICATED && !defined(_MSC_VER)
     
    const float terrainHeight = ((cameraHeightmapCluster()->getHeightInWorldCoords(
        m_defaultTransformation.m[12], m_defaultTransformation.m[14]))+((0.5f)));
    if (((terrainHeight)>((m_defaultTransformation.m[13]))))
#else
    const float terrainHeight = static_cast<float>(cameraHeightmapCluster()->getHeightInWorldCoords(
        m_defaultTransformation.m[12], m_defaultTransformation.m[14]) + 0.5f);
    if (terrainHeight > m_defaultTransformation.m[13])
#endif
    {
#if DEDICATED && !defined(_MSC_VER)
        m_defaultTransformation.m[13] = ((float)(terrainHeight));  
#else
        m_defaultTransformation.m[13] = terrainHeight;
#endif
        const Vec3 adjustedPosition(
            m_defaultTransformation.m[12],
            m_defaultTransformation.m[13],
            m_defaultTransformation.m[14]
        );
        const Vec3 up(0.0f, 1.0f, 0.0f);
        calcLookAtMatrix(m_defaultTransformation, adjustedPosition, cameraPosition, up);
    }
    return m_defaultTransformation;
}

 
 
 
void Camera::writeFrame(const Vec3& position, float interval)
{
    Frame frame;
    if (m_traceBuffer.empty() || !(m_frameTime < m_traceBuffer.front().time + interval))
    {
        setCameraVector(frame.position, position.x, position.y, position.z); // [CHOSEN, not recovered] helper stands for a set call
        frame.time = m_frameTime;
        m_traceBuffer.insert(m_traceBuffer.end(), frame);
    }
}

 
 
Vec3 Camera::readFrame()
/* RECON: different 33:22737 */ {
    Vec3 result;
    Vec3 currentPosition;

    if (m_traceBuffer.empty())
        Debug(DEBUGTYPE_6, "Game/Objects/Base/Camera.cpp", 410, "")
            << "trace buffer size 0.";

    std::list<Frame>::iterator frame = m_traceBuffer.begin();
    std::list<Frame>& buffer = m_traceBuffer;
    while (frame != m_traceBuffer.end())
    {
        std::list<Frame>::iterator next = frame;
        ++next;
        if (next == m_traceBuffer.end() || next->time >= m_frameTime)
            break;
        buffer.erase(m_traceBuffer.begin());
        frame = m_traceBuffer.begin();
    }

    readCameraVector(currentPosition, frame->position.x, frame->position.y, frame->position.z);
    const float currentTime = frame->time;
    ++frame;
    if (frame == m_traceBuffer.end())
        return Vec3(currentPosition.x, currentPosition.y, currentPosition.z);

    readCameraVector(result, frame->position.x, frame->position.y, frame->position.z);
    float blend = (m_frameTime - currentTime) / (frame->time - currentTime);
    if (blend < 0.0f)
        blend = 0.0f;                                          
    const float inverseBlend = 1.0f - blend;
    currentPosition.set(currentPosition.x * inverseBlend,
                        currentPosition.y * inverseBlend,
                        currentPosition.z * inverseBlend);
    result.set(result.x * blend, result.y * blend, result.z * blend);
    result.set(result.x + currentPosition.x,
               result.y + currentPosition.y,
               result.z + currentPosition.z);
    return Vec3(result.x, result.y, result.z);
}

 
 
void Camera::viewFrame()
{
    Vec3 framePosition;
    Vec3 currentPosition;
    Vec3 direction;

    framePosition = readFrame();
    currentPosition.set(&getAbsolutePosition().x); // [CHOSEN, not recovered] set call stands for an assignment

    if (m_viewMode == 3 || m_viewMode == 4)
    {
        const float radius = getRootParent(this)->getPhysicBoundingRadius() * 1.2f; // [CHOSEN, not recovered] factor value kept unproven
        const Vec3& offset = cameraFrameDirection(currentPosition, framePosition); // [CHOSEN, not recovered] named reference, guessed helper
        direction.set(&offset.x); // [CHOSEN, not recovered] set call stands for an assignment
        const float length = sqrtf(cameraLengthSquared(direction));
        if (length > 0.01) // [CHOSEN, not recovered] limit value kept unproven
        {
            cameraSetVectorLength(direction, radius);
        }
        else
        {
            const Mat4& transformation = getAbsoluteTransformation();
            const Vec3& forward =
                *reinterpret_cast<const Vec3*>(&transformation.m[8]);
            const Vec3& backward = cameraScaledVector( // [CHOSEN, not recovered] named reference is guessed
                Vec3(-forward.x, -forward.y, -forward.z), radius);
            direction.set(&backward.x); // [CHOSEN, not recovered] set call stands for an assignment
        }
        const Vec3& moved = Vec3( // [CHOSEN, not recovered] named reference is guessed
            currentPosition.x + direction.x,
            currentPosition.y + direction.y,
            currentPosition.z + direction.z);
        framePosition.set(&moved.x); // [CHOSEN, not recovered] set call stands for an assignment
    }
    else
    {
        const Vec3& offset = cameraFrameDirection(currentPosition, framePosition); // [CHOSEN, not recovered] named reference, guessed helper
        direction.set(&offset.x); // [CHOSEN, not recovered] set call stands for an assignment
    }

    cameraScaleVector(direction, -1.0f); // [CHOSEN, not recovered] factor value kept unproven
    calcLookAtMatrix(m_defaultTransformation, Vec3(0.0f, 0.0f, 0.0f), // [CHOSEN, not recovered] constants zero and one kept
                     direction, Vec3(0.0f, 1.0f, 0.0f));
    Vec3& translation = *reinterpret_cast<Vec3*>(&m_defaultTransformation.m[12]); // [CHOSEN, not recovered] named reference is guessed
    translation = framePosition;
}

float Camera::getActiveFOV() const
{
    const CameraTemplate* t = static_cast<const CameraTemplate*>(getTemplate());
    if (m_viewMode == 1)                      
        return t->getInsideFOV();             
    return t->getWorldFOV();                  
}

 
 
void Camera::changeSubGeometry(unsigned int viewMode, int subGeom)
/* RECON: different 33:22232 */ {
    const CameraTemplate* templ = static_cast<const CameraTemplate*>(getTemplate());

     
    IPlayerControlObject* pco = 0;
    for (IObject* node = this; node; node = node->getParent())
    {
        pco = static_cast<IPlayerControlObject*>(node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (!pco)
        return;

     
    IPlayer* local = playerManager->getLocalHumanPlayer();
    if (!local)
        return;

     
    IPlayer* occupant = pco->getOccupingPlayer();
#if !DEDICATED && defined(_MSC_VER)
     
    const bool traceCsg = vehgeom::enabled();
    IObject* const tracePco = traceCsg
        ? static_cast<IObject*>(pco->queryInterface(IID_IObject)) : 0;
    if (traceCsg && vehgeom::budget())
    {
        std::fprintf(stderr,
            "[VEHGEOM-CSG] call camera=%s mode(arg)=%u subGeom(arg)=%d cameraMode=%d pco=%s "
            "occupant=%p local=%p camTemplate cockpitSubGeom=%d cockpitLod=%d pco cockpitSubGeom=%d "
            "cockpitLod=%d CVMInside=%d\n",
            vehgeom::templateName(static_cast<IObject*>(this)), viewMode, subGeom, m_viewMode,
            vehgeom::templateName(tracePco),
            static_cast<void*>(occupant), static_cast<void*>(local), templ->getCockpitSubGeom(),
            templ->getCockpitLod(), pco->getCockpitSubGeom(), pco->getCockpitLod(),
            templ->getCVMInside() ? 1 : 0);
        std::fflush(stderr);
    }
    if (traceCsg && occupant && occupant != local && vehgeom::budget())
    {
        std::fprintf(stderr, "[VEHGEOM-CSG] skipped: the occupant is not the local player\n");
        std::fflush(stderr);
    }
#endif
    if (occupant)
    {
        if (occupant != local)
            return;
    }
    else
    {
        subGeom = 3;                      
    }

    IObject* pcoObject = static_cast<IObject*>(pco->queryInterface(IID_IObject));

     
    void* vehicleGeom = object_detail::LayoutAccess::geometry(pcoObject);           
    if (!vehicleGeom)
        vehicleGeom = object_detail::LayoutAccess::geometry(getRootParent(this));

#if !DEDICATED && defined(_MSC_VER)
    if (traceCsg && (!vehicleGeom || geomSubGeometryCount(vehicleGeom) <= 1) && vehgeom::budget())
    {
        std::fprintf(stderr, "[VEHGEOM-CSG] skipped: vehicle geometry %p has %d sub-geometries\n",
                     vehicleGeom, vehicleGeom ? geomSubGeometryCount(vehicleGeom) : -1);
        std::fflush(stderr);
    }
#endif
     
    if (!vehicleGeom || geomSubGeometryCount(vehicleGeom) <= 1)
        return;

    std::vector<void*> geometries;
    geometries.push_back(vehicleGeom);

     
    if (pcoObject->getTemplate()->getClassID() != CID_SoldierTemplate)
    {
        std::vector<IObject*>* weapons = static_cast<std::vector<IObject*>*>(pco->getWeapons());
        for (std::vector<IObject*>::iterator w = weapons->begin(); w != weapons->end(); ++w)
        {
            void* g = object_detail::LayoutAccess::geometry(*w);
            if (g && geomSubGeometryCount(g) > 1)
                geometries.push_back(g);
        }
    }

     
    for (std::vector<void*>::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        void* g = *it;
#if !DEDICATED && defined(_MSC_VER)
         
        const int traceGeomBefore = traceCsg ? vehgeom::geomIndex(g) : 0;
        const int traceLodBefore  = traceCsg ? vehgeom::lodIndex(g) : 0;
#endif

        if (subGeom == -1)
        {
             
            if (viewMode > 1)
            {
                geomSetSubGeometry(g, 1);
                geomSetLod(g, -1);
            }
            else
            {
                int sub = templ->getCockpitSubGeom();                  
                if (sub == -1)
                    sub = pco->getCockpitSubGeom();
                geomSetSubGeometry(g, sub);

                int lod = templ->getCockpitLod();                      
                if (lod == -1)
                    lod = pco->getCockpitLod();
                geomSetLod(g, lod);
            }
        }
        else if (subGeom == 2)
        {
             
            if (templ->getCVMInside())
            {
                geomSetSubGeometry(g, pco->getCockpitSubGeom());
                geomSetLod(g, pco->getCockpitLod());
            }
            else
            {
                geomSetSubGeometry(g, 1);
                geomSetLod(g, -1);
            }
        }
        else if (subGeom == 3)
        {
            geomSetSubGeometry(g, 1);
            geomSetLod(g, -1);
        }
         
#if !DEDICATED && defined(_MSC_VER)
        if (traceCsg && vehgeom::budget())
        {
            std::fprintf(stderr,
                "[VEHGEOM-CSG] geometry=%p %s count=%d geom %d->%d lod %d->%d (subGeom used=%d)\n",
                g, g == vehicleGeom ? "vehicle" : "weapon", geomSubGeometryCount(g),
                traceGeomBefore, vehgeom::geomIndex(g), traceLodBefore, vehgeom::lodIndex(g), subGeom);
            std::fflush(stderr);
        }
#endif
    }
}

 
void Camera::resetChaseCamera()
/* RECON: different 33:60112 */ {
    setCameraVector(*reinterpret_cast<Vec3*>(&m_chaseRotation), 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] helper stands for a set call
    m_chaseDistance = 0.0f;                       
    assignCameraMatrix(m_defaultTransformation, getAbsoluteTransformation()); // [CHOSEN, not recovered] call of invented helper
    setCameraVector(m_traceOrigin, m_defaultTransformation.m[12], // [CHOSEN, not recovered] helper stands for a set call
                    m_defaultTransformation.m[13], m_defaultTransformation.m[14]);
}

 
 
void Camera::disableCachedObject()
{
    resetCameraView(true);
    RotationalBundle::disableCachedObject();
}

void Camera::resetCameraView(bool force)
/* RECON: different 33:12425 */ {
    m_traceBuffer.clear();

    if (!setViewMode(static_cast<CameraViewMode>(1), 0, force))
        toggleViewMode(this, true);               

    m_previousViewMode = 1;
    reinterpret_cast<int&>(m_vector200.x) = 0; // [CHOSEN, not recovered] integer store kept as before
    m_vector200.z = -1.0f; // [CHOSEN, not recovered] member name guessed
    reinterpret_cast<int&>(m_vector200.y) = 0; // [CHOSEN, not recovered] integer store kept as before
    static_cast<Mat4&>(m_externCameraTrans) = Mat4::getIdentity(); // [CHOSEN, not recovered] cast for invented member type

    resetChaseCamera();
}

 
 
 
void Camera::updateCameraView(bool force)
/* RECON: different 33:36317 */ {
    m_traceBuffer.clear();

    if (!setViewMode(static_cast<CameraViewMode>(m_viewMode), 0, force))
        toggleViewMode(this, true);

    reinterpret_cast<int&>(m_vector200.x) = 0; // [CHOSEN, not recovered] integer store kept as before
    m_vector200.z = -1.0f; // [CHOSEN, not recovered] member name guessed
    reinterpret_cast<int&>(m_vector200.y) = 0; // [CHOSEN, not recovered] integer store kept as before
    static_cast<Mat4&>(m_externCameraTrans) = Mat4::getIdentity(); // [CHOSEN, not recovered] cast for invented member type
    resetChaseCamera();
}


 
 
void Camera::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                               float dt, unsigned int flags)
/* RECON: different 33:66680 */ {
    if (m_viewMode == 6)                                      
        return;

    const CameraTemplate* t = static_cast<const CameraTemplate*>(getTemplate());
    if (!t->getToggleMouseLook())                             
    {
        RotationalBundle::handlePlayerInput(player, input, dt, flags);
        return;
    }

     
    bool lookHeld = false;
    if ((input.mappingFlags >> io::PIMouseLook) & 1ull)
        lookHeld = (input.inputs[io::PIMouseLook] > 0.5f);

    if (lookHeld)
    {
        RotationalBundle::handlePlayerInput(player, input, dt, flags);
        return;
    }

     
    m_currentRotationalSpeed.x = 0.0f;
    m_currentRotationalSpeed.y = 0.0f;
    m_currentRotationalSpeed.z = 0.0f;
    m_rotationInput.x = 0.0f;                                 
    m_rotationInput.y = 0.0f;
    m_rotationInput.z = 0.0f;

    const float oldX = m_currentRotation.x;
    const float oldY = m_currentRotation.y;
    const float oldZ = m_currentRotation.z;

    m_currentRotation.x = oldX * 0.75f;                       
    m_currentRotation.y = oldY * 0.75f;
    m_currentRotation.z = oldZ * 0.75f;

    const bool settled = fabsf(m_currentRotation.x - oldX) <= 1.1920929e-7f
                      && fabsf(m_currentRotation.y - oldY) <= 1.1920929e-7f
                      && fabsf(m_currentRotation.z - oldZ) <= 1.1920929e-7f;

    if (!settled)
        setState();                                           
}

 
 
void Camera::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
{
    const int m = static_cast<int>(message);
    if (m == 2)
    {
        m_savedViewMode = 8;                                           
        if (player)
        {
            if (!player->getIsAIPlayer())                         
            {
                setRecordingValid(true);
                resetChaseCamera();
            }
            if (player == playerManager->getLocalHumanPlayer())   
                changeSubGeometry(0, 2);
        }
    }
    else if (m == 3)
    {
        setRecordingValid(false);                                 
        if (player && player == playerManager->getLocalHumanPlayer())
            changeSubGeometry(0, 3);
    }
    RotationalBundle::handleMessage(message, player, flag);
}

 
 
 
void Camera::setRecordingValid(bool valid)
{
    m_recordingValid = valid;                                     
    if (valid)
        m_traceBuffer.clear();                                    
}

}  
}  
}  
/* RECON: missing 33:12069 dice::hfe::world::RotationalBundle::getCurrentRotation */
/* RECON: missing 33:16449 dice::hfe::world::ICameraObject::allowCameraModeCycle */
/* RECON: missing 33:16873 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_Camera.cppmBRwFb::HeavyEngineForcePredicator::performCulling */
/* RECON: missing 33:18245 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_Camera.cppmBRwFb::HeavyEnginePredicator::predicate */
/* RECON: missing 33:19286 std::vector::_M_insert_aux */
/* RECON: missing 33:30568 dice::hfe::world::RotationalBundle::getCurrentRotationalSpeed */
/* RECON: missing 33:31389 _ZThn8_N4dice3hfe5world14CameraTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:32996 dice::hfe::world::CameraTemplate::~CameraTemplate */
/* RECON: missing 33:42172 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_Camera.cppmBRwFb::HeavyEnginePredicator::performCulling */
/* RECON: missing 33:50502 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_Camera.cppmBRwFb::HeavyEngineForcePredicator::predicate */
/* RECON: missing 33:52381 dice::hfe::world::RotationalBundle::setCurrentRotationalSpeed */
/* RECON: missing 33:59711 dice::hfe::world::CameraTemplate::~CameraTemplate */
/* RECON: missing 33:60795 dice::hfe::world::CameraTemplate::getClassID */
/* RECON: missing 33:61383 dice::hfe::world::CameraTemplate::createObject */
/* RECON: missing 33:65571 dice::hfe::world::ICameraObject::isOverheadCamera */
/* RECON: missing 33:67672 dice::hfe::world::RotationalBundle::setCurrentRotation */
/* RECON: missing 33:68036 dice::hfe::world::CameraTemplate::queryImplementation */
