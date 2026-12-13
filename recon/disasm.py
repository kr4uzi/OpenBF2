"""Indexed ia-32 disassembly from the offline kit; no original is executed."""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import sqlite3
import struct
import tempfile

from match import ELF
from . import build, symbols, toolchains
from .config import ReconError
from .inventory import read_binary, csv_bytes
from .util import atomic_json, atomic_bytes, digest, file_hash

LOGIC_VERSION = 3
KIT = 'gcc336-i386'
COMMAND = ['objdump', '-d', '-z', '-w', '/original/program']
MAX_RAW_BYTES = 1024 * 1024 * 1024
MAX_NAMES_BYTES = 64 * 1024 * 1024
METRICS = ('size', 'instructions', 'conditional_branches', 'backward_jumps', 'calls',
           'indirect_jumps', 'switch_tables', 'other_indirect_jumps', 'floating_point', 'stack_frame', 'string_references', 'data_references')
LINE = re.compile(r'^\s*([0-9a-fA-F]+):\s*((?:[0-9a-fA-F]{2}(?:\s+|$))+)(.*)$')
HEADER = re.compile(r'^([0-9a-fA-F]+) <(.*)>:$')
VALUE = re.compile(r'(?<![\w-])(?:0x[0-9a-fA-F]+)(?![\w])')
BRANCH = re.compile(r'^(?:j\w+|loop\w*)(?:,p[nt])?$')
SSE_FLOAT = re.compile(r'^(?:(?:add|sub|mul|div|sqrt|rsqrt|rcp|min|max|cmp|comi|ucomi|'
                       r'mov[a-z]*|shuf|unpck[lh]|hadd|hsub|addsub|xor|andn?|or|round|dp|blend)'
                       r'(?:ss|sd|ps|pd)|cmp(?:eq|lt|le|unord|neq|nlt|nle|ord)(?:ss|sd|ps|pd)|cvt\w+|movddup|movshdup|movsldup)$')


def container_call(config, kit, work, command, original):
    """The single replaceable boundary for disassembly and batched demangling."""
    from . import remote
    if remote.enabled(config):
        result = remote.run(config, kit, command, work=work, original=original)
    else:
        result = toolchains.run(config, kit, command, work=str(work), capture=True,
                                checkout=False, readonly=True,
                                readonly_sources=((original, '/original/program'),))
    if result.returncode:
        raise ReconError('disasm: kit command failed: '+str(result.stderr or result.stdout))


def function_id(program, row):
    return 'function-'+digest([program, row['address'], row['name'], row.get('unit_table', ''),
                               row.get('unit_index', ''), row.get('binding', ''), row.get('section', '')])[:24]


def parse(stream):
    """Continuation byte lines extend an instruction; headers never invent extents."""
    previous = None
    section = ''
    for line in stream:
        if line.startswith('Disassembly of section '):
            section = line.strip().removeprefix('Disassembly of section ').removesuffix(':')
        match = LINE.match(line)
        if not match:
            if previous is not None:
                yield previous
                previous = None
            continue
        address, raw, text = match.groups()
        address, raw, text = int(address, 16), bytes.fromhex(raw), text.strip()
        if not text and previous is not None and address == previous['address']+len(previous['bytes']):
            previous['bytes'] += raw
            continue
        if previous is not None:
            yield previous
        previous = dict(address=address, bytes=raw, text=text, section=section)
    if previous is not None:
        yield previous


