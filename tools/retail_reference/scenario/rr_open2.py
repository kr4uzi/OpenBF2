# Admin module for the server scenario variant "open2" (Python 2.3: no generators, no sets, no
# sorted(), no decorators). scenario_server.py mounts it in place of rr_scenario.py, so the base,
# coop and open1 traces stay as they are.
#
# It drives the console helpers and activity conditions of the second server work batch:
# ObjectTemplate.listTemplateClasses / Player.listPlayerClasses, heightmapcluster.create (the
# class name with an optional "Editable" suffix), the heightmap / heightmapcluster / controlMap /
# animationSystem / animationManager / combatArea / localPlayer activity conditions (probed with
# no arguments, so a live object is never changed: an inactive object answers "Unknown object or
# method!", an active one refuses the missing argument), combatArea properties on an area the
# module creates, localPlayer.*CommanderSelectDelay (active through the server squad manager),
# InputDevices.setInvertAxis / setAxisScale, admin.kickPlayer with id strings (unsigned-integer
# test of the player id), collisionManager.createTemplate (new, then existing), and the python
# host's timer fields (time / interval / alwaysTrigger read from timer objects the module
# registers with host.timer_created).
#
# heightmapcluster.create is only given names that create nothing: the console has no getter that
# would show a created cluster (heightmapcluster.* is already active before the first level), and
# replacing the live cluster is not something the trace needs. The timers only use well-formed
# fields (float, int and bool values): with a field the host cannot read (a string or float
# alwaysTrigger, a long, a missing attribute) the host leaves a Python error set, the next update()
# call raises it and the retail server stops calling update() (seen in a trial run); those paths
# are covered by the emulator cases of extractField.
#
# The module imports nothing but host and sys (see rr_open1.py). Record format as in
# rr_scenario.py: rr_out/scenario.log, one line per record,
#     <record number> TAB <kind> TAB <name> TAB <repr of the value>
# Steps advance on game status changes and frame counts only.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5
TIMER_FRAMES = 30

# Activity probes: no arguments, so nothing changes on an active object.
PROBES = ['heightmapcluster.setClusterSize', 'heightmap.setModified', 'heightmap.setSize',
          'controlMap.setButtonRiseTime', 'animationSystem.createBundle',
          'animationManager.length', 'combatArea.addAreaPoint', 'combatArea.layer',
          'localPlayer.commanderSelectDelay']

LISTS = ['ObjectTemplate.listTemplateClasses', 'Player.listPlayerClasses']

BOOT_COMMANDS = (
    LISTS + PROBES +
    # Unknown class: nothing is created.
    ['heightmapcluster.create NoSuchClass', 'heightmapcluster.setClusterSize',
     # The part before "Editable" is empty here: nothing is created either.
     'heightmapcluster.create EditableHeightmapCluster', 'heightmapcluster.setClusterSize',
     'heightmapcluster.create', 'heightmapcluster.setClusterSize'] +
    ['InputDevices.setInvertAxis IDFMouse IDAxis_1 1', 'InputDevices.setAxisScale IDFMouse IDAxis_1 0.5']
)


def set_get(name, values):
    out = [name]
    for value in values:
        out.append('%s %s' % (name, value))
        out.append(name)
    return out


AREA_GETTERS = ['combatArea.getActiveCombatAreaName', 'combatArea.layer', 'combatArea.team',
                'combatArea.min', 'combatArea.max', 'combatArea.inverted', 'combatArea.vehicles',
                'combatArea.usedByPathFinding']

MAIN_COMMANDS = (
    LISTS + PROBES +
    # The level's areas, then an own area made active by combatArea.create.
    AREA_GETTERS +
    ['combatArea.create rr_area'] + AREA_GETTERS +
    set_get('combatArea.layer', ['2', '-1', '0.5', 'abc']) +
    set_get('combatArea.team', ['1', '3']) +
    set_get('combatArea.min', ['1/2', '-3.5/4']) +
    set_get('combatArea.max', ['10/20', '1e3/0']) +
    set_get('combatArea.inverted', ['1', '0', '2']) +
    set_get('combatArea.vehicles', ['3', '0']) +
    set_get('combatArea.usedByPathFinding', ['0', '1']) +
    ['combatArea.addAreaPoint 5/6', 'combatArea.addAreaPoint 7/-8', 'combatArea.addAreaPoint'] +
    AREA_GETTERS +
    # Server squad manager: active when the GSIsServer setting is true.
    set_get('localPlayer.commanderSelectDelay', ['5', '0.25', '-1', 'abc']) +
    set_get('localPlayer.firstCommanderSelectDelay', ['7', '0']) +
    # No input device on the dedicated server.
    ['InputDevices.setInvertAxis IDFMouse IDAxis_1 1', 'InputDevices.setInvertAxis IDFKeyboard IDAxis_0 0',
     'InputDevices.setInvertAxis 1 1 1', 'InputDevices.setInvertAxis IDFNone IDAxis_9 true',
     'InputDevices.setAxisScale IDFMouse IDAxis_1 0.5', 'InputDevices.setAxisScale IDFAll IDAxis_2 -2',
     'InputDevices.setAxisScale nonsense IDAxis_2 1'] +
    # Player id strings: digits only, then other text (no players on the server).
    ['admin.kickPlayer 0', 'admin.kickPlayer 12', 'admin.kickPlayer 4294967296', 'admin.kickPlayer -1',
     'admin.kickPlayer 1a', 'admin.kickPlayer abc', 'admin.kickPlayer', 'admin.kickPlayer " 1"'] +
    # Collision templates: a new name is created, an existing one gets its directory set.
    ['collisionManager.createTemplate rr_mesh', 'collisionManager.createTemplate rr_mesh',
     'collisionManager.createTemplate rr_mesh2']
)

