#include "applications/town_map/wild_encounters.h"

#include <nitro.h>
#include <string.h>

#include "constants/charcode.h"
#include "generated/species.h"

#include "struct_defs/wild_encounters.h"

#include "bg_window.h"
#include "font.h"
#include "gx_layers.h"
#include "heap.h"
#include "map_header.h"
#include "narc.h"
#include "message.h"
#include "pokedex.h"
#include "sound_playback.h"
#include "string_gf.h"
#include "system.h"
#include "text.h"

#include "res/text/bank/town_map.h"

#define WILD_WINDOW_WIDTH  32
#define WILD_WINDOW_HEIGHT 24
#define WILD_WINDOW_TILE   1
#define WILD_HINT_TILE     (WILD_WINDOW_TILE + WILD_WINDOW_WIDTH * WILD_WINDOW_HEIGHT)
#define WILD_ROWS_PER_COLUMN 6
#define WILD_COLUMN_WIDTH    128
#define WILD_COMPACT_LEVEL_X 94
#define WILD_COMPACT_RATE_X  124

#define WILD_TEXT_COLOR TEXT_COLOR(1, 2, 0)

enum TownMapWildMethod {
    WILD_METHOD_WALK,
    WILD_METHOD_SURF,
    WILD_METHOD_OLD_ROD,
    WILD_METHOD_GOOD_ROD,
    WILD_METHOD_SUPER_ROD,
    WILD_METHOD_COUNT,
};

enum TownMapWildTime {
    WILD_TIME_MORNING,
    WILD_TIME_DAY,
    WILD_TIME_NIGHT,
    WILD_TIME_COUNT,
};

typedef struct TownMapWildArea {
    u16 textID;
    enum MapHeaderID header;
} TownMapWildArea;

typedef struct TownMapWildLandmark {
    u16 textID;
    enum MapHeaderID header;
    enum MapHeaderID extraHeader;
} TownMapWildLandmark;

typedef struct TownMapWildAreaName {
    enum MapHeaderID header;
    u16 textID;
} TownMapWildAreaName;

typedef struct TownMapWildEntry {
    u16 species;
    u8 minLevel;
    u8 maxLevel;
    u8 rate;
} TownMapWildEntry;

struct TownMapWildView {
    Window window;
    MessageLoader *speciesNames;
    NARC *encounterArchive;
    String *text;
    String *number;
    WildEncounters encounters;
    enum MapHeaderID headers[MAP_HEADER_COUNT];
    TownMapWildEntry entries[MAX_GRASS_ENCOUNTERS];
    int headerCount;
    int headerIndex;
    int entryCount;
    int previousLayers;
    enum TownMapWildMethod method;
    enum TownMapWildTime time;
};

static const u8 sGrassRates[MAX_GRASS_ENCOUNTERS] = { 20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1 };
static const u8 sWaterRates[MAX_WATER_ENCOUNTERS] = { 60, 30, 5, 4, 1 };
static const u8 sRodRates[MAX_WATER_ENCOUNTERS] = { 40, 40, 15, 4, 1 };

static const u16 sMethodNames[WILD_METHOD_COUNT] = {
    TownMap_Text_WildWalk,
    TownMap_Text_WildSurf,
    TownMap_Text_WildOldRod,
    TownMap_Text_WildGoodRod,
    TownMap_Text_WildSuperRod,
};

static const u16 sTimeNames[WILD_TIME_COUNT] = {
    TownMap_Text_WildMorning,
    TownMap_Text_WildDay,
    TownMap_Text_WildNight,
};

