"""Read compilation-unit root DIEs, without inferring missing unit provenance."""
from .config import ReconError
from .identify import Reader


def compilation_units(info, abbrev, strings, endian):
    r = Reader(info, endian)
    ar = Reader(abbrev, endian)
    sr = Reader(strings, endian)

    def leb(reader, cursor, signed=False):
        value = shift = 0
        while True:
            byte, = reader.unpack('B', cursor)
            cursor += 1
            value |= (byte & 127) << shift
            shift += 7
            if shift > 70:
                raise ReconError('DWARF: oversized LEB128')
            if byte < 128:
                if signed and byte & 64:
                    value -= 1 << shift
                return value, cursor

    def form_value(form, cursor, address_size, offset_size, version):
        sizes = {1: address_size, 5: 2, 6: 4, 7: 8, 11: 1, 12: 1,
                 14: offset_size, 16: address_size if version == 2 else offset_size,
                 17: 1, 18: 2, 19: 4, 20: 8, 23: offset_size, 31: offset_size}
        if form in sizes:
            size = sizes[form]
            value = int.from_bytes(r.take(cursor, size), 'little' if endian == '<' else 'big')
            return (sr.string(value) if form == 14 else value), cursor + size
        if form == 8:
            value = r.string(cursor)
            return value, info.index(b'\0', cursor) + 1
        if form in (13, 15, 21):
            return leb(r, cursor, signed=form == 13)
        if form == 22:
            actual, cursor = leb(r, cursor)
            return form_value(actual, cursor, address_size, offset_size, version)
        if form == 25:
            return True, cursor
        if form in (3, 4, 9, 10, 24):
            if form in (9, 24):
                length, cursor = leb(r, cursor)
            else:
                size = {3: 2, 4: 4, 10: 1}[form]
                length = int.from_bytes(r.take(cursor, size), 'little' if endian == '<' else 'big')
                cursor += size
            return r.take(cursor, length).hex(), cursor + length
        raise ReconError(f'DWARF: unsupported root attribute form {form:#x}')

    result = []
    cursor = 0
    while cursor < len(info):
        start = cursor
        length, = r.unpack('I', cursor)
        cursor += 4
        offset_size = 4
        if length == 0xffffffff:
            length, = r.unpack('Q', cursor)
            cursor += 8
            offset_size = 8
        end = cursor + length
        r.take(cursor, length)
        version, = r.unpack('H', cursor)
        cursor += 2
        if version not in (2, 3, 4):
            raise ReconError(f'DWARF: unit version {version} unsupported (root reader supports 2–4)')
        offset = int.from_bytes(r.take(cursor, offset_size), 'little' if endian == '<' else 'big')
        cursor += offset_size
        address_size, = r.unpack('B', cursor)
        cursor += 1
        if address_size not in (4, 8):
            raise ReconError('DWARF: invalid address size')
        code, cursor = leb(r, cursor)
        acursor = offset
        specification = None
        while True:
            entry, acursor = leb(ar, acursor)
            if not entry:
                break
            tag, acursor = leb(ar, acursor)
            _, = ar.unpack('B', acursor)
            acursor += 1
            attributes = []
            while True:
                attr, acursor = leb(ar, acursor)
                form, acursor = leb(ar, acursor)
                if not attr and not form:
                    break
                attributes.append((attr, form))
            if entry == code:
                if tag != 0x11:
                    raise ReconError('DWARF: root is not a compilation unit')
                specification = attributes
                break
        if specification is None:
            raise ReconError('DWARF: missing root abbreviation')
        attrs = {}
        for attr, form in specification:
            value, cursor = form_value(form, cursor, address_size, offset_size, version)
            attrs[attr] = value
        if cursor > end:
            raise ReconError('DWARF: root extends beyond compilation unit')
        record = {'offset': start, 'version': version}
        for number, key in ((3, 'name'), (0x25, 'producer'), (0x1b, 'comp_dir'),
                            (0x11, 'low_pc'), (0x12, 'high_pc'), (0x55, 'ranges_offset')):
            if number in attrs:
                record[key] = attrs[number]
        result.append(record)
        cursor = end
    return result
