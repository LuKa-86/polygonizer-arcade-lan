#!/usr/bin/env python3
"""engine/rom_crcs.h from packaging/arcade-lan-kit/romlist.txt: each chip's name and checksum, for the games whose own tables have no checksums
(engine/romzip.c finds a chip by it when no file has its name). A name that means two different chips is left out.  Usage: python tools/make_rom_crcs.py"""
import os, collections
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'
m = collections.defaultdict(set)
for l in open(R + 'packaging/arcade-lan-kit/romlist.txt', encoding='utf-8'):
    p = l.split()
    if len(p) >= 3 and l[0] not in '#[': m[p[2]].add((int(p[0].lstrip('?'), 16), int(p[1])))
one = sorted((n, *next(iter(v))) for n, v in m.items() if len(v) == 1)
with open(R + 'engine/rom_crcs.h', 'w', encoding='utf-8', newline='\n') as f:
    f.write('/* made by tools/make_rom_crcs.py from packaging/arcade-lan-kit/romlist.txt: do not edit */\nstatic const struct { const char *name; uint32_t crc, size; } k_rom_crcs[] = {\n')
    for n, c, s in one: f.write('    { "%s", 0x%08x, %d },\n' % (n, c, s))
    f.write('};\n/* the chip\'s checksum, 0 = not in the list */\nstatic uint32_t rom_crc_of(const char *name, uint32_t size)\n{\n    for (size_t i = 0; name && i < sizeof k_rom_crcs / sizeof k_rom_crcs[0]; i++)\n'
            '        if (k_rom_crcs[i].size == size && !strcmp(k_rom_crcs[i].name, name)) return k_rom_crcs[i].crc;\n    return 0;\n}\n')
print(len(one), 'chips;', 'left out:', [n for n, v in m.items() if len(v) > 1])