static const TownMapWildArea sAreas[] = {
    { TownMap_Text_AreaDescription_Route201, MAP_HEADER_ROUTE_201 },
    { TownMap_Text_AreaDescription_Route202, MAP_HEADER_ROUTE_202 },
    { TownMap_Text_AreaDescription_Route203, MAP_HEADER_ROUTE_203 },
    { TownMap_Text_AreaDescription_Route204, MAP_HEADER_ROUTE_204_SOUTH },
    { TownMap_Text_AreaDescription_Route205North, MAP_HEADER_ROUTE_205_NORTH },
    { TownMap_Text_AreaDescription_Route205South, MAP_HEADER_ROUTE_205_SOUTH },
    { TownMap_Text_AreaDescription_Route206, MAP_HEADER_ROUTE_206 },
    { TownMap_Text_AreaDescription_Route207, MAP_HEADER_ROUTE_207 },
    { TownMap_Text_AreaDescription_Route208, MAP_HEADER_ROUTE_208 },
    { TownMap_Text_AreaDescription_Route209, MAP_HEADER_ROUTE_209 },
    { TownMap_Text_AreaDescription_Route210North, MAP_HEADER_ROUTE_210_NORTH },
    { TownMap_Text_AreaDescription_Route210South, MAP_HEADER_ROUTE_210_SOUTH },
    { TownMap_Text_AreaDescription_Route211, MAP_HEADER_ROUTE_211_WEST },
    { TownMap_Text_AreaDescription_Route212North, MAP_HEADER_ROUTE_212_NORTH },
    { TownMap_Text_AreaDescription_Route212South, MAP_HEADER_ROUTE_212_SOUTH },
    { TownMap_Text_AreaDescription_Route213, MAP_HEADER_ROUTE_213 },
    { TownMap_Text_AreaDescription_Route214, MAP_HEADER_ROUTE_214 },
    { TownMap_Text_AreaDescription_Route215, MAP_HEADER_ROUTE_215 },
    { TownMap_Text_AreaDescription_Route216, MAP_HEADER_ROUTE_216 },
    { TownMap_Text_AreaDescription_Route217, MAP_HEADER_ROUTE_217 },
    { TownMap_Text_AreaDescription_Route218, MAP_HEADER_ROUTE_218 },
    { TownMap_Text_AreaDescription_Route219, MAP_HEADER_ROUTE_219 },
    { TownMap_Text_AreaDescription_Route220, MAP_HEADER_ROUTE_220 },
    { TownMap_Text_AreaDescription_Route221, MAP_HEADER_ROUTE_221 },
    { TownMap_Text_AreaDescription_Route222, MAP_HEADER_ROUTE_222 },
    { TownMap_Text_AreaDescription_Route223, MAP_HEADER_ROUTE_223 },
    { TownMap_Text_AreaDescription_Route224, MAP_HEADER_ROUTE_224 },
    { TownMap_Text_AreaDescription_Route225, MAP_HEADER_ROUTE_225 },
    { TownMap_Text_AreaDescription_Route226, MAP_HEADER_ROUTE_226 },
    { TownMap_Text_AreaDescription_Route227, MAP_HEADER_ROUTE_227 },
    { TownMap_Text_AreaDescription_Route228, MAP_HEADER_ROUTE_228 },
    { TownMap_Text_AreaDescription_Route229, MAP_HEADER_ROUTE_229 },
    { TownMap_Text_AreaDescription_Route230, MAP_HEADER_ROUTE_230 },
    { TownMap_Text_AreaDescription_SeabreakPath, MAP_HEADER_SEABREAK_PATH },
    { TownMap_Text_AreaDescription_TwinleafTown, MAP_HEADER_TWINLEAF_TOWN },
    { TownMap_Text_AreaDescription_SandgemTown, MAP_HEADER_SANDGEM_TOWN },
    { TownMap_Text_AreaDescription_FloaromaTown, MAP_HEADER_FLOAROMA_TOWN },
    { TownMap_Text_AreaDescription_SolaceonTown, MAP_HEADER_SOLACEON_TOWN },
    { TownMap_Text_AreaDescription_CelesticTown, MAP_HEADER_CELESTIC_TOWN },
    { TownMap_Text_AreaDescription_SurvivalArea, MAP_HEADER_SURVIVAL_AREA },
    { TownMap_Text_AreaDescription_ResortArea, MAP_HEADER_RESORT_AREA },
    { TownMap_Text_AreaDescription_JubilifeCity, MAP_HEADER_JUBILIFE_CITY },
    { TownMap_Text_AreaDescription_CanalaveCity, MAP_HEADER_CANALAVE_CITY },
    { TownMap_Text_AreaDescription_OreburghCity, MAP_HEADER_OREBURGH_CITY },
    { TownMap_Text_AreaDescription_EterniaCity, MAP_HEADER_ETERNA_CITY },
    { TownMap_Text_AreaDescription_HearthomeCity, MAP_HEADER_HEARTHOME_CITY },
    { TownMap_Text_AreaDescription_PastoriaCity, MAP_HEADER_PASTORIA_CITY },
    { TownMap_Text_AreaDescription_VeilstoneCity, MAP_HEADER_VEILSTONE_CITY },
    { TownMap_Text_AreaDescription_SunyshoreCity, MAP_HEADER_SUNYSHORE_CITY },
    { TownMap_Text_AreaDescription_SnowpointCity, MAP_HEADER_SNOWPOINT_CITY },
    { TownMap_Text_AreaDescription_PokemonLeague, MAP_HEADER_POKEMON_LEAGUE },
    { TownMap_Text_AreaDescription_FightArea, MAP_HEADER_FIGHT_AREA },
    { TownMap_Text_AreaDescription_VerityLakefront, MAP_HEADER_VERITY_LAKEFRONT },
    { TownMap_Text_AreaDescription_ValorLakefront, MAP_HEADER_VALOR_LAKEFRONT },
    { TownMap_Text_AreaDescription_AcuityLakefront, MAP_HEADER_ACUITY_LAKEFRONT },
    { TownMap_Text_AreaDescription_SpringPath, MAP_HEADER_SENDOFF_SPRING },
    { TownMap_Text_AreaDescription_ValleyWindworks, MAP_HEADER_VALLEY_WINDWORKS_OUTSIDE },
    { TownMap_Text_AreaDescription_EternaForest, MAP_HEADER_ETERNA_FOREST },
    { TownMap_Text_AreaDescription_FuegoIronworks, MAP_HEADER_FUEGO_IRONWORKS_OUTSIDE },
    { TownMap_Text_AreaDescription_MountCoronet, MAP_HEADER_MT_CORONET_1F_SOUTH },
    { TownMap_Text_AreaDescription_FullmoonIsland, MAP_HEADER_FULLMOON_ISLAND },
    { TownMap_Text_AreaDescription_StarkMountain, MAP_HEADER_STARK_MOUNTAIN_OUTSIDE },
    { TownMap_Text_AreaDescription_FlowerParadise, MAP_HEADER_FLOWER_PARADISE },
    { TownMap_Text_AreaDescription_IronIsland, MAP_HEADER_IRON_ISLAND },
    { TownMap_Text_AreaDescription_NewmoonIsland, MAP_HEADER_NEWMOON_ISLAND },
    { TownMap_Text_AreaDescription_BattleFrontier, MAP_HEADER_BATTLE_FRONTIER },
};

