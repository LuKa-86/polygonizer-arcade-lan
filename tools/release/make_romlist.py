# make_romlist.py CAT.json USE.json OUT : romlist.txt from MAME's own list (mame -listxml): "[set]" then "crc size name" a line. USE.json: the files each game has
# unpacked here, so what it does not read is left out. "?" before the checksum: under 4 KB (logic chips), the game does without it. A board's own chip (namco*) is listed once, under the board
import json,sys
g=json.load(open(sys.argv[1])); use=json.load(open(sys.argv[2])); dev={c[2] for k,v in g.items() if k.startswith('namco') for c in v if c[2]}
with open(sys.argv[3],'w',newline='\n') as f:
    f.write('# The ROM files each game uses, as MAME lists them: checksum, size, name. The launcher finds them by checksum, whatever they are called.\n')
    for k in sorted(g):
        seen=set(); L=[]
        for n,s,c,m,st in g[k]:
            if not c or (c in dev and not k.startswith('namco')) or n in seen or (k in use and c not in use[k]) or (k not in use and not k.startswith('namco')): continue
            seen.add(n); L.append(f'{"?" if s<4096 else ""}{c} {s} {n}\n')
        if L: f.write(f'[{k}]\n'+''.join(L))
