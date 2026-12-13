"""Recognised x86 linker filler encodings."""
PADDING = (b'\x90', b'\x8d\x76\x00', b'\x8d\x74\x26\x00', b'\x8d\xb6\x00\x00\x00\x00',
           b'\x8d\xb4\x26\x00\x00\x00\x00', b'\x8d\xbc\x27\x00\x00\x00\x00', b'\x66\x90', b'\x89\xf6', b'\x8d\xbf\x00\x00\x00\x00')


def padding_instruction(code, cursor, machine=3):
    if machine == 3 and code[cursor:cursor+1] == b'\xeb' and cursor+2 <= len(code):
        length = code[cursor+1]
        if length < 128 and code[cursor+2:cursor+2+length] == b'\x90'*length:
            return 2+length
    start = cursor
    while code[cursor:cursor+1] == b'\x66':
        cursor += 1
    if machine == 62 and cursor-start <= 4 and code[cursor:cursor+1] == b'\x90':
        return cursor-start+1
    if code[cursor:cursor+2] == b'\x0f\x1f' and cursor+3 <= len(code):
        modrm = code[cursor+2]; mod, reg, rm = modrm >> 6, (modrm >> 3) & 7, modrm & 7
        if mod != 3 and reg == 0:
            end = cursor+3
            if rm == 4:
                if end == len(code): return 0
                base = code[end] & 7; end += 1
            else:
                base = rm
            end += 1 if mod == 1 else 4 if mod == 2 or (mod == 0 and base == 5) else 0
            if end <= len(code) and end-start <= 15:
                return end-start
    for instruction in PADDING if machine == 3 else ():
        if code.startswith(instruction, start):
            return len(instruction)
    return 0



def filler_only(code, machine=3):
    limit = len(code.rstrip(b'\0'))
    cursor = 0
    while cursor < limit:
        length = padding_instruction(code, cursor, machine)
        if not length:
            return False
        cursor += length
    return True
