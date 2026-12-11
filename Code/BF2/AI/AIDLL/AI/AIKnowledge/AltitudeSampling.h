// Shared selective stores in the three information altitude samplers.
#ifndef BF2_AI_ALTITUDESAMPLING_H
#define BF2_AI_ALTITUDESAMPLING_H
#include "../../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace ai {
// ELF 002D9BCC..002D9C82, 002DC34F..002DC402, 002DC9CE..002DCA9C.
// Query the start and then the second step onward, retaining the final selected altitude.
template<class Query>
CoordinateScalar sampleInformationAltitude(const Vec3& direction, float length, Vec3 probe,
                                           float divisor, Query query)
{
    using bf2x87::wide;
    using R = bf2x87::Real;
    R lowest = wide(query(probe));
    const R fraction = wide(1.0f) / wide(divisor);
    const R dx = wide(direction.x) * fraction, dy = wide(direction.y) * fraction,
            dz = wide(direction.z) * fraction;
    const Vec3 step = {static_cast<float>(dx), static_cast<float>(dy), static_cast<float>(dz)};
    R travelled = wide(length) / wide(divisor);
    const float storedStep = static_cast<float>(travelled);
    probe.x = static_cast<float>(dx + wide(probe.x));
    probe.y = static_cast<float>(dy + wide(probe.y));
    probe.z = static_cast<float>(dz + wide(probe.z));
    if (wide(length) > travelled)
    {
        do
        {
            probe.x = static_cast<float>(wide(step.x) + wide(probe.x));
            probe.y = static_cast<float>(wide(step.y) + wide(probe.y));
            probe.z = static_cast<float>(wide(step.z) + wide(probe.z));
            const float previous = static_cast<float>(lowest);
            const float distance = static_cast<float>(travelled);
            const R altitude = wide(query(probe));
            travelled = wide(distance) + wide(storedStep);
            lowest = altitude > wide(previous) ? wide(previous) : altitude;
        }
        while (wide(length) > travelled);
    }
    return static_cast<CoordinateScalar>(lowest);
}
}}}
#endif
#endif