class References:
    def __init__(self, image):
        self.image = image
        self.named = defaultdict(list)
        for s in image.symtab:
            if s.name and s.kind in (1, 2) and 0 < s.section < len(image.sections):
                self.named[s.value].append(s)
        self.starts = sorted(self.named)
        self.prefix_ends = []
        end = 0
        for start in self.starts:
            end = max(end, *(s.value+max(1, s.size) for s in self.named[start]))
            self.prefix_ends.append(end)
        self.ro = [s for s in image.sections if s.flags & 2 and not s.flags & (1 | 4) and s.kind == 1]
        # Linked relocations are not retained by the function judge. Here only
        # dynamic symbol relocations identify GOT slots, without guessing a value.
        self.got_address = None
        for sec in image.sections:
            if sec.kind == 6:
                for offset in range(0, sec.size, 8):
                    tag, value = image.unpack('II', sec.offset+offset)
                    if tag == 0:
                        break
                    if tag == 3:  # DT_PLTGOT, independent of section or symbol names.
                        self.got_address = value
        self.got_slots = {}
        got_sections = [s for s in image.sections if s.name in ('.got', '.got.plt')]
        for sec in image.sections:
            if sec.kind != 9 or image.section(sec.link).kind != 11:
                continue
            for offset in range(0, sec.size, 8):
                address, info = image.unpack('II', sec.offset+offset)
                symbol = image.tables[sec.link][info >> 8]
                if (info & 255 in (6, 7) and symbol.name and
                        any(s.address <= address and address+4 <= s.address+s.size for s in got_sections)):
                    self.got_slots[address] = symbol

    def named_at(self, value, kind=None):
        i = bisect_right(self.starts, value)-1
        candidates = []
        while i >= 0 and self.prefix_ends[i] > value:
            candidates.extend(s for s in self.named[self.starts[i]]
                              if (kind is None or s.kind == kind) and
                              (s.value == value or s.value <= value < s.value+s.size))
            i -= 1
        return min(candidates, key=lambda s: (s.value != value, s.size, s.name), default=None)

    def address_label(self, value, function=None):
        sec = next((s for s in self.image.sections if s.flags & 2 and
                    s.address <= value < s.address+s.size), None)
        if value == 0 or sec is None:
            return None
        if function and function['address'] <= value < function['address']+function['size']:
            return f'L{value-function["address"]:04x}'
        symbol = self.named_at(value)
        if symbol is not None:
            return symbol.name+(f'+0x{value-symbol.value:x}' if value != symbol.value else '')
        return sec.name+f'+0x{value-sec.address:x}'

    def data(self, value, width=None, *, address=None, table_base=None, function=None):
        if address is None:
            address = width is None
        symbol = self.named_at(value)
        label = (symbol.name+(f'+0x{value-symbol.value:x}' if value != symbol.value else '')
                 if symbol is not None else f'0x{value:x}')
        sec = next((s for s in self.ro if s.address <= value < s.address+s.size), None)
        if sec is not None:
            start = sec.offset+value-sec.address
            end = sec.offset+sec.size
            # A zero-size symbol is a name, not a bound on the available bytes.
            if symbol is not None and symbol.size:
                end = min(end, start+symbol.value+symbol.size-value)
            raw = self.image.data[start:min(start+4097, end)]
            entries = []
            for offset in range(0, min(len(raw)//4, 64)*4, 4):
                target = (struct.unpack_from('<I', raw, offset)[0]+(table_base or 0)) & 0xffffffff
                target_label = self.address_label(target, function)
                if target_label is None:
                    break
                entries.append(dict(value=target, label=target_label))
            if entries:
                return dict(kind='table', value=value, label=label, entries=entries,
                            table_relative=table_base is not None)
            # Only taking an address supplies string evidence. A memory read
            # remains numerical even when the same bytes happen to be text.
            if address and symbol is None:
                zero = raw.find(b'\0')
                content = raw[:zero] if zero >= 0 else b''
                try:
                    text = content.decode('utf-8')
                except UnicodeDecodeError:
                    text = ''
                if 0 < zero <= 4096 and text and all(c.isprintable() or c in '\n\r\t' for c in text):
                    return dict(kind='string', value=value,
                                label=json.dumps(text[:256], ensure_ascii=True), shortened=len(text) > 256)
            if symbol is not None and symbol.size and address:
                return dict(kind='data', value=value, label=label, name=symbol.name, hex=raw[:64].hex(' '))
            values = []
            for count in ([width] if width else [4, 8]):
                if count > len(raw):
                    continue
                sample = raw[:count]
                item = dict(size=count, hex=sample.hex(' '))
                if count == 4:
                    item.update(float=decimal32(sample), int32=struct.unpack('<i', sample)[0],
                                uint32=struct.unpack('<I', sample)[0])
                elif count == 8:
                    item.update(double=repr(struct.unpack('<d', sample)[0]), int64=struct.unpack('<q', sample)[0])
                values.append(item)
            return dict(kind='constant', value=value, label=label, values=values,
                        width=width, hex=raw[:width or 8].hex(' '))
        if symbol is not None:
            return dict(kind='function' if symbol.kind == 2 else 'data', value=value, label=label, name=symbol.name)
        return None


def decimal32(raw):
    """The fewest significant decimal digits that round-trip through binary32."""
    value = struct.unpack('<f', raw)[0]
    for digits in range(1, 10):
        text = format(value, f'.{digits}g')
        try:
            if struct.pack('<f', float(text)) == raw:
                return text
        except OverflowError:
            continue
    return repr(value)  # NaN payloads have no decimal round-trip representation.


def operand_width(mnemonic, operands=''):
    """Memory source width; general integer widths follow suffix or register."""
    if mnemonic in ('fldcw', 'fnstcw', 'fstcw', 'fnstsw', 'fstsw'):
        return 2
    if mnemonic in ('fbld', 'fbstp'):
        return 10
    if mnemonic in ('ldmxcsr', 'stmxcsr'):
        return 4
    if mnemonic in ('fldenv', 'fnstenv', 'fstenv'):
        return 28
    if mnemonic in ('frstor', 'fnsave', 'fsave'):
        return 108
    if mnemonic in ('fxsave', 'fxrstor'):
        return 512
    if mnemonic == 'cmpxchg8b':
        return 8
    if mnemonic.startswith('set'):
        return 1
    if mnemonic.startswith(('fild', 'fist', 'fiadd', 'fisub', 'fimul', 'fidiv', 'ficom')):
        return 8 if mnemonic.endswith('ll') else {'s': 2, 'l': 4}.get(mnemonic[-1:])
    if mnemonic.startswith(('fld', 'fst', 'fadd', 'fsub', 'fmul', 'fdiv', 'fcom')):
        return {'s': 4, 'l': 8, 't': 10}.get(mnemonic[-1:])
    conversion = re.match(r'^cvtt?(ss|sd|si|pi|ps|pd|dq)2(ss|sd|si|pi|ps|pd|dq)', mnemonic)
    if conversion:
        source, destination = conversion.groups()
        if source in ('ps', 'dq') and destination in ('pd', 'pi'):
            return 8
        return {'ss': 4, 'sd': 8, 'si': 4, 'pi': 8, 'ps': 16, 'pd': 16, 'dq': 16}[source]
    if mnemonic in ('movlps', 'movhps', 'movlpd', 'movhpd', 'movddup'):
        return 8
    if SSE_FLOAT.fullmatch(mnemonic):
        return 4 if mnemonic.endswith('ss') else 8 if mnemonic.endswith('sd') else 16
    if mnemonic in ('pinsrw', 'pextrw'):
        return 2
    if mnemonic in ('movd', 'movq'):
        return 4 if mnemonic == 'movd' else 8
    if mnemonic.startswith(('movdq', 'movntdq', 'padd', 'psub', 'pmul', 'pcmp', 'pand', 'por', 'pxor', 'pshuf', 'punpck')):
        return 16 if '%xmm' in operands else 8
    if '%xmm' in operands:
        return 16
    integer = re.fullmatch(r'(?:mov|cmp|test|add|adc|sub|sbb|and|or|xor|imul|mul|idiv|div|inc|dec|neg|not|shl|shr|sar|sal|rol|ror|rcl|rcr|bt|btc|btr|bts|cmpxchg|xadd|shld|shrd)([bwlq]?)', mnemonic)
    if integer:
        if integer[1]:
            return {'b': 1, 'w': 2, 'l': 4, 'q': 8}[integer[1]]
        regs = re.findall(r'%(\w+)', re.sub(r'\([^)]*\)', '', operands))
        for register in regs:
            if re.fullmatch(r'[abcd][lh]', register):
                return 1
            if re.fullmatch(r'(?:[abcd]x|[sd]i|[bs]p)', register):
                return 2
            if re.fullmatch(r'e(?:[abcd]x|[sd]i|[bs]p)', register):
                return 4
    extended = re.fullmatch(r'mov[sz]([bw])(?:[wlq])', mnemonic)
    if extended:
        return {'b': 1, 'w': 2}[extended[1]]
    return None


def split_instruction(ins):
    fields = ins['text'].split('#', 1)[0].strip().split(None, 1)
    return (fields[0], fields[1] if len(fields) > 1 else '') if fields else ('', '')


def instruction_args(operands):
    return [a.strip() for a in re.split(r',\s*(?![^()]*\))', operands.split('#', 1)[0].strip())]


THUNK_REGISTERS = dict(ax='eax', bx='ebx', cx='ecx', dx='edx', si='esi', di='edi', bp='ebp')
REGISTER_PARTS = dict(eax=('eax', 'ax', 'al', 'ah'), ebx=('ebx', 'bx', 'bl', 'bh'),
                      ecx=('ecx', 'cx', 'cl', 'ch'), edx=('edx', 'dx', 'dl', 'dh'),
                      esi=('esi', 'si'), edi=('edi', 'di'), ebp=('ebp', 'bp'))


def thunk_register(ins, refs):
    mnemonic, operands = split_instruction(ins)
    direct = re.match(r'^([0-9a-fA-F]+)(?:\s|$)', operands) if mnemonic in ('call', 'calll') else None
    symbol = refs.named_at(int(direct[1], 16), 2) if direct else None
    if symbol is not None and symbol.value == int(direct[1], 16):
        return THUNK_REGISTERS.get(symbol.name.removeprefix('__i686.get_pc_thunk.')) if symbol.name.startswith('__i686.get_pc_thunk.') else None
    return None


def writes_register(ins, register, refs):
    """Conservative AT&T write check, including partial and implicit writes."""
    mnemonic, operands = split_instruction(ins)
    if mnemonic.startswith('rep') and register == 'ecx':
        return True
    while mnemonic in ('rep', 'repz', 'repnz', 'repe', 'repne', 'lock'):
        fields = operands.split(None, 1)
        if not fields:
            return False
        mnemonic, operands = fields[0], fields[1] if len(fields) > 1 else ''
    if mnemonic in ('call', 'calll'):
        return thunk_register(ins, refs) == register
    if (re.fullmatch(r'(?:cmp|test)[bwl]?', mnemonic) or mnemonic.startswith(('push', 'j', 'loop'))
            or mnemonic in ('nop', 'ret', 'retl')):
        return mnemonic.startswith('loop') and register == 'ecx'
    args = instruction_args(operands)
    destinations = args if mnemonic.startswith(('xchg', 'xadd')) else args[-1:]
    if any(arg in ('%'+r for r in REGISTER_PARTS[register]) for arg in destinations):
        return True
    if mnemonic in ('popa', 'popal') or mnemonic == 'cpuid' and register in ('eax', 'ebx', 'ecx', 'edx'):
        return True
    if register in ('eax', 'edx') and (re.fullmatch(r'(?:i?div|mul)[bwl]?', mnemonic) or
                                      re.fullmatch(r'imul[bwl]?', mnemonic) and len(args) == 1):
        return True
    if register == 'eax' and mnemonic.startswith(('cmpxchg', 'lods', 'cbtw', 'cwtl')):
        return True
    if register == 'edx' and mnemonic in ('cltd', 'cwtd'):
        return True
    if register == 'ebp' and mnemonic in ('leave', 'enter'):
        return True
    return bool(register == 'esi' and re.fullmatch(r'(?:movs|lods|cmps)[bwl]?', mnemonic) or
            register == 'edi' and re.fullmatch(r'(?:movs|stos|scas|cmps)[bwl]?', mnemonic))


def pic_base(instructions, row, refs):
    """Validate a table setup anywhere in the function, then all register writes."""
    setups = []
    reason = 'no_setup'
    for n, ins in enumerate(instructions[:-1]):
        register = thunk_register(ins, refs)
        if register is None:
            continue
        following = instructions[n+1]
        add, operands = split_instruction(following)
        immediate = re.fullmatch(r'\$(-?(?:0x[0-9a-fA-F]+|[0-9]+)),\s*%'+register, operands.strip())
        if (ins['address']+len(ins['bytes']) != following['address'] or
                add not in ('add', 'addl') or immediate is None):
            continue
        reason = 'missing_got' if refs.got_address is None else 'got_mismatch'
        value = int(immediate[1], 16 if '0x' in immediate[1] else 10)
        if refs.got_address is not None and (following['address']+value) & 0xffffffff == refs.got_address:
            setups.append((n, register))
    if not setups:
        return dict(setup=False, reason=reason)
    for n, register in setups:
        forbidden = []
        for index, ins in enumerate(instructions):
            mnemonic, operands = split_instruction(ins)
            if index in (n, n+1) or mnemonic in ('pop', 'popl') and operands.strip() == '%'+register:
                continue
            if writes_register(ins, register, refs):
                forbidden.append(index)
        if forbidden:
            reason = 'register_write'
            continue
        if register != 'ebx' and any(i != n and split_instruction(ins)[0] in ('call', 'calll')
                                     for i, ins in enumerate(instructions)):
            reason = 'other_call'
            continue
        return dict(setup=True, reason='', index=n+1, register=register, value=refs.got_address)
    return dict(setup=True, reason=reason)


def normalise(instructions, row, refs, plt):
    start, size = row['address'], row['size']
    labels = set()
    parsed = []
    metrics = dict.fromkeys(METRICS, 0)
    metrics.update(size=size, stack_frame=None)
    referenced, callees = {}, set()
    inside_instruction_jumps = []
    instruction_starts = {i['address'] for i in instructions}
    base = pic_base(instructions, row, refs) if refs.image.kind == 3 else None
    plt_starts = sorted(plt)
    for number, ins in enumerate(instructions):
        text = ins['text']
        fields = text.split(None, 1)
        mnemonic = fields[0] if fields else ''
        operation = mnemonic.split(',', 1)[0]
        operands = fields[1] if len(fields) > 1 else ''
        branch = bool(BRANCH.fullmatch(mnemonic))
        call = mnemonic in ('call', 'calll')
        direct = re.match(r'^([0-9a-fA-F]+)(?:\s|$)', operands) if branch or call else None
        target = int(direct[1], 16) if direct else None
        notes = []
        instruction_table = False
        if target is not None:
            if branch and start <= target < start+size:
                label = f'L{target-start:04x}'
                if target in instruction_starts:
                    labels.add(target-start)
                else:
                    label += ' (inside instruction)'
                    inside_instruction_jumps.append(dict(offset=ins['address']-start, target=target-start))
            else:
                symbol = refs.named_at(target, 2)
                slot = bisect_right(plt_starts, target)-1
                plt_start = plt_starts[slot] if slot >= 0 and target < plt_starts[slot]+16 else None
                label = (plt[plt_start]+(f'+0x{target-plt_start:x}' if target != plt_start else '')) if plt_start is not None else None
                if label is None and symbol is not None:
                    label = symbol.name+(f'+0x{target-symbol.value:x}' if target != symbol.value else '')
                label = label or f'0x{target:x}'
                if call or operation in ('jmp', 'jmpl'):
                    if plt_start is not None:
                        callees.add(plt[plt_start].removesuffix('@plt'))
                    elif symbol is not None:
                        callees.add(symbol.name)
            operands = label
        else:
            # Drop objdump's advisory target comment; numerical values below
            # are independently classified against the original's sections.
            operands = re.sub(r'\s*<.*>\s*$', '', operands)
            operands = operands.split('#', 1)[0].rstrip()
            candidates = []
            args = instruction_args(operands)
            width = operand_width(mnemonic, operands)
            for arg in args:
                address_use = (mnemonic.startswith('lea') or arg.startswith('$') and
                               bool(re.fullmatch(r'(?:mov|push)[bwl]?', mnemonic)))
                if arg.startswith('$') and not address_use:
                    continue
                indexed = bool(re.search(r',%\w+,4\)', arg.replace(' ', '')))
                if refs.image.kind != 3:
                    # A displacement with a run-time base is not an absolute address.
                    if '(' in arg and not re.search(r'\(\s*,', arg):
                        continue
                    candidates.extend((int(m[0], 16), '', address_use, indexed) for m in VALUE.finditer(arg))
                elif base is not None and not base['reason'] and ins['address'] > instructions[base['index']]['address']:
                    pattern = r'(?<![\w])(-?(?:0x[0-9a-fA-F]+|[0-9]+))?\(%'+base['register']+r'(?:,%\w+,4)?\)'
                    for match in re.finditer(pattern, arg.replace(' ', '')):
                        displacement = int(match[1], 16 if '0x' in (match[1] or '') else 10) if match[1] else 0
                        candidates.append(((base['value']+displacement) & 0xffffffff, '@GOTOFF', address_use, indexed))
            for value, relative, address_use, indexed in candidates:
                slot = refs.got_slots.get(value) if relative and not indexed else None
                if slot is not None:
                    ref = dict(kind='function' if slot.kind == 2 else 'data', value=value,
                               label=slot.name, name=slot.name)
                    relative = '@GOT'
                else:
                    ref = refs.data(value, None if address_use else width, address=address_use,
                                    table_base=base['value'] if relative and indexed else None, function=row)
                if ref is not None:
                    ref = dict(ref, relative=relative)
                    referenced[(ref['kind'], ref['value'], ref.get('width'), relative)] = ref
                    notes.append('inferred '+ref['kind']+': '+ref['label']+relative+
                                 (' [literal shortened to 256 characters]' if ref.get('shortened') else ''))
                    if ref['kind'] == 'table':
                        instruction_table = True
                        labels.update(e['value']-start for e in ref['entries'] if e['value'] in instruction_starts and
                                      start <= e['value'] < start+size)
                    if (call or operation in ('jmp', 'jmpl')) and ref['kind'] == 'function':
                        callees.add(ref['name'])
                    if ref['kind'] == 'string': metrics['string_references'] += 1
                    elif ref['kind'] in ('data', 'constant', 'table'): metrics['data_references'] += 1
        metrics['instructions'] += 1
        metrics['conditional_branches'] += int(branch and operation not in ('jmp', 'jmpl'))
        metrics['backward_jumps'] += int(branch and target is not None and start <= target < ins['address'])
        metrics['calls'] += int(call)
        metrics['indirect_jumps'] += int(operation in ('jmp', 'jmpl') and operands.startswith('*'))
        metrics['switch_tables'] += int(instruction_table)
        metrics['other_indirect_jumps'] += int(operation in ('jmp', 'jmpl') and operands.startswith('*') and not instruction_table)
        metrics['floating_point'] += int(mnemonic.startswith('f') or bool(SSE_FLOAT.fullmatch(mnemonic)))
        frame = re.fullmatch(r'\$0x([0-9a-fA-F]+),%esp', operands.replace(' ', ''))
        if mnemonic in ('sub', 'subl') and frame and ins['address']-start <= 32:
            metrics['stack_frame'] = int(frame[1], 16)
        enter = re.match(r'\$0x([0-9a-fA-F]+),\$0x0$', operands)
        if mnemonic == 'enter' and enter:
            metrics['stack_frame'] = int(enter[1], 16)
        parsed.append(dict(offset=ins['address']-start, bytes=ins['bytes'].hex(' '),
                           mnemonic=mnemonic, operands=operands, inferred=notes))
    lines = []
    for ins in parsed:
        if ins['offset'] in labels:
            lines.append(f'L{ins["offset"]:04x}:')
        line = f'+{ins["offset"]:04x}  {ins["bytes"]:<44} {ins["mnemonic"]} {ins["operands"]}'.rstrip()
        if ins['inferred']: line += ' ; '+'; '.join(ins['inferred'])
        lines.append(line)
    return dict(text='\n'.join(lines)+'\n' if lines else '', instructions=parsed, metrics=metrics,
                references=list(referenced.values()), callees=sorted(callees), origin=start,
                inside_instruction_jumps=inside_instruction_jumps, pic=base)


def index_path(config, program):
    return config.root/'targets'/program/'disasm.json'


def open_index(config, program, *, expected_sha=None):
    path = index_path(config, program)
    if not path.exists():
        return None
    manifest = json.loads(path.read_text())
    if manifest.get('sha256') != (expected_sha or file_hash(config.original(program))):
        raise ReconError('disasm: original changed; rerun disasm '+program)
    if manifest.get('logic_version') != LOGIC_VERSION:
        raise ReconError('disasm: stale listing; rerun disasm '+program)
    if manifest.get('symbols_logic_version') != symbols.LOGIC_VERSION:
        raise ReconError('disasm: stale symbol logic; rerun disasm '+program)
    relative = Path(manifest['database'])
    if relative.is_absolute() or '..' in relative.parts or relative.parts[:2] != ('cache', 'disasm'):
        raise ReconError('disasm: invalid database path')
    database = config.root/relative
    if not database.is_file():
        return None
    connection = sqlite3.connect(database.as_uri()+'?mode=ro', uri=True)
    connection.row_factory = sqlite3.Row
    return connection


def read_function(connection, value):
    rows = connection.execute('SELECT * FROM functions WHERE id=? OR name=? ORDER BY id', (value, value)).fetchall()
    if not rows:
        return None
    if len(rows) != 1:
        raise ReconError('disasm: ambiguous function name; use its function id')
    row = rows[0]
    listing = json.loads(connection.execute('SELECT content FROM listings WHERE id=?', (row['listing'],)).fetchone()[0])
    listing['origin'] = row['address']
    return dict(json.loads(row['metadata']), id=row['id'], listing=listing,
                coverage=bool(row['coverage']), failure=row['failure'])


def export(config, program, *, identity_fn=None):
    original = config.original(program)
    data = read_binary(original)
    if data is None:
        raise ReconError('disasm: input is not a program file')
    image = ELF(data)
    # The match reader deliberately accepts only little-endian ia-32.
    sha = hashlib.sha256(data).hexdigest()
    identity = (identity_fn or build.kit_identity)(config, KIT)
    key = digest(dict(sha256=sha, kit=identity, command=COMMAND))
    manifest_path = index_path(config, program)
    if manifest_path.exists():
        manifest = json.loads(manifest_path.read_text())
        if (manifest.get('sha256') == sha and manifest.get('raw_key') == key and
                manifest.get('logic_version') == LOGIC_VERSION and
                manifest.get('symbols_logic_version') == symbols.LOGIC_VERSION):
            try:
                cached = open_index(config, program, expected_sha=sha)
            except (ReconError, sqlite3.Error):
                cached = None
            if cached is not None:
                cached.close()
                difficulty_path = config.root/'targets'/program/'difficulty.csv'
                if (difficulty_path.is_file() and manifest.get('difficulty_sha256') == file_hash(difficulty_path)):
                    return manifest['report']
    table, _, _ = symbols.lists(data, program=program)
    rows = list(csv.DictReader(io.StringIO(table.decode())))
    for row in rows:
        row['address'], row['size'] = int(row['address'], 0), int(row['size'])
    raw_dir = config.root/'cache/disasm'/key
    raw_dir.mkdir(parents=True, exist_ok=True)
    raw = raw_dir/'objdump.txt'
    work_cache = config.root/'cache/work'
    work_cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='export-', dir=work_cache) as temp:
        work = Path(temp)
        if not raw.exists():
            container_call(config, KIT, work, ['sh', '-c', 'exec "$@" > objdump.txt', 'disasm', *COMMAND], original)
            produced = work/'objdump.txt'
            if not produced.is_file() or produced.stat().st_size > MAX_RAW_BYTES:
                raise ReconError('disasm: missing or excessive raw output')
            produced.replace(raw)
        if raw.stat().st_size > MAX_RAW_BYTES:
            raise ReconError('disasm: raw output byte limit exceeded')
        plt = {address: name+'@plt' for address, name in image.plt.items()}
        refs = References(image)
        all_names = {s.name for s in image.symtab if s.name and s.kind in (1, 2)}
        all_names.update(image.plt.values())
        all_names.update(s.name for s in refs.got_slots.values())
        with raw.open(encoding='utf-8', errors='replace') as stream:
            for line in stream:
                header = HEADER.match(line.strip())
                if header and header[2].endswith('@plt'):
                    plt[int(header[1], 16)] = header[2]
                    all_names.add(header[2].removesuffix('@plt'))
        names = sorted(all_names)
        if any('\n' in name or '\r' in name for name in names):
            raise ReconError('disasm: newline in symbol name')
        names_blob = ('\n'.join(names)+'\n').encode()
        if len(names_blob) > MAX_NAMES_BYTES:
            raise ReconError('disasm: demangler input byte limit exceeded')
        demangle_key = digest(dict(names=hashlib.sha256(names_blob).hexdigest(), kit=identity, command=['c++filt']))
        demangled_path = raw_dir/('names-'+demangle_key+'.json')
        if not demangled_path.exists():
            (work/'names').write_bytes(names_blob)
            container_call(config, KIT, work, ['sh', '-c', 'exec c++filt < names > demangled'], original)
            if (work/'demangled').stat().st_size > MAX_NAMES_BYTES:
                raise ReconError('disasm: demangler output byte limit exceeded')
            decoded = (work/'demangled').read_text(encoding='utf-8').splitlines()
            if len(decoded) != len(names):
                raise ReconError('disasm: demangler changed name count')
            atomic_json(demangled_path, dict(zip(names, decoded)))
        demangled = json.loads(demangled_path.read_text())
        database = work/'listings.sqlite'
        db = sqlite3.connect(database)
        try:
            db.executescript('''
                CREATE TABLE raw(address INTEGER PRIMARY KEY, bytes BLOB, text TEXT);
                CREATE TABLE listings(id TEXT PRIMARY KEY, content TEXT);
                CREATE TABLE functions(id TEXT PRIMARY KEY, name TEXT, address INTEGER, listing TEXT,
                                       metadata TEXT, coverage INTEGER, failure TEXT);
                CREATE INDEX function_name ON functions(name);
            ''')
            with raw.open(encoding='utf-8', errors='replace') as stream:
                for ins in parse(stream):
                    db.execute('INSERT INTO raw VALUES(?,?,?)', (ins['address'], ins['bytes'], ins['text']))
            source_symbols = defaultdict(list)
            ordered = [s for s in image.symtab if s.kind == 2 and s.section]
            neighbours = {}
            address_order = sorted(r['address'] for r in rows)
            units = defaultdict(list)
            for s in ordered:
                source_symbols[(s.value, s.size, s.name)].append(s)
            for row in rows:
                # Use the symbol stage's file-record assignment, including the
                # kept weak copy's record. Unassigned functions have no unit.
                table = source_symbols[(row['address'], row['size'], row['name'])][0].table
                unit = (row['unit_table'] or str(table), row['unit_index'] or row.get('emitted_index', ''))
                if unit[1] != '':
                    units[unit].append(row)
            for functions in units.values():
                functions.sort(key=lambda r: (r['address'], r['name']))
                for n, row in enumerate(functions):
                    previous = functions[n-1] if n else None
                    following = functions[n+1] if n+1 < len(functions) else None
                    def intervening(other):
                        if other is None:
                            return 0
                        low, high = sorted((row['address'], other['address']))
                        return max(0, bisect_left(address_order, high)-bisect_right(address_order, low))
                    neighbours[function_id(program, row)] = dict(previous=previous['name'] if previous else '',
                        next=following['name'] if following else '', previous_intervening=intervening(previous),
                        next_intervening=intervening(following))
            clones = {}
            byte_groups = defaultdict(set)
            failures, inferred = [], Counter()
            pic_report = dict(functions_with_setup=0, functions_annotated=0, skipped=Counter(), references=Counter())
            inside_jumps = []
            total_instructions = coverage = 0
            difficulty = []
            for row in rows:
                start, size = row['address'], row['size']
                section = next((i for i, s in enumerate(image.sections) if s.name == row['section']), None)
                body = image.bytes(section, start-image.section(section).address, size)
                instructions = [dict(address=a, bytes=bytes(b), text=t) for a, b, t in db.execute(
                    'SELECT * FROM raw WHERE address>=? AND address<? ORDER BY address', (start, start+size))]
                cursor = start
                exact = True
                bad = False
                for ins in instructions:
                    exact &= ins['address'] == cursor
                    cursor = ins['address']+len(ins['bytes'])
                    bad |= '(bad)' in ins['text']
                exact &= cursor == start+size and b''.join(i['bytes'] for i in instructions) == body
                failure = '; '.join(x for x in ('instruction bytes do not cover symbol extent' if not exact else '',
                                               '(bad) instruction' if bad else '') if x)
                covered = bool(exact and not bad)
                coverage += covered
                if failure: failures.append(dict(name=row['name'], address=f'0x{start:x}', reason=failure))
                listing = normalise(instructions, row, refs, plt)
                inside_jumps.extend(dict(name=row['name'], address=f'0x{start:x}', **jump)
                                    for jump in listing['inside_instruction_jumps'])
                if listing['pic'] is not None:
                    pic = listing['pic']
                    pic_report['functions_with_setup'] += int(pic['setup'])
                    if pic['reason']:
                        pic_report['skipped'][pic['reason']] += 1
                    else:
                        pic_report['functions_annotated'] += int(bool(listing['references']))
                        if not listing['references']:
                            pic_report['skipped']['no_references'] += 1
                        for ins in listing['instructions']:
                            for note in ins['inferred']:
                                pic_report['references'][note.split()[1].rstrip(':')] += 1
                total_instructions += listing['metrics']['instructions']
                for ins in listing['instructions']:
                    for note in ins['inferred']:
                        inferred[note.split()[1].rstrip(':')] += 1
                listing['callee_prototypes'] = {name: demangled.get(name, name) for name in listing['callees']}
                normalized = dict(text=listing['text'], callees=listing['callees'],
                                  prototypes=listing['callee_prototypes'])
                if size:
                    byte_groups[hashlib.sha256(body).hexdigest()].add(digest(normalized))
                content = {k: v for k, v in listing.items() if k != 'origin'}
                clone_key = digest(dict(content, coverage=covered, failure=failure))
                if clone_key not in clones:
                    clones[clone_key] = function_id(program, row)
                    db.execute('INSERT INTO listings VALUES(?,?)', (clone_key, json.dumps(listing, sort_keys=True)))
                syms = source_symbols[(start, size, row['name'])]
                symbol = syms.pop(0)
                metadata = dict(row, prototype=demangled.get(row['name'], row['name']),
                                symbol_table=symbol.table, symbol_index=symbol.index,
                                neighbours=neighbours.get(function_id(program, row), dict(previous='', next='')),
                                clone_representative=clones[clone_key], body=body.hex(' ') if size <= 16 else '')
                identifier = function_id(program, row)
                db.execute('INSERT INTO functions VALUES(?,?,?,?,?,?,?)',
                           (identifier, row['name'], start, clone_key, json.dumps(metadata, sort_keys=True), int(covered), failure))
                difficulty.append(dict(function=identifier, name=row['name'], address=f'0x{start:x}',
                                       coverage=covered, **listing['metrics']))
            db.execute('DROP TABLE raw')
            db.commit()
            db.execute('VACUUM')
        finally:
            db.close()
        if file_hash(original) != sha:
            raise ReconError('disasm: original changed during export')
        database_path = raw_dir/('listings-'+digest([program, LOGIC_VERSION, symbols.LOGIC_VERSION])+'.sqlite')
        database.replace(database_path)
    report = dict(program=program, functions=len(rows), exact_coverage=coverage, failures=failures,
                  instructions=total_instructions, inferred_references=dict(sorted(inferred.items())),
                  shared_listings=len(clones), byte_identical_groups_split=sum(len(v) > 1 for v in byte_groups.values()),
                  inside_instruction_jumps=inside_jumps)
    if image.kind == 3:
        report['pic'] = pic_report
    destination = config.root/'targets'/program
    difficulty_blob = csv_bytes(('function', 'name', 'address', 'coverage', *METRICS), difficulty)
    atomic_bytes(destination/'difficulty.csv', difficulty_blob)
    atomic_json(index_path(config, program), dict(logic_version=LOGIC_VERSION,
                symbols_logic_version=symbols.LOGIC_VERSION, raw_key=key, sha256=sha,
                database=database_path.relative_to(config.root).as_posix(), report=report,
                difficulty_sha256=hashlib.sha256(difficulty_blob).hexdigest()))
    return report


def report_text(report):
    lines = [f'{report["program"]}: functions {report["functions"]}; exact coverage {report["exact_coverage"]}; '
             f'failures {len(report["failures"])}; instructions {report["instructions"]}; shared listings {report["shared_listings"]}',
             'Inferred references: '+json.dumps(report['inferred_references'], sort_keys=True)]
    if 'pic' in report:
        lines.append('Position-independent table register: '+json.dumps(report['pic'], sort_keys=True))
    lines.append(f'Byte-identical groups split because targets differ: {report["byte_identical_groups_split"]}')
    lines.append(f'Jumps inside instructions: {len(report["inside_instruction_jumps"])}')
    lines.extend('inside instruction '+j['name']+f': +0x{j["offset"]:x} -> +0x{j["target"]:x}'
                 for j in report['inside_instruction_jumps'])
    lines.extend('failure '+f['name']+': '+f['reason'] for f in report['failures'][:20])
    return '\n'.join(lines)+'\n'
