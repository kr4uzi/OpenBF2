"""Re-derive event declarations for shared local compiler tasks."""
from hashlib import sha256
import re

from . import (auto_event_family as family, auto_returns, auto_type_events as events, auto_type_plan, comparison, source,
               stream_tree, type_evidence)


# Reviewed, marked void implementations. The linked return paths differ even
# for closely related overrides. Never infer a return from a worker request.
_BODIES = {
    'EndOfRoundEvent': '7990bad33c830b727e2a4b8cacc17b882f13b9e1cfb2b1df2d23106888a12642',
    'DestroyObjectEvent': '81c7a7e7c9cf5f0a09bfe6234c68dd420eb7f4f70ddbec069e4f7bc631963029',
    'DestroyPlayerEvent': 'dc1a255505d291c819b452c5bc8302a80ffa1ca74260d1ceadecb98fde4ac4d4',
    'ExitVehicleEvent': '3d61c5f6bbecd97ccf7e3fd4f028d69a04d0c23f7ab09686dd0731068893384d',
    'HandleDropEvent': '4f4a690bf03daaa64096b8cf134c8493a7f24d8d054815f522edc6604c7238ab',
    'HandlePickupEvent': '3875780c9412173ca95d5548b2726a52dd55f191d4d829fe341ec4ee33655373',
    'VerifyPlayerTeamEvent': '20c6d0fc241560c0716e25e2d48e0355fdfe37a7ec595f50b8d226154ca368d5',
    'EnterVehicleEvent': '98bbfb02ccb07cd84add55be509fb9495ee67a4e377d83c47b5af026dd21e41f',
    'ChangePlayerNameEvent': 'cb488cfab4b1dc7b4dae82c5e5365dec64bb7bb0069164b15204b21ae4126ec9',
    'AmbientEffectAreaEvent': '8dac4f60662337a6cd420ed54dd5e5ae8f943b77659c0b40205c9f6c82d204e4',
    'VoteEvent': '0234c4fdc44c676bb2917dd0a86ac219125ce6ef734eedafd45cb30d4e94f116',
    'BeginRoundEvent': 'a3864cd70c7e380bd6a6a7680036de07f588a6e1ff5a0909756b587e5ac5e22c',
    'ChangeSquadNameEvent': '70aebedd3db79595cbd8f27eb8f8314e782b358ba7909144a4ccd9bf5af0a92e',
    'SetPrivateSquadEvent': 'c5474d255c654ebc22f335f5f3b6583eaaf1250f1203797d354950ad30a53ee2',
    'FixPlayerTeamEvent': '964de4308b2ecc782c1ef41e8256f3b80e91d4e264efd97c68c684086dc22a48',
}
_INHERITED = {'54feec0c5d9638d87fd4689dbafab9f341f8214883337dc078356d27b3f53100',
              'b43bc2172c957d546303b5d9867de1679a9fbd6046d1cd8878967033e7adbf22'}


def _body(cls, body):
    if _BODIES.get(cls) != sha256(body.encode()).hexdigest():
        return
    if cls == 'VerifyPlayerTeamEvent':
        # Both lookups occur before either result is tested.
        return '''{
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    world::IPlayer* local = world::playerManager->getPlayerFromId(m_localPlayerId);
    if (!player || !local)
        return false;
    return true;
}'''
    if cls in ('EnterVehicleEvent', 'ExitVehicleEvent', 'DestroyObjectEvent', 'DestroyPlayerEvent'):
        body = body.replace('if (gameClient)\n        gameClient->',
                            'if (!gameClient)\n        return false;\n    gameClient->')
    elif cls == 'FixPlayerTeamEvent':
        body = body.replace('return;', 'return false;', 2)
    elif cls in ('ChangePlayerNameEvent', 'EndOfRoundEvent', 'HandleDropEvent', 'HandlePickupEvent'):
        body = body.replace('return;', 'return false;')
    return body[:-1].replace('return;', 'return true;')+'    return true;\n}'


def _client(cls, text, marker, header, headers, image):
    changes = family.client_headers(image, headers, header)
    if not changes:
        return
    tag = '/* recon:'+marker+' */'
    finish = '/* end:'+marker+' */'
    if text.count(tag) != 1 or text.count(finish) != 1:
        return
    before, _, tail = text.partition(tag)
    body, _, after = tail.partition(finish)
    hit = re.search(r'\bvoid(?=\s+'+cls+r'::executeClient\(\)\s*$)', source.masked(before))
    changed = _body(cls, body.strip())
    if not hit or not changed:
        return
    comparison.body_bytes(changed.encode())
    definition = before[:hit.start()]+'bool'+before[hit.end():]+tag+' '+changed+' '+finish+after
    return dict(kind='virtual-return', type='dice::hfe::GameEvent::executeClient',
                changes=changes, definition=definition,
                unresolved=['The return expression and type require independent comparison.'])


