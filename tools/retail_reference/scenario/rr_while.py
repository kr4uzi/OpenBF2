# Admin module for the server scenario variant "while" (Python 2.3). scenario_server.py mounts it in
# place of rr_scenario.py.
#
# Console scripts with while blocks, written by this module into rr_out/ and run with Console.run at
# boot. Each block's body sets a server-settings string (sv.welcomeMessage / sv.serverName), read
# back after the run, so whether a body ran is observable. Then the module quits once the first
# level settles. Record format as in rr_scenario.py.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5

COMMANDS = ['sv.welcomeMessage rr_start', 'sv.serverName rr_start', 'sv.welcomeMessage', 'sv.serverName']
COMMANDS_AFTER = []
COMMANDS_TAIL = []
SCRIPTS = [
    ('while_once.con', ['var v_once_flag = 1', 'while v_once_flag == 1', 'sv.welcomeMessage rr_once_body',
                        'v_once_flag = 0', 'endWhile', 'sv.serverName rr_once_after']),
    ('while_nested.con', ['var v_nest_a = 1', 'var v_nest_b = 1', 'while v_nest_a == 1', 'while v_nest_b == 1',
                          'sv.serverName rr_nested_inner', 'v_nest_b = 0', 'endWhile',
                          'sv.welcomeMessage rr_nested_outer', 'v_nest_a = 0', 'endWhile']),
    ('while_false.con', ['var v_false_x = 0', 'while v_false_x == 1', 'sv.serverName rr_false_body', 'endWhile',
                         'sv.welcomeMessage rr_false_after']),
    ('while_const.con', ['const c_rrw = 1', 'var v_c = 1', 'while v_c == c_rrw', 'sv.serverName rr_const_body',
                         'v_c = 2', 'endWhile']),
    ('while_open.con', ['var v_open_z = 1', 'while v_open_z == 1', 'sv.welcomeMessage rr_open_body', 'v_open_z = 0']),
    ('while_stray_end.con', ['sv.serverName rr_stray_before', 'endWhile', 'sv.welcomeMessage rr_stray_after']),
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
    emit('stage', 'boot', 'while')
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
        rcon('sv.welcomeMessage')
        rcon('sv.serverName')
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
