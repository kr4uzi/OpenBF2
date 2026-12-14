"""Two complete dedicated game units for compiler discovery on Linux ia32."""
from hashlib import sha256
import posixpath
import re
import subprocess

import prepare_game as game
from recon.util import digest


# Digest of the two source blobs and their nine transitive quoted includes,
# keyed by path relative to Code/BF2. Hash the bytes before C++98 adaptation.
SOURCE_DIGEST = 'ed01a4071643f73b31243fba32eca5923e3e919fb67c25367d339a697401a810'

# One symbol per selected method. Omit base-object duplicates, the empty
# Vote::update and the second accessor for the majority threshold.
UNITS = {
    '33:571': ('Game/GameLogic/ActionBuffer.cpp', [
        (65094, 'constructor', 'ActionBuffer complete constructor, neutral input and action setup'),
        (48484, 'destructor', 'ActionBuffer complete destructor, reset before list teardown'),
        (49812, 'container', 'ActionBuffer::add stamps and inserts a queued action'),
        (34358, 'loop', 'ActionBuffer::removeOlderThanIndex consumes entries up to a stamp'),
        (24738, 'call', 'ActionBuffer::clear resets input and calls PlayerAction::set'),
        (45664, 'container', 'ActionBuffer::size returns the list length'),
        (46565, 'container', 'ActionBuffer::pushBack inserts an action retaining its input index'),
    ]),
    '33:992': ('Game/GameServer/Vote.cpp', [
        (61367, 'constructor', 'Vote complete constructor with map, vector and string members'),
        (34680, 'call', 'Vote::getVoteCount conditionally calls sumVotes'),
        (30845, 'call', 'Vote::voteComplete checks participation and expiration'),
        (13954, 'container', 'Vote::layVote inserts a ballot after option bounds checks'),
        (45432, 'container', 'Vote::getPlayerVote finds and reads a ballot by player id'),
        (46025, 'float', 'Vote::issueVote sets a deadline from a clock reading and duration'),
        (25662, 'container', 'Vote::cancelVote clears the tally vector'),
        (30073, 'float', 'Vote::voteInProgress compares the clock with the deadline'),
        (18173, 'float', 'Vote::timeRemaining subtracts the clock reading from the deadline'),
        (36529, 'loop', 'Vote::sumVotes walks the ballot map and updates option counts'),
        (15874, 'accessor', 'Vote::getMajority reads the majority threshold'),
    ]),
}


def prepare():
    sources, pins = {}, {}
    pending = [name for name, _ in UNITS.values()]
    while pending:
        name = pending.pop()
        if name in sources:
            continue
        if name.startswith(('/', '../')):
            raise ValueError('discovery input outside reference tree')
        blob = game.reference.REVISION+':'+game.reference.PREFIX+name
        data = subprocess.check_output(['git', 'cat-file', 'blob', blob], cwd=game.ROOT)
        pins[name] = sha256(data).hexdigest()
        sources[name] = game.adapt({name: data.decode('utf-8')}, name)
        for quoted in re.findall(r'^\s*#\s*include\s*"([^"\n]+)"', sources[name], re.M):
            pending.append(posixpath.normpath(posixpath.join(posixpath.dirname(name), quoted)))
    if digest(pins) != SOURCE_DIGEST:
        raise ValueError('game discovery reference inputs changed')

    # The dedicated branch writes its alias without spaces around the equals sign.
    alias = 'Game/Common/PlayerActionArithmetic.h'
    sources[alias] = sources[alias].replace('using ActionAxisResult=bf2x87::Real;',
                                          'typedef bf2x87::Real ActionAxisResult;')
    return sources, UNITS
