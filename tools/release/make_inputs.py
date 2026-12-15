"""make_inputs.py OUT_DIR -- what the Linux and macOS release builds need besides this repository, from this PC's finished builds.

The translated programs (each game's gen/) are made from the ROMs, so they are never in git. The release builds on GitHub's machines
get them from a private bundle on the DRAFT release (removed before the release is published). Run after every build in
tools/release/builds.txt has finished (MSYS2, ninja on PATH):

  OUT_DIR/inputs/...        every git-ignored file under a gen/ folder that a build reads (+ the headers and .inc files beside them)
  OUT_DIR/placeholders.txt  every OTHER git-ignored file a build lists as an input (ROM pieces in extracted/, *.bin, *.pcode): the
                            builds on GitHub get EMPTY stand-ins dated 2001, so nothing ROM-made beyond gen/ leaves this PC. Their
                            only job is to exist and be older than gen/, so the steps that translate them again do not run.
"""
import os, shutil, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
out = os.path.abspath(sys.argv[1])
builds = [l.split('|') for l in open(os.path.join(ROOT, 'tools', 'release', 'builds.txt')) if l.strip() and not l.startswith('#')]

inputs = set()
for src, bdir, _opts in builds:
    r = subprocess.run(['ninja', '-C', os.path.join(ROOT, bdir), '-t', 'inputs'], capture_output=True, text=True)
    if r.returncode: sys.exit(f'{bdir}: ninja -t inputs failed: {r.stderr.strip()}')
    for line in r.stdout.splitlines():
        p = os.path.abspath(line.strip().strip('"'))
        if not p.startswith(ROOT + os.sep): continue                    # system libraries
        rel = os.path.relpath(p, ROOT).replace(os.sep, '/')
        if any(c.startswith('build') for c in rel.split('/')[:-1]): continue     # made by the build itself
        inputs.add(rel)

ignored = set(p for p in subprocess.run(['git', '-C', ROOT, 'check-ignore', '-z', '--stdin'], input='\0'.join(sorted(inputs)) + '\0',
                                        capture_output=True, text=True).stdout.split('\0') if p)     # -z: names exactly, never quoted
gen = sorted(p for p in ignored if '/gen/' in '/' + p)
other = sorted(p for p in ignored if p not in gen and os.path.isfile(os.path.join(ROOT, p)))
gendirs = sorted({os.path.dirname(p) for p in gen})
for d in gendirs:                                                       # headers and included pieces beside the translated sources
    for f in os.listdir(os.path.join(ROOT, d)):
        if f.endswith(('.h', '.inc')): gen.append(d + '/' + f)
gen = sorted(set(gen))

if os.path.exists(out): shutil.rmtree(out)
for p in gen:
    dst = os.path.join(out, 'inputs', p)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(os.path.join(ROOT, p), dst)
open(os.path.join(out, 'placeholders.txt'), 'w', newline='\n').write(''.join(p + '\n' for p in other))
size = sum(os.path.getsize(os.path.join(ROOT, p)) for p in gen)
print(f'{len(gen)} translated files ({size >> 20} MB) in {len(gendirs)} gen folders; {len(other)} stand-ins')