static const TownMapWildLandmark sLandmarks[] = {
    { TownMap_Text_LandmarkDescription_OreburghGate, MAP_HEADER_OREBURGH_GATE_1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_RavagedPath, MAP_HEADER_RAVAGED_PATH, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_WaywardCave, MAP_HEADER_WAYWARD_CAVE_1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_LostTower, MAP_HEADER_ROUTE_209_LOST_TOWER_1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_PokemonMansion, MAP_HEADER_TROPHY_GARDEN, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_RuinManiacCave, MAP_HEADER_RUIN_MANIAC_CAVE_SHORT, MAP_HEADER_MANIAC_TUNNEL },
    { TownMap_Text_LandmarkDescription_SolaceonRuins, MAP_HEADER_SOLACEON_RUINS_ROOM_1, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_OreburghMine, MAP_HEADER_OREBURGH_MINE_B1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_GreatMarsh, MAP_HEADER_GREAT_MARSH_1, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_SnowpointTempleAndGym, MAP_HEADER_SNOWPOINT_TEMPLE_1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_VictoryRoad, MAP_HEADER_VICTORY_ROAD_1F, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_VerityCavern, MAP_HEADER_LAKE_VERITY, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_ValorCavern, MAP_HEADER_LAKE_VALOR, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_AcuityCavern, MAP_HEADER_LAKE_ACUITY, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_TurnbackCave, MAP_HEADER_TURNBACK_CAVE_ENTRANCE, MAP_HEADER_INVALID },
    { TownMap_Text_LandmarkDescription_OldChateau, MAP_HEADER_OLD_CHATEAU, MAP_HEADER_INVALID },
};

