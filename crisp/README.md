# Crisp Games on Pinedra Collection

Unofficial fan port (portage de fan) by sukoshi1507, made with respect for the games' independent origins. It contains 24 short games by ABA Games:

- 16 games and the C library from [crisp-game-lib-portable at 7c318dc](https://github.com/abagames/crisp-game-lib-portable/tree/7c318dc87f1f6fb8cc03449613d8fdba73b380e9), under the MIT licence in LICENSE.txt. They are not copied here: the build fetches that commit.
- Eight C adaptations in games/ of [ABA Games' JavaScript originals](https://github.com/abagames/crisp-game-lib-games/tree/cfb39d2f988feb5918eb83697145b5a35adabf58/docs), under the MIT licence in LICENSE-games.txt: CYWALL, GROWTH, LLAND, LIGHT DARK, ORBIT MAN, BAMBOO, NUMBER BALL and FLIP O.

crisp.c and common.h are the SDL2 program (video, controls, scheduled audio), save.h writes the score table through a temporary file, and crisp.patch holds the changes to the library and its games. title.png is the picture for the Collection tile.

## Build

The build script, launcher and manifest are in [Pinedra Collection](https://github.com/pinedra-collection/collection), in ports/crisp. Its build.sh takes this directory and crisp-game-lib-portable at full commit ids. It removes trailing whitespace and carriage returns from the library before applying crisp.patch.

Keep the 24 entries in menuGameList.c in the same order to preserve saved scores.

## PC checks

Run `bash crisp/test.sh /path/to/crisp-game-lib-portable` with Clang, SDL2 development files and pkg-config. The checkout must contain commit 7c318dc. The test uses dummy SDL drivers and a temporary directory, under ASan and UBSan. It starts all 24 games from the menu, plays the last four at length, and checks recovery from failed writes with tables of 16, 20 and 24 records. Three save warnings are expected.
