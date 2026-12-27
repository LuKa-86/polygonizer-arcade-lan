#!/usr/bin/env python3
"""patch_gen.py -- the hand-made changes to the translated program (run it after tools/namco22/lift_split.py; run twice = no change).

0x93D6   the gun's X: widescreen's sides can be shot at (tc_gun_side, src/tc_game.c)
0x19010  the Story mode begins at stage 0: at the stage of the Esc menu instead (tc_story_stage; 0 as the ROM)"""
import glob, os, re, sys
G = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gen')
SUBS = [
    ('A_93D6: ', r'(  P_93D6_2: )(u10500 = \([^;]*;)', '{ uint32_t tc_gun_side(uint32_t, uint32_t); u10500 = tc_gun_side((uint32_t)(u49b00 & 0xFFFFU), (uint32_t)(RG2(0x2) & 0xFFFFU)); }', 'tc_gun_side('),
    ('A_19010: ', r'(  P_19010_1: )(ua600 = \(0x0ULL\) & 0xFFFFULL;)', '{ uint32_t tc_story_stage(void); ua600 = tc_story_stage(); }', 'tc_story_stage('),
]
for label, pat, new, mark in SUBS:
    for p in sorted(glob.glob(G + '/tc_lifted_[0-9]*.c')):
        t = open(p, encoding='utf-8', newline='').read(); at = t.find('\n' + label)
        if at < 0: continue
        if mark in t[at:at + 3000]: print(label, 'already patched'); break
        m = re.compile(pat).search(t, at, at + 3000)
        if not m: sys.exit(label + 'does not look as expected: not patched')
        t = t[:m.start()] + m[1] + new + '   /* tools/patch_gen.py */' + t[m.end():]
        open(p, 'w', encoding='utf-8', newline='').write(t); print(label, 'patched'); break
    else: sys.exit(label + 'not found')