static const TownMapWildAreaName sAreaNames[] = {
    { MAP_HEADER_GREAT_MARSH_1, TownMap_Text_WildAreaGreatMarsh1 },
    { MAP_HEADER_GREAT_MARSH_2, TownMap_Text_WildAreaGreatMarsh2 },
    { MAP_HEADER_GREAT_MARSH_3, TownMap_Text_WildAreaGreatMarsh3 },
    { MAP_HEADER_GREAT_MARSH_4, TownMap_Text_WildAreaGreatMarsh4 },
    { MAP_HEADER_GREAT_MARSH_5, TownMap_Text_WildAreaGreatMarsh5 },
    { MAP_HEADER_GREAT_MARSH_6, TownMap_Text_WildAreaGreatMarsh6 },
    { MAP_HEADER_IRON_ISLAND, TownMap_Text_WildAreaIronIsland },
    { MAP_HEADER_IRON_ISLAND_1F, TownMap_Text_WildAreaIronIsland1f },
    { MAP_HEADER_IRON_ISLAND_B1F_LEFT_ROOM, TownMap_Text_WildAreaIronIslandB1fLeftRoom },
    { MAP_HEADER_IRON_ISLAND_B1F_RIGHT_ROOM, TownMap_Text_WildAreaIronIslandB1fRightRoom },
    { MAP_HEADER_IRON_ISLAND_B2F_RIGHT_ROOM, TownMap_Text_WildAreaIronIslandB2fRightRoom },
    { MAP_HEADER_IRON_ISLAND_B2F_LEFT_ROOM, TownMap_Text_WildAreaIronIslandB2fLeftRoom },
    { MAP_HEADER_IRON_ISLAND_B3F, TownMap_Text_WildAreaIronIslandB3f },
    { MAP_HEADER_LAKE_VERITY_LOW_WATER, TownMap_Text_WildAreaLakeVerityLowWater },
    { MAP_HEADER_LAKE_VERITY, TownMap_Text_WildAreaLakeVerity },
    { MAP_HEADER_MT_CORONET_1F_SOUTH, TownMap_Text_WildAreaMtCoronet1fSouth },
    { MAP_HEADER_MT_CORONET_2F, TownMap_Text_WildAreaMtCoronet2f },
    { MAP_HEADER_MT_CORONET_3F, TownMap_Text_WildAreaMtCoronet3f },
    { MAP_HEADER_MT_CORONET_OUTSIDE_NORTH, TownMap_Text_WildAreaMtCoronetOutsideNorth },
    { MAP_HEADER_MT_CORONET_OUTSIDE_SOUTH, TownMap_Text_WildAreaMtCoronetOutsideSouth },
    { MAP_HEADER_MT_CORONET_4F_ROOMS_1_AND_2, TownMap_Text_WildAreaMtCoronet4fRooms1And2 },
    { MAP_HEADER_MT_CORONET_4F_ROOM_3, TownMap_Text_WildAreaMtCoronet4fRoom3 },
    { MAP_HEADER_MT_CORONET_5F, TownMap_Text_WildAreaMtCoronet5f },
    { MAP_HEADER_MT_CORONET_6F, TownMap_Text_WildAreaMtCoronet6f },
    { MAP_HEADER_MT_CORONET_1F_TUNNEL_ROOM, TownMap_Text_WildAreaMtCoronet1fTunnelRoom },
    { MAP_HEADER_MT_CORONET_1F_NORTH_ROOM_2, TownMap_Text_WildAreaMtCoronet1fNorthRoom2 },
    { MAP_HEADER_MT_CORONET_1F_NORTH_ROOM_1, TownMap_Text_WildAreaMtCoronet1fNorthRoom1 },
    { MAP_HEADER_MT_CORONET_B1F, TownMap_Text_WildAreaMtCoronetB1f },
    { MAP_HEADER_OLD_CHATEAU, TownMap_Text_WildAreaOldChateau },
    { MAP_HEADER_OLD_CHATEAU_DINING_AREA, TownMap_Text_WildAreaOldChateauDiningArea },
    { MAP_HEADER_OLD_CHATEAU_SIDE_ROOMS, TownMap_Text_WildAreaOldChateauSideRooms },
    { MAP_HEADER_OLD_CHATEAU_CORRIDOR, TownMap_Text_WildAreaOldChateauCorridor },
    { MAP_HEADER_OLD_CHATEAU_BACK_WEST_ROOM, TownMap_Text_WildAreaOldChateauBackWestRoom },
    { MAP_HEADER_OLD_CHATEAU_BACK_MIDDLE_WEST_ROOM, TownMap_Text_WildAreaOldChateauBackMiddleWestRoom },
    { MAP_HEADER_OLD_CHATEAU_BACK_MIDDLE_ROOM, TownMap_Text_WildAreaOldChateauBackMiddleRoom },
    { MAP_HEADER_OLD_CHATEAU_BACK_MIDDLE_EAST_ROOM, TownMap_Text_WildAreaOldChateauBackMiddleEastRoom },
    { MAP_HEADER_OLD_CHATEAU_BACK_EAST_ROOM, TownMap_Text_WildAreaOldChateauBackEastRoom },
    { MAP_HEADER_OREBURGH_GATE_1F, TownMap_Text_WildAreaOreburghGate1f },
    { MAP_HEADER_OREBURGH_GATE_B1F, TownMap_Text_WildAreaOreburghGateB1f },
    { MAP_HEADER_OREBURGH_MINE_B1F, TownMap_Text_WildAreaOreburghMineB1f },
    { MAP_HEADER_OREBURGH_MINE_B2F, TownMap_Text_WildAreaOreburghMineB2f },
    { MAP_HEADER_ROUTE_204_SOUTH, TownMap_Text_WildAreaRoute204South },
    { MAP_HEADER_ROUTE_204_NORTH, TownMap_Text_WildAreaRoute204North },
    { MAP_HEADER_ROUTE_205_SOUTH, TownMap_Text_WildAreaRoute205South },
    { MAP_HEADER_ROUTE_205_NORTH, TownMap_Text_WildAreaRoute205North },
    { MAP_HEADER_ROUTE_209, TownMap_Text_WildAreaRoute209 },
    { MAP_HEADER_ROUTE_209_LOST_TOWER_1F, TownMap_Text_WildAreaRoute209LostTower1f },
    { MAP_HEADER_ROUTE_209_LOST_TOWER_2F, TownMap_Text_WildAreaRoute209LostTower2f },
    { MAP_HEADER_ROUTE_209_LOST_TOWER_3F, TownMap_Text_WildAreaRoute209LostTower3f },
    { MAP_HEADER_ROUTE_209_LOST_TOWER_4F, TownMap_Text_WildAreaRoute209LostTower4f },
    { MAP_HEADER_ROUTE_209_LOST_TOWER_5F, TownMap_Text_WildAreaRoute209LostTower5f },
    { MAP_HEADER_ROUTE_210_SOUTH, TownMap_Text_WildAreaRoute210South },
    { MAP_HEADER_ROUTE_210_NORTH, TownMap_Text_WildAreaRoute210North },
    { MAP_HEADER_ROUTE_211_WEST, TownMap_Text_WildAreaRoute211West },
    { MAP_HEADER_ROUTE_211_EAST, TownMap_Text_WildAreaRoute211East },
    { MAP_HEADER_ROUTE_212_NORTH, TownMap_Text_WildAreaRoute212North },
    { MAP_HEADER_ROUTE_212_SOUTH, TownMap_Text_WildAreaRoute212South },
    { MAP_HEADER_RUIN_MANIAC_CAVE_SHORT, TownMap_Text_WildAreaRuinManiacCaveShort },
    { MAP_HEADER_RUIN_MANIAC_CAVE_LONG, TownMap_Text_WildAreaRuinManiacCaveLong },
    { MAP_HEADER_SNOWPOINT_TEMPLE_1F, TownMap_Text_WildAreaSnowpointTemple1f },
    { MAP_HEADER_SNOWPOINT_TEMPLE_B1F, TownMap_Text_WildAreaSnowpointTempleB1f },
    { MAP_HEADER_SNOWPOINT_TEMPLE_B2F, TownMap_Text_WildAreaSnowpointTempleB2f },
    { MAP_HEADER_SNOWPOINT_TEMPLE_B3F, TownMap_Text_WildAreaSnowpointTempleB3f },
    { MAP_HEADER_SNOWPOINT_TEMPLE_B4F, TownMap_Text_WildAreaSnowpointTempleB4f },
    { MAP_HEADER_SNOWPOINT_TEMPLE_B5F, TownMap_Text_WildAreaSnowpointTempleB5f },
    { MAP_HEADER_SOLACEON_RUINS_MANIAC_TUNNEL_ROOM, TownMap_Text_WildAreaSolaceonRuinsManiacTunnelRoom },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_2_NORTHEAST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom2NortheastDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_1_NORTHWEST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom1NorthwestDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_2, TownMap_Text_WildAreaSolaceonRuinsRoom2 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_1_SOUTHEAST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom1SoutheastDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_3, TownMap_Text_WildAreaSolaceonRuinsRoom3 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_2_SOUTHEAST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom2SoutheastDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_6_SOUTHEAST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom6SoutheastDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_5_SOUTHWEST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom5SouthwestDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_3_NORTHWEST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom3NorthwestDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_3_SOUTHWEST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom3SouthwestDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_4, TownMap_Text_WildAreaSolaceonRuinsRoom4 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_6, TownMap_Text_WildAreaSolaceonRuinsRoom6 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_5, TownMap_Text_WildAreaSolaceonRuinsRoom5 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_7, TownMap_Text_WildAreaSolaceonRuinsRoom7 },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_4_SOUTHEAST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom4SoutheastDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_6_NORTHWEST_DEAD_END, TownMap_Text_WildAreaSolaceonRuinsRoom6NorthwestDeadEnd },
    { MAP_HEADER_SOLACEON_RUINS_ROOM_5_SOUTHEAST_DEADEND, TownMap_Text_WildAreaSolaceonRuinsRoom5SoutheastDeadend },
    { MAP_HEADER_STARK_MOUNTAIN_OUTSIDE, TownMap_Text_WildAreaStarkMountainOutside },
    { MAP_HEADER_STARK_MOUNTAIN_ROOM_1, TownMap_Text_WildAreaStarkMountainRoom1 },
    { MAP_HEADER_STARK_MOUNTAIN_ROOM_2, TownMap_Text_WildAreaStarkMountainRoom2 },
    { MAP_HEADER_TURNBACK_CAVE_ENTRANCE, TownMap_Text_WildAreaTurnbackCaveEntrance },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_ROOM, TownMap_Text_WildAreaTurnbackCavePillarRoom },
    { MAP_HEADER_TURNBACK_CAVE_GIRATINA_ROOM, TownMap_Text_WildAreaTurnbackCaveGiratinaRoom },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_1, TownMap_Text_WildAreaTurnbackCavePillar1Room1 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_2, TownMap_Text_WildAreaTurnbackCavePillar1Room2 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_3, TownMap_Text_WildAreaTurnbackCavePillar1Room3 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_4, TownMap_Text_WildAreaTurnbackCavePillar1Room4 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_5, TownMap_Text_WildAreaTurnbackCavePillar1Room5 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_1_ROOM_6, TownMap_Text_WildAreaTurnbackCavePillar1Room6 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_1, TownMap_Text_WildAreaTurnbackCavePillar2Room1 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_2, TownMap_Text_WildAreaTurnbackCavePillar2Room2 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_3, TownMap_Text_WildAreaTurnbackCavePillar2Room3 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_4, TownMap_Text_WildAreaTurnbackCavePillar2Room4 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_5, TownMap_Text_WildAreaTurnbackCavePillar2Room5 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_2_ROOM_6, TownMap_Text_WildAreaTurnbackCavePillar2Room6 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_1, TownMap_Text_WildAreaTurnbackCavePillar3Room1 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_2, TownMap_Text_WildAreaTurnbackCavePillar3Room2 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_3, TownMap_Text_WildAreaTurnbackCavePillar3Room3 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_4, TownMap_Text_WildAreaTurnbackCavePillar3Room4 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_5, TownMap_Text_WildAreaTurnbackCavePillar3Room5 },
    { MAP_HEADER_TURNBACK_CAVE_PILLAR_3_ROOM_6, TownMap_Text_WildAreaTurnbackCavePillar3Room6 },
    { MAP_HEADER_VICTORY_ROAD_1F, TownMap_Text_WildAreaVictoryRoad1f },
    { MAP_HEADER_VICTORY_ROAD_2F, TownMap_Text_WildAreaVictoryRoad2f },
    { MAP_HEADER_VICTORY_ROAD_B1F, TownMap_Text_WildAreaVictoryRoadB1f },
    { MAP_HEADER_VICTORY_ROAD_1F_ROOM_2, TownMap_Text_WildAreaVictoryRoad1fRoom2 },
    { MAP_HEADER_VICTORY_ROAD_1F_ROOM_1, TownMap_Text_WildAreaVictoryRoad1fRoom1 },
    { MAP_HEADER_VICTORY_ROAD_1F_ROOM_3, TownMap_Text_WildAreaVictoryRoad1fRoom3 },
    { MAP_HEADER_WAYWARD_CAVE_1F, TownMap_Text_WildAreaWaywardCave1f },
    { MAP_HEADER_WAYWARD_CAVE_B1F, TownMap_Text_WildAreaWaywardCaveB1f },
};