def _width(code, address):
    # A serializer with no fields has just one call and saves one fewer register.
    return events._width(code, address) or (
        code[19:28] == bytes.fromhex('ff5218 31c9 8945f4 a1')
        and code[28:32] == address.to_bytes(4, 'little')
        and code[32:62] == bytes.fromhex('8b5020 83fa00 7612 bb01000000 8d7600 '
                                        '41 89d8 d3e0 48 39c2 77f6 894c2408'))


def _registry(cls, text, marker, common, image, symbol, calls, slots):
    body = events._body(text, marker, cls, 'serialize')
    registry = type_evidence.unique([s for s in image.symtab if s.kind == 1 and s.size == 4
                                     and s.section and s.name == '_ZN4dice3hfe17gameEventRegistryE'],
                                    'event registry')
    code = image.bytes(symbol.section, symbol.value-image.section(symbol.section).address, symbol.size)
    getter = image.function(f'_ZNK4dice3hfe{len(cls)}{cls}7getTypeEv')
    writer = image.function(events._WRITER)
    if (not body or not _width(code, registry.value) or not calls
            or any(address != writer.value for _, address in calls)
            or slots[6]['targets'] != [dict(symbol=type_evidence.key(getter), name=getter.name)]
            or common.count(events._DECL) != 1 or common.count(events._REGISTRY) != 1):
        return
    # The linked loop has no upper-bound branch. This diagnostic is compiled
    # only, never installed. The guarded source remains the ordinary proposal.
    helper = events._INLINE.replace('bits < 32 && ', '')
    common = common.replace('class GameEvent\n', 'class GameEvent : public IBase\n')
    common = common.replace(events._DECL, 'inline '+events._DECL)
    common = common.replace(events._REGISTRY, events._REGISTRY+'\n'+helper)
    return dict(kind='event-registry-width', type='dice::hfe::gameEventTypeIdBitCount',
                changes={auto_returns.BASE: common}, body=body,
                unresolved=['Diagnostic only. The linked shift assumes nonnegative signed event IDs.'])


def _operands(image, side):
    game, iid = (type_evidence.unique([s for s in image.symbols if s.name == name], name)
                 for name in ('_ZN4dice3hfe4gameE', '_ZN4dice3hfe15IID_IGame'+side+'E'))
    for obj in (game, iid):
        if ((obj.kind, obj.binding, obj.visibility, obj.size) != (1, 1, 0, 4)
                or not 0 < obj.section < len(image.sections) or obj.value % 4 or image.relocated(obj.value, 4)):
            return
    ro = image.section(iid.section)
    if (ro.name, ro.kind, ro.flags) != ('.rodata', 1, 2):
        return
    return game, iid, ro


def _client_id(image, symbol, cls, ids):
    """Check the named game and client ID operands and the queryInterface call."""
    if sha256(ids.encode()).hexdigest() != stream_tree.PINS[stream_tree.IDS]:
        return
    operands = _operands(image, 'Client')
    if not operands:
        return
    game, iid, ro = operands
    vehicle = cls in ('EnterVehicleEvent', 'ExitVehicleEvent')
    frame = '83ec18 895dfc' if vehicle else ('83ec08' if cls == 'DestroyObjectEvent' else '81ec68010000')
    prefix = (bytes.fromhex('55 89e5 '+frame+' a1')+game.value.to_bytes(4, 'little')
              +bytes.fromhex('8b15')+iid.value.to_bytes(4, 'little')
              +(bytes.fromhex('8b5d08') if vehicle else b'')
              +bytes.fromhex('8b08 89542404 890424 ff510c 89c1 31c0 85c9 74'))
    if symbol.size <= len(prefix) or image.bytes(
            symbol.section, symbol.value-image.section(symbol.section).address, len(prefix)) != prefix:
        return
    value = int.from_bytes(image.bytes(iid.section, iid.value-ro.address, 4), 'little')
    changed, count = re.subn(r'(?m)^const unsigned int IID_IGameClient += '+str(value)+r';$',
                             'extern const unsigned int IID_IGameClient;', ids)
    if count == 1:
        return changed


