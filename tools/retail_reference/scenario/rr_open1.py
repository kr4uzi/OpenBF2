# Admin module for the server scenario variant "open1" (Python 2.3: no generators, no sets, no
# sorted(), no decorators). scenario_server.py --variant open1 mounts it in place of
# rr_scenario.py, so the base and coop traces stay as they are.
#
# It sets and reads back the console commands of the first server work batch with values that
# show the argument type (bool, int, float, enum name), the range and the activity condition:
# objectTemplate.accumulate / remoteEngineInput / animation.loopingFire (they act on the active
# object template, so the module creates a firearm with an animation component and an engine and
# switches between them), combatAreaManager.addVehicleDamage / addVehicleTimer (vehicle category
# names and numbers), renderer.listScreenModes / screenMode (no renderer on the dedicated
# server), CollisionCheck.checkStaticCollisionMeshes (last: it walks the loaded level), and the
# console's PunkBuster pre-dispatch hook (PB_ commands with PunkBuster off).
#
# The retail server crashes (SIGSEGV) inside CollisionCheck.checkStaticCollisionMeshes, so that
# command comes last, once per run, with the argument from rr_out/params (collision=<arg>, written
# by scenario_server.py per variant); main=0 skips the main block for the runs that only exist to
# try another collision-check argument.
#
# The module imports nothing but host and sys, like rr_scenario.py: with "import os" (at module
# level, or later inside update()) the retail server stopped calling update() or hung in the
# import, in five of six runs (cause not investigated).
#
# Record format as in rr_scenario.py: rr_out/scenario.log, one line per record,
#     <record number> TAB <kind> TAB <name> TAB <repr of the value>
# Steps advance on game status changes only. A first block runs from init(), before the first
# level is loaded; the main block runs once the first round is playing; then the server quits.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5

BOOT_COMMANDS = [
    'renderer.listScreenModes', 'renderer.screenMode',
    'combatAreaManager.damage', 'combatAreaManager.addVehicleDamage 0 0.5',
    'combatAreaManager.addVehicleTimer 0 0.5',
    'objectTemplate.accumulate', 'objectTemplate.remoteEngineInput',
    'objectTemplate.animation.loopingFire',
]


def set_get(name, values):
    out = [name]
    for value in values:
        out.append('%s %s' % (name, value))
        out.append(name)
    return out


def vehicle_method(name):
    out = []
    for args in ['0 0.5', '1 2', 'Land 1', 'VCAir 1.5', 'Helicopter -1', 'Sea 0',
                 'NoVehicleCategory 3', 'VCNoVehicleCategory 3', '4 1', '99 1', '-1 1',
                 'land 1', 'abc 1', '0 abc', '0 1e40', '0', '0 1 2']:
        out.append('%s %s' % (name, args))
    out.append(name)
    return out


LOOPING = 'objectTemplate.animation.loopingFire'
ACCUMULATE = 'objectTemplate.accumulate'
REMOTE = 'objectTemplate.remoteEngineInput'

