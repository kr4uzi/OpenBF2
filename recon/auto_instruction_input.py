"""Read-only local instruction diagnostics from the object of a saved comparison."""
from collections import Counter
import os
from pathlib import Path
import re
import subprocess
import tempfile

from . import auto_data, disasm
from . import programs
from .config import ReconError


_MAX_OUTPUT = 4 * 1024 * 1024
_NAME = re.compile(r'[a-zA-Z_.$][a-zA-Z_.$0-9]{0,1023}')


def _dump(data, section, start, stop):
    # Disassemble a private copy of the exact bytes verified by _cached, never
    # a path a concurrent comparison might replace. Nothing here executes it.
    with tempfile.TemporaryDirectory() as work, tempfile.TemporaryFile() as output:
        path = Path(work)/'unit.o'
        path.write_bytes(data)
        subprocess.run([programs.path('objdump'), '-d', '-z', '--section='+section, f'--start-address={start}',
                        f'--stop-address={stop}', str(path)], stdin=subprocess.DEVNULL,
                       stdout=output, stderr=subprocess.DEVNULL, env=dict(os.environ, LC_ALL='C'),
                       timeout=5, check=True)
        if output.tell() > _MAX_OUTPUT:
            return []
        output.seek(0)
        return list(disasm.parse(output.read(_MAX_OUTPUT).decode('ascii').splitlines()))


def _direct(ins, raw, fields, names, starts):
    """Use the encoded displacement, never objdump's guessed destination in a .o."""
    end = ins['address'] + len(raw)
    near = ((len(raw) == 5 and raw[0] in (0xe8, 0xe9))
            or (len(raw) == 6 and raw[0] == 0x0f and 0x80 <= raw[1] <= 0x8f))
    short = len(raw) == 2 and (0x70 <= raw[0] <= 0x7f or 0xe0 <= raw[0] <= 0xe3 or raw[0] == 0xeb)
    if not (near or short):
        return '?'
    displacement = int.from_bytes(raw[-4:] if near else raw[-1:], 'little', signed=True)
    if fields:
        # IA-32 REL: S + A - P. P is the address of the displacement,
        # four bytes before the processor's reference point.
        rel = fields[0]
        if (near and len(fields) == 1 and rel.offset == end-4 and rel.kind == 2
                and displacement == -4 and rel.symbol.kind in (0, 2) and rel.symbol.name in names):
            return rel.symbol.name
        return '?'
    target = end + displacement
    return f'L{starts[target]:04x}' if target in starts else '?'


def _rows(obj, fn, listing):
    raw = obj.bytes(fn.section, fn.value, fn.size)
    starts = {i['address']: i['address']-fn.value for i in listing}
    names = {name for name, count in Counter(s.name for s in obj.symtab).items()
             if count == 1 and _NAME.fullmatch(name)}
    relocations = iter(r for r in obj.relocations.get(fn.section, ())
                       if r.offset+4 > fn.value and r.offset < fn.value+fn.size)
    rel = next(relocations, None)
    result = []
    offset = 0
    for ins in listing:
        code = ins['bytes']
        mnemonic, args = disasm.split_instruction(ins)
        if (ins['section'] != obj.section(fn.section).name or ins['address'] != fn.value+offset
                or not 1 <= len(code) <= 15 or raw[offset:offset+len(code)] != code
                or not re.fullmatch(r'[a-zA-Z][a-zA-Z0-9_.]*(?:,p[nt])?', mnemonic)):
            return []
        fields = []
        end = ins['address'] + len(code)
        while rel is not None and rel.offset < end:
            if rel.offset < ins['address'] or rel.offset+4 > end:
                return []
            fields.append(rel)
            rel = next(relocations, None)
        args = re.sub(r'\s*<.*>\s*$', '', args)
        if (disasm.BRANCH.fullmatch(mnemonic) or mnemonic.startswith('call')) and not args.startswith('*'):
            args = _direct(ins, code, fields, names, starts)
        row = dict(offset=offset, bytes=code.hex(' '), mnemonic=mnemonic, operands=args)
        notes = []
        for field in fields:
            if field.kind == 1 and field.symbol.name in names and field.symbol.kind in (0, 1, 2):
                at = field.offset-fn.value
                addend = int.from_bytes(raw[at:at+4], 'little', signed=True)
                notes.append('R_386_32: '+field.symbol.name+(f'{addend:+#x}' if addend else ''))
        if notes:
            row['inferred'] = notes
        result.append(row)
        offset += len(code)
    return result if offset == fn.size else []


def instructions(root, unit_key, report, name):
    """Return fully covered AT&T instructions or no feedback if unavailable."""
    try:
        if not re.fullmatch(r'[1-9][0-9]*:[1-9][0-9]*', unit_key):
            return []
        obj = auto_data._cached(root, unit_key, report)
        if obj.kind != 1 or len(obj.data) > 16 * 1024 * 1024:
            return []
        fn = obj.function(name)
        section = obj.section(fn.section)
        if (fn.size > 65536 or section.address or not _NAME.fullmatch(section.name)
                or sum(s.name == section.name for s in obj.sections) != 1):
            return []
        return _rows(obj, fn, _dump(obj.data, section.name, fn.value, fn.value+fn.size))
    except (OSError, ValueError, TypeError, LookupError, ReconError, subprocess.SubprocessError):
        return []
