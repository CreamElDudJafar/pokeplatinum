#include "applications/pokedex/infomain.h"

#include <nitro.h>
#include <string.h>

#include "constants/contests.h"
#include "constants/forms.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "generated/pokemon_types.h"
#include "generated/evolution_methods.h"
#include "generated/egg_groups.h"
#include "generated/exp_rates.h"
#include "generated/gender_ratios.h"

#include "applications/pokedex/footprint.h"
#include "applications/pokedex/ov21_021E29DC.h"
#include "applications/pokedex/pokedex_app.h"
#include "applications/pokedex/pokedex_data_manager.h"
#include "applications/pokedex/pokedex_graphics.h"
#include "applications/pokedex/pokedex_graphics_manager.h"
#include "applications/pokedex/pokedex_main.h"
#include "applications/pokedex/pokedex_sort.h"
#include "applications/pokedex/pokedex_text.h"
#include "applications/pokedex/pokedex_text_manager.h"
#include "applications/pokedex/species_caught_status.h"
#include "applications/pokedex/struct_ov21_021E68F4.h"

#include "bg_window.h"
#include "font.h"
#include "heap.h"
#include "item.h"
#include "move_table.h"
#include "tutor_movesets.h"
#include "unk_02094EDC.h"
#include "message.h"
#include "narc.h"
#include "pokedex_data_index.h"
#include "pokemon.h"
#include "pokemon_sprite.h"
#include "sound_playback.h"
#include "system.h"
#include "sprite.h"
#include "sprite_resource.h"
#include "sprite_transfer.h"
#include "sprite_util.h"
#include "string_gf.h"
#include "text.h"
#include "unk_02012744.h"

#include "res/graphics/pokedex/zukan.naix"
#include "res/pokemon/species_egg_moves.h"
#include "res/pokemon/species_learnsets_by_tutor.h"
#include "res/text/bank/pokedex.h"

#define POKEDEX_TYPE_ICON_BACKGROUND_BOX_CELL 0x11
#define POKEDEX_TYPE_ICON_RESOURCE_OFFSET     4000
#define STRING_BUFFER_SIZE                    64
#define POKEDEX_MAX_LEVEL_UP_MOVES             25

enum InfoMainGraphicsSpriteIndex {
    INFOMAIN_SPRITE_FOOTPRINT = 0, // Footprint sprite
    INFOMAIN_SPRITE_TYPE_ICON_1 = 1, // Type icon sprite 1
    INFOMAIN_SPRITE_TYPE_ICON_2 = 2, // Type icon sprite 2
    INFOMAIN_SPRITE_MAX = 3, // Maximum number of sprites
};

typedef struct InfoMainGraphics {
    Sprite *footprintAndTypeSprites[INFOMAIN_SPRITE_MAX];
    Sprite *categoryBoxSprite;
    PokedexTextData *categoryTextData;
    SpriteResource *typeIconResources[MAX_SPRITE_RESOURCE_GEN4];
    SpriteResource *footprintResources[MAX_SPRITE_RESOURCE_GEN4];
    SpriteTransformation transformPokemon;
    SpriteTransformation transformLabel;
    u32 revision;
    BOOL expandedLayout;
    BOOL shinyPreview;
} InfoMainGraphics;

