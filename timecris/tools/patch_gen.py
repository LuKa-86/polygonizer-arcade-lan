#!/usr/bin/env python3
"""patch_gen.py -- the hand-made changes to the translated program (run it after tools/namco22/lift_split.py; run twice = no change).

0x93D6   the gun's X: widescreen's sides can be shot at (tc_gun_side, src/tc_game.c)
0x19010  the Story mode begins at stage 0: at the stage of the Esc menu instead (tc_story_stage; 0 as the ROM)
0x16290  and at the menu's area of it (tc_story_area; 0 as the ROM)
0x1651A  an area without an opening scene goes straight to its first section, as after "AREA CLEAR" (tc_area_start; 2 = there is none)
0x1656C, 0x166C6, 0x1679C, 0x16CCE  the loops of the opening scene, of play and of the continue: the menu's stage and area at once (tc_area_jump)"""
import glob, os, re, sys
G = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gen')
SUBS = [
    ('A_93D6: ', r'(  P_93D6_2: )(u10500 = \([^;]*;)', '{ uint32_t tc_gun_side(uint32_t, uint32_t); u10500 = tc_gun_side((uint32_t)(u49b00 & 0xFFFFU), (uint32_t)(RG2(0x2) & 0xFFFFU)); }', 'tc_gun_side('),
    ('A_19010: ', r'(  P_19010_1: )(ua600 = \(0x0ULL\) & 0xFFFFULL;)', '{ uint32_t tc_story_stage(void); ua600 = tc_story_stage(); }', 'tc_story_stage('),
    ('A_16290: ', r'(  P_16290_2: )(u10500 = \(\(u49b00 & 0xFFFFULL\)\) & 0xFFFFULL;)', '{ uint32_t tc_story_area(void); u10500 = tc_story_area(); }', 'tc_story_area('),
    ('A_1651A: ', r'(A_1651A: RR_INS\(0x1651AU\);)()', ' { uint32_t tc_area_start(uint32_t); RS2(0x1E, tc_area_start((uint32_t)(RG2(0x1E) & 0xFFFFU))); }', 'tc_area_start('),
    ('A_1656C: ', r'(A_1656C: RR_INS\(0x1656CU\);)()', ' { int tc_area_jump(void); if (tc_area_jump()) goto A_16288; }', 'tc_area_jump('),
    ('A_166C6: ', r'(A_166C6: RR_INS\(0x166C6U\);)()', ' { int tc_area_jump(void); if (tc_area_jump()) goto A_16288; }', 'tc_area_jump('),
    ('A_1679C: ', r'(A_1679C: RR_INS\(0x1679CU\);)()', ' { int tc_area_jump(void); if (tc_area_jump()) goto A_16288; }', 'tc_area_jump('),
    ('A_16CCE: ', r'(A_16CCE: RR_INS\(0x16CCEU\);)()', ' { int tc_area_jump(void); if (tc_area_jump()) goto A_16288; }', 'tc_area_jump('),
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
