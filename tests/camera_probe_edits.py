"""Source hypotheses for the camera probes in the dedicated C++98 unit."""


def apply(sources):
    name = 'Game/Objects/Base/Camera.cpp'
    text = sources[name]

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError('expected one camera pattern '+old)
        text = text.replace(old, new)

    def body(marker, code):
        start = text.index('\n{', text.index(marker))
        end = text.index('\n}', start)+2
        replace(text[start:end], '\n{\n'+code+'\n}')

    # The parent-dependent path also stores a byte in RotationalBundle.
    replace('    updateFlags(0u, 2048u);', '''    m_rotatesContinuously = true;
    updateFlags(0u, 2048u);''')

    # The executable defines a strong function, absent from the inline-only unit.
    header = 'Game/Objects/CameraTemplate.h'
    inline = 'void setHasTarget(bool value) { m_hasTarget = value; }'
    if sources[header].count(inline) != 1:
        raise ValueError('missing inline camera setter')
    sources[header] = sources[header].replace(inline, 'void setHasTarget(bool value);')
    replace('} // namespace world', '''void CameraTemplate::setHasTarget(bool value)
{
    m_hasTarget = value;
}

} // namespace world''')

    # The expression order and the write through the reference affect x87 rounding.
    body('void implicitEulerSpring(', '''    const float force = stiffness * initialPosition - damping * initialVelocity;
    const float coefficient = stiffness - damping * initialVelocity;
    const float derivative = stiffness * initialPosition - damping;
    velocity = (force + dt * coefficient * initialVelocity) * dt /
               (1.0f - derivative * dt - dt * dt * coefficient);
    position = dt * (initialVelocity + velocity);''')

    # File-local tuning references in linked order. The static initializer
    # also registers an integer option between recoil and explosion settings.
    replace('#include "Camera.h"', '#include "Camera.h"\n#include "../../Utility/Vars.h"')
    first = text.index('// ELF `_ZN4dice3hfe5world20g_explosionShakeTimeE')
    last = text.index('inline float cameraLengthSquared')
    replace(text[first:last], '''static const float& g_cam_dist = 2.0f;
static const float& g_acc = 0.0f;
static const float& g_vehicleShakeFrequency = 10.0f;
static const float& g_vehicleShakeDistance = 7.0f;
static const float& g_vehicleShakeAmplitude = 0.2f;
static const float& g_recoilAmplitude = 0.6f;
static const float& g_recoilSpeed = 1.0f;
static int* g_recoilType = Vars::getInt("camera-recoil-type", 0);
static const float& g_explosionShakeTime = 0.6f;
static const float& g_explosionShakeAmplitude = 2.0f;
static const float& g_explosionShakeFrequency = 7.0f;
static const float& g_checkCloseVehicleFreq = 1.0f;
static const float& g_speedShakeAmp = 0.5f;
static const float& g_speedShakeFrequency = 40.0f;
static const float& g_insideVehicleMod = 5.0f;
static const float& g_snapSurfaceYOffset = 0.09f;

extern IBase* heightmapCluster;

namespace {
''')
    text = text.replace('s_chaseDistanceScale', 'g_cam_dist')
    text = text.replace('s_chaseAccelerationScale', 'g_acc')
    text = text.replace('s_insideSurfaceClearance', 'g_snapSurfaceYOffset')
    body('void Camera::updateCameraRecoil(', '''    if (m_updateCameraRecoil) {
        m_cameraRecoilX += deltaTime * m_recoilImpulseSpeed * g_recoilSpeed;
        if (m_cameraRecoilX > 1.0f) {
            m_updateCameraRecoil = false;
            m_cameraRecoilX = 0.0f;
        }
        const float phase = 6.2831855f * m_cameraRecoilX;
        const float amplitude = m_recoilImpulseSize * g_recoilAmplitude;
        m_cameraRecoilY = amplitude * sinf(phase);
    } else {
        m_cameraRecoilX = 0.0f;
        m_cameraRecoilY = 0.0f;
    }''')
    sources[name] = text