def _interface_id(text, marker, cls, ids, image, symbol):
    """A load of the named object is distinct from passing its value as an immediate."""
    if sha256(ids.encode()).hexdigest() != stream_tree.PINS[stream_tree.IDS]:
        return
    begin, end = '/* recon:'+marker+' */', '/* end:'+marker+' */'
    comments = {m[0] for m in source.MASK.finditer(text) if m[0].startswith('/*')}
    if text.count(begin) != 1 or text.count(end) != 1 or not {begin, end} <= comments:
        return
    before, _, tail = text.partition(begin)
    body, closing, _ = tail.partition(end)
    if (not closing or not re.search(r'\bbool\s+'+cls+r'::executeServer\(int\s*\)\s*$', source.masked(before))
            or body.strip() != '{\n    return game->queryInterface(IID_IGameServer) != 0;\n}'):
        return
    operands = _operands(image, 'Server')
    if not operands:
        return
    game, iid, ro = operands
    # The full instruction sequence binds both absolute operands to the
    # virtual call, including its argument order and the non-null result.
    code = image.bytes(symbol.section, symbol.value-image.section(symbol.section).address, symbol.size)
    if code != (bytes.fromhex('55 89e5 83ec08 8b15')+game.value.to_bytes(4, 'little')
                +b'\xa1'+iid.value.to_bytes(4, 'little')
                +bytes.fromhex('8b0a 89442404 891424 ff510c 85c0 0f95c0 89ec 5d 0fb6c0 c3')):
        return
    value = int.from_bytes(image.bytes(iid.section, iid.value-ro.address, 4), 'little')
    changed, count = re.subn(r'(?m)^const unsigned int IID_IGameServer += '+str(value)+r';$',
                             'extern const unsigned int IID_IGameServer;', ids)
    if count == 1:
        return dict(kind='external-interface-id', type='dice::hfe::IID_IGameServer',
                    changes={'src/'+stream_tree.IDS: changed},
                    unresolved=['Storage ownership requires independent unit comparison.'])


def propose(config, plan, image, files, row, item, kind):
    """Bind a checked listing, direct base, slot and dependency closure before projection."""
    if (kind not in family.METHODS and kind != 'external-interface-id'
            or row['state'] != 'different'
            or plan['units'].keys() != {item['unit']} or plan.get('experiments')):
        return
    auto_type_plan._identity(plan, image)
    headers, _ = auto_type_plan._inputs(plan, item, row, files)
    path = plan['units'][item['unit']]
    if kind == 'external-interface-id':
        match = re.fullmatch(r'dice::hfe::(\w+Event)::executeServer\(int\)', item['prototype'], re.ASCII)
        ids = headers.get('src/'+stream_tree.IDS)
        if not ids or not match or path != 'src/Game/GameEvents/'+match[1]+'.cpp':
            return
        marker = plan['description']['units'][item['unit']]['bodies'][item['symbol']]
        symbol, calls, _ = auto_type_plan._linked(config, image, item)
        if not calls:
            return _interface_id(files[path], marker, match[1], ids, image, symbol)
        return
    common = headers.get(auto_returns.BASE, '')
    if sha256(common.encode()).hexdigest() not in events._HEADERS | _INHERITED:
        return
    method, index = family.METHODS[kind]
    match = method.fullmatch(item['prototype'])
    if not match:
        return
    cls = match[1]
    header = path[:-4]+'.h'
    if path not in ('src/Game/GameEvents/'+cls+'.cpp', 'src/Game/Common/'+cls+'.cpp') or header not in headers:
        return
    marker = plan['description']['units'][item['unit']]['bodies'][item['symbol']]
    symbol, calls, listing = auto_type_plan._linked(config, image, item)
    slots = family.slot(image, cls, index, symbol)
    if not slots:
        return
    if kind in (family.READ, family.DECODE):
        return family.reader(cls, files[path], marker, headers, header, image, symbol, calls, listing, kind=kind)
    if kind == family.CLIENT:
        proposal = _client(cls, files[path], marker, header, headers, image)
        if proposal and cls in family.CLIENT_IDS:
            ids = 'src/'+stream_tree.IDS
            changed = _client_id(image, symbol, cls, headers.get(ids, ''))
            if changed:
                proposal['changes'][ids] = changed
                proposal['unresolved'].append('Client interface ID storage requires independent comparison.')
        return proposal
    proposal = _registry(cls, files[path], marker, common, image, symbol, calls, slots)
    if kind == family.SCALAR:
        return family.writer(proposal, headers.get(events.serial.STREAM), calls)
    return proposal
