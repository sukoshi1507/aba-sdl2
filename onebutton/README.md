# One Button for All on Pinedra Collection

Unofficial fan port (portage de fan) by sukoshi1507 of [One Button for All by ABA Games](https://github.com/abagames/one-button-for-all/tree/d96c1f6badeb750e0bf53362126b1b8a19c89601). The game code and the [Moonrit dot font](https://github.com/abagames/moonrit/tree/7725a2cf676fd237ca3f65b7eb707b4b10f7f169) are under the MIT licence in LICENSE.txt.

Choose any of the four titles directly in Collection. All four launch the same C++17 SDL2 executable with built-in data. The 128 × 128 playfield is scaled 3× inside a 640 × 480 display with vertical sync enabled by default.

| Game | Tap A | Hold A |
|---|---|---|
| ROPES | Jump before the rope turns red. Time on the ground earns points on the next landing. | Fall more slowly |
| INVORB | Fire outwards from orbit, with up to three shots in flight | Orbit faster |
| IMBALL | Reverse the ball horizontally and aim for the automatic paddle | Quadruple the speed |
| REFREV | Fire and collect N, L and W weapon upgrades | Speed up the ship's automatic movement |

A (Z, Enter or Space) starts a game. Start (P or F1) pauses and resumes. Select (Escape) returns to the title, then exits. After two seconds at the title, the last run replays silently if available. Replay inputs stay in memory until a new game or exit.

The simulation runs at 60 steps per second even at lower display rates. A or Start begins a new game during a replay. Release A after starting before using it in play. The title shows the last score.

The ARM executable links GNU libstdc++ statically. See LICENSE-libstdc++.txt for GPLv3 and the GCC Runtime Library Exception.

Each game keeps its own best score in the Collection data folder under ropes.txt, invorb.txt, imball.txt or refrev.txt. Game over, returning to the title and normal exit save improvements through a temporary file and rename. A failed write keeps the record in memory for retry.

The SDL2 adaptation uses redrawn pixel graphics, generated sound effects, a separate particle system and a different random generator. It omits browser music and URL sharing. No JavaScript libraries or downloads are required.

## Build and verification

Run `bash ports/onebutton/build.sh WORKDIR` with the local pinedra-arm image and the Collection runtime in WORKDIR/runtime. Package all of onebutton-mister together. Generate the four catalogue entries with `python3 tools/titles.py`. This branch includes support for built-in editions before the first save.

Run `bash ports/onebutton/test.sh` with Clang, SDL2 development files and pkg-config. It uses dummy SDL drivers and a temporary directory. Four save warnings are intentional. The checks cover pause, simulated games, deterministic replay, independent records, failed writes and retries, virtual controller buttons on SDL 2.0.14+, sound and all four launchers under ASan and UBSan.
