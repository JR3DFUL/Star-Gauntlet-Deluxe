"""Star Gauntlet ship-door test: start the game with the exit-door mod on, and list the rooms the game opens.

The mod is door_test.dll (source: door_test.c). It is kept as door_test.off, which the game ignores, so the desktop shortcut
plays the normal game; this starter gives it its .dll name while the test runs.
Uses a copy of the save (build\\userdata_doortest). The real save is not touched.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import time

MOD = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.dirname(os.path.dirname(MOD))
REPO = os.path.dirname(BUILD)
try:                                                          # the build folder may be on another drive than the program: the setup notes where that is
    with open(os.path.join(MOD, 'where.txt'), encoding='utf-8') as f_:
        REPO = f_.read().strip() or REPO
except OSError:
    pass
ON, OFF = os.path.join(MOD, 'door_test.dll'), os.path.join(MOD, 'door_test.off')
SAVE = os.path.join(BUILD, 'userdata_doortest')
OPEN = re.compile(r'^fslog: open "content:/(map/Step/[^"]+)" mode \d+ -> ok (.*)$')


def switch(on):
    src, dst = (OFF, ON) if on else (ON, OFF)
    if os.path.isfile(src):
        os.replace(src, dst)
    return os.path.isfile(dst)


class Watch:
    """Follows the log and keeps the rooms opened and the mod's own lines."""
    def __init__(self):
        self.pos, self.rest, self.rooms, self.mod = 0, b'', [], []

    def line(self, text):
        if text.startswith('door_test:') and text not in self.mod:
            self.mod.append(text)
            print('  ' + text, flush=True)
        m = OPEN.match(text)
        if not m:
            return
        room = m.group(1).rsplit('.', 1)[0]
        if not self.rooms or self.rooms[-1] != room:
            self.rooms.append(room)
            print('  room: %s%s' % (room, '   <-- boss rush room' if '/Arena/' in room else ''), flush=True)

    def read(self, path):
        with open(path, 'rb') as f:
            f.seek(self.pos)
            data = f.read()
        self.pos += len(data)
        parts = (self.rest + data).split(b'\n')
        self.rest = parts.pop()
        for p in parts:
            self.line(p.decode('utf-8', 'replace').rstrip('\r'))


def picture_switches():
    """Some passes read the picture they are drawing into. On NVIDIA cards that leaves a grid of small squares, so they read a copy instead."""
    out = []
    for name in ('SSBU_VK_COLORCOPY', 'SSBU_VK_DEPTHCOPY'):
        out += ['--env', name + '=' + os.environ.get(name, '1')]      # set it to 0 yourself to turn it off
    return out


def main():
    if not os.path.isdir(os.path.join(SAVE, 'save')):
        real = os.path.join(BUILD, 'userdata', 'save')
        if os.path.isdir(real):
            shutil.copytree(real, os.path.join(SAVE, 'save'))  # from now on a save of its own
            print('Star Gauntlet uses a copy of your save from now on: %s' % SAVE)
        else:
            os.makedirs(SAVE, exist_ok=True)
            print('No save yet: Star Gauntlet starts a new one in %s' % SAVE)
    if not switch(True):
        print('The mod is missing: %s' % OFF)
        return 1
    logs = os.path.join(BUILD, 'logs', 'game_*.log')
    before = set(glob.glob(logs))
    w, log, p = Watch(), None, None
    try:
        p = subprocess.Popen([sys.executable, os.path.join(REPO, 'scripts', 'run.py'), '--userdata', SAVE,
                              '--env', 'SSBU_FSLOG=1'] + picture_switches() + sys.argv[1:])
        while True:
            over = p.poll() is not None
            if not log:
                new = sorted(set(glob.glob(logs)) - before)
                log = new[-1] if new else None
            if log:
                w.read(log)
            if over:
                break
            time.sleep(0.1)
    finally:
        if p and p.poll() is None:
            p.wait()
        off = switch(False)
    out = os.path.join(MOD, 'last_run.txt')
    with open(out, 'w', encoding='utf-8') as f:
        f.write('log: %s\nexit code: %s\nmod off again: %s\nmod lines:\n' % (log, p.returncode, off))
        f.writelines('  %s\n' % x for x in w.mod)
        f.write('rooms in order:\n')
        f.writelines('  %s\n' % r for r in w.rooms)
    print('Test over. Results: %s' % out)
    if p.returncode:
        print('The game stopped with code %d. Its log: %s' % (p.returncode, log))
    return 1 if p.returncode else 0


if __name__ == '__main__':
    sys.exit(main())
