# Admin module for the retail reference server scenario (Python 2.3: no generators, no sets,
# no sorted(), no decorators). Loaded by the dedicated server through sv.adminScript; the same
# file runs on the retail Linux server and on ours.
#
# It drives a fixed sequence of steps from game status changes only (never from wall time) and
# appends one record per line to rr_out/scenario.log:
#     <record number> TAB <kind> TAB <name> TAB <repr of the value>
# No record holds a time stamp, a frame count or an address. The query client (query.py) runs
# next to the server; the script hands it the server in a fixed state by writing
# rr_out/q<N>.ready and waits, frame by frame, for rr_out/q<N>.done before it goes on.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5          # update() calls between a trigger and the getters
HOLD_FRAMES = 40           # update() calls between the getters and a query window: the server
                           # refreshes its query cache every 30 ticks, so the window sees the state
                           # the getters saw
QUERY_WAIT_FRAMES = 20000  # give up waiting for the query client after this many updates

# Console getters: properties called without an argument return their value; methods without
# arguments return a listing. Only names that read state.
CONSOLE_GETTERS = [
    'Console.allowMultipleFileLoad', 'Console.echoErrors', 'Console.maxCommandHistorySize',
    'Console.maxHistorySize', 'Console.maxLineSize', 'Console.useRelativePaths',
    'admin.currentLevel', 'admin.nextLevel', 'admin.listPlayers', 'admin.listBannedAddresses',
    'admin.listBannedKeys',
    'collisionManager.useDeferredLoading',
    'game.allowToggleFullscreen', 'game.lockFps', 'game.simulationRate',
    'gameLogic.damageForBeingOutSideWorld', 'gameLogic.defaultLevel',
    'gameLogic.defaultTimeToNextAIWave', 'gameLogic.enableVoHelp',
    'gameLogic.extraUAVVehicleFlightHeight', 'gameLogic.feslEnvironment',
    'gameLogic.hitIndicationThreshold', 'gameLogic.maximumLevelViewDistance',
    'gameLogic.outputPlayerStats', 'gameLogic.roundNr', 'gameLogic.spawnAtCameraPosition',
    'gameLogic.spawnObjectSpeed', 'gameLogic.spawnPlayers', 'gameLogic.supplyDropHeight',
    'gameLogic.supplyDropNumSecsToLive', 'gameLogic.timeAllowedOutSideWorld',
    'gameLogic.timeToNextAIWave', 'gameLogic.vehicleDropHeight',
    'gameLogic.getTicketLossAtEndPerMin', 'gameLogic.getBeforeSpawnCameraPosition',
    'gameLogic.getBeforeSpawnCameraDirection',
    'gameLogic.getNumberOfTickets 1', 'gameLogic.getNumberOfTickets 2',
    'gameLogic.getDefaultNumberOfTickets 1', 'gameLogic.getDefaultNumberOfTickets 2',
    'gameLogic.getTicketLossPerMin 1', 'gameLogic.getTicketLossPerMin 2',
    'gameLogic.getTeamName 1', 'gameLogic.getTeamName 2',
    'gameLogic.getTeamLanguage 1', 'gameLogic.getTeamLanguage 2',
    'gameLogic.getTeamDropVehicle 1', 'gameLogic.getTeamDropVehicle 2',
    'maplist.list', 'maplist.currentMap', 'maplist.mapCount',
    'network.globalPredictionMode',
    'physics.airDensityZeroAtHeight', 'physics.gravity', 'physics.wind',
    'portal.debugLevel', 'portal.showStats',
    'reservedSlots.list',
    'scoreManager.TK', 'scoreManager.ammo', 'scoreManager.ammoScoreLimit',
    'scoreManager.assistKill', 'scoreManager.controlPointCapture', 'scoreManager.death',
    'scoreManager.driverPassenger', 'scoreManager.flagCapture', 'scoreManager.flagReturn',
    'scoreManager.heal', 'scoreManager.healScoreLimit', 'scoreManager.inDirectKill',
    'scoreManager.kill', 'scoreManager.objective', 'scoreManager.repair',
    'scoreManager.repairScoreLimit', 'scoreManager.soldierRevive', 'scoreManager.teamDamage',
    'scoreManager.teamDamageLimit', 'scoreManager.teamVehicleDamage',
    'scoreManager.teamVehicleDamageLimit', 'scoreManager.vehicleRevive',
    'sv.adminScript', 'sv.allowExternalViews', 'sv.allowFreeCam', 'sv.allowNATNegotiation',
    'sv.allowNoseCam', 'sv.autoBalanceTeam', 'sv.autoDemoHook', 'sv.autoRecord',
    'sv.communityLogoURL', 'sv.coopBotCount', 'sv.coopBotDifficulty', 'sv.coopBotRatio',
    'sv.demoDownloadURL', 'sv.demoIndexURL', 'sv.demoQuality', 'sv.endDelay',
    'sv.endOfRoundDelay', 'sv.friendlyFireWithMines', 'sv.gameSpyPort', 'sv.hitIndicator',
    'sv.interfaceIP', 'sv.internet', 'sv.manDownTime', 'sv.maxConnectionType', 'sv.maxPlayers',
    'sv.minPlayersForVoting', 'sv.noVehicles', 'sv.notEnoughPlayersRestartDelay',
    'sv.numPlayersNeededToStart', 'sv.numReservedSlots', 'sv.password', 'sv.punkBuster',
    'sv.radioBlockedDurationTime', 'sv.radioMaxSpamFlagCount', 'sv.radioSpamInterval',
    'sv.ranked', 'sv.roundsPerMap', 'sv.scoreLimit', 'sv.serverIP', 'sv.serverName',
    'sv.serverPort', 'sv.soldierFriendlyFire', 'sv.soldierSplashFriendlyFire', 'sv.spawnTime',
    'sv.sponsorLogoURL', 'sv.sponsorText', 'sv.startDelay', 'sv.teamRatioPercent',
    'sv.teamVoteOnly', 'sv.ticketRatio', 'sv.timeBeforeRestartMap', 'sv.timeLimit',
    'sv.tkNumPunishToKick', 'sv.tkPunishByDefault', 'sv.tkPunishEnabled', 'sv.useGlobalRank',
    'sv.useGlobalUnlocks', 'sv.vehicleFriendlyFire', 'sv.vehicleSplashFriendlyFire',
    'sv.voipBFClientPort', 'sv.voipBFServerPort', 'sv.voipEnabled', 'sv.voipQuality',
    'sv.voipServerPort', 'sv.voipServerRemote', 'sv.voipServerRemoteIP',
    'sv.voipSharedPassword', 'sv.voteTime', 'sv.votingEnabled', 'sv.welcomeMessage',
    'windManager.globalWindDirection', 'windManager.globalWindSpeed',
]