static InfoMainState *AllocateState(enum HeapID heapID, PokedexApp *pokedexApp);
static PokedexGraphicData **AllocateGraphicsData(enum HeapID heapID, PokedexApp *pokedexApp);
static void FreeState(InfoMainState *displayState);
static void FreeGraphicsData(PokedexGraphicData **graphicsData);
static int GetNumScreenStates(void);
static int InitData(PokedexDataManager *dataMan, void *data);
static int UpdateData(PokedexDataManager *dataMan, void *data);
static int FinalizeData(PokedexDataManager *dataMan, void *data);
static int InitGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan);
static int UpdateGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan);
static int FinalizeGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan);
static void InitBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static BOOL UpdateBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static void InitPositionBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static BOOL UpdatePositionBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static void InitPositionMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static BOOL UpdatePositionMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing);
static void BlendPokemonSprite(PokedexGraphicData **graphicsData);
static void SetXluMode(InfoMainGraphics *graphicsStruct);
static void SetNormalMode(InfoMainGraphics *graphicsStruct);
static void InitPokemonTransform(InfoMainGraphics *graphicsStruct, int posX, int posY, int numSteps);
static BOOL UpdatePokemonTransform(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void InitLabelTransform(InfoMainGraphics *graphicsStruct);
static BOOL UpdateLabelTransform(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void SetupGraphics(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void CleanupGraphics(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void LoadBackground(PokedexGraphicData **graphicsData, BOOL expandedLayout, enum HeapID heapID);
static void SetExpandedLayout(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, BOOL expandedLayout);
static void RenderAllText(PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void RenderBaseStats(Window *window, int species, int form, enum HeapID heapID);
static void RenderMoves(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID);
static void RenderSpeciesData(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID);
static void RenderEvolutions(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID);
static void PrintDexMessage(Window *window, MessageLoader *loader, String *string, int message, int x, int y);
static void PrintDexNumber(Window *window, String *string, int value, int digits, int x, int y);
static int GetDisplayForm(const InfoMainState *displayState, int species);
static void DrawFormHint(Window *window, enum HeapID heapID);
static int GetExpandedFormLabel(int species, int form, int fallback);
static void RenderHeight(Window *window, enum HeapID heapID, int species, u32 textColor);
static void RenderWeight(Window *window, enum HeapID heapID, int species, u32 textColor);
static void RenderDexEntry(Window *window, enum HeapID heapID, int species, int entryOffset, u32 textColor);
static void CreateFootprintSprite(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void DeleteFootprintSprite(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void LoadFootprintResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID, int footprintSpecies);
static void UnloadFootprintResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void CreateFootprintSpriteFromResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID);
static void DeleteFootprintSpriteInstance(InfoMainGraphics *graphicsStruct);
static void RenderEntryName(PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void ConfigureLabel(PokedexGraphicData **graphicsData);
static void ShowPokemonSprite(PokedexGraphicData **graphicsData, const InfoMainState *displayState);
static void HidePokemonSprite(PokedexGraphicData **graphicsData);
static void LoadTypeIconResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID);
static void UnloadTypeIconResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData);
static void CreateTypeIconSprites(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void DeleteTypeIconSprites(InfoMainGraphics *graphicsStruct);
static void CreateCategoryBox(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID);
static void DeleteCategoryBox(InfoMainGraphics *graphicsStruct);

void InfoMain_InitScreen(PokedexScreenManager *screenManager, PokedexApp *pokedexApp, enum HeapID heapID)
{
    InfoMainState *displayState = AllocateState(heapID, pokedexApp);
    PokedexGraphicData **graphicsData = AllocateGraphicsData(heapID, pokedexApp);

    screenManager->pageData = displayState;
    screenManager->pageGraphics = graphicsData;
    screenManager->screenStates = NULL;
    screenManager->numStates = GetNumScreenStates();
    screenManager->dataFunc[0] = InitData;
    screenManager->dataFunc[1] = UpdateData;
    screenManager->dataFunc[2] = FinalizeData;
    screenManager->graphicsFunc[0] = InitGraphics;
    screenManager->graphicsFunc[1] = UpdateGraphics;
    screenManager->graphicsFunc[2] = FinalizeGraphics;
}

void InfoMain_FreeScreen(PokedexScreenManager *screenManager)
{
    FreeState(screenManager->pageData);
    FreeGraphicsData(screenManager->pageGraphics);
}

// Compatibility stub for InfoMainForeign_SetDisplayPosition. Main screen doesn't support position animations.
BOOL InfoMain_SetDisplayPosition(InfoMainState *displayState, int unused)
{
    return FALSE;
}

BOOL InfoMain_SetEntryOffset(InfoMainState *displayState, int entryOffset)
{
    BOOL result = TRUE;

    if (entryOffset == 1) {
        entryOffset = 0;
        result = FALSE;
    }

    displayState->entryOffset = entryOffset;
    return result;
}

static InfoMainState *AllocateState(enum HeapID heapID, PokedexApp *pokedexApp)
{
    InfoMainState *displayState = Heap_Alloc(heapID, sizeof(InfoMainState));

    GF_ASSERT(displayState);
    memset(displayState, 0, sizeof(InfoMainState));

    displayState->displayWorkData = ov21_021D138C(pokedexApp);
    displayState->sortData = PokedexMain_GetSortData(pokedexApp);
    displayState->screenManager = ov21_021D1410(pokedexApp, 5);

    return displayState;
}

static PokedexGraphicData **AllocateGraphicsData(enum HeapID heapID, PokedexApp *pokedexApp)
{
    PokedexGraphicData **graphicsData = Heap_Alloc(heapID, sizeof(PokedexGraphicData *));

    GF_ASSERT(graphicsData);
    memset(graphicsData, 0, sizeof(PokedexGraphicData *));

    *graphicsData = PokedexMain_GetGraphicData(pokedexApp);

    return graphicsData;
}

static void FreeState(InfoMainState *displayState)
{
    GF_ASSERT(displayState);
    Heap_Free(displayState);
}

static void FreeGraphicsData(PokedexGraphicData **graphicsData)
{
    GF_ASSERT(graphicsData);
    Heap_Free(graphicsData);
}

static int GetNumScreenStates(void)
{
    return 0;
}

static int InitData(PokedexDataManager *dataMan, void *data)
{
    InfoMainState *displayState = data;

    PokedexSort_SetCurrentSpecies(displayState->sortData, PokedexSort_CurrentSpecies(displayState->sortData));
    PokedexSort_SetBootMode(displayState->sortData, PokedexSort_IsNationalDex(displayState->sortData));

    return TRUE;
}

static int UpdateData(PokedexDataManager *dataMan, void *data)
{
    InfoMainState *displayState = data;

    if (dataMan->exit == TRUE) {
        return TRUE;
    }

    if (dataMan->unchanged == TRUE) {
        return FALSE;
    }

    if (!displayState->expandedPage && (gSystem.pressedKeysRaw & PAD_BUTTON_START)) {
        displayState->shinyPreview = !displayState->shinyPreview;
        Sound_PlayEffect(SEQ_SE_DP_DENSI06_sseq);
    }

    switch (dataMan->state) {
    case 0:
        if (displayState->playCry == TRUE) {
            // The pan, volume, and heapID parameters are unused by the sound system's code path, which is why their values are set to 0x1ff
            Sound_PlayPokemonCryEx(POKECRY_POKEDEX, PokedexSort_CurrentSpecies(displayState->sortData), 0x1ff, 0x1ff, 0x1ff, 0);
            displayState->playCry = FALSE;
        }

        dataMan->state++;
        break;
    default:
        break;
    }

    return FALSE;
}

static int FinalizeData(PokedexDataManager *dataMan, void *data)
{
    Sound_StopPokemonCries(0);
    return TRUE;
}

static int InitGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan)
{
    const InfoMainState *displayState = data;
    PokedexGraphicData **graphicsData = graphics;
    InfoMainGraphics *graphicsStruct = graphicsMan->pageGraphics;
    BOOL animationComplete;

    switch (graphicsMan->state) {
    case 0:
        graphicsMan->pageGraphics = Heap_Alloc(graphicsMan->heapID, sizeof(InfoMainGraphics));
        memset(graphicsMan->pageGraphics, 0, sizeof(InfoMainGraphics));
        graphicsMan->state++;
        break;
    case 1:
        SetupGraphics(graphicsStruct, graphicsData, displayState, graphicsMan->heapID);

        switch (displayState->animationMode) {
        case ANIM_POSITION_BLEND:
            InitPositionBlendMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        case ANIM_BLEND:
            InitBlendMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        case ANIM_POSITION:
            InitPositionMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        }

        graphicsMan->state++;
        break;
    case 2:
        switch (displayState->animationMode) {
        case ANIM_POSITION_BLEND:
            animationComplete = UpdatePositionBlendMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        case ANIM_BLEND:
            animationComplete = UpdateBlendMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        case ANIM_POSITION:
            animationComplete = UpdatePositionMode(graphicsStruct, graphicsData, displayState, TRUE);
            break;
        }

        if (animationComplete) {
            graphicsMan->state++;
        }
        break;
    case 3:
        G2_BlendNone();
        return TRUE;
    default:
        break;
    }

    return FALSE;
}

static int UpdateGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan)
{
    const InfoMainState *displayState = data;
    InfoMainGraphics *graphicsStruct = graphicsMan->pageGraphics;
    PokedexGraphicData **graphicsData = graphics;

    if (!displayState->expandedPage && graphicsStruct->shinyPreview != displayState->shinyPreview) {
        graphicsStruct->shinyPreview = displayState->shinyPreview;
        PokedexGraphics_SetPreviewPalette(*graphicsData, PokedexSort_CurrentSpecies(displayState->sortData), graphicsStruct->shinyPreview, SPRITEINDEX_CURRENT_FRONT);
        PokedexGraphics_DrawShinyLabel(*graphicsData, graphicsStruct->shinyPreview, graphicsMan->heapID);
    }

    if (displayState->expandedPage && graphicsStruct->revision != displayState->revision) {
        Window *window = &(*graphicsData)->window;
        BOOL expandedLayout = displayState->expandedPage;

        if (graphicsStruct->expandedLayout != expandedLayout) {
            LoadBackground(graphicsData, expandedLayout, graphicsMan->heapID);
            SetExpandedLayout(graphicsStruct, graphicsData, expandedLayout);
        }

        Window_FillTilemap(window, 0);
        RenderAllText(graphicsData, displayState, graphicsMan->heapID);
        Window_ScheduleCopyToVRAM(window);
        graphicsStruct->revision = displayState->revision;
    }

    return FALSE;
}

static int FinalizeGraphics(void *graphics, PokedexGraphicsManager *graphicsMan, const void *data, const PokedexDataManager *dataMan)
{
    const InfoMainState *displayState = data;
    PokedexGraphicData **graphicsData = graphics;
    InfoMainGraphics *graphicsStruct = graphicsMan->pageGraphics;
    BOOL animationComplete;

    switch (graphicsMan->state) {
    case 0:
        switch (displayState->animationMode) {
        case ANIM_POSITION_BLEND:
            InitPositionBlendMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        case ANIM_BLEND:
            InitBlendMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        case ANIM_POSITION:
            InitPositionMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        }

        graphicsMan->state++;
        break;
    case 1:
        switch (displayState->animationMode) {
        case ANIM_POSITION_BLEND:
            animationComplete = UpdatePositionBlendMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        case ANIM_BLEND:
            animationComplete = UpdateBlendMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        case ANIM_POSITION:
            animationComplete = UpdatePositionMode(graphicsStruct, graphicsData, displayState, FALSE);
            break;
        }

        if (animationComplete) {
            graphicsMan->state++;
        }
        break;
    case 2:
        CleanupGraphics(graphicsStruct, graphicsData);
        graphicsMan->state++;
        break;
    case 3:
        Heap_Free(graphicsMan->pageGraphics);
        graphicsMan->state++;
        break;
    case 4:
        return TRUE;
    default:
        break;
    }

    return FALSE;
}

static void SetupGraphics(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    RenderEntryName(graphicsData, displayState, heapID);
    ShowPokemonSprite(graphicsData, displayState);
    LoadTypeIconResources(graphicsStruct, graphicsData, heapID);
    CreateCategoryBox(graphicsStruct, graphicsData, displayState, heapID);
    LoadBackground(graphicsData, displayState->expandedPage, heapID);
    RenderAllText(graphicsData, displayState, heapID);
    graphicsStruct->revision = displayState->revision;

    if (PokedexSort_CurrentCaughtStatus(displayState->sortData) == CS_CAUGHT) {
        CreateFootprintSprite(graphicsStruct, graphicsData, displayState, heapID);
        CreateTypeIconSprites(graphicsStruct, graphicsData, displayState, heapID);
    }

    SetExpandedLayout(graphicsStruct, graphicsData, displayState->expandedPage);
    if (!displayState->expandedPage) {
        if (displayState->shinyPreview) {
            graphicsStruct->shinyPreview = TRUE;
            PokedexGraphics_SetPreviewPalette(*graphicsData, PokedexSort_CurrentSpecies(displayState->sortData), TRUE, SPRITEINDEX_CURRENT_FRONT);
        }
        PokedexGraphics_DrawShinyLabel(*graphicsData, displayState->shinyPreview, heapID);
    }
}

static void SetExpandedLayout(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, BOOL expandedLayout)
{
    int i;
    PokemonSprite *pokemonSprite = PokemonGraphics_GetPokemonChar(*graphicsData);

    PokemonSprite_SetAttribute(pokemonSprite, MON_SPRITE_HIDE, expandedLayout);
    Sprite_SetDrawFlag(graphicsStruct->categoryBoxSprite, !expandedLayout);
    sub_020129D0(graphicsStruct->categoryTextData->fontOAM, !expandedLayout);

    for (i = 0; i < INFOMAIN_SPRITE_MAX; i++) {
        if (graphicsStruct->footprintAndTypeSprites[i]) {
            Sprite_SetDrawFlag(graphicsStruct->footprintAndTypeSprites[i], !expandedLayout);
        }
    }

    graphicsStruct->expandedLayout = expandedLayout;
}

static void CleanupGraphics(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    DeleteCategoryBox(graphicsStruct);

    Window_FillTilemap(&(*graphicsData)->window, 0);

    DeleteFootprintSprite(graphicsStruct, graphicsData);
    DeleteTypeIconSprites(graphicsStruct);
    UnloadTypeIconResources(graphicsStruct, graphicsData);

    Bg_ClearTilemap((*graphicsData)->bgConfig, BG_LAYER_MAIN_1);
}

static void LoadBackground(PokedexGraphicData **graphicsData, BOOL expandedLayout, enum HeapID heapID)
{
    void *tilemapData;
    NNSG2dScreenData *screenData;

    PokedexGraphics_LoadGraphicNarcCharacterData(*graphicsData, entry_main_NCGR_lz, (*graphicsData)->bgConfig, BG_LAYER_MAIN_3, 0, 0, TRUE, heapID);

    tilemapData = PokedexGraphics_GetGraphicNarcTilemapData(*graphicsData, info_main_NSCR_lz, TRUE, &screenData, heapID);
    Bg_LoadToTilemapRect((*graphicsData)->bgConfig, BG_LAYER_MAIN_3, screenData->rawData, 0, 0, screenData->screenWidth / 8, screenData->screenHeight / 8);
    Heap_Free(tilemapData);

    if (expandedLayout) {
        int row;
        const u16 *tiles;
        BgConfig *bgConfig = (*graphicsData)->bgConfig;

        tilemapData = PokedexGraphics_GetGraphicNarcTilemapData(*graphicsData, info_entry_window_NSCR_lz, TRUE, &screenData, heapID);
        tiles = (const u16 *)screenData->rawData;
        Bg_LoadToTilemapRect(bgConfig, BG_LAYER_MAIN_3, tiles, 0, 5, 32, 2);

        for (row = 7; row < 22; row++) {
            Bg_LoadToTilemapRect(bgConfig, BG_LAYER_MAIN_3, tiles + 32 * 3, 0, row, 32, 1);
        }

        Bg_LoadToTilemapRect(bgConfig, BG_LAYER_MAIN_3, tiles + 32 * 6, 0, 22, 32, 2);
        Heap_Free(tilemapData);
        Bg_ScheduleTilemapTransfer(bgConfig, BG_LAYER_MAIN_3);
        return;
    }

    tilemapData = PokedexGraphics_GetGraphicNarcTilemapData(*graphicsData, info_species_window_NSCR_lz, TRUE, &screenData, heapID);
    Bg_LoadToTilemapRect((*graphicsData)->bgConfig, BG_LAYER_MAIN_3, screenData->rawData, 0, 3, screenData->screenWidth / 8, screenData->screenHeight / 8);
    Heap_Free(tilemapData);

    tilemapData = PokedexGraphics_GetGraphicNarcTilemapData(*graphicsData, info_footprint_window_NSCR_lz, TRUE, &screenData, heapID);
    Bg_LoadToTilemapRect((*graphicsData)->bgConfig, BG_LAYER_MAIN_3, screenData->rawData, 12, 8, screenData->screenWidth / 8, screenData->screenHeight / 8);
    Heap_Free(tilemapData);

    tilemapData = PokedexGraphics_GetGraphicNarcTilemapData(*graphicsData, info_entry_window_NSCR_lz, TRUE, &screenData, heapID);
    Bg_LoadToTilemapRect((*graphicsData)->bgConfig, BG_LAYER_MAIN_3, screenData->rawData, 0, 16, screenData->screenWidth / 8, screenData->screenHeight / 8);
    Heap_Free(tilemapData);
    Bg_ScheduleTilemapTransfer((*graphicsData)->bgConfig, BG_LAYER_MAIN_3);
}

static void RenderAllText(PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    int species = PokedexSort_CurrentSpecies(displayState->sortData);

    if (PokedexSort_CurrentCaughtStatus(displayState->sortData) != CS_CAUGHT) {
        species = SPECIES_NONE;
    }

    if (displayState->expandedPage) {
        switch (displayState->expandedTab) {
        case INFOMAIN_EXPANDED_MOVES:
            RenderMoves(&(*graphicsData)->window, displayState, species, heapID);
            break;
        case INFOMAIN_EXPANDED_EVO:
            RenderEvolutions(&(*graphicsData)->window, displayState, species, heapID);
            break;
        case INFOMAIN_EXPANDED_DATA:
            RenderSpeciesData(&(*graphicsData)->window, displayState, species, heapID);
            break;
        default:
            RenderBaseStats(&(*graphicsData)->window, species, GetDisplayForm(displayState, species), heapID);
            break;
        }
        if (InfoMain_NumSelectableForms(displayState) > 1) {
            DrawFormHint(&(*graphicsData)->window, heapID);
        }
    } else {
        InfoMain_RenderHeightWeightEntry(&(*graphicsData)->window, species, heapID, displayState->entryOffset, TEXT_COLOR(2, 1, 0));
    }
}

static void DrawFormHint(Window *window, enum HeapID heapID)
{
    MessageLoader *loader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);
    String *string = MessageLoader_GetNewString(loader, pl_msg_pokedex_form_select);
    int x = 236 - Font_CalcStringWidth(FONT_SYSTEM, string, 0);

    Window_FillRectWithColor(window, 0, 160, 0, 80, 16);
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, string, x, 1, TEXT_SPEED_NO_TRANSFER, TEXT_COLOR(13, 2, 0), NULL);
    String_Free(string);
    MessageLoader_Free(loader);
    Window_ScheduleCopyToVRAM(window);
}

static void RenderBaseStats(Window *window, int species, int form, enum HeapID heapID)
{
    static const struct {
        enum SpeciesDataParam param;
        enum SpeciesDataParam evParam;
        u32 messageID;
    } stats[] = {
        { SPECIES_DATA_BASE_HP, SPECIES_DATA_EV_HP_YIELD, pl_msg_pokedex_stat_hp },
        { SPECIES_DATA_BASE_ATK, SPECIES_DATA_EV_ATK_YIELD, pl_msg_pokedex_stat_atk },
        { SPECIES_DATA_BASE_DEF, SPECIES_DATA_EV_DEF_YIELD, pl_msg_pokedex_stat_def },
        { SPECIES_DATA_BASE_SP_ATK, SPECIES_DATA_EV_SP_ATK_YIELD, pl_msg_pokedex_stat_sp_atk },
        { SPECIES_DATA_BASE_SP_DEF, SPECIES_DATA_EV_SP_DEF_YIELD, pl_msg_pokedex_stat_sp_def },
        { SPECIES_DATA_BASE_SPEED, SPECIES_DATA_EV_SPEED_YIELD, pl_msg_pokedex_stat_speed },
    };

    MessageLoader *pokedexMessageBank = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);
    String *string = String_Init(STRING_BUFFER_SIZE, heapID);
    SpeciesData *speciesData = NULL;
    u32 total = 0;
    u32 totalEVs = 0;
    u32 value;
    int i, y;

    if (species != SPECIES_NONE) {
        speciesData = SpeciesData_FromMonForm(species, form, heapID);
    }

    if (GetExpandedFormLabel(species, form, pl_msg_pokedex_stats) != pl_msg_pokedex_stats) {
        PrintDexMessage(window, pokedexMessageBank, string, GetExpandedFormLabel(species, form, pl_msg_pokedex_stats), 8, 24);
    }
    PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_stat_base, 128, 55);
    PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_stat_ev, 180, 55);

    for (i = 0; i < NELEMS(stats); i++) {
        y = 72 + i * 16;
        PrintDexMessage(window, pokedexMessageBank, string, stats[i].messageID, 28, y);

        if (speciesData != NULL) {
            value = SpeciesData_GetValue(speciesData, stats[i].param);
            total += value;
            Window_FillRectWithColor(window, 1, 81, y + 5, 48, 5);
            Window_FillRectWithColor(window, 4, 81, y + 5, (value * 48 + 254) / 255, 5);
            PrintDexNumber(window, string, value, 3, 136, y);
            value = SpeciesData_GetValue(speciesData, stats[i].evParam);
            totalEVs += value;
            PrintDexNumber(window, string, value, 1, 202, y);
        } else {
            PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_moves_dash, 136, y);
            PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_moves_dash, 198, y);
        }
    }

    PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_stat_total, 28, 168);
    if (speciesData != NULL) {
        PrintDexNumber(window, string, total, 4, 136, 168);
        PrintDexNumber(window, string, totalEVs, 2, 202, 168);
        SpeciesData_Free(speciesData);
    } else {
        PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_moves_dash, 136, 168);
        PrintDexMessage(window, pokedexMessageBank, string, pl_msg_pokedex_moves_dash, 198, 168);
    }

    String_Free(string);
    MessageLoader_Free(pokedexMessageBank);
    Window_ScheduleCopyToVRAM(window);
}

