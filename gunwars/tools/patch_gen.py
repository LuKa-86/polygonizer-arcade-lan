#!/usr/bin/env python3
"""patch_gen.py -- the hand-made change to the translated program (gen/ is made by regen.sh, which runs this last; run twice = no change).

0x800085F0 is the game's own question "which country's version am I?": `jr ra; clear v0`, so always 0 = Japan in this ROM set, but 30
places ask it and carry seven versions' texts. It now answers gw_region() (src/gw_game.c: Options > Language; 0 as the ROM)."""
import os, re, sys
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gen', 'gunwars_lifted_00.c')
t = open(p, encoding='utf-8', newline='').read()
if 'gw_region()' in t: print('already patched'); sys.exit(0)
at = t.index('A_800085F0: RR_INS(0x800085F0U); /* jr ra */')
m = re.compile(r'(  P_800085F0_6: )RS8\(0x10, 0x0ULL\);').search(t, at, at + 1500)
if not m: sys.exit('0x800085F0 does not look as expected: not patched')
t = t[:m.start()] + m[1] + '{ extern int gw_region(void); RS8(0x10, (uint64_t)gw_region()); }   /* tools/patch_gen.py */' + t[m.end():]
open(p, 'w', encoding='utf-8', newline='').write(t); print('patched')
