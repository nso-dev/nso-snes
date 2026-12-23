/* snes.h - STB-style SNES system module: platform entry and game catalog. */
#ifndef SNES_H
#define SNES_H

#include "nso.h"

extern PlatformEntry snes_platform;
extern GameEntry     snes_games[];
extern const int     snes_game_count;

#endif /* SNES_H */

#ifdef SNES_IMPLEMENTATION
#ifndef SNES_IMPLEMENTATION_ONCE
#define SNES_IMPLEMENTATION_ONCE

PlatformEntry snes_platform = {
    .id = "snes",
    .name = "SNES",
    .imagePath = "systems/snes/assets/snes.png",
    .orient = SLOT_ORIENT_USA,   /* wide US covers; a tall cover sets its own orient */
};

GameEntry snes_games[] = {
    {
        .title = "Aladdin",
        .boxartPath = "systems/snes/games/aladdin/aladdin.png",
        .dir = "systems/snes/games/aladdin",
        .binary = "libaladdinmod.so",
        .orient = SLOT_ORIENT_INHERIT,
        .stateDir = "systems/snes/games/aladdin/saves",
        .embeddedModule = true,
    },
};

const int snes_game_count = (int)(sizeof(snes_games) / sizeof(snes_games[0]));

#endif /* SNES_IMPLEMENTATION_ONCE */
#endif /* SNES_IMPLEMENTATION */