state = {'n': 0, 'frames': -1, 'stage': 0, 'timers': [], 'fired': {}}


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
    out = {'main': '1'}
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


class RRTimer:
    """A timer object as the host reads it: time, interval, alwaysTrigger, onTrigger()."""

    def __init__(self, name, fields):
        self.rr_name = name
        for key in fields.keys():
            setattr(self, key, fields[key])

    def onTrigger(self):
        state['fired'][self.rr_name] = state['fired'].get(self.rr_name, 0) + 1


def timer_specs(now):
    past = now - 1.0
    return [
        ('due', {'time': past, 'interval': 0.0, 'alwaysTrigger': 1}),
        ('due-always0', {'time': past, 'interval': 0.0, 'alwaysTrigger': 0}),
        ('future', {'time': now + 100000.0, 'interval': 0.0, 'alwaysTrigger': 1}),
        ('int-time', {'time': int(past) - 5, 'interval': 0.0, 'alwaysTrigger': 1}),
        ('int-interval', {'time': past, 'interval': 0, 'alwaysTrigger': 1}),
        ('bool-always', {'time': past, 'interval': 0.0, 'alwaysTrigger': True}),
        ('bool-always-false', {'time': past, 'interval': 0.0, 'alwaysTrigger': False}),
    ]


def start_timers():
    now = host.timer_getWallTime()
    for name, fields in timer_specs(now):
        timer = RRTimer(name, fields)
        state['timers'].append(timer)
        try:
            host.timer_created(timer)
            emit('timer', name, 'created')
        except Exception, e:
            emit('timer', name, ['exception', e.__class__.__name__, str(e)])


def report_timers():
    names = []
    for timer in state['timers']:
        names.append(timer.rr_name)
    names.sort()
    out = []
    for name in names:
        out.append([name, state['fired'].get(name, 0)])
    emit('timers', 'fired', out)
    for timer in state['timers']:
        if state['fired'].get(timer.rr_name, 0) == 0:
            try:
                host.timer_destroy(timer)
            except Exception, e:
                emit('timer', timer.rr_name, ['destroy', e.__class__.__name__, str(e)])


def on_status(status):
    emit('status', 'gameStatus', status)
    if status == 1 and state['stage'] == 0 and state['frames'] < 0:
        state['frames'] = 0


def init():
    emit('admin', 'init', 0)
    host.registerGameStatusHandler(on_status)
    settings = params()
    emit('params', 'open2', [settings['main']])
    emit('stage', 'boot', 'commands')
    for cmd in BOOT_COMMANDS:
        rcon(cmd)


def shutdown():
    emit('admin', 'shutdown', state['stage'])
    try:
        host.unregisterGameStatusHandler(on_status)
    except Exception, e:
        emit('error', 'shutdown', [e.__class__.__name__, str(e)])


def update():
    try:
        step()
    except Exception:
        kind, value = sys.exc_info()[:2]
        emit('error', 'update', [str(kind), str(value)])


def finish():
    state['stage'] = 3
    emit('action', 'quit', 1)
    rcon('quit')


def step():
    if state['frames'] < 0 or state['stage'] == 3:
        return
    state['frames'] = state['frames'] + 1
    if state['stage'] == 0:
        if state['frames'] < SETTLE_FRAMES:
            return
        settings = params()
        if settings['main'] == '0':
            finish()
            return
        state['stage'] = 1
        emit('stage', 'map1', 'commands')
        for cmd in MAIN_COMMANDS:
            rcon(cmd)
        emit('stage', 'map1', 'timers')
        start_timers()
        state['frames'] = 0
        return
    if state['stage'] == 1:
        if state['frames'] < TIMER_FRAMES:
            return
        state['stage'] = 2
        report_timers()
        emit('stage', 'map1', 'end')
        rcon('sv.serverName')
        finish()
