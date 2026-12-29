"""Star Gauntlet: the ship-door test with Star Allies' Whispy Woods in the Arena room.

His model and animations are in romfs.off, which the game ignores, so the desktop shortcut plays the normal game. This starter
names the folder romfs while the test runs, and starts the ship-door test (its copy of the save, not the real one).
star_whispy.off is the code part (camera frame, start of the fight); it is switched on and off the same way.
The files in romfs.off are made from the games' own files by C:\\Games\\StarAllies\\tools: never upload or commit them.
"""
import os
import re
import sys

MOD = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(MOD), 'StarGauntletDoorTest'))
import start_door_test as door                               # noqa: E402

ON, OFF = os.path.join(MOD, 'romfs'), os.path.join(MOD, 'romfs.off')
DLL_ON, DLL_OFF = os.path.join(MOD, 'star_whispy.dll'), os.path.join(MOD, 'star_whispy.off')
NOTE = re.compile(r'WhispyWoods|not translated|rejected|could not be|CRASH|crash|exception|access violation|abort|assert', re.I)


def switch(on):
    a, b = (DLL_OFF, DLL_ON) if on else (DLL_ON, DLL_OFF)
    if os.path.isfile(a):
        os.replace(a, b)
    src, dst = (OFF, ON) if on else (ON, OFF)
    if os.path.isdir(src) and not os.path.exists(dst):
        os.rename(src, dst)
    return os.path.isdir(dst)


class Watch(door.Watch):
    notes = []

    def line(self, text):
        super().line(text)
        if NOTE.search(text) and text not in self.notes and len(self.notes) < 200:
            self.notes.append(text)
            if 'WhispyWoods' in text and 'open' in text:
                print('  Whispy file: ' + text[:200], flush=True)


# --story: the fight as in the story (its light, Friend Hearts: hold X, let go to throw); --friend: player two is Star Allies' Parasol Waddle Dee
OPTIONS = {'--story': 'SA_STORY', '--friend': 'SA_FRIEND'}


def main():
    for word, name in OPTIONS.items():
        os.environ[name] = '1' if word in sys.argv else '0'
    sys.argv[1:] = [a for a in sys.argv[1:] if a not in OPTIONS]
    if not switch(True):
        print('The Whispy files are missing: %s' % OFF)
        return 1
    door.Watch = Watch
    try:
        code = door.main()
    finally:
        off = switch(False)
    with open(os.path.join(MOD, 'last_run.txt'), 'w', encoding='utf-8') as f:
        f.write('Whispy files off again: %s\nlog lines of interest:\n' % off)
        f.writelines('  %s\n' % x[:400] for x in Watch.notes)
    return code


if __name__ == '__main__':
    sys.exit(main())