static void PrintText(Window *window, const String *text, int x, int y)
{
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, text, x, y, TEXT_SPEED_NO_TRANSFER, WILD_TEXT_COLOR, NULL);
}

static void PrintMessage(TownMapAppData *appData, TownMapWildView *view, int textID, int x, int y)
{
    MessageLoader_GetString(appData->townMapStrings, textID, view->text);
    PrintText(&view->window, view->text, x, y);
}

static void PrintRight(Window *window, const String *text, int x, int y)
{
    int width = Font_CalcStringWidth(FONT_SYSTEM, text, 0);

    PrintText(window, text, x - width, y);
}

static void AppendNumber(TownMapWildView *view, int value, int digits)
{
    String_FormatInt(view->number, value, digits, PADDING_MODE_NONE, CHARSET_MODE_EN);
    String_Concat(view->text, view->number);
}

static BOOL IsValidHeader(enum MapHeaderID header)
{
    return header > MAP_HEADER_EVERYWHERE && header < MAP_HEADER_COUNT;
}

static BOOL GetEncounterBank(const TownMapWildView *view, enum MapHeaderID header, u32 *bank)
{
    if (!IsValidHeader(header) || !MapHeader_HasWildEncounters(header) || view->encounterArchive == NULL) {
        return FALSE;
    }

    *bank = MapHeader_GetWildEncountersArchiveID(header);

    return *bank < NARC_GetFileCount(view->encounterArchive)
        && NARC_GetMemberSize(view->encounterArchive, *bank) == sizeof(WildEncounters);
}