# Console calls that change state or fail, each followed by the getter that shows the effect.
# Every change is undone in the same list, so the later steps see the configured server.
CONSOLE_EDITS = [
    'sv.serverName "rr edited name"', 'sv.serverName',
    'sv.serverName "rr reference"', 'sv.serverName',
    'sv.timeLimit 1234', 'sv.timeLimit', 'sv.timeLimit 0', 'sv.timeLimit',
    'sv.maxPlayers 12', 'sv.maxPlayers', 'sv.maxPlayers 16', 'sv.maxPlayers',
    'sv.timeLimit notanumber', 'sv.timeLimit',
    'sv.welcomeMessage "two words"', 'sv.welcomeMessage', 'sv.welcomeMessage ""',
    'gameLogic.setNumberOfTickets 1 77', 'gameLogic.getNumberOfTickets 1',
    'gameLogic.getNumberOfTickets 3', 'gameLogic.getTeamName 0', 'gameLogic.getTeamName 3',
    'maplist.append dalian_plant gpm_cq 16', 'maplist.list', 'maplist.mapCount',
    'maplist.remove 2', 'maplist.list', 'maplist.remove 9', 'maplist.list',
    'admin.kickPlayer 99', 'admin.banPlayer 99', 'admin.listPlayers',
    'sv.noSuchSetting', 'noSuchObject.noSuchMethod', 'maplist.list extra arguments',
    'admin.kickPlayer', 'gameLogic.getTeamName', 'sv.serverName two words', 'sv.serverName',
    'sv.serverName "rr reference"',
    'sv.numReservedSlots', 'admin.currentLevel', 'admin.nextLevel',
]

