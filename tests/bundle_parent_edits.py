"""C++98 additions to the ordered snapshot for the full RotationalBundle unit."""

import object_parent_edits
import prepare_game


# The ordered snapshot uses native library calls in place of the reference
# transcendental emulator. Follow that same hypothesis for the missing asin.
_EDITS = {
    'Game/Objects/Game/RotationalBundle.cpp': (
        ('bf2x87::libAsinf(', '::asinf('),
        ('auto v=smooth_in_out(', 'SmoothingResult v=smooth_in_out('),
        ('const rotation_axis_arithmetic::Settings settings{',
         'const rotation_axis_arithmetic::Settings settings = {'),
        # Vec3 in the ordered snapshot has a default and a three-float constructor.
        ('const Vec3 local{store(lx),store(ly),store(lz)};',
         'const Vec3 local(store(lx),store(ly),store(lz));'),
        ('const Vec3 acceleration{store(mul(lx,inverseDt)),store(mul(ly,inverseDt)),store(mul(inverseDt,lz))};',
         'const Vec3 acceleration(store(mul(lx,inverseDt)),store(mul(ly,inverseDt)),store(mul(inverseDt,lz)));'),
        ('static Vec3 regulate = {};', 'static Vec3 regulate;'),
    ),
    'Math/SmoothingArithmetic.h': (
        ('using SmoothingResult=bf2x87::Real;', 'typedef bf2x87::Real SmoothingResult;'),
    ),
}


def adapt(raw, name):
    """Specialize the pinned input without changing any shared ordered files."""
    if name == 'Physics/DragArithmetic.h':
        return object_parent_edits.adapt(raw, name)
    text = raw[name]
    for before, after in _EDITS.get(name, ()):
        if text.count(before) != 1:
            raise ValueError('unexpected RotationalBundle input in ' + name + ': ' + before)
        text = text.replace(before, after)
    result = prepare_game.adapt({name: text}, name)
    if name == 'Game/Objects/Game/RotationalBundle.cpp':
        accessors = prepare_game.lines(raw[name], (625, 626))
        if 'RotationalBundle::getTransform(' not in accessors or 'RotationalBundle::getVelocity(' not in accessors \
                or result.count(accessors) != 1:
            raise ValueError('RotationalBundle accessors changed')
    return result
