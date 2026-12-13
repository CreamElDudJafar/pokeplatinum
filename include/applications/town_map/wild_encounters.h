#ifndef POKEPLATINUM_APPLICATIONS_TOWN_MAP_WILD_ENCOUNTERS_H
#define POKEPLATINUM_APPLICATIONS_TOWN_MAP_WILD_ENCOUNTERS_H

#include "applications/town_map/defs.h"

void TownMapWild_Init(TownMapAppData *appData);
void TownMapWild_Free(TownMapAppData *appData);
BOOL TownMapWild_HandleInput(TownMapAppData *appData);

#endif // POKEPLATINUM_APPLICATIONS_TOWN_MAP_WILD_ENCOUNTERS_H
