# The walk module (src_mod/dl1_walk.c): notes

No game data in here, only our own measurements.

## The zoomed picture and the lock in the rest room (room 415), 30 December 2026, old module
- Seen: in the log of a play session he takes off at 12.392 / 8.0 and about 160 frames later stands puffed up at 14.615 / 8.0 until the log ends. The zoom was first put down to the camera of Deluxe's own way through the door; that was wrong (31 December: the camera is the same in good and bad rooms). The game draws its 3D picture at 1440x810 and lowers it to 960x540 when the graphics card seems too busy; on the PC that time is measured wrongly, so every room fell to the small size after one frame, and in some rest rooms a part of the small picture was shown enlarged (it is right again the moment the whole size comes back). The hub now keeps the whole size (on_size in hub.c). The lock is another matter: next lines.
- Proved: the old module could give one Up to both. The controller is read twice between two steps of the original; Deluxe goes by the first of the two, the original by the last. A press that begins at the last one: the original takes off, Deluxe gets nothing (4 of 4). One that begins at the first: the original takes off and Deluxe begins its door as well (5 of 5, at x 13.56).
- Not proved: that this is what locked the game. In 4 passes the original flew on (to about 14.6 / 9.5) while the door ran; Deluxe drew him back to 13.5 and the room ended each time. The take-off at 12.392, at the edge of the door's area, was not reproduced.