static void AddHeader(TownMapWildView *view, enum MapHeaderID header)
{
    u32 bank;

    if (!GetEncounterBank(view, header, &bank)) {
        return;
    }

    for (int i = 0; i < view->headerCount; i++) {
        if (view->headers[i] == header) {
            return;
        }
    }

    if (view->headerCount < NELEMS(view->headers)) {
        view->headers[view->headerCount++] = header;
    }
}

static void AddArea(TownMapWildView *view, enum MapHeaderID anchor)
{
    if (!IsValidHeader(anchor)) {
        return;
    }

    u32 label = MapHeader_GetMapLabelTextID(anchor);
    AddHeader(view, anchor);

    for (int i = MAP_HEADER_EVERYWHERE + 1; i < MAP_HEADER_COUNT; i++) {
        if (MapHeader_GetMapLabelTextID(i) == label) {
            AddHeader(view, i);
        }
    }
}

static void BuildAreaList(TownMapAppData *appData, TownMapWildView *view)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;
    TownMapBlock *block = graphicsMan->hoveredBlock;
    enum MapHeaderID hovered = graphicsMan->hoveredLocationMapHeader;
    enum MapHeaderID area = hovered;

    if (block != NULL) {
        for (int i = 0; i < NELEMS(sAreas); i++) {
            if (block->areaDescString == sAreas[i].textID) {
                area = sAreas[i].header;
                break;
            }
        }

        for (int i = 0; i < NELEMS(sLandmarks); i++) {
            if (block->landmarkDescString == sLandmarks[i].textID) {
                AddArea(view, sLandmarks[i].header);
                AddArea(view, sLandmarks[i].extraHeader);
                break;
            }
        }
    }

    if (IsValidHeader(hovered) && IsValidHeader(area)
        && MapHeader_GetMapLabelTextID(hovered) == MapHeader_GetMapLabelTextID(area)) {
        AddArea(view, hovered);
    }

    AddArea(view, area);

    if (view->headerCount == 0) {
        view->headers[view->headerCount++] = IsValidHeader(area) ? area : MAP_HEADER_EVERYWHERE;
    }
}

static void AddEntry(TownMapWildView *view, int species, int minLevel, int maxLevel, int rate)
{
    if (species <= SPECIES_NONE || species >= SPECIES_EGG || minLevel <= 0 || maxLevel <= 0) {
        return;
    }

    if (minLevel > maxLevel) {
        int level = minLevel;
        minLevel = maxLevel;
        maxLevel = level;
    }

    if (view->entryCount < NELEMS(view->entries)) {
        TownMapWildEntry *entry = &view->entries[view->entryCount++];
        entry->species = species;
        entry->minLevel = minLevel;
        entry->maxLevel = maxLevel;
        entry->rate = rate;
    }
}

static const WaterEncounters *GetWaterEncounters(const TownMapWildView *view)
{
    switch (view->method) {
    case WILD_METHOD_SURF:
        return &view->encounters.surfEncounters;
    case WILD_METHOD_OLD_ROD:
        return &view->encounters.oldRodEncounters;
    case WILD_METHOD_GOOD_ROD:
        return &view->encounters.goodRodEncounters;
    case WILD_METHOD_SUPER_ROD:
        return &view->encounters.superRodEncounters;
    default:
        return NULL;
    }
}

static void BuildEntries(TownMapWildView *view)
{
    view->entryCount = 0;

    if (view->method == WILD_METHOD_WALK) {
        const GrassEncounters *grass = &view->encounters.grassEncounters;

        if (grass->encounterRate == 0) {
            return;
        }

        for (int i = 0; i < MAX_GRASS_ENCOUNTERS; i++) {
            int species = grass->encounters[i].species;
            int level = grass->encounters[i].level;

            if (i == 2 || i == 3) {
                if (view->time == WILD_TIME_DAY) {
                    species = view->encounters.dayEncounters[i - 2];
                } else if (view->time == WILD_TIME_NIGHT) {
                    species = view->encounters.nightEncounters[i - 2];
                }
            }

            AddEntry(view, species, level, level, sGrassRates[i]);
        }
    } else {
        const WaterEncounters *water = GetWaterEncounters(view);
        const u8 *rates = view->method >= WILD_METHOD_GOOD_ROD ? sRodRates : sWaterRates;

        if (water == NULL || water->encounterRate == 0) {
            return;
        }

        for (int i = 0; i < MAX_WATER_ENCOUNTERS; i++) {
            const WaterEncounter *entry = &water->encounters[i];
            AddEntry(view, entry->species, entry->minLevel, entry->maxLevel, rates[i]);
        }
    }
}

static void LoadArea(TownMapWildView *view)
{
    u32 bank;

    memset(&view->encounters, 0, sizeof(WildEncounters));

    if (GetEncounterBank(view, view->headers[view->headerIndex], &bank)) {
        NARC_ReadWholeMember(view->encounterArchive, bank, &view->encounters);
    }

    BuildEntries(view);

    if (view->entryCount == 0) {
        enum TownMapWildMethod previousMethod = view->method;

        for (int i = 0; i < WILD_METHOD_COUNT; i++) {
            view->method = i;
            BuildEntries(view);

            if (view->entryCount != 0) {
                return;
            }
        }

        view->method = previousMethod;
        BuildEntries(view);
    }
}