void InfoMain_RenderHeightWeightEntry(Window *window, int species, enum HeapID heapID, int entryOffset, u32 textColor)
{
    String *labelString = String_Init(STRING_BUFFER_SIZE, heapID);
    MessageLoader *pokedexMessageBank = MessageLoader_Init(MSG_LOADER_PRELOAD_ENTIRE_BANK, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);

    MessageLoader_GetString(pokedexMessageBank, pl_msg_pokedex_ht, labelString);
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, labelString, 152, 88, TEXT_SPEED_INSTANT, textColor, NULL);

    MessageLoader_GetString(pokedexMessageBank, pl_msg_pokedex_wt, labelString);
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, labelString, 152, 104, TEXT_SPEED_INSTANT, textColor, NULL);
    String_Free(labelString);
    MessageLoader_Free(pokedexMessageBank);

    RenderHeight(window, heapID, species, textColor);
    RenderWeight(window, heapID, species, textColor);
    RenderDexEntry(window, heapID, species, entryOffset, textColor);
}

static void RenderHeight(Window *window, enum HeapID heapID, int species, u32 textColor)
{
    String *heightString = String_Init(STRING_BUFFER_SIZE, heapID);
    MessageLoader *heightMsgLoader = MessageLoader_Init(MSG_LOADER_PRELOAD_ENTIRE_BANK, NARC_INDEX_MSGDATA__PL_MSG, Height_Message_Bank_Index(), heapID);

    MessageLoader_GetString(heightMsgLoader, species, heightString);
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, heightString, 184, 88, TEXT_SPEED_INSTANT, textColor, NULL);
    String_Free(heightString);
    MessageLoader_Free(heightMsgLoader);
}

static void RenderWeight(Window *window, enum HeapID heapID, int species, u32 textColor)
{
    String *weightString = String_Init(STRING_BUFFER_SIZE, heapID);
    MessageLoader *weightMsgLoader = MessageLoader_Init(MSG_LOADER_PRELOAD_ENTIRE_BANK, NARC_INDEX_MSGDATA__PL_MSG, Weight_Message_Bank_Index(), heapID);

    MessageLoader_GetString(weightMsgLoader, species, weightString);
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, weightString, 184, 104, TEXT_SPEED_INSTANT, textColor, NULL);
    String_Free(weightString);
    MessageLoader_Free(weightMsgLoader);
}

static void RenderDexEntry(Window *window, enum HeapID heapID, int species, int entryOffset, u32 textColor)
{
    String *entryString = PokedexText_DexEntry(species, GAME_LANGUAGE, entryOffset, heapID);
    u32 stringWidth = Font_CalcMaxLineWidth(FONT_SYSTEM, entryString, 0);
    u32 xPosition = (stringWidth < 240) ? 128 - stringWidth / 2 : 8;

    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, entryString, xPosition, 136, TEXT_SPEED_INSTANT, textColor, NULL);
    PokedexText_Free(entryString);
}

static void CreateFootprintSprite(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    enum Species species = PokedexSort_CurrentSpecies(displayState->sortData);
    int form = GetDisplayForm(displayState, species);

    if ((species == SPECIES_GIRATINA) && (form > 0)) {
        species = SPECIES_METAPOD;
    }

    LoadFootprintResources(graphicsStruct, graphicsData, heapID, species);
    CreateFootprintSpriteFromResources(graphicsStruct, graphicsData, heapID);
}

static void DeleteFootprintSprite(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    DeleteFootprintSpriteInstance(graphicsStruct);
    UnloadFootprintResources(graphicsStruct, graphicsData);
}

static void LoadFootprintResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID, int footprintSpecies)
{
    PokedexGraphicData *gfxData = *graphicsData;
    int narcID = GetPokedexFootprintsNarcID();
    int tilesFileID = GetSpeciesFootprintTiles(footprintSpecies);
    int paletteFileID = GetSharedFootprintPalette();
    int cellsFileID = GetSharedFootprintCells();
    int animsFileID = GetSharedFootprintAnims();

    graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR] = SpriteResourceCollection_AddTiles(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], narcID, tilesFileID, TRUE, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, NNS_G2D_VRAM_TYPE_2DMAIN, heapID);

    SpriteTransfer_RequestCharAtEnd(graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR]);
    SpriteResource_ReleaseData(graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR]);

    graphicsStruct->footprintResources[SPRITE_RESOURCE_PLTT] = SpriteResourceCollection_AddPalette(gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], narcID, paletteFileID, FALSE, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, NNS_G2D_VRAM_TYPE_2DMAIN, 1, heapID);

    SpriteTransfer_RequestPlttFreeSpace(graphicsStruct->footprintResources[SPRITE_RESOURCE_PLTT]);
    SpriteResource_ReleaseData(graphicsStruct->footprintResources[SPRITE_RESOURCE_PLTT]);

    graphicsStruct->footprintResources[SPRITE_RESOURCE_CELL] = SpriteResourceCollection_Add(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], narcID, cellsFileID, TRUE, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, SPRITE_RESOURCE_CELL, heapID);
    graphicsStruct->footprintResources[SPRITE_RESOURCE_ANIM] = SpriteResourceCollection_Add(gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], narcID, animsFileID, TRUE, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, SPRITE_RESOURCE_ANIM, heapID);
}

static void UnloadFootprintResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    PokedexGraphicData *gfxData = *graphicsData;

    if (graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR] == NULL) {
        return;
    }

    SpriteTransfer_ResetCharTransfer(graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR]);
    SpriteTransfer_ResetPlttTransfer(graphicsStruct->footprintResources[SPRITE_RESOURCE_PLTT]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], graphicsStruct->footprintResources[SPRITE_RESOURCE_CHAR]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], graphicsStruct->footprintResources[SPRITE_RESOURCE_PLTT]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], graphicsStruct->footprintResources[SPRITE_RESOURCE_CELL]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], graphicsStruct->footprintResources[SPRITE_RESOURCE_ANIM]);
}

static void CreateFootprintSpriteFromResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID)
{
    SpriteResourcesHeader resourceHeader;
    SpriteListTemplate spriteTemplate;
    PokedexGraphicData *gfxData = *graphicsData;

    SpriteResourcesHeader_Init(&resourceHeader, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, POKEDEX_TYPE_ICON_RESOURCE_OFFSET, 0xffffffff, 0xffffffff, FALSE, 0, gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], NULL, NULL);

    spriteTemplate.list = gfxData->spriteList;
    spriteTemplate.resourceData = &resourceHeader;
    spriteTemplate.priority = 32;
    spriteTemplate.vramType = NNS_G2D_VRAM_TYPE_2DMAIN;
    spriteTemplate.heapID = heapID;
    spriteTemplate.position.y = (88 * FX32_ONE);
    spriteTemplate.position.x = (120 * FX32_ONE);

    graphicsStruct->footprintAndTypeSprites[0] = SpriteList_Add(&spriteTemplate);
}

static void DeleteFootprintSpriteInstance(InfoMainGraphics *graphicsStruct)
{
    if (graphicsStruct->footprintAndTypeSprites[0]) {
        Sprite_Delete(graphicsStruct->footprintAndTypeSprites[0]);
    }
}

static void RenderEntryName(PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    PokedexMain_EntryNameNumber(*graphicsData, displayState->sortData, heapID, PokedexSort_CurrentStatusIndex(displayState->sortData), (172 * FX32_ONE), (32 * FX32_ONE));
    PokedexGraphics_SetSpeciesLabelPriority(*graphicsData, 0);
}

static void ConfigureLabel(PokedexGraphicData **graphicsData)
{
    PokedexGraphics_SetPokedexSpeciesLabelDraw(*graphicsData, 0);
    PokedexGraphics_SetSpeciesLabelGXOamMode(*graphicsData, GX_OAM_MODE_NORMAL);
}

static void ShowPokemonSprite(PokedexGraphicData **graphicsData, const InfoMainState *displayState)
{
    PokemonSprite *pokemonSprite;
    int species = PokedexSort_CurrentSpecies(displayState->sortData);

    if (displayState->expandedPage && InfoMain_SelectedFormIndex(displayState) != 0) {
        int gender = PokedexSort_Gender(displayState->sortData, species, 0);
        PokedexGraphics_LoadPokemonSprite(*graphicsData, species, gender, 2, FALSE, GetDisplayForm(displayState, species), 0, 48, 72, SPRITEINDEX_CURRENT_FRONT);
    } else {
        PokedexMain_DisplayPokemonSprite(*graphicsData, displayState->sortData, species, 2, 48, 72);
    }

    pokemonSprite = PokemonGraphics_GetPokemonChar(*graphicsData);
    PokemonSprite_SetAttribute(pokemonSprite, MON_SPRITE_HIDE, FALSE);
}

static void HidePokemonSprite(PokedexGraphicData **graphicsData)
{
    PokemonSprite *pokemonSprite = PokemonGraphics_GetPokemonChar(*graphicsData);

    PokemonSprite_SetAttribute(pokemonSprite, MON_SPRITE_HIDE, TRUE);
    PokemonSprite_ClearFade(pokemonSprite);
}

