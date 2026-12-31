"""Where the files of the two games are, and the lists made from them: set by mods/setup_star_allies.py; the defaults are the work folders on the PC this was written on"""
import os
SA = os.environ.get('SA_ROMFS', r'C:\Games\StarAllies\dump\romfs')
DX = os.environ.get('DX_ROMFS', r'C:\Games\KirbyRedream\build\dump\romfs')
GEN = os.environ.get('SA_GEN', r'C:\Games\StarAllies\notes')      # names.txt, anims.txt