static void PrintAreaName(TownMapAppData *appData, TownMapWildView *view)
{
    enum MapHeaderID header = view->headers[view->headerIndex];

    MessageLoader_GetString(appData->locationNames, MapHeader_GetMapLabelTextID(header), view->text);
    PrintText(&view->window, view->text, 8, 0);

    for (int i = 0; i < NELEMS(sAreaNames); i++) {
        if (sAreaNames[i].header == header) {
            PrintMessage(appData, view, sAreaNames[i].textID, 8, 16);
            break;
        }
    }

    String_Clear(view->text);
    AppendNumber(view, view->headerIndex + 1, 3);
    String_AppendChar(view->text, CHAR_SLASH);
    AppendNumber(view, view->headerCount, 3);
    PrintRight(&view->window, view->text, 248, 16);
}

static void DrawCaughtBall(Window *window, int x, int y)
{
    static const u8 pixels[8][8] = {
        { 0, 0, 1, 1, 1, 1, 0, 0 },
        { 0, 1, 3, 3, 3, 3, 1, 0 },
        { 1, 3, 3, 3, 3, 3, 3, 1 },
        { 1, 1, 1, 15, 15, 1, 1, 1 },
        { 1, 15, 15, 1, 1, 15, 15, 1 },
        { 1, 15, 15, 15, 15, 15, 15, 1 },
        { 0, 1, 15, 15, 15, 15, 1, 0 },
        { 0, 0, 1, 1, 1, 1, 0, 0 },
    };

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (pixels[row][col] != 0) {
                Window_FillRectWithColor(window, pixels[row][col], x + col, y + row, 1, 1);
            }
        }
    }
}

static void DrawEntry(TownMapAppData *appData, TownMapWildView *view, const TownMapWildEntry *entry, int column, int row, BOOL compact)
{
    int x = compact ? column * WILD_COLUMN_WIDTH : 0;
    int y = 64 + row * 16;
    int nameX = compact ? x + 12 : 20;
    int levelX = compact ? x + WILD_COMPACT_LEVEL_X : 184;
    int rateX = compact ? x + WILD_COMPACT_RATE_X : 248;

    if (appData->context->pokedex != NULL && Pokedex_HasCaughtSpecies(appData->context->pokedex, entry->species)) {
        DrawCaughtBall(&view->window, nameX - 10, y + 4);
    }

    MessageLoader_GetString(view->speciesNames, entry->species, view->text);
    PrintText(&view->window, view->text, nameX, y);

    String_Clear(view->text);
    AppendNumber(view, entry->minLevel, 3);

    if (entry->minLevel != entry->maxLevel) {
        String_AppendChar(view->text, CHAR_MINUS);
        AppendNumber(view, entry->maxLevel, 3);
    }

    PrintRight(&view->window, view->text, levelX, y);
    String_Clear(view->text);
    AppendNumber(view, entry->rate, 3);
    String_AppendChar(view->text, CHAR_PERCENT);
    PrintRight(&view->window, view->text, rateX, y);
}

static void DrawEntries(TownMapAppData *appData, TownMapWildView *view)
{
    BOOL compact = view->entryCount > WILD_ROWS_PER_COLUMN;

    Window_FillTilemap(&view->window, 15);
    PrintAreaName(appData, view);
    Window_FillRectWithColor(&view->window, 2, 4, 31, 248, 1);
    PrintMessage(appData, view, sMethodNames[view->method], 8, 32);
    MessageLoader_GetString(appData->townMapStrings, view->method == WILD_METHOD_WALK ? sTimeNames[view->time] : TownMap_Text_WildAnyTime, view->text);
    PrintRight(&view->window, view->text, 248, 32);

    if (compact) {
        for (int column = 0; column < 2; column++) {
            int x = column * WILD_COLUMN_WIDTH;
            PrintMessage(appData, view, TownMap_Text_WildPokemon, x + 12, 48);
            MessageLoader_GetString(appData->townMapStrings, TownMap_Text_WildLevel, view->text);
            PrintRight(&view->window, view->text, x + WILD_COMPACT_LEVEL_X, 48);
            MessageLoader_GetString(appData->townMapStrings, TownMap_Text_WildRate, view->text);
            PrintRight(&view->window, view->text, x + WILD_COMPACT_RATE_X, 48);
        }
        Window_FillRectWithColor(&view->window, 2, 127, 48, 1, 112);
    } else {
        PrintMessage(appData, view, TownMap_Text_WildPokemon, 20, 48);
        MessageLoader_GetString(appData->townMapStrings, TownMap_Text_WildLevel, view->text);
        PrintRight(&view->window, view->text, 184, 48);
        MessageLoader_GetString(appData->townMapStrings, TownMap_Text_WildRate, view->text);
        PrintRight(&view->window, view->text, 248, 48);
    }

    if (view->entryCount == 0) {
        PrintMessage(appData, view, TownMap_Text_WildEmpty, 8, 94);
    }

    for (int i = 0; i < view->entryCount; i++) {
        DrawEntry(appData, view, &view->entries[i], i / WILD_ROWS_PER_COLUMN, i % WILD_ROWS_PER_COLUMN, compact);
    }

    PrintMessage(appData, view, view->method == WILD_METHOD_WALK ? TownMap_Text_WildMethodHelp : TownMap_Text_WildMethodOnlyHelp, 8, 160);
    PrintMessage(appData, view, TownMap_Text_WildAreaHelp, 8, 176);
    Window_CopyToVRAM(&view->window);
}