static void LoadTypeIconResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, enum HeapID heapID)
{
    PokedexGraphicData *gfxData = *graphicsData;
    NARC *pokedexNarc = PokedexGraphics_GetNARC(*graphicsData);

    graphicsStruct->typeIconResources[SPRITE_RESOURCE_CHAR] = SpriteResourceCollection_AddTilesFrom(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], pokedexNarc, type_icons_NCGR_lz, TRUE, type_icons_NCGR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, NNS_G2D_VRAM_TYPE_2DMAIN, heapID);

    SpriteTransfer_RequestCharAtEnd(graphicsStruct->typeIconResources[SPRITE_RESOURCE_CHAR]);
    SpriteResource_ReleaseData(graphicsStruct->typeIconResources[SPRITE_RESOURCE_CHAR]);

    graphicsStruct->typeIconResources[SPRITE_RESOURCE_PLTT] = SpriteResourceCollection_AddPaletteFrom(gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], pokedexNarc, type_icons_NCLR, FALSE, type_icons_NCLR + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, NNS_G2D_VRAM_TYPE_2DMAIN, 5, heapID);

    SpriteTransfer_RequestPlttFreeSpace(graphicsStruct->typeIconResources[SPRITE_RESOURCE_PLTT]);
    SpriteResource_ReleaseData(graphicsStruct->typeIconResources[SPRITE_RESOURCE_PLTT]);

    graphicsStruct->typeIconResources[SPRITE_RESOURCE_CELL] = SpriteResourceCollection_AddFrom(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], pokedexNarc, type_icons_cell_NCER_lz, TRUE, type_icons_cell_NCER_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, SPRITE_RESOURCE_CELL, heapID);
    graphicsStruct->typeIconResources[SPRITE_RESOURCE_ANIM] = SpriteResourceCollection_AddFrom(gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], pokedexNarc, type_icons_anim_NANR_lz, TRUE, type_icons_anim_NANR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, SPRITE_RESOURCE_ANIM, heapID);
}

static void UnloadTypeIconResources(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    PokedexGraphicData *gfxData = *graphicsData;

    SpriteTransfer_ResetCharTransfer(graphicsStruct->typeIconResources[SPRITE_RESOURCE_CHAR]);
    SpriteTransfer_ResetPlttTransfer(graphicsStruct->typeIconResources[SPRITE_RESOURCE_PLTT]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], graphicsStruct->typeIconResources[SPRITE_RESOURCE_CHAR]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], graphicsStruct->typeIconResources[SPRITE_RESOURCE_PLTT]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], graphicsStruct->typeIconResources[SPRITE_RESOURCE_CELL]);
    SpriteResourceCollection_Remove(gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], graphicsStruct->typeIconResources[SPRITE_RESOURCE_ANIM]);
}

static void CreateTypeIconSprites(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    SpriteResourcesHeader resourceHeader;
    SpriteListTemplate spriteTemplate;
    PokedexGraphicData *gfxData = *graphicsData;
    int species = PokedexSort_CurrentSpecies(displayState->sortData);
    int formID = GetDisplayForm(displayState, species);
    int type1 = SpeciesData_GetFormValue(species, formID, SPECIES_DATA_TYPE_1);
    int type2 = SpeciesData_GetFormValue(species, formID, SPECIES_DATA_TYPE_2);
    type1 = PokedexGraphics_GetAnimIDfromType(type1);
    type2 = PokedexGraphics_GetAnimIDfromType(type2);

    SpriteResourcesHeader_Init(&resourceHeader, type_icons_NCGR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_NCLR + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_cell_NCER_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_anim_NANR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, 0xffffffff, 0xffffffff, FALSE, 0, gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], NULL, NULL);

    spriteTemplate.list = gfxData->spriteList;
    spriteTemplate.resourceData = &resourceHeader;
    spriteTemplate.priority = 32;
    spriteTemplate.vramType = NNS_G2D_VRAM_TYPE_2DMAIN;
    spriteTemplate.heapID = heapID;
    spriteTemplate.position.x = (170 * FX32_ONE);
    spriteTemplate.position.y = (72 * FX32_ONE);

    graphicsStruct->footprintAndTypeSprites[1] = SpriteList_Add(&spriteTemplate);

    Sprite_SetAnim(graphicsStruct->footprintAndTypeSprites[1], 0 + type1);

    if (type1 != type2) {
        spriteTemplate.position.x = (220 * FX32_ONE);
        spriteTemplate.position.y = (72 * FX32_ONE);
        graphicsStruct->footprintAndTypeSprites[2] = SpriteList_Add(&spriteTemplate);
        Sprite_SetAnim(graphicsStruct->footprintAndTypeSprites[2], 0 + type2);
    } else {
        graphicsStruct->footprintAndTypeSprites[2] = NULL;
    }
}

// This maps the type to an animation ID used in the Pokedex graphics. See zukan.narc -> files type_icons_cell_NCER_lz, type_icons_anim_NANR_lz, type_icons_NCGR_lz
int PokedexGraphics_GetAnimIDfromType(int monType)
{
    int animID;

    switch (monType) {
    case TYPE_NORMAL:
        animID = 0;
        break;
    case TYPE_FIGHTING:
        animID = 6;
        break;
    case TYPE_FLYING:
        animID = 14;
        break;
    case TYPE_POISON:
        animID = 10;
        break;
    case TYPE_GROUND:
        animID = 8;
        break;
    case TYPE_ROCK:
        animID = 5;
        break;
    case TYPE_BUG:
        animID = 11;
        break;
    case TYPE_GHOST:
    case TYPE_MYSTERY:
        animID = 7;
        break;
    case TYPE_STEEL:
        animID = 9;
        break;
    case TYPE_FIRE:
        animID = 1;
        break;
    case TYPE_WATER:
        animID = 3;
        break;
    case TYPE_GRASS:
        animID = 2;
        break;
    case TYPE_ELECTRIC:
        animID = 4;
        break;
    case TYPE_PSYCHIC:
        animID = 15;
        break;
    case TYPE_ICE:
        animID = 13;
        break;
    case TYPE_DRAGON:
        animID = 16;
        break;
    case TYPE_DARK:
        animID = 12;
        break;
    }

    return animID;
}

static void DeleteTypeIconSprites(InfoMainGraphics *graphicsStruct)
{
    if (graphicsStruct->footprintAndTypeSprites[1]) {
        Sprite_Delete(graphicsStruct->footprintAndTypeSprites[1]);
    }

    if (graphicsStruct->footprintAndTypeSprites[2]) {
        Sprite_Delete(graphicsStruct->footprintAndTypeSprites[2]);
    }
}

static void CreateCategoryBox(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, enum HeapID heapID)
{
    SpriteResourcesHeader resourceHeader;
    SpriteListTemplate spriteTemplate;
    PokedexGraphicData *gfxData = *graphicsData;
    int species = PokedexSort_CurrentSpecies(displayState->sortData);
    PokedexDisplayBox displayBox;

    SpriteResourcesHeader_Init(&resourceHeader, type_icons_NCGR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_NCLR + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_cell_NCER_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, type_icons_anim_NANR_lz + POKEDEX_TYPE_ICON_RESOURCE_OFFSET, 0xffffffff, 0xffffffff, FALSE, 0, gfxData->spriteResourceCollection[SPRITE_RESOURCE_CHAR], gfxData->spriteResourceCollection[SPRITE_RESOURCE_PLTT], gfxData->spriteResourceCollection[SPRITE_RESOURCE_CELL], gfxData->spriteResourceCollection[SPRITE_RESOURCE_ANIM], NULL, NULL);

    spriteTemplate.list = gfxData->spriteList;
    spriteTemplate.resourceData = &resourceHeader;
    spriteTemplate.priority = 32;
    spriteTemplate.vramType = NNS_G2D_VRAM_TYPE_2DMAIN;
    spriteTemplate.heapID = heapID;
    spriteTemplate.position.x = (192 * FX32_ONE);
    spriteTemplate.position.y = (52 * FX32_ONE);

    graphicsStruct->categoryBoxSprite = SpriteList_Add(&spriteTemplate);

    Sprite_SetAnim(graphicsStruct->categoryBoxSprite, POKEDEX_TYPE_ICON_BACKGROUND_BOX_CELL);

    if (PokedexSort_CurrentCaughtStatus(displayState->sortData) != CS_CAUGHT) {
        species = SPECIES_NONE;
    }

    Window *categoryWindow = InfoMain_CreateCategoryWindow((*graphicsData)->textMan, species, heapID);
    SpriteResource *paletteResource = PokedexGraphics_GetSpeciesLabelSpriteResource(*graphicsData, SPRITE_RESOURCE_PLTT);

    displayBox.textMan = (*graphicsData)->textMan;
    displayBox.paletteProxy = SpriteTransfer_GetPaletteProxy(paletteResource, NULL);
    displayBox.sprite = graphicsStruct->categoryBoxSprite;
    displayBox.x = -78;
    displayBox.y = -8;
    displayBox.spriteResourcePriority = 0;
    displayBox.spriteListPriority = 32 - 1;
    displayBox.vramType = NNS_G2D_VRAM_TYPE_2DMAIN;
    displayBox.heapID = heapID;
    displayBox.window = categoryWindow;

    graphicsStruct->categoryTextData = PokedexTextManager_NextTextData(&displayBox);

    PokedexTextManager_FreeWindow(categoryWindow);
}

Window *InfoMain_CreateCategoryWindow(PokedexTextManager *textMan, enum Species species, enum HeapID heapID)
{
    Window *categoryWindow = PokedexTextManager_NewWindow(textMan, 18, 2);
    String *categoryString = PokedexText_Category(species, GAME_LANGUAGE, heapID);

    {
        u32 stringWidth = Font_CalcStringWidth(FONT_SUBSCREEN, categoryString, 0);
        u32 xOffset = (stringWidth < 136) ? (136 - stringWidth) / 2 : 0;

        PokedexTextManager_DisplayString(textMan, categoryWindow, categoryString, xOffset, 0);
    }

    PokedexText_Free(categoryString);

    return categoryWindow;
}

static void DeleteCategoryBox(InfoMainGraphics *graphicsStruct)
{
    Sprite_Delete(graphicsStruct->categoryBoxSprite);
    graphicsStruct->categoryBoxSprite = NULL;
    PokedexTextManager_FreeTextData(graphicsStruct->categoryTextData);
}

static void InitBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    PokedexGraphics_SetSpeciesLabelGXOamMode(*graphicsData, GX_OAM_MODE_XLU);
    SetXluMode(graphicsStruct);

    if (ov21_021E2A54(displayState->screenManager)) {
        if (isInitializing) {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 1, -16, 0, 0, 16, (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), GX_BLEND_PLANEMASK_BG3, 0);
        } else {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 1, 0, -16, 16, 0, (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), GX_BLEND_PLANEMASK_BG3, 0);
        }
    }

    BlendPokemonSprite(graphicsData);
}

static BOOL UpdateBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    BOOL blendComplete;

    if (ov21_021E2A54(displayState->screenManager)) {
        blendComplete = PokedexGraphics_TakeBlendTransitionStep(&(*graphicsData)->blendMain);
    } else {
        blendComplete = PokedexGraphics_BlendTransitionComplete(&(*graphicsData)->blendMain);
    }

    if (blendComplete == TRUE) {
        if (isInitializing == TRUE) {
            SetNormalMode(graphicsStruct);
            PokedexGraphics_SetSpeciesLabelGXOamMode(*graphicsData, GX_OAM_MODE_NORMAL);
        } else {
            HidePokemonSprite(graphicsData);
            ConfigureLabel(graphicsData);
        }
    } else {
        BlendPokemonSprite(graphicsData);
    }

    return blendComplete;
}

static void InitPositionBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    SetXluMode(graphicsStruct);

    if (isInitializing == FALSE) {
        InitPokemonTransform(graphicsStruct, displayState->displayPositionX, displayState->displayPositionY, 4);
        InitLabelTransform(graphicsStruct);
    }

    if (ov21_021E2A54(displayState->screenManager)) {
        if (isInitializing) {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 4, -16, 0, 0, 16, (GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), 0);
        } else {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 4, 0, -16, 16, 0, (GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), 0);
        }
    }
}

static BOOL UpdatePositionBlendMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    BOOL allComplete[3];
    int i;

    if (isInitializing == FALSE) {
        allComplete[0] = UpdatePokemonTransform(graphicsStruct, graphicsData);
        allComplete[1] = UpdateLabelTransform(graphicsStruct, graphicsData);
    } else {
        allComplete[0] = TRUE;
        allComplete[1] = TRUE;
    }

    if (ov21_021E2A54(displayState->screenManager)) {
        allComplete[2] = PokedexGraphics_TakeBlendTransitionStep(&(*graphicsData)->blendMain);
    } else {
        allComplete[2] = PokedexGraphics_BlendTransitionComplete(&(*graphicsData)->blendMain);
    }

    for (i = 0; i < 3; i++) {
        if (allComplete[i] == FALSE) {
            break;
        }
    }

    if (i == 3) {
        if (isInitializing == TRUE) {
            SetNormalMode(graphicsStruct);
        }

        return TRUE;
    }

    return FALSE;
}

