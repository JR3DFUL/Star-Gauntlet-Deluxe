# The walk module (src_mod/dl1_walk.c): notes

No game data in here, only our own measurements.

## The zoomed picture and the lock in the rest room (room 415), 30 December 2026, old module
- Seen: in the log of a play session he takes off at 12.392 / 8.0 and about 160 frames later stands puffed up at 14.615 / 8.0 until the log ends. The zoom was first put down to the camera of Deluxe's own way through the door; that was wrong (31 December: the camera is the same in good and bad rooms). The game draws its 3D picture at 1440x810 and lowers it to 960x540 when the graphics card seems too busy; on the PC that time is measured wrongly, so every room fell to the small size after one frame, and in some rest rooms a part of the small picture was shown enlarged (it is right again the moment the whole size comes back). The hub now keeps the whole size (on_size in hub.c). The lock is another matter: next lines.
- Proved: the old module could give one Up to both. The controller is read twice between two steps of the original; Deluxe goes by the first of the two, the original by the last. A press that begins at the last one: the original takes off, Deluxe gets nothing (4 of 4). One that begins at the first: the original takes off and Deluxe begins its door as well (5 of 5, at x 13.56).
- Not proved: that this is what locked the game. In 4 passes the original flew on (to about 14.6 / 9.5) while the door ran; Deluxe drew him back to 13.5 and the room ended each time. The take-off at 12.392, at the edge of the door's area, was not reproduced.

## His death in Deluxe's world
When Deluxe's health is at 0 the original takes its last blow through its own routine and dies its own death to its end, wherever Deluxe takes its unseen Kirby meanwhile ("dying" in dl1_walk.c).
- Length in steps: 222 (1992), 287 (1993), 288 (1995).
- Tune: Deluxe asks 10f9a90 for "_NO_SOUND" at once (e4d9cc) and 60 steps later for BGM_NOLP_DEAD1 (from efbb90, return address efbbf8). The second question is turned into the first one again, so only the original's tune is heard.
- Deluxe's own music in the fights of the older games (src_dx/room_music.h, for all of them): the boss room asks 10f9a90 for its music by itself, with rank 0, when it is loaded and about when the fight begins. That requestor is stopped with 10f9944, so that only the original's music is heard. The next room asks with its own.
- End of the stage: Deluxe's death state e4d468 (this +8 = player, +16 = its counter); the player's parameters (+200) hold the step of the fade at +2708 and of the end at +2716, 244 steps after the death in a boss room. The counter waits right before the fade until the original is done, 400 steps at most.
- Deluxe's own death sound SE_Hero_Dead starts at step 0 from the source hero+656, 1304 (one of the game's sources): left out by its name, for player one only.
- In a fight of his own game (dl1_deluxe.c) the original dies inside the fight. When its death is over (about 221 steps) Deluxe's count goes right before the fade: no second death and no second tune, the stage is over 46 steps later.

## What he has caught, and the button (31 December 2026)
- Deluxe's unseen Kirby breathes in beside the original, and his button is held for him until the original's mouth is full. The original shows its full mouth for one step and then gulps (state 14) for some 20 steps. The button used to be pressed again in that gulp: the unseen one spat everything out 7 to 10 steps after the catch, and when the original spat later, no star flew.
- Seen in 3 of 7 catches in one game, 1 of 1 in another. Now the button is let go for good as soon as the original's mouth is full; the catch then stays until the original spits.
- In the Star Allies fights he tells the fight when he ducks: *_walk.c sets Deluxe's mark for ducking (Hero.StateChecker, +20) on the unseen Kirby under him, who only stands. The fight then lets blows go over him. Nowhere else is the mark touched.
