# Admin module for the server scenario variant "registration" (Python 2.3). scenario_server.py mounts
# it in place of rr_scenario.py.
#
# Registration order and duplicate console names, read through the dedicated server's own
# reflection: Console.getActiveMethods <object> lists an object's active methods in its list order;
# ObjectTemplate.listTemplateClasses and Console.listVariables / listConstants list their tables.
# Then one template per class (ObjectTemplate.create activates it) and, per class, the active
# objectTemplate methods plus category, argument types and value of each duplicated name
# (timeToLive, damage, visibleOn3dMap, 3dMapIcon, seatInformation, radius, team, triggerId), the two
# seek components' trackingDelay, set-then-read of a few duplicates, and object.setIsInTweakModeRecursive.
# Before the templates, console scripts with while blocks (written by this module into rr_out/ and run with
# Console.run; Console.listVariables shows their effect). All at boot; after the first level reaches
# Playing and settles, the module quits. Record format as in rr_scenario.py.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5

OBJECTS = ['game', 'Vars', 'demo', 'bf2Engine', 'fileManager', 'controlMap', 'InputDevices', 'heightmapcluster',
           'heightmap', 'Console', 'sv', 'admin', 'gameLogic', 'maplist', 'renderer', 'sound', 'physics',
           'ObjectTemplate', 'objectTemplate', 'Object', 'object', 'player', 'Player', 'combatArea',
           'scoreManager', 'animationSystem', 'material', 'Editor']
CLASSES = ['GenericProjectile', 'GenericFireArm', 'PlayerControlObject', 'Soldier', 'Kit', 'EffectBundle', 'Emitter',
           'ParticleSystemEmitter', 'SpriteParticleSystem', 'MeshParticleSystem', 'TrailSystem', 'ControlPoint',
           'SupplyObject', 'SupplyDepot', 'Trigger', 'TargetObject', 'DestroyableObject', 'SimpleObject', 'Bundle',
           'LandingGear', 'Engine', 'Wing', 'Rotor', 'LightSource', 'Decal', 'AreaObject', 'ObjectSpawner', 'Item',
           'Particle', 'Ladder']
DUPLICATES = ['timeToLive', 'damage', 'visibleOn3dMap', '3dMapIcon', 'seatInformation', 'radius', 'team', 'triggerId']

COMMANDS = []
for o in OBJECTS:
    COMMANDS.append('Console.getActiveMethods ' + o)
COMMANDS += ['ObjectTemplate.listTemplateClasses', 'Console.listConstants', 'Console.listVariables']
# Value reads only for the first classes: reading objectTemplate.timeToLive on a ParticleSystemEmitter
# template crashes the retail server (and ours) at boot, so later classes are read by reflection only.
VALUE_READ_CLASSES = 7
TEMPLATE_COMMANDS = []
for i in range(len(CLASSES)):
    c = CLASSES[i]
    TEMPLATE_COMMANDS.append('ObjectTemplate.create %s rr_reg_%d' % (c, i))
    TEMPLATE_COMMANDS.append('Console.getActiveMethods objectTemplate')
    for m in DUPLICATES:
        TEMPLATE_COMMANDS.append('Console.getCategory objectTemplate ' + m)
        TEMPLATE_COMMANDS.append('Console.getArgumentTypes objectTemplate ' + m)
        if i < VALUE_READ_CLASSES:
            TEMPLATE_COMMANDS.append('objectTemplate.' + m)
COMMANDS_AFTER = TEMPLATE_COMMANDS
COMMANDS_TAIL = []
for c, value in (('GenericProjectile', '7.25'), ('EffectBundle', '3.5'), ('Emitter', '2.75')):
    COMMANDS_TAIL += ['ObjectTemplate.create %s rr_set_%s' % (c, c), 'objectTemplate.timeToLive ' + value,
                 'objectTemplate.timeToLive', 'objectTemplate.damage 12.5', 'objectTemplate.damage',
                 'objectTemplate.radius 4.25', 'objectTemplate.radius', 'objectTemplate.team 2', 'objectTemplate.team']
for comp in ('SeekClosestTargetComp', 'FixedTargetComp'):
    COMMANDS_TAIL += ['ObjectTemplate.create GenericProjectile rr_seek_' + comp, 'ObjectTemplate.createComponent ' + comp,
                 'Console.getActiveMethods objectTemplate.seek', 'Console.getArgumentTypes objectTemplate seek.trackingDelay',
                 'objectTemplate.seek.trackingDelay', 'objectTemplate.seek.trackingDelay 0.75',
                 'objectTemplate.seek.trackingDelay']
COMMANDS_TAIL += ['Console.getCategory object setIsInTweakModeRecursive',
             'Console.getArgumentTypes object setIsInTweakModeRecursive', 'Console.getActiveMethods object']

SCRIPTS = [
    ('while_once.con', ['var v_once_flag = 1', 'var v_once_count = 0', 'while v_once_flag == 1',
                        'v_once_flag = 0', 'v_once_count = 1', 'endWhile']),
    ('while_nested.con', ['var v_nest_a = 1', 'var v_nest_b = 1', 'var v_nest_hit = 0', 'while v_nest_a == 1',
                          'while v_nest_b == 1', 'v_nest_b = 0', 'v_nest_hit = 2', 'endWhile', 'v_nest_a = 0',
                          'endWhile']),
    ('while_false.con', ['var v_false_x = 0', 'var v_false_y = 5', 'while v_false_x == 1', 'v_false_y = 6',
                         'endWhile']),
    ('while_open.con', ['var v_open_z = 1', 'while v_open_z == 1', 'v_open_z = 0']),
]

state = {'n': 0, 'frames': -1, 'stage': 0}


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


def on_status(status):
    emit('status', 'gameStatus', status)
    if status == 1 and state['stage'] == 0 and state['frames'] < 0:
        state['frames'] = 0


def init():
    emit('admin', 'init', 0)
    host.registerGameStatusHandler(on_status)
    emit('stage', 'boot', 'registration')
    for cmd in COMMANDS:
        rcon(cmd)
    # The while scripts before any template work (a crash later loses nothing recorded before it).
    for name, lines in SCRIPTS:
        try:
            f = open(OUT + name, 'w')
            f.write('\n'.join(lines) + '\n')
            f.close()
        except Exception, e:
            emit('error', 'script ' + name, [e.__class__.__name__, str(e)])
        rcon('Console.run ' + OUT + name)
        rcon('Console.listVariables')
    for cmd in COMMANDS_AFTER + COMMANDS_TAIL:
        rcon(cmd)


def shutdown():
    emit('admin', 'shutdown', state['stage'])
    try:
        host.unregisterGameStatusHandler(on_status)
    except Exception, e:
        emit('error', 'shutdown', [e.__class__.__name__, str(e)])


def update():
    try:
        if state['frames'] < 0 or state['stage'] == 1:
            return
        state['frames'] = state['frames'] + 1
        if state['frames'] < SETTLE_FRAMES:
            return
        state['stage'] = 1
        emit('action', 'quit', 1)
        rcon('quit')
    except Exception:
        kind, value = sys.exc_info()[:2]
        emit('error', 'update', [str(kind), str(value)])