static void InitPositionMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    SetXluMode(graphicsStruct);
    PokedexGraphics_SetSpeciesLabelGXOamMode(*graphicsData, GX_OAM_MODE_XLU);

    if (isInitializing == FALSE) {
        InitPokemonTransform(graphicsStruct, displayState->displayPositionX, displayState->displayPositionY, 1);
    }

    if (ov21_021E2A54(displayState->screenManager)) {
        if (isInitializing) {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 1, -16, 0, 0, 16, (GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), 0);
        } else {
            PokedexGraphics_InitBlendTransition(&(*graphicsData)->blendMain, 1, 0, -16, 16, 0, (GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD), 0);
        }
    }
}

static BOOL UpdatePositionMode(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData, const InfoMainState *displayState, BOOL isInitializing)
{
    BOOL allComplete[2];
    int i;

    if (isInitializing == FALSE) {
        allComplete[0] = UpdatePokemonTransform(graphicsStruct, graphicsData);
    } else {
        allComplete[0] = TRUE;
    }

    if (ov21_021E2A54(displayState->screenManager)) {
        allComplete[1] = PokedexGraphics_TakeBlendTransitionStep(&(*graphicsData)->blendMain);
    } else {
        allComplete[1] = PokedexGraphics_BlendTransitionComplete(&(*graphicsData)->blendMain);
    }

    for (i = 0; i < 2; i++) {
        if (allComplete[i] == FALSE) {
            break;
        }
    }

    if (i == 2) {
        if (isInitializing == TRUE) {
            SetNormalMode(graphicsStruct);
            PokedexGraphics_SetSpeciesLabelGXOamMode(*graphicsData, GX_OAM_MODE_NORMAL);
        } else {
            ConfigureLabel(graphicsData);
        }

        return TRUE;
    }

    return FALSE;
}

static void SetXluMode(InfoMainGraphics *graphicsStruct)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (graphicsStruct->footprintAndTypeSprites[i]) {
            Sprite_SetExplicitOAMMode(graphicsStruct->footprintAndTypeSprites[i], GX_OAM_MODE_XLU);
        }
    }

    Sprite_SetExplicitOAMMode(graphicsStruct->categoryBoxSprite, GX_OAM_MODE_XLU);
    sub_02012AF0(graphicsStruct->categoryTextData->fontOAM, GX_OAM_MODE_XLU);
}

static void SetNormalMode(InfoMainGraphics *graphicsStruct)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (graphicsStruct->footprintAndTypeSprites[i]) {
            Sprite_SetExplicitOAMMode(graphicsStruct->footprintAndTypeSprites[i], GX_OAM_MODE_NORMAL);
        }
    }

    Sprite_SetExplicitOAMMode(graphicsStruct->categoryBoxSprite, GX_OAM_MODE_NORMAL);
    sub_02012AF0(graphicsStruct->categoryTextData->fontOAM, GX_OAM_MODE_NORMAL);
}

static void BlendPokemonSprite(PokedexGraphicData **graphicsData)
{
    PokedexGraphics_BlendPokemonChar(*graphicsData, &(*graphicsData)->blendMain);
}

static void InitPokemonTransform(InfoMainGraphics *graphicsStruct, int posX, int posY, int numSteps)
{
    PokedexGraphics_InitTransformation(&graphicsStruct->transformPokemon, 48, posX, 72, posY, numSteps);
}

static BOOL UpdatePokemonTransform(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    BOOL transformComplete = PokedexGraphics_TakeTransformStep(&graphicsStruct->transformPokemon);
    PokemonGraphics_SetCharCenterXY(*graphicsData, graphicsStruct->transformPokemon.currentX, graphicsStruct->transformPokemon.currentY);

    return transformComplete;
}

static void InitLabelTransform(InfoMainGraphics *graphicsStruct)
{
    PokedexGraphics_InitTransformation(&graphicsStruct->transformLabel, 172, 170, 32, 82, 4);
}

static BOOL UpdateLabelTransform(InfoMainGraphics *graphicsStruct, PokedexGraphicData **graphicsData)
{
    BOOL transformComplete = PokedexGraphics_TakeTransformStep(&graphicsStruct->transformLabel);
    ov21_021D1848(*graphicsData, graphicsStruct->transformLabel.currentX, graphicsStruct->transformLabel.currentY);

    return transformComplete;
}

enum PokedexMoveSource {
    DEX_MOVE_SOURCE_LEVEL,
    DEX_MOVE_SOURCE_TM,
    DEX_MOVE_SOURCE_HM,
    DEX_MOVE_SOURCE_TUTOR,
    DEX_MOVE_SOURCE_DRACO,
    DEX_MOVE_SOURCE_ULTIMATE,
    DEX_MOVE_SOURCE_EGG,
    DEX_MOVE_SOURCE_LIGHT_BALL,
    DEX_MOVE_SOURCE_APPLIANCE,
    DEX_MOVE_SOURCE_DRAGON_PLATE,
};

typedef struct PokedexMoveEntry {
    u16 move;
    u16 param;
    u8 source;
} PokedexMoveEntry;

static void AddDexMove(PokedexMoveEntry *entries, int *count, int move, enum PokedexMoveSource source, int param)
{
    if (move <= MOVE_NONE || move >= MAX_MOVES || *count >= MAX_MOVES) {
        return;
    }

    entries[*count].move = move;
    entries[*count].source = source;
    entries[*count].param = param;
    (*count)++;
}

static int GetTutorMoveset(int species, int form)
{
    if (form == 0) {
        return species;
    }

    switch (species) {
    case SPECIES_DEOXYS:
        return MOVESET_FORM_DEOXYS_ATTACK + form - 1;
    case SPECIES_WORMADAM:
        return MOVESET_FORM_WORMADAM_SANDY + form - 1;
    case SPECIES_GIRATINA:
        return MOVESET_FORM_GIRATINA_ORIGIN;
    case SPECIES_SHAYMIN:
        return MOVESET_FORM_SHAYMIN_SKY;
    case SPECIES_ROTOM:
        return MOVESET_FORM_ROTOM_HEAT + form - 1;
    default:
        return species;
    }
}

static int GetUltimateTutorMove(int species)
{
    switch (species) {
    case SPECIES_VENUSAUR:
    case SPECIES_MEGANIUM:
    case SPECIES_SCEPTILE:
    case SPECIES_TORTERRA:
        return MOVE_FRENZY_PLANT;
    case SPECIES_CHARIZARD:
    case SPECIES_TYPHLOSION:
    case SPECIES_BLAZIKEN:
    case SPECIES_INFERNAPE:
        return MOVE_BLAST_BURN;
    case SPECIES_BLASTOISE:
    case SPECIES_FERALIGATR:
    case SPECIES_SWAMPERT:
    case SPECIES_EMPOLEON:
        return MOVE_HYDRO_CANNON;
    default:
        return MOVE_NONE;
    }
}

static int GetIncenseAlternative(int species)
{
    switch (species) {
    case SPECIES_WYNAUT: return SPECIES_WOBBUFFET;
    case SPECIES_AZURILL: return SPECIES_MARILL;
    case SPECIES_MIME_JR: return SPECIES_MR_MIME;
    case SPECIES_BONSLY: return SPECIES_SUDOWOODO;
    case SPECIES_MUNCHLAX: return SPECIES_SNORLAX;
    case SPECIES_MANTYKE: return SPECIES_MANTINE;
    case SPECIES_BUDEW: return SPECIES_ROSELIA;
    case SPECIES_HAPPINY: return SPECIES_CHANSEY;
    case SPECIES_CHINGLING: return SPECIES_CHIMECHO;
    default: return SPECIES_NONE;
    }
}

static void AddEggMoves(PokedexMoveEntry *entries, int *count, int species)
{
    int i;

    for (i = 0; i < NELEMS(sEggMoves) - 1; i++) {
        if (sEggMoves[i] == EGG_MOVES_SPECIES_OFFSET + species) {
            for (i++; i < NELEMS(sEggMoves) && sEggMoves[i] < EGG_MOVES_SPECIES_OFFSET; i++) {
                AddDexMove(entries, count, sEggMoves[i], DEX_MOVE_SOURCE_EGG, species);
            }
            break;
        }
    }

    if (species == SPECIES_PICHU) {
        AddDexMove(entries, count, MOVE_VOLT_TACKLE, DEX_MOVE_SOURCE_LIGHT_BALL, species);
    }
}

static int BuildMoveList(PokedexMoveEntry *entries, int species, int form, enum PokedexMoveCategory category, enum HeapID heapID)
{
    int count = 0;
    int i;
    int baseSpecies;
    int alternative;
    SpeciesData *speciesData;
    switch (category) {
    case DEX_MOVES_LEVEL: {
        u16 levelMoves[POKEDEX_MAX_LEVEL_UP_MOVES];
        int moveset = GetTutorMoveset(species, Pokemon_SanitizeFormId(species, form));
        int member = moveset > NATIONAL_DEX_COUNT ? moveset + MAX_SPECIES - NATIONAL_DEX_COUNT : moveset;
        NARC *narc = NARC_ctor(NARC_INDEX_POKETOOL__PERSONAL__WOTBL, heapID);
        int numMoves = NARC_GetMemberSize(narc, member) / sizeof(u16);

        if (numMoves > NELEMS(levelMoves)) {
            numMoves = NELEMS(levelMoves);
        }
        if (numMoves > 0) {
            NARC_ReadFromMember(narc, member, 0, numMoves * sizeof(u16), levelMoves);
        }
        NARC_dtor(narc);

        for (i = 0; i < numMoves && levelMoves[i] != LEARNSET_SENTINEL_ENTRY; i++) {
            AddDexMove(entries, &count, levelMoves[i] & 0x1FF, DEX_MOVE_SOURCE_LEVEL, levelMoves[i] >> 9);
        }
        break;
    }
    case DEX_MOVES_TMHM:
        speciesData = SpeciesData_FromMonForm(species, form, heapID);
        for (i = 0; i < NUM_TMHMS; i++) {
            if (speciesData->tmLearnsetMasks[i / 32] & (1u << (i % 32))) {
                AddDexMove(entries, &count, Item_MoveForTMHM(FIRST_TMHM_IDX + i), i < NUM_TMS ? DEX_MOVE_SOURCE_TM : DEX_MOVE_SOURCE_HM, i < NUM_TMS ? i + 1 : i - NUM_TMS + 1);
            }
        }
        SpeciesData_Free(speciesData);
        break;
    case DEX_MOVES_TUTOR: {
        int moveset = GetTutorMoveset(species, form);
        for (i = 0; i < NELEMS(sTeachableMoves); i++) {
            if (sSpeciesLearnsetsByTutor[moveset - 1].maskData[i / 8] & (1 << (i % 8))) {
                AddDexMove(entries, &count, sTeachableMoves[i].moveID, DEX_MOVE_SOURCE_TUTOR, i);
            }
        }
        AddDexMove(entries, &count, GetUltimateTutorMove(species), DEX_MOVE_SOURCE_ULTIMATE, 0);
        speciesData = SpeciesData_FromMonForm(species, form, heapID);
        if (speciesData->types[0] == TYPE_DRAGON || speciesData->types[1] == TYPE_DRAGON) {
            AddDexMove(entries, &count, MOVE_DRACO_METEOR, DEX_MOVE_SOURCE_DRACO, 0);
        } else if (species == SPECIES_ARCEUS) {
            AddDexMove(entries, &count, MOVE_DRACO_METEOR, DEX_MOVE_SOURCE_DRAGON_PLATE, 0);
        }
        SpeciesData_Free(speciesData);
        break;
    }
    case DEX_MOVES_EGG:
        baseSpecies = Pokemon_GetBaseSpeciesFromPersonalData(species);
        AddEggMoves(entries, &count, baseSpecies);
        alternative = GetIncenseAlternative(baseSpecies);
        if (alternative != SPECIES_NONE && species != baseSpecies) {
            AddEggMoves(entries, &count, alternative);
        }
        break;
    case DEX_MOVES_FORM:
        if (species == SPECIES_ROTOM && form >= ROTOM_FORM_BASE && form < ROTOM_FORM_COUNT) {
            static const u16 formMoves[] = { MOVE_NONE, MOVE_OVERHEAT, MOVE_HYDRO_PUMP, MOVE_BLIZZARD, MOVE_AIR_SLASH, MOVE_LEAF_STORM };

            if (form == ROTOM_FORM_BASE) {
                for (i = ROTOM_FORM_HEAT; i < ROTOM_FORM_COUNT; i++) {
                    AddDexMove(entries, &count, formMoves[i], DEX_MOVE_SOURCE_APPLIANCE, i);
                }
            } else {
                AddDexMove(entries, &count, formMoves[form], DEX_MOVE_SOURCE_APPLIANCE, form);
            }
        }
        break;
    }

    return count;
}