SS_KEYS = ['ticketRatio', 'teamRatioPct', 'maxPlayers', 'gameMode', 'mapName', 'timeLimit',
           'scoreLimit', 'autoBalance', 'tkpEnabled', 'tkpNeeded', 'tkpDefault', 'globRank',
           'globUnlocks', 'noSuchKey']
SGL_TEAM_KEYS = ['teamName', 'ticketState', 'tickets', 'startTickets', 'ticketChangePerSecond',
                 'defaultTicketLossPerMin']
SGL_KEYS = ['winner', 'victoryType', 'defaultTicketLossAtEndPerMin']
CP_KEYS = ['team', 'flag', 'isHemisphere', 'timeToGetControl', 'timeToLoseControl',
           'unableToChangeTeam', 'onlyTakeableByTeam', 'enemyTicketLossWhenCaptured']
EVENTS = ['PlayerConnect', 'PlayerDisconnect', 'PlayerSpawn', 'PlayerDeath', 'PlayerKilled',
          'PlayerRevived', 'PlayerChangeTeams', 'PlayerChangeWeapon', 'PlayerChangedSquad',
          'PlayerScore', 'PlayerBanned', 'PlayerKicked', 'PlayerHealPoint', 'PlayerRepairPoint',
          'PlayerGiveAmmoPoint', 'PlayerTeamDamagePoint', 'ChangedCommander',
          'ChangedSquadLeader', 'ChatMessage', 'ClientCommand', 'RemoteCommand',
          'ControlPointChangedOwner', 'TimeLimitReached', 'TicketLimitReached', 'EnterVehicle',
          'ExitVehicle', 'VehicleDestroyed', 'PickupKit', 'DropKit', 'Reset', 'ConsoleSendCommand',
          'DeployGrapplingHook', 'DeployZipLine', 'DeployTactical', 'NoSuchEvent']

# The steps: wait for the status, then the getters, a query window, and the action.
STEPS = [
    ('map1', 1, 1, 'admin.restartMap'),
    ('restart', 1, 1, 'admin.runNextLevel'),
    ('map2', 1, 1, 'quit'),
]

state = {'n': 0, 'step': 0, 'frames': -1, 'query': None, 'qwait': 0, 'edits': 0, 'hold': -1}


def load_state():
    try:
        f = open(OUT + 'state', 'r')
        parts = f.read().split()
        f.close()
        state['n'] = int(parts[0])
        state['step'] = int(parts[1])
    except Exception:
        pass


def save_state():
    f = open(OUT + 'state', 'w')
    f.write('%d %d\n' % (state['n'], state['step']))
    f.close()


def emit(kind, name, value):
    state['n'] = state['n'] + 1
    line = '%d\t%s\t%s\t%s\n' % (state['n'], kind, name, repr(value))
    f = open(OUT + 'scenario.log', 'a')
    f.write(line)
    f.close()
    save_state()


def norm(value):
    t = type(value)
    if value is None or t in (int, long, float, str, unicode, bool):
        return value
    if t in (list, tuple):
        return [norm(v) for v in value]
    if hasattr(value, 'index') and hasattr(value, 'getName'):
        return ['player', value.index]
    if hasattr(value, 'templateName'):
        return ['object', value.templateName]
    return ['type', t.__name__]


def call(kind, name, fn, *args):
    try:
        value = norm(fn(*args))
    except Exception, e:
        value = ['exception', e.__class__.__name__, str(e)]
    emit(kind, name, value)


def rcon(cmd):
    call('rcon', cmd, host.rcon_invoke, cmd)