static void CloseView(TownMapAppData *appData)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;
    TownMapWildView *view = graphicsMan->wildView;

    if (view == NULL) {
        return;
    }

    Window_ClearAndCopyToVRAM(&view->window);
    Window_Remove(&view->window);
    if (view->encounterArchive != NULL) {
        NARC_dtor(view->encounterArchive);
    }

    if (view->speciesNames != NULL) {
        MessageLoader_Free(view->speciesNames);
    }

    if (view->text != NULL) {
        String_Free(view->text);
    }

    if (view->number != NULL) {
        String_Free(view->number);
    }
    GXLayers_EngineASetLayers(view->previousLayers);
    Heap_Free(view);
    graphicsMan->wildView = NULL;

    if (Window_IsInUse(&graphicsMan->wildHint)) {
        Window_CopyToVRAM(&graphicsMan->wildHint);
    }
}

static void OpenView(TownMapAppData *appData)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;
    TownMapWildView *view = Heap_Alloc(appData->heapID, sizeof(TownMapWildView));

    if (view == NULL) {
        return;
    }

    memset(view, 0, sizeof(TownMapWildView));
    Window_Init(&view->window);
    Window_Add(appData->bgConfig, &view->window, BG_LAYER_MAIN_0, 0, 0, WILD_WINDOW_WIDTH, WILD_WINDOW_HEIGHT, 15, WILD_WINDOW_TILE);

    if (!Window_IsInUse(&view->window)) {
        Heap_Free(view);
        return;
    }

    view->encounterArchive = NARC_ctor(NARC_INDEX_FIELDDATA__ENCOUNTDATA__PL_ENC_DATA, appData->heapID);
    view->speciesNames = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_SPECIES_NAME, appData->heapID);
    view->text = String_Init(64, appData->heapID);
    view->number = String_Init(8, appData->heapID);
    view->previousLayers = GXLayers_EngineAGetLayers();
    graphicsMan->wildView = view;

    if (view->encounterArchive == NULL || view->speciesNames == NULL || view->text == NULL || view->number == NULL) {
        CloseView(appData);
        return;
    }

    BuildAreaList(appData, view);
    LoadArea(view);
    DrawEntries(appData, view);
    GXLayers_EngineASetLayers(GX_PLANEMASK_BG0);
    Sound_PlayEffect(SEQ_SE_DP_DECIDE_sseq);
}

void TownMapWild_Init(TownMapAppData *appData)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;

    if (appData->mode != TOWN_MAP_MODE_ITEM) {
        return;
    }

    Window_Init(&graphicsMan->wildHint);
    Window_Add(appData->bgConfig, &graphicsMan->wildHint, BG_LAYER_MAIN_0, 24, 19, 6, 2, 15, WILD_HINT_TILE);

    if (Window_IsInUse(&graphicsMan->wildHint)) {
        String *hint = MessageLoader_GetNewString(appData->townMapStrings, TownMap_Text_WildStart);
        if (hint != NULL) {
            Window_FillTilemap(&graphicsMan->wildHint, 0);
            Window_FillRectWithColor(&graphicsMan->wildHint, 15, 4, 0, 40, 16);
            PrintText(&graphicsMan->wildHint, hint, 6, 0);
            Window_CopyToVRAM(&graphicsMan->wildHint);
            String_Free(hint);
        } else {
            Window_Remove(&graphicsMan->wildHint);
        }
    }
}

void TownMapWild_Free(TownMapAppData *appData)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;

    CloseView(appData);

    if (Window_IsInUse(&graphicsMan->wildHint)) {
        Window_Remove(&graphicsMan->wildHint);
    }
}

BOOL TownMapWild_HandleInput(TownMapAppData *appData)
{
    TownMapGraphicsManager *graphicsMan = appData->graphicsMan;
    TownMapWildView *view = graphicsMan->wildView;

    if (view == NULL) {
        if ((gSystem.pressedKeysRaw & PAD_BUTTON_A) && graphicsMan->queuedMovement == 0 && graphicsMan->zoomedInMapTransitionStage <= 1 && graphicsMan->hoveredBlock != NULL) {
            OpenView(appData);
            return TRUE;
        }

        return FALSE;
    }

    if (JOY_NEW(PAD_BUTTON_B)) {
        CloseView(appData);
        Sound_PlayEffect(SEQ_SE_DP_DECIDE_sseq);
        return TRUE;
    }

    if ((gSystem.pressedKeysRaw & PAD_BUTTON_L) && view->headerCount > 1) {
        view->headerIndex = (view->headerIndex + view->headerCount - 1) % view->headerCount;
        LoadArea(view);
    } else if ((gSystem.pressedKeysRaw & PAD_BUTTON_R) && view->headerCount > 1) {
        view->headerIndex = (view->headerIndex + 1) % view->headerCount;
        LoadArea(view);
    } else if (JOY_NEW(PAD_KEY_LEFT)) {
        view->method = (view->method + WILD_METHOD_COUNT - 1) % WILD_METHOD_COUNT;
        BuildEntries(view);
    } else if (JOY_NEW(PAD_KEY_RIGHT)) {
        view->method = (view->method + 1) % WILD_METHOD_COUNT;
        BuildEntries(view);
    } else if (JOY_NEW(PAD_BUTTON_SELECT) && view->method == WILD_METHOD_WALK) {
        view->time = (view->time + 1) % WILD_TIME_COUNT;
        BuildEntries(view);
    } else {
        return TRUE;
    }

    DrawEntries(appData, view);
    Sound_PlayEffect(SEQ_SE_DP_DECIDE_sseq);
    return TRUE;
}