static int GetDisplayForm(const InfoMainState *displayState, int species)
{
    if (species == SPECIES_NONE) {
        return 0;
    }

    return PokedexSort_Form(displayState->sortData, species, displayState->expandedPage ? InfoMain_SelectedFormIndex(displayState) : 0);
}

static int GetExpandedFormLabel(int species, int form, int fallback)
{
    switch (species) {
    case SPECIES_DEOXYS:
        return pl_msg_pokedex_normalforme + form;
    case SPECIES_WORMADAM:
        return pl_msg_pokedex_plantcloak + form;
    case SPECIES_GIRATINA:
        return pl_msg_pokedex_alteredforme + form;
    case SPECIES_SHAYMIN:
        return pl_msg_pokedex_landforme + form;
    case SPECIES_ROTOM:
        return pl_msg_pokedex_rotom + form;
    default:
        return fallback;
    }
}

void InfoMain_ResetExpandedEntry(InfoMainState *displayState)
{
    displayState->moveIndex = 0;
    displayState->formIndex = 0;
    displayState->formSpecies = PokedexSort_CurrentSpecies(displayState->sortData);
    displayState->dataPage = 0;
    if (displayState->moveCategory == DEX_MOVES_FORM && !InfoMain_HasFormMoves(displayState)) {
        displayState->moveCategory = DEX_MOVES_LEVEL;
        displayState->moveView = DEX_MOVE_LIST;
    }
    displayState->revision++;
}

void InfoMain_SelectExpandedTab(InfoMainState *displayState, enum InfoMainExpandedTab tab)
{
    displayState->expandedTab = tab;
    displayState->dataPage = 0;
    if (tab == INFOMAIN_EXPANDED_EVO && !displayState->previousEvolutionsReady) {
        NARC *narc = NARC_ctor(NARC_INDEX_POKETOOL__PERSONAL__EVO, HEAP_ID_POKEDEX);
        SpeciesEvolution evolutions[MAX_EVOLUTIONS];
        int species, i;

        for (species = 1; species <= NATIONAL_DEX_COUNT; species++) {
            NARC_ReadFromMember(narc, species, 0, sizeof(evolutions), evolutions);
            for (i = 0; i < MAX_EVOLUTIONS; i++) {
                int target = evolutions[i].targetSpecies;

                if (evolutions[i].method != EVO_NONE && target > SPECIES_NONE && target <= NATIONAL_DEX_COUNT) {
                    displayState->previousEvolutions[target] = species;
                    displayState->previousEvolutionMethods[target] = evolutions[i].method;
                    displayState->previousEvolutionParams[target] = evolutions[i].param;
                }
            }
        }
        NARC_dtor(narc);
        displayState->previousEvolutionsReady = TRUE;
    }
    displayState->moveCategory = DEX_MOVES_LEVEL;
    displayState->moveView = DEX_MOVE_LIST;
    displayState->moveIndex = 0;
    displayState->revision++;
}

BOOL InfoMain_HasFormMoves(const InfoMainState *displayState)
{
    int species = PokedexSort_CurrentSpecies(displayState->sortData);
    int form;

    if (species != SPECIES_ROTOM || PokedexSort_CurrentCaughtStatus(displayState->sortData) != CS_CAUGHT) {
        return FALSE;
    }

    form = GetDisplayForm(displayState, species);
    return form >= ROTOM_FORM_BASE && form < ROTOM_FORM_COUNT;
}

void InfoMain_SelectMoveCategory(InfoMainState *displayState, enum PokedexMoveCategory category)
{
    if (category == DEX_MOVES_FORM && !InfoMain_HasFormMoves(displayState)) {
        return;
    }
    displayState->moveCategory = category;
    displayState->moveIndex = 0;
    displayState->moveView = DEX_MOVE_LIST;
    displayState->revision++;
}

void InfoMain_CycleMoveCategory(InfoMainState *displayState)
{
    enum PokedexMoveCategory category = (displayState->moveCategory + 1) % DEX_MOVES_CATEGORY_COUNT;

    if (category == DEX_MOVES_FORM && !InfoMain_HasFormMoves(displayState)) {
        category = DEX_MOVES_LEVEL;
    }
    InfoMain_SelectMoveCategory(displayState, category);
}

enum PokedexMoveView InfoMain_NextMoveView(const InfoMainState *displayState)
{
    enum PokedexMoveView view = (displayState->moveView + 1) % DEX_MOVE_VIEW_COUNT;

    if (view == DEX_MOVE_SOURCE_DETAIL && (displayState->moveCategory == DEX_MOVES_LEVEL || displayState->moveCategory == DEX_MOVES_TMHM || displayState->moveCategory == DEX_MOVES_EGG)) {
        view = DEX_MOVE_LIST;
    }

    return view;
}

void InfoMain_CycleMoveView(InfoMainState *displayState)
{
    displayState->moveView = InfoMain_NextMoveView(displayState);
    displayState->revision++;
}

void InfoMain_CycleDataPage(InfoMainState *displayState, int delta)
{
    displayState->dataPage += delta;
    displayState->revision++;
}

void InfoMain_ScrollMoves(InfoMainState *displayState, int delta)
{
    displayState->moveIndex += delta;
    displayState->revision++;
}

int InfoMain_NumSelectableForms(const InfoMainState *displayState)
{
    int species = PokedexSort_CurrentSpecies(displayState->sortData);

    if (PokedexSort_CurrentCaughtStatus(displayState->sortData) != CS_CAUGHT) {
        return 0;
    }

    switch (species) {
    case SPECIES_DEOXYS:
    case SPECIES_WORMADAM:
    case SPECIES_GIRATINA:
    case SPECIES_SHAYMIN:
    case SPECIES_ROTOM:
        return PokedexSort_NumFormsSeen(displayState->sortData, species);
    default:
        return 0;
    }
}

int InfoMain_SelectedFormIndex(const InfoMainState *displayState)
{
    int count = InfoMain_NumSelectableForms(displayState);

    if (displayState->formSpecies != PokedexSort_CurrentSpecies(displayState->sortData) || displayState->formIndex < 0 || displayState->formIndex >= count) {
        return 0;
    }

    return displayState->formIndex;
}

void InfoMain_SetSelectedFormIndex(InfoMainState *displayState, int formIndex)
{
    int count = InfoMain_NumSelectableForms(displayState);

    if (count <= 1 || formIndex < 0 || formIndex >= count) {
        return;
    }

    displayState->formSpecies = PokedexSort_CurrentSpecies(displayState->sortData);
    displayState->formIndex = formIndex;
    displayState->moveIndex = 0;
    displayState->revision++;
}

BOOL InfoMain_CycleForm(InfoMainState *displayState)
{
    int count = InfoMain_NumSelectableForms(displayState);

    if (count <= 1) {
        return FALSE;
    }

    InfoMain_SetSelectedFormIndex(displayState, (InfoMain_SelectedFormIndex(displayState) + 1) % count);
    if (displayState->moveCategory == DEX_MOVES_FORM && !InfoMain_HasFormMoves(displayState)) {
        displayState->moveCategory = DEX_MOVES_LEVEL;
        displayState->moveView = DEX_MOVE_LIST;
    }
    return TRUE;
}

static void PrintDexString(Window *window, String *string, int x, int y)
{
    Text_AddPrinterWithParamsAndColor(window, FONT_SYSTEM, string, x, y, TEXT_SPEED_NO_TRANSFER, TEXT_COLOR(2, 1, 0), NULL);
}

static void PrintDexMessage(Window *window, MessageLoader *loader, String *string, int message, int x, int y)
{
    MessageLoader_GetString(loader, message, string);
    PrintDexString(window, string, x, y);
}

static void PrintDexNumber(Window *window, String *string, int value, int digits, int x, int y)
{
    String_FormatInt(string, value, digits, PADDING_MODE_NONE, CHARSET_MODE_EN);
    PrintDexString(window, string, x, y);
}

static void PrintDexBankMessage(Window *window, String *string, int bank, int message, int x, int y, enum HeapID heapID)
{
    MessageLoader *loader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, bank, heapID);
    PrintDexMessage(window, loader, string, message, x, y);
    MessageLoader_Free(loader);
}

static void PrintMoveSource(Window *window, MessageLoader *loader, String *string, const PokedexMoveEntry *entry, int x, int y, enum HeapID heapID)
{
    static const int tutorLabels[] = { pl_msg_pokedex_moves_route212, pl_msg_pokedex_moves_survival, pl_msg_pokedex_moves_snowpoint };
    int label;
    switch (entry->source) {
    case DEX_MOVE_SOURCE_LEVEL:
    case DEX_MOVE_SOURCE_TM:
    case DEX_MOVE_SOURCE_HM:
        label = entry->source == DEX_MOVE_SOURCE_LEVEL ? pl_msg_pokedex_moves_lv : entry->source == DEX_MOVE_SOURCE_TM ? pl_msg_pokedex_moves_tm_label : pl_msg_pokedex_moves_hm_label;
        PrintDexMessage(window, loader, string, label, x, y);
        PrintDexNumber(window, string, entry->param, 3, x + 22, y);
        break;
    case DEX_MOVE_SOURCE_TUTOR:
        PrintDexMessage(window, loader, string, tutorLabels[sTeachableMoves[entry->param].location], x, y);
        break;
    case DEX_MOVE_SOURCE_DRACO:
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_route210, x, y);
        break;
    case DEX_MOVE_SOURCE_ULTIMATE:
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_route228, x, y);
        break;
    case DEX_MOVE_SOURCE_DRAGON_PLATE:
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_dragonplate, x, y);
        break;
    case DEX_MOVE_SOURCE_EGG:
        PrintDexBankMessage(window, string, TEXT_BANK_SPECIES_NAME, entry->param, x, y, heapID);
        break;
    case DEX_MOVE_SOURCE_LIGHT_BALL:
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_lightball, x, y);
        break;
    case DEX_MOVE_SOURCE_APPLIANCE:
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_appliance, x, y);
        break;
    }
}

