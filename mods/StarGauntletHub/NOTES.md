# Boss hub: notes

- `compute_room.h` keeps Redream from ending with code 6 in the second half of Mr. Dooter and Mr. Dooter EX, for the one exe of 2026-12-28 only; every other build needs the repair in `runtime/nvn_vk_draw.c` (1,024 entries instead of 256), and there the header leaves everything alone.