MAIN_COMMANDS = (
    # PunkBuster pre-dispatch hook: true for every PB_ command (consumed), false otherwise.
    ['pb_sv_ver', 'PB_SV_VER', 'pb_cl_ver', 'pb_', 'pb', 'pbsv_ver', 'pb_sv_'] +
    # No renderer object on the dedicated server.
    ['renderer.listScreenModes', 'renderer.listScreenModes extra', 'renderer.screenMode',
     'renderer.screenMode 1', 'renderer.screenMode'] +
    # Combat area: the two methods take (VehicleCategory, float) and have no getter; the
    # neighbouring properties are read before and after.
    ['combatAreaManager.use', 'combatAreaManager.damage', 'combatAreaManager.timeAllowedOutside'] +
    vehicle_method('combatAreaManager.addVehicleDamage') +
    vehicle_method('combatAreaManager.addVehicleTimer') +
    ['combatAreaManager.damage', 'combatAreaManager.timeAllowedOutside'] +
    # Object template properties with whatever template the level load left active.
    [ACCUMULATE, REMOTE, LOOPING] +
    # A firearm: not an engine, no animation component yet.
    ['ObjectTemplate.create GenericFireArm rr_open_gun',
     ACCUMULATE, ACCUMULATE + ' 1', REMOTE, REMOTE + ' 3', LOOPING, LOOPING + ' 1',
     'ObjectTemplate.createComponent DefaultAnimationComp'] +
    set_get(LOOPING, ['1', '0', '0.5', '2', '-1', '1e-30', '-0', 'true', 'abc', '0', '1 2']) +
    # An engine: accumulate (bool console argument over a float template value) and
    # remoteEngineInput (int, range 0..64).
    ['ObjectTemplate.create Engine rr_open_engine', LOOPING] +
    set_get(ACCUMULATE, ['1', '0', '0.5', 'true', '2', '-1', 'abc', '1', '0 1']) +
    set_get(REMOTE, ['5', '64', '65', '-1', '0', '2.7', 'abc', '12', '2147483648', '63 1']) +
    # Back and forth: each value stays with its template.
    ['ObjectTemplate.active rr_open_gun', LOOPING, ACCUMULATE, REMOTE,
     'ObjectTemplate.active rr_open_engine', ACCUMULATE, REMOTE, LOOPING] +
    # Two templates per property with different values, switched repeatedly: an implementation
    # that kept one value per property instead of per template fails here.
    ['ObjectTemplate.create Engine rr_open_engine2', ACCUMULATE + ' 0', REMOTE + ' 7',
     'ObjectTemplate.active rr_open_engine', ACCUMULATE + ' 1', REMOTE + ' 33',
     'ObjectTemplate.active rr_open_engine2', ACCUMULATE, REMOTE,
     'ObjectTemplate.active rr_open_engine', ACCUMULATE, REMOTE,
     'ObjectTemplate.active rr_open_engine2', ACCUMULATE, REMOTE,
     'ObjectTemplate.create GenericFireArm rr_open_gun2',
     'ObjectTemplate.createComponent DefaultAnimationComp', LOOPING + ' 1',
     'ObjectTemplate.active rr_open_gun', LOOPING + ' 0',
     'ObjectTemplate.active rr_open_gun2', LOOPING,
     'ObjectTemplate.active rr_open_gun', LOOPING,
     'ObjectTemplate.active rr_open_gun2', LOOPING] +
    # Unparsable text right after a nonzero value: the failed parse keeps the previous converted
    # argument (a function static), which the executor then stores again.
    ['ObjectTemplate.active rr_open_gun', LOOPING + ' 2', LOOPING + ' true', LOOPING,
     LOOPING + ' 0', LOOPING + ' abc', LOOPING,
     'ObjectTemplate.active rr_open_engine', ACCUMULATE + ' 1', ACCUMULATE + ' abc', ACCUMULATE,
     ACCUMULATE + ' 0', ACCUMULATE + ' abc', ACCUMULATE,
     REMOTE + ' 9', REMOTE + ' abc', REMOTE, REMOTE + ' 0', REMOTE + ' abc', REMOTE] +
    # Collision check without its argument (refused before the call).
    ['CollisionCheck.checkStaticCollisionMeshes']
)

state = {'n': 0, 'frames': -1, 'done': 0}


def emit(kind, name, value):
    state['n'] = state['n'] + 1
    f = open(OUT + 'scenario.log', 'a')
    f.write('%d\t%s\t%s\t%s\n' % (state['n'], kind, name, repr(value)))
    f.close()


def rcon(cmd):
    try:
        value = host.rcon_invoke(cmd)
    except Exception, e:
        value = ['exception', e.__class__.__name__, str(e)]
    emit('rcon', cmd, value)


def params():
    out = {'collision': '0', 'main': '1'}
    try:
        f = open(OUT + 'params', 'r')
        lines = f.read().split('\n')
        f.close()
    except IOError:
        return out
    for line in lines:
        if '=' in line:
            key, value = line.split('=', 1)
            out[key.strip()] = value.strip()
    return out


def on_status(status):
    emit('status', 'gameStatus', status)
    if status == 1 and state['done'] == 0 and state['frames'] < 0:
        state['frames'] = 0


def init():
    emit('admin', 'init', 0)
    host.registerGameStatusHandler(on_status)
    emit('stage', 'boot', 'commands')
    for cmd in BOOT_COMMANDS:
        rcon(cmd)


def shutdown():
    emit('admin', 'shutdown', state['done'])
    try:
        host.unregisterGameStatusHandler(on_status)
    except Exception:
        pass


def update():
    try:
        step()
    except Exception:
        kind, value = sys.exc_info()[:2]
        emit('error', 'update', [str(kind), str(value)])


def step():
    if state['frames'] < 0 or state['done']:
        return
    state['frames'] = state['frames'] + 1
    if state['frames'] < SETTLE_FRAMES:
        return
    state['done'] = 1
    settings = params()
    emit('params', 'open1', [settings['main'], settings['collision']])
    if settings['main'] != '0':
        emit('stage', 'map1', 'commands')
        for cmd in MAIN_COMMANDS:
            rcon(cmd)
    emit('stage', 'map1', 'collision')
    cmd = 'CollisionCheck.checkStaticCollisionMeshes %s' % settings['collision']
    emit('send', cmd, 'before the call')       # the retail server does not come back from it
    rcon(cmd)
    rcon('sv.serverName')
    emit('action', 'quit', 1)
    rcon('quit')