static void RenderMoves(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID)
{
    static const int categoryLabels[] = { pl_msg_pokedex_moves_level, pl_msg_pokedex_moves_tm, pl_msg_pokedex_moves_tutor, pl_msg_pokedex_moves_egg, pl_msg_pokedex_moves_form };
    static const int classLabels[] = { pl_msg_pokedex_moves_physical, pl_msg_pokedex_moves_special, pl_msg_pokedex_moves_status };
    static const int contestLabels[] = { pl_msg_pokedex_moves_cool, pl_msg_pokedex_moves_beauty, pl_msg_pokedex_moves_cute, pl_msg_pokedex_moves_smart, pl_msg_pokedex_moves_tough };
    MessageLoader *loader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);
    String *string = String_Init(256, heapID);
    PokedexMoveEntry *entries = NULL;
    int count = 0;
    int index, start, i, y, move, power, accuracy, contestEffect;
    const PokedexMoveEntry *entry;

    static const int viewLabels[] = { pl_msg_pokedex_moves_list, pl_msg_pokedex_moves_details, pl_msg_pokedex_moves_contest, pl_msg_pokedex_moves_source };
    int formLabel = GetExpandedFormLabel(species, GetDisplayForm(displayState, species), pl_msg_pokedex_moves);

    if (formLabel != pl_msg_pokedex_moves) {
        PrintDexMessage(window, loader, string, formLabel, 8, 24);
    } else {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_controls, 8, 24);
    }
    PrintDexMessage(window, loader, string, categoryLabels[displayState->moveCategory], 28, 47);
    PrintDexMessage(window, loader, string, viewLabels[displayState->moveView], 106, 47);

    if (species == SPECIES_NONE) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_unknown, 28, 88);
        goto finish;
    }

    entries = Heap_Alloc(heapID, sizeof(PokedexMoveEntry) * MAX_MOVES);
    count = BuildMoveList(entries, species, GetDisplayForm(displayState, species), displayState->moveCategory, heapID);
    if (count == 0) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_empty, 28, 88);
        goto finish;
    }

    index = (displayState->moveIndex % count + count) % count;
    entry = &entries[index];
    move = entry->move;
    PrintDexNumber(window, string, index + 1, 3, 178, 47);
    PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_slash, 200, 47);
    PrintDexNumber(window, string, count, 3, 207, 47);

    switch (displayState->moveView) {
    case DEX_MOVE_LIST:
        start = index / 7 * 7;
        for (i = start; i < count && i < start + 7; i++) {
            y = 64 + (i - start) * 16;
            if (i == index) {
                PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_selected, 27, y);
            }
            PrintDexBankMessage(window, string, TEXT_BANK_MOVE_NAMES, entries[i].move, 38, y, heapID);
            if (entries[i].source == DEX_MOVE_SOURCE_DRACO || entries[i].source == DEX_MOVE_SOURCE_ULTIMATE || entries[i].source == DEX_MOVE_SOURCE_DRAGON_PLATE) {
                PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_special, 146, y);
            } else if (entries[i].source != DEX_MOVE_SOURCE_EGG) {
                PrintMoveSource(window, loader, string, &entries[i], 146, y, heapID);
            }
        }
        break;
    case DEX_MOVE_BATTLE: {
        MessageLoader *descriptions = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_MOVE_DESCRIPTIONS, heapID);
        String *description = MessageLoader_GetNewString(descriptions, move);

        PrintDexBankMessage(window, string, TEXT_BANK_MOVE_NAMES, move, 28, 62, heapID);
        PrintDexBankMessage(window, string, TEXT_BANK_POKEMON_TYPE_NAMES, MoveTable_LoadParam(move, MOVEATTRIBUTE_TYPE), 146, 62, heapID);
        PrintDexMessage(window, loader, string, classLabels[MoveTable_LoadParam(move, MOVEATTRIBUTE_CLASS)], 28, 77);
        if (entry->source == DEX_MOVE_SOURCE_LEVEL || entry->source == DEX_MOVE_SOURCE_TM || entry->source == DEX_MOVE_SOURCE_HM || entry->source == DEX_MOVE_SOURCE_LIGHT_BALL) {
            PrintMoveSource(window, loader, string, entry, 146, 77, heapID);
        }
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_power, 28, 92);
        power = MoveTable_LoadParam(move, MOVEATTRIBUTE_POWER);
        if (power <= 1) {
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_dash, 51, 92);
        } else {
            PrintDexNumber(window, string, power, 3, 51, 92);
        }
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_accuracy, 138, 92);
        accuracy = MoveTable_LoadParam(move, MOVEATTRIBUTE_ACCURACY);
        if (accuracy == 0) {
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_dash, 176, 92);
        } else {
            PrintDexNumber(window, string, accuracy, 3, 176, 92);
        }
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_pp, 28, 106);
        PrintDexNumber(window, string, MoveTable_LoadParam(move, MOVEATTRIBUTE_PP), 2, 65, 106);
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_priority, 138, 106);
        PrintDexNumber(window, string, (s8)MoveTable_LoadParam(move, MOVEATTRIBUTE_PRIORTY), 2, 176, 106);

        for (i = 0; i < String_NumLines(description) && i < 5; i++) {
            String_CopyLineNum(string, description, i);
            PrintDexString(window, string, 28, 121 + i * 13);
        }
        String_Free(description);
        MessageLoader_Free(descriptions);
        break;
    }
    case DEX_MOVE_CONTEST: {
        MessageLoader *effects = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_CONTEST_EFFECTS, heapID);
        String *description;

        contestEffect = MoveTable_LoadParam(move, MOVEATTRIBUTE_CONTEST_EFFECT);
        PrintDexBankMessage(window, string, TEXT_BANK_MOVE_NAMES, move, 28, 76, heapID);
        PrintDexMessage(window, loader, string, contestLabels[MoveTable_LoadParam(move, MOVEATTRIBUTE_CONTEST_TYPE)], 28, 96);
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_appeal, 110, 96);
        power = sub_02095734(contestEffect) / POINTS_PER_APPEAL_HEART;
        PrintDexNumber(window, string, power, 1, 151, 96);
        for (i = 0; i < power && i < 6; i++) {
            PrintDexMessage(window, loader, string, pl_msg_pokedex_appeal_heart, 164 + i * 10, 96);
        }
        if (contestEffect != 0) {
            description = MessageLoader_GetNewString(effects, sub_0209577C(contestEffect));
            for (i = 0; i < String_NumLines(description) && i < 4; i++) {
                String_CopyLineNum(string, description, i);
                PrintDexString(window, string, 28, 112 + i * 16);
            }
            String_Free(description);
        }
        MessageLoader_Free(effects);
        break;
    }
    case DEX_MOVE_SOURCE_DETAIL:
        PrintDexBankMessage(window, string, TEXT_BANK_MOVE_NAMES, move, 28, 76, heapID);
        PrintMoveSource(window, loader, string, entry, 28, 98, heapID);
        if (entry->source == DEX_MOVE_SOURCE_TUTOR) {
            const TeachableMove *tutor = &sTeachableMoves[entry->param];
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_red, 28, 120);
            PrintDexNumber(window, string, tutor->redCost, 2, 83, 120);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_blue, 146, 120);
            PrintDexNumber(window, string, tutor->blueCost, 2, 207, 120);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_yellow, 28, 142);
            PrintDexNumber(window, string, tutor->yellowCost, 2, 83, 142);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_green, 146, 142);
            PrintDexNumber(window, string, tutor->greenCost, 2, 207, 142);
        }
        break;
    }

finish:
    if (entries != NULL) {
        Heap_Free(entries);
    }
    String_Free(string);
    MessageLoader_Free(loader);
    Window_ScheduleCopyToVRAM(window);
}

static void PrintDataValue(Window *window, MessageLoader *loader, String *string, int label, int value, int y)
{
    PrintDexMessage(window, loader, string, label, 28, y);
    PrintDexNumber(window, string, value, 3, 136, y);
}

static void PrintDataMessage(Window *window, MessageLoader *loader, String *string, int label, int value, int y)
{
    PrintDexMessage(window, loader, string, label, 28, y);
    PrintDexMessage(window, loader, string, value, 136, y);
}

static void PrintDataBank(Window *window, MessageLoader *loader, String *string, int label, int bank, int value, int y, enum HeapID heapID)
{
    PrintDexMessage(window, loader, string, label, 28, y);
    if (value == 0) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_data_none, 136, y);
    } else {
        PrintDexBankMessage(window, string, bank, value, 136, y, heapID);
    }
}

static int GenderMessage(int ratio)
{
    switch (ratio) {
    case GENDER_RATIO_MALE_ONLY: return pl_msg_pokedex_data_gender_male;
    case GENDER_RATIO_FEMALE_ONLY: return pl_msg_pokedex_data_gender_female;
    case GENDER_RATIO_NO_GENDER: return pl_msg_pokedex_data_genderless;
    case GENDER_RATIO_FEMALE_12_5: return pl_msg_pokedex_data_gender_125;
    case GENDER_RATIO_FEMALE_25: return pl_msg_pokedex_data_gender_25;
    case GENDER_RATIO_FEMALE_50: return pl_msg_pokedex_data_gender_50;
    case GENDER_RATIO_FEMALE_75: return pl_msg_pokedex_data_gender_75;
    case GENDER_RATIO_FEMALE_87_5: return pl_msg_pokedex_data_gender_875;
    default: return pl_msg_pokedex_moves_dash;
    }
}