def control_points():
    cps = None
    names = sys.modules.keys()
    names.sort()
    for name in names:
        module = sys.modules[name]
        if module is not None and name.startswith('game.') and hasattr(module, 'g_controlPoints'):
            cps = module.g_controlPoints
            break
    if cps is None:
        emit('cp', 'count', None)
        return
    emit('cp', 'count', len(cps))
    i = 0
    for cp in cps:
        call('cp', '%d.templateName' % i, getattr, cp, 'templateName')
        call('cp', '%d.position' % i, cp.getPosition)
        call('cp', '%d.rotation' % i, cp.getRotation)
        for key in CP_KEYS:
            call('cp', '%d.%s' % (i, key), cp.cp_getParam, key)
        call('cp', '%d.areaValue.1' % i, cp.cp_getParam, 'areaValue', 1)
        call('cp', '%d.areaValue.2' % i, cp.cp_getParam, 'areaValue', 2)
        i = i + 1


def getters(stage):
    emit('stage', stage, 'getters')
    call('host', 'sgl_getMapName', host.sgl_getMapName)
    call('host', 'sgl_getModDirectory', host.sgl_getModDirectory)
    call('host', 'sgl_getWorldSize', host.sgl_getWorldSize)
    call('host', 'sgl_getIsAIGame', host.sgl_getIsAIGame)
    call('host', 'pmgr_getNumberOfPlayers', host.pmgr_getNumberOfPlayers)
    call('host', 'pmgr_getPlayers', host.pmgr_getPlayers)
    call('host', 'pmgr_getCommander 1', host.pmgr_getCommander, 1)
    call('host', 'pmgr_getCommander 2', host.pmgr_getCommander, 2)
    call('host', 'timer_getWallTime type', lambda: type(host.timer_getWallTime()).__name__)
    for key in SS_KEYS:
        call('ss', key, host.ss_getParam, key)
    for key in SGL_TEAM_KEYS:
        for team in (0, 1, 2):
            call('sgl', '%s %d' % (key, team), host.sgl_getParam, key, team, 0)
    for team in (1, 2):
        for i in (0, 1, 2):
            call('sgl', 'ticketLimit %d %d' % (team, i), host.sgl_getParam, 'ticketLimit', team, i)
    for key in SGL_KEYS:
        call('sgl', key, host.sgl_getParam, key, 0, 0)
    control_points()
    for cmd in CONSOLE_GETTERS:
        rcon(cmd)


def make_handler(name):
    def handler(*args):
        emit('event', name, norm(list(args)))
    return handler


def on_status(status):
    emit('status', 'gameStatus', status)
    if state['step'] < len(STEPS) and status == STEPS[state['step']][1] and state['frames'] < 0:
        state['frames'] = 0


def init():
    load_state()
    emit('admin', 'init', state['step'])
    host.registerGameStatusHandler(on_status)
    for name in EVENTS:
        call('register', name, host.registerHandler, name, make_handler(name), 1)


def shutdown():
    emit('admin', 'shutdown', state['step'])
    try:
        host.unregisterGameStatusHandler(on_status)
    except Exception:
        pass


def update():
    if state['step'] >= len(STEPS):
        return
    stage, status, query, action = STEPS[state['step']]
    if state['hold'] >= 0:
        state['hold'] = state['hold'] + 1
        if state['hold'] < HOLD_FRAMES:
            return
        state['hold'] = -1
        emit('query', state['query'], 'ready')
        f = open(OUT + state['query'] + '.ready', 'w')
        f.write(stage + '\n')
        f.close()
        return
    if state['query'] is not None:
        try:
            open(OUT + state['query'] + '.done', 'r').close()
        except IOError:
            state['qwait'] = state['qwait'] + 1
            if state['qwait'] < QUERY_WAIT_FRAMES:
                return
            emit('query', state['query'], 'timeout')
        else:
            emit('query', state['query'], 'done')
        state['query'] = None
        run_action(action)
        return
    if state['frames'] < 0:
        return
    state['frames'] = state['frames'] + 1
    if state['frames'] < SETTLE_FRAMES:
        return
    state['frames'] = -1
    getters(stage)
    if state['edits'] == 0 and stage == 'map1':
        state['edits'] = 1
        emit('stage', stage, 'edits')
        for cmd in CONSOLE_EDITS:
            rcon(cmd)
    if query:
        state['query'] = 'q%d' % (state['step'] + 1)
        state['qwait'] = 0
        state['hold'] = 0
        return
    run_action(action)


def run_action(action):
    state['step'] = state['step'] + 1
    emit('action', action, state['step'])
    rcon(action)
