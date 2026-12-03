# Admin module for the server scenario variant "particle" (Python 2.3). scenario_server.py mounts it in
# place of rr_scenario.py.
#
# Property reads of a particle-system template on the dedicated server, where the template has no
# particle-system descriptor: at boot, ObjectTemplate.create <class> rr_particle, then the class's
# active objectTemplate methods (Console.getActiveMethods objectTemplate) from the first class
# property on (the generic objectTemplate methods before it are not touched), each read without an
# argument, one by one, from the index given in rr_out/params (start=<n>). Each read is announced by a
# "try" record before it is sent, so a read that ends the process is the last "try" without an
# answer. Optionally (set=<name>,<name>...) each named property is written with a value derived from
# its read answer and read back. After the first level reaches Playing and settles, the module quits.
# Record format as in rr_scenario.py.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5
FIRST_PROPERTY = 'cullRadiusScale'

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
    return value


def params():
    out = {'class': 'ParticleSystemEmitter', 'start': '0', 'stop': '', 'set': ''}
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


def shifted(text):
    # A different value of the same shape: every number of the answer plus 1.5 ("/" separates vector
    # lanes); None when the answer is not numeric.
    text = text.strip()
    if not text:
        return None
    lanes = text.split('/')
    out = []
    for lane in lanes:
        try:
            value = float(lane)
        except ValueError:
            return None
        out.append(repr(value + 1.5))
    return '/'.join(out)


def init():
    emit('admin', 'init', 0)
    host.registerGameStatusHandler(on_status)
    settings = params()
    emit('params', 'particle', [settings['class'], settings['start'], settings['stop'], settings['set']])
    emit('stage', 'boot', 'particle')
    rcon('ObjectTemplate.create %s rr_particle' % settings['class'])
    methods = rcon('Console.getActiveMethods objectTemplate')
    names = []
    if type(methods) == type(''):
        names = [m for m in methods.split('\n') if m]
    if FIRST_PROPERTY in names:
        names = names[names.index(FIRST_PROPERTY):]
    else:
        names = []
    emit('list', 'properties', names)
    start = int(settings['start'])
    stop = len(names)
    if settings['stop']:
        stop = min(stop, int(settings['stop']))
    for i in range(start, stop):
        emit('try', names[i], i)
        rcon('objectTemplate.' + names[i])
    if settings['set']:
        emit('stage', 'boot', 'set')
        for name in settings['set'].split(','):
            if not name:
                continue
            before = rcon('objectTemplate.' + name)
            value = None
            if type(before) == type(''):
                value = shifted(before)
            if value is None:
                emit('skip', name, 'answer is not numeric')
                continue
            emit('try', 'set ' + name, value)
            rcon('objectTemplate.%s %s' % (name, value))
            emit('try', 'set ' + name, 'read back')
            rcon('objectTemplate.' + name)


def on_status(status):
    emit('status', 'gameStatus', status)
    if status == 1 and state['stage'] == 0 and state['frames'] < 0:
        state['frames'] = 0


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
