"""Synthetic installer writer used only by extractor tests."""
import hashlib
import struct
import zlib


def cabinet(entries):
    base, table = 32, 544
    directories = list(dict.fromkeys(e.get('directory', '') for e in entries))
    records = table+4*len(directories)
    header = bytearray(records+0x57*len(entries))
    def put(offset, width, value):
        struct.pack_into({2: '<H', 4: '<I', 8: '<Q'}[width], header, offset, value)
    def text(value):
        pos = len(header)
        header.extend(value.encode('ascii')+b'\0')
        return pos
    put(0, 4, 0x28635349)
    put(4, 4, 0x01009500)
    put(12, 4, base)
    put(16, 4, 1)
    put(base+12, 4, table-base)
    put(base+28, 4, len(directories))
    put(base+40, 4, len(entries))
    put(base+44, 4, records-table)
    for index, directory in enumerate(directories):
        put(table+index*4, 4, text(directory)-table)
    volumes = {1: bytearray(64), 2: bytearray(64)}
    nodes = []
    for index, entry in enumerate(entries):
        data = entry.get('data', b'')
        payload = entry.get('payload', data)
        volume = entry.get('volume', 1)
        flags = entry.get('flags', 4 if entry.get('deflated') else 0)
        previous = entry.get('previous')
        offset = len(volumes[volume])
        packed = bytearray()
        if entry.get('deflated'):
            for pos in range(0, len(payload), 32768):
                encoder = zlib.compressobj(wbits=-15)
                block = encoder.compress(payload[pos:pos+32768])+encoder.flush()
                packed.extend(struct.pack('<H', len(block))+block)
        else:
            packed.extend(payload)
        if previous is None:
            volumes[volume].extend(packed)
        else:
            offset = 0
        if entry.get('placeholder'):
            offset = 0
        pos = records+index*0x57
        put(pos, 2, flags)
        put(pos+2, 8, entry.get('size', len(data)))
        put(pos+10, 8, len(packed))
        put(pos+18, 8, offset)
        header[pos+26:pos+42] = hashlib.md5(data).digest()
        put(pos+58, 4, text(entry['path'])-table)
        put(pos+62, 2, directories.index(entry.get('directory', '')))
        put(pos+76, 4, previous if previous is not None else 0)
        header[pos+84] = entry.get('links', 1 if previous is not None else 0)
        put(pos+85, 2, volume)
        for group in entry.get('groups', ['Root - Binaries']):
            groupname = text(group)
            desc = len(header)
            header.extend(bytes(30))
            put(desc, 4, groupname-base)
            put(desc+22, 4, index)
            put(desc+26, 4, index)
            node = len(header)
            header.extend(bytes(12))
            put(node+4, 4, desc-base)
            nodes.append(node)
    if nodes:
        put(base+0x3e, 4, nodes[0]-base)
    for left, right in zip(nodes, nodes[1:]):
        put(left+8, 4, right-base)
    return {'Disk1/data1.cab': bytes(volumes[1]), 'Disk1/data1.hdr': bytes(header),
            'Disk1/data2.cab': bytes(volumes[2])}


def sfx(records):
    image = bytearray(0x300)
    image[:2] = b'MZ'
    struct.pack_into('<I', image, 60, 0x80)
    struct.pack_into('<IHH', image, 0x80, 0x4550, 0x14c, 1)
    struct.pack_into('<H', image, 0x80+20, 0xe0)
    struct.pack_into('<H', image, 0x98, 0x10b)
    struct.pack_into('<II', image, 0x178+16, 0x100, 0x200)
    for path, data in records.items():
        name = path.replace('\\', '/').split('/')[-1]
        image.extend((name+'\0'+path+'\0'+'1.0\0'+str(len(data))+'\0').encode('ascii'))
        image.extend(data)
    return bytes(image)


def installer(entries):
    return sfx(cabinet(entries))
