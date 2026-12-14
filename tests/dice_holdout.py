"""Frozen ia32 holdout selected by file ownership, source signatures and operations.

Use complete reference translation units without rewriting their definitions.
The other three BoneManager methods are const-qualified in this source and
lack the corresponding const qualification in the executable's symbol names.
Only one complete-object constructor and destructor are counted for MemStream.
"""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import subprocess

from recon.util import digest


ROOT = Path(__file__).resolve().parents[1]
REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
SOURCE_DIGEST = 'cc1bfd570b63fac68fb60cb9016efcba09f86dc8d7f6bc2d189b46501a9813c2'
HEADERS = (
    'Animation/BoneAnimation/BoneManager.h',
    'Core/IBase.h',
    'Core/Ids.h',
    'Core/StringUtil.h',
    'IO/Stream/IStream.h',
    'IO/Stream/MemStream.h',
)

# Bounded file ownership in the original static symbol table. Every selected
# global has a unique name, a distinct address and a positive, disjoint extent.
UNITS = {
    '33:3176': ('Animation/BoneAnimation/BoneManager.cpp', [
        (11029, 'call', 'BoneManager::getInstance constructs the function-local registry on first use'),
        (59604, 'loop', 'BoneManager::addBoneName scans names case-insensitively before vector insertion'),
    ]),
    '33:4677': ('IO/Stream/MemStream.cpp', [
        (16458, 'constructor', 'MemStream complete constructor C1 initializes two stream interfaces'),
        (65617, 'destructor', 'MemStream complete destructor D1 conditionally releases the buffer'),
        (13234, 'call', 'MemStream::read bounds the copy by available bytes and advances the cursor'),
        (32759, 'call', 'MemStream::write checks the size limit and grows storage before copying'),
        (51570, 'call', 'MemStream::skip checks availability and clamps the cursor'),
        (23428, 'accessor', 'MemStream::getAvailableBytes subtracts the position from the size'),
        (54898, 'call', 'MemStream::seek passes the origin and offset to calcSeek'),
        (15635, 'call', 'MemStream::setSize grows capacity if needed and clamps the position'),
        (55296, 'call', 'MemStream::beginRead copies at an offset and allocates a completion token'),
        (59636, 'accessor', 'MemStream::endRead returns the count stored in the completion token'),
    ]),
}


def prepare():
    """Return the unmodified UTF-8 sources and an independent copy of the selection."""
    sources = {}
    pins = {}
    for name in [*HEADERS, *(name for name, _ in UNITS.values())]:
        blob = REVISION+':Code/BF2/'+name
        data = subprocess.check_output(['git', 'cat-file', 'blob', blob], cwd=ROOT)
        pins[name] = sha256(data).hexdigest()
        sources[name] = data.decode('utf-8')
    if digest(pins) != SOURCE_DIGEST:
        raise ValueError('holdout input digest mismatch')
    return sources, deepcopy(UNITS)