static void RenderSpeciesData(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID)
{
    static const int growthLabels[] = {
        pl_msg_pokedex_growth_medium_fast, pl_msg_pokedex_growth_erratic, pl_msg_pokedex_growth_fluctuating,
        pl_msg_pokedex_growth_medium_slow, pl_msg_pokedex_growth_fast, pl_msg_pokedex_growth_slow,
    };
    static const int eggLabels[] = {
        pl_msg_pokedex_egg_none, pl_msg_pokedex_egg_monster, pl_msg_pokedex_egg_water1, pl_msg_pokedex_egg_bug,
        pl_msg_pokedex_egg_flying, pl_msg_pokedex_egg_field, pl_msg_pokedex_egg_fairy, pl_msg_pokedex_egg_grass,
        pl_msg_pokedex_egg_human, pl_msg_pokedex_egg_water3, pl_msg_pokedex_egg_mineral, pl_msg_pokedex_egg_amorphous,
        pl_msg_pokedex_egg_water2, pl_msg_pokedex_egg_ditto, pl_msg_pokedex_egg_dragon, pl_msg_pokedex_egg_undiscovered,
    };
    MessageLoader *loader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);
    String *string = String_Init(STRING_BUFFER_SIZE, heapID);
    SpeciesData *data;
    enum { DATA_PAGE_COUNT = 4 };
    int page = (displayState->dataPage % DATA_PAGE_COUNT + DATA_PAGE_COUNT) % DATA_PAGE_COUNT;
    int form = GetDisplayForm(displayState, species);
    int value;

    static const int pageLabels[] = {
        pl_msg_pokedex_data_general, pl_msg_pokedex_data_other, pl_msg_pokedex_data_abilities, pl_msg_pokedex_data_training,
    };

    PrintDexMessage(window, loader, string, GetExpandedFormLabel(species, form, pl_msg_pokedex_data_controls), 8, 24);

    PrintDexMessage(window, loader, string, pageLabels[page], 28, 47);
    PrintDexNumber(window, string, page + 1, 1, 198, 47);
    PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_slash, 207, 47);
    PrintDexNumber(window, string, DATA_PAGE_COUNT, 1, 218, 47);

    if (species == SPECIES_NONE) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_unknown, 28, 88);
    } else {
        data = SpeciesData_FromMonForm(species, form, heapID);
        if (page == 0) {
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_exp, SpeciesData_GetValue(data, SPECIES_DATA_BASE_EXP_REWARD), 64);
            value = SpeciesData_GetValue(data, SPECIES_DATA_EXP_RATE);
            PrintDataMessage(window, loader, string, pl_msg_pokedex_data_growth, value < NELEMS(growthLabels) ? growthLabels[value] : pl_msg_pokedex_moves_dash, 80);
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_catch, SpeciesData_GetValue(data, SPECIES_DATA_CATCH_RATE), 96);
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_friendship, SpeciesData_GetValue(data, SPECIES_DATA_BASE_FRIENDSHIP), 112);
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_cycles, SpeciesData_GetValue(data, SPECIES_DATA_HATCH_CYCLES), 128);
            PrintDataMessage(window, loader, string, pl_msg_pokedex_data_gender, GenderMessage(SpeciesData_GetValue(data, SPECIES_DATA_GENDER_RATIO)), 144);
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_flee, SpeciesData_GetValue(data, SPECIES_DATA_SAFARI_FLEE_RATE), 160);
        } else if (page == 1) {
            int commonItem = SpeciesData_GetValue(data, SPECIES_DATA_HELD_ITEM_COMMON);
            int rareItem = SpeciesData_GetValue(data, SPECIES_DATA_HELD_ITEM_RARE);

            PrintDataBank(window, loader, string, pl_msg_pokedex_data_ability1, TEXT_BANK_ABILITY_NAMES, SpeciesData_GetValue(data, SPECIES_DATA_ABILITY_1), 64, heapID);
            PrintDataBank(window, loader, string, pl_msg_pokedex_data_ability2, TEXT_BANK_ABILITY_NAMES, SpeciesData_GetValue(data, SPECIES_DATA_ABILITY_2), 79, heapID);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_type1, 28, 94);
            PrintDexBankMessage(window, string, TEXT_BANK_POKEMON_TYPE_NAMES, SpeciesData_GetValue(data, SPECIES_DATA_TYPE_1), 136, 94, heapID);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_type2, 28, 109);
            PrintDexBankMessage(window, string, TEXT_BANK_POKEMON_TYPE_NAMES, SpeciesData_GetValue(data, SPECIES_DATA_TYPE_2), 136, 109, heapID);
            value = SpeciesData_GetValue(data, SPECIES_DATA_EGG_GROUP_1);
            PrintDataMessage(window, loader, string, pl_msg_pokedex_data_egg1, value < NELEMS(eggLabels) ? eggLabels[value] : pl_msg_pokedex_moves_dash, 124);
            value = SpeciesData_GetValue(data, SPECIES_DATA_EGG_GROUP_2);
            PrintDataMessage(window, loader, string, pl_msg_pokedex_data_egg2, value < NELEMS(eggLabels) ? eggLabels[value] : pl_msg_pokedex_moves_dash, 139);
            if (commonItem == rareItem && commonItem != ITEM_NONE) {
                PrintDataBank(window, loader, string, pl_msg_pokedex_data_held_guaranteed, TEXT_BANK_ITEM_NAMES, commonItem, 154, heapID);
            } else {
                PrintDataBank(window, loader, string, commonItem == ITEM_NONE ? pl_msg_pokedex_data_common : pl_msg_pokedex_data_common_rate, TEXT_BANK_ITEM_NAMES, commonItem, 154, heapID);
                PrintDataBank(window, loader, string, rareItem == ITEM_NONE ? pl_msg_pokedex_data_rare : pl_msg_pokedex_data_rare_rate, TEXT_BANK_ITEM_NAMES, rareItem, 169, heapID);
            }
        } else if (page == 2) {
            MessageLoader *descriptions = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_ABILITY_DESCRIPTIONS, heapID);
            int i, j;

            for (i = 0; i < 2; i++) {
                int y = 64 + i * 60;
                int ability = SpeciesData_GetValue(data, i == 0 ? SPECIES_DATA_ABILITY_1 : SPECIES_DATA_ABILITY_2);

                PrintDataBank(window, loader, string, i == 0 ? pl_msg_pokedex_data_ability1 : pl_msg_pokedex_data_ability2, TEXT_BANK_ABILITY_NAMES, ability, y, heapID);
                if (ability != 0) {
                    String *description = MessageLoader_GetNewString(descriptions, ability);

                    for (j = 0; j < String_NumLines(description) && j < 3; j++) {
                        String_CopyLineNum(string, description, j);
                        PrintDexString(window, string, 28, y + 15 + j * 13);
                    }
                    String_Free(description);
                }
            }
            MessageLoader_Free(descriptions);
        } else {
            int cycles = SpeciesData_GetValue(data, SPECIES_DATA_HATCH_CYCLES);

            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_exp100, 28, 64);
            PrintDexNumber(window, string, Pokemon_GetSpeciesBaseExpAt(species, MAX_POKEMON_LEVEL), 7, 136, 64);
            PrintDataValue(window, loader, string, pl_msg_pokedex_data_cycles, cycles, 86);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_steps, 28, 108);
            PrintDexNumber(window, string, (cycles + 1) * 255, 5, 136, 108);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_step_note1, 28, 135);
            PrintDexMessage(window, loader, string, pl_msg_pokedex_data_step_note2, 28, 150);
        }
        SpeciesData_Free(data);
    }

    String_Free(string);
    MessageLoader_Free(loader);
    Window_ScheduleCopyToVRAM(window);
}

static void RenderEvolutionRequirement(Window *window, MessageLoader *loader, String *string, const SpeciesEvolution *evo, int y, enum HeapID heapID)
{
    int label = pl_msg_pokedex_evo_unknown;
    int bank = -1;
    int value = -1;
    int extra = -1;

    switch (evo->method) {
    case EVO_LEVEL_HAPPINESS:
    case EVO_LEVEL_HAPPINESS_DAY:
    case EVO_LEVEL_HAPPINESS_NIGHT:
        label = evo->method == EVO_LEVEL_HAPPINESS ? pl_msg_pokedex_evo_friend : evo->method == EVO_LEVEL_HAPPINESS_DAY ? pl_msg_pokedex_evo_friend_day : pl_msg_pokedex_evo_friend_night;
        value = EVOLVE_FRIENDSHIP_THRESHOLD;
        break;
    case EVO_LEVEL:
    case EVO_LEVEL_NINJASK:
        label = pl_msg_pokedex_evo_level;
        value = evo->param;
        break;
    case EVO_TRADE:
        label = pl_msg_pokedex_evo_trade;
        break;
    case EVO_TRADE_WITH_HELD_ITEM:
        label = pl_msg_pokedex_evo_trade_item;
        bank = TEXT_BANK_ITEM_NAMES;
        break;
    case EVO_USE_ITEM:
    case EVO_USE_ITEM_MALE:
    case EVO_USE_ITEM_FEMALE:
        label = evo->method == EVO_USE_ITEM ? pl_msg_pokedex_evo_item : evo->method == EVO_USE_ITEM_MALE ? pl_msg_pokedex_evo_item_male : pl_msg_pokedex_evo_item_female;
        bank = TEXT_BANK_ITEM_NAMES;
        break;
    case EVO_LEVEL_ATK_GT_DEF:
    case EVO_LEVEL_ATK_EQ_DEF:
    case EVO_LEVEL_ATK_LT_DEF:
    case EVO_LEVEL_PID_LOW:
    case EVO_LEVEL_PID_HIGH:
        label = pl_msg_pokedex_evo_level;
        value = evo->param;
        switch (evo->method) {
        case EVO_LEVEL_ATK_GT_DEF: extra = pl_msg_pokedex_evo_atk_gt; break;
        case EVO_LEVEL_ATK_EQ_DEF: extra = pl_msg_pokedex_evo_atk_eq; break;
        case EVO_LEVEL_ATK_LT_DEF: extra = pl_msg_pokedex_evo_atk_lt; break;
        case EVO_LEVEL_PID_LOW: extra = pl_msg_pokedex_evo_pid_low; break;
        case EVO_LEVEL_PID_HIGH: extra = pl_msg_pokedex_evo_pid_high; break;
        }
        break;
    case EVO_LEVEL_SHEDINJA:
        label = pl_msg_pokedex_evo_level;
        value = evo->param;
        extra = pl_msg_pokedex_evo_shedinja;
        break;
    case EVO_LEVEL_BEAUTY:
        label = pl_msg_pokedex_evo_beauty;
        value = evo->param;
        break;
    case EVO_LEVEL_WITH_HELD_ITEM_DAY:
    case EVO_LEVEL_WITH_HELD_ITEM_NIGHT:
        label = evo->method == EVO_LEVEL_WITH_HELD_ITEM_DAY ? pl_msg_pokedex_evo_held_day : pl_msg_pokedex_evo_held_night;
        bank = TEXT_BANK_ITEM_NAMES;
        break;
    case EVO_LEVEL_KNOW_MOVE:
        label = pl_msg_pokedex_evo_move;
        bank = TEXT_BANK_MOVE_NAMES;
        break;
    case EVO_LEVEL_SPECIES_IN_PARTY:
        label = pl_msg_pokedex_evo_party;
        bank = TEXT_BANK_SPECIES_NAME;
        break;
    case EVO_LEVEL_MALE:
    case EVO_LEVEL_FEMALE:
        label = evo->method == EVO_LEVEL_MALE ? pl_msg_pokedex_evo_male : pl_msg_pokedex_evo_female;
        value = evo->param;
        break;
    case EVO_LEVEL_MAGNETIC_FIELD:
        label = pl_msg_pokedex_evo_magnet;
        break;
    case EVO_LEVEL_MOSS_ROCK:
        label = pl_msg_pokedex_evo_moss;
        break;
    case EVO_LEVEL_ICE_ROCK:
        label = pl_msg_pokedex_evo_ice;
        break;
    }

    PrintDexMessage(window, loader, string, label, 28, y);
    if (value >= 0) {
        PrintDexNumber(window, string, value, 3, 204, y);
    }
    if (bank >= 0) {
        PrintDexBankMessage(window, string, bank, evo->param, 28, y + 14, heapID);
    } else if (extra >= 0) {
        PrintDexMessage(window, loader, string, extra, 28, y + 14);
    }
}

static void RenderEvolutions(Window *window, const InfoMainState *displayState, int species, enum HeapID heapID)
{
    enum { EVOLUTIONS_PER_PAGE = 2 };
    SpeciesEvolution evolutions[MAX_EVOLUTIONS + 1];
    SpeciesEvolution table[MAX_EVOLUTIONS];
    MessageLoader *loader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_POKEDEX, heapID);
    String *string = String_Init(STRING_BUFFER_SIZE, heapID);
    int count = 0, pages, page, i, y;
    int parent = SPECIES_NONE;

    PrintDexMessage(window, loader, string, pl_msg_pokedex_evo_controls, 8, 24);
    PrintDexMessage(window, loader, string, pl_msg_pokedex_evo_family, 28, 47);
    if (species == SPECIES_NONE) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_unknown, 28, 88);
        goto finish;
    }

    if (species <= NATIONAL_DEX_COUNT && displayState->previousEvolutionsReady) {
        parent = displayState->previousEvolutions[species];
    }
    if (parent != SPECIES_NONE) {
        evolutions[0].method = displayState->previousEvolutionMethods[species];
        evolutions[0].param = displayState->previousEvolutionParams[species];
        evolutions[0].targetSpecies = species;
        count = 1;
    }

    NARC_ReadFromMemberByIndexPair(table, NARC_INDEX_POKETOOL__PERSONAL__EVO, species, 0, sizeof(table));
    for (i = 0; i < MAX_EVOLUTIONS; i++) {
        if (table[i].method != EVO_NONE && table[i].targetSpecies != SPECIES_NONE) {
            evolutions[count].method = table[i].method;
            evolutions[count].param = table[i].param;
            evolutions[count].targetSpecies = table[i].targetSpecies;
            count++;
        }
    }
    if (count == 0) {
        PrintDexMessage(window, loader, string, pl_msg_pokedex_evo_none, 28, 88);
        goto finish;
    }
    pages = (count + EVOLUTIONS_PER_PAGE - 1) / EVOLUTIONS_PER_PAGE;
    page = (displayState->dataPage % pages + pages) % pages;
    PrintDexNumber(window, string, page + 1, 1, 198, 47);
    PrintDexMessage(window, loader, string, pl_msg_pokedex_moves_slash, 207, 47);
    PrintDexNumber(window, string, pages, 1, 218, 47);

    for (i = page * EVOLUTIONS_PER_PAGE; i < count && i < (page + 1) * EVOLUTIONS_PER_PAGE; i++) {
        BOOL previous = i == 0 && parent != SPECIES_NONE;

        y = 66 + (i % EVOLUTIONS_PER_PAGE) * 58;
        PrintDexMessage(window, loader, string, previous ? pl_msg_pokedex_evo_from : pl_msg_pokedex_evo_to, 28, y);
        PrintDexBankMessage(window, string, TEXT_BANK_SPECIES_NAME, previous ? parent : evolutions[i].targetSpecies, 72, y, heapID);
        RenderEvolutionRequirement(window, loader, string, &evolutions[i], y + 16, heapID);
    }

finish:
    String_Free(string);
    MessageLoader_Free(loader);
    Window_ScheduleCopyToVRAM(window);
}
