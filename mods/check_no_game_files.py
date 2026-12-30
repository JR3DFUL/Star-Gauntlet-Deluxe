"""Refuses to let game data into the repository.

    python mods/check_no_game_files.py            what is staged for the next commit
    python mods/check_no_game_files.py --all      everything in the repository's current state
    python mods/check_no_game_files.py --install  run it by itself before every commit on this PC

This repository holds only the project's own code. Pictures, sounds, models, texts and ROMs are made or read on the player's PC, from the
player's own games, by mods/setup_star_gauntlet.py. Under mods/ nothing but plain text of a few kinds is allowed.
"""
import os
import re
import subprocess
import sys

OWN = 'mods/'
KINDS = ('.c', '.h', '.py', '.sh', '.md', '.json', '.def', '.txt', '.bat', '')                       # what may be under mods/
NEVER = re.compile(r'(\.(gb|gbc|nes|sfc|smc|gba|nds|3ds|n64|z64|wbfs|iso|xci|nsp|nsz|nca|cmp|zs|bfres|bntx|ptcl|bflan|bflyt|arc|sarc|msbt|cndbin|bfstm|bfwav|bwav|'
                   r'bfsar|byml|raw|gbs|sav)$)|(^|/)(prod|title)\.keys$|(^|/)romfs(\.off)?/|(^|/)exefs/|^games/', re.I)
MAX = 160 * 1024
TABLE = re.compile(rb'(?:\s*-?(?:0x[0-9a-fA-F]+|\d+(?:\.\d+)?)f?\s*,){400,}')                         # a long list of numbers is probably converted data
CODED = re.compile(rb'[A-Za-z0-9+/=]{400,}|(?:\\x[0-9a-fA-F]{2}){100,}')
KNOWN = {'mods/DreamLand/tools/gbtest.c': 'the processor timings, published in every Game Boy manual'}
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def git(*a):
    return subprocess.run(['git'] + list(a), capture_output=True, check=True, cwd=ROOT).stdout


def problems(name, data):
    if NEVER.search(name):
        yield 'a game file or a folder for game files'
    if not name.startswith(OWN):
        return
    if os.path.splitext(name)[1].lower() not in KINDS:
        yield 'only source text is allowed here'
    if b'\0' in data:
        yield 'not a text file'
    if len(data) > MAX:
        yield 'larger than %d KB' % (MAX // 1024)
    if name not in KNOWN and (TABLE.search(data) or CODED.search(data)):
        yield 'a long table of numbers or coded data'


def main():
    if '--install' in sys.argv:
        p = os.path.join(git('rev-parse', '--git-path', 'hooks').decode().strip(), 'pre-commit')
        if os.path.exists(p):
            sys.exit('There is already a pre-commit hook: %s' % p)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', newline='\n') as f:
            f.write('#!/bin/sh\nexec "%s" mods/check_no_game_files.py\n' % sys.executable.replace('\\', '/'))
        print('Installed: %s' % p)
        return
    where = 'HEAD:' if '--all' in sys.argv else ':'
    names = git('ls-tree', '-r', '-z', '--name-only', 'HEAD') if '--all' in sys.argv else git('diff', '--cached', '-z', '--name-only', '--diff-filter=ACMR')
    bad = 0
    names = [n for n in names.decode('utf-8').split('\0') if n]
    for n in names:
        for why in problems(n, git('cat-file', '-p', where + n) if n.startswith(OWN) or NEVER.search(n) else b''):
            print('REFUSED %s: %s' % (n, why))
            bad += 1
    print('%d files checked, %d problems' % (len(names), bad))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
