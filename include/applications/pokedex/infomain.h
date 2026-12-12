#ifndef POKEPLATINUM_POKEDEX_INFOMAIN_H
#define POKEPLATINUM_POKEDEX_INFOMAIN_H

/**
 * Animation modes for Pokedex info screen transitions.
 * Used by both the default language and multi-language info screens.
 */
enum AnimationMode {
    ANIM_POSITION_BLEND = 0, // Animate position and blend transparency
    ANIM_BLEND, // Animate blend transparency only
    ANIM_POSITION, // Animate position only
};

#include "constants/species.h"

#include "applications/pokedex/pokedex_app.h"
#include "applications/pokedex/pokedex_sort_data.h"
#include "applications/pokedex/pokedex_text_manager.h"
#include "applications/pokedex/struct_ov21_021E68F4.h"

#include "bg_window.h"
#include "heap.h"

/**
 * State information for the Pokedex info main screen.
 */
enum InfoMainExpandedTab {
    INFOMAIN_EXPANDED_STATS,
    INFOMAIN_EXPANDED_MOVES,
    INFOMAIN_EXPANDED_EVO,
    INFOMAIN_EXPANDED_DATA,
};

enum PokedexMoveCategory {
    DEX_MOVES_LEVEL = 0,
    DEX_MOVES_TMHM,
    DEX_MOVES_TUTOR,
    DEX_MOVES_EGG,
    DEX_MOVES_FORM,
    DEX_MOVES_CATEGORY_COUNT,
};

enum PokedexMoveView {
    DEX_MOVE_LIST = 0,
    DEX_MOVE_BATTLE,
    DEX_MOVE_CONTEST,
    DEX_MOVE_SOURCE_DETAIL,
    DEX_MOVE_VIEW_COUNT,
};

typedef struct InfoMainState {
    int *displayWorkData; // Work data pointer set from ov21_021D138C
    PokedexSortData *sortData; // Pokemon sort/listing data
    int displayPositionX; // X coordinate for display position animation
    int displayPositionY; // Y coordinate for display position animation
    const PokedexScreenManager *screenManager; // Screen manager reference
    enum AnimationMode animationMode;
    int entryOffset; // Dex entry offset (0 = current entry)
    BOOL playCry; // Flag to play Pokemon cry
    BOOL expandedPage;
    enum InfoMainExpandedTab expandedTab;
    enum PokedexMoveCategory moveCategory;
    int moveIndex;
    enum PokedexMoveView moveView;
    int formIndex;
    int formSpecies;
    int dataPage;
    u32 revision;
    BOOL shinyPreview;
    BOOL previousEvolutionsReady;
    u16 previousEvolutions[NATIONAL_DEX_COUNT + 1];
    u16 previousEvolutionMethods[NATIONAL_DEX_COUNT + 1];
    u16 previousEvolutionParams[NATIONAL_DEX_COUNT + 1];
} InfoMainState;

void InfoMain_InitScreen(PokedexScreenManager *screenManager, PokedexApp *pokedexApp, enum HeapID heapID);
void InfoMain_FreeScreen(PokedexScreenManager *screenManager);
void InfoMain_SelectExpandedTab(InfoMainState *displayState, enum InfoMainExpandedTab tab);
void InfoMain_ResetExpandedEntry(InfoMainState *displayState);
BOOL InfoMain_HasFormMoves(const InfoMainState *displayState);
void InfoMain_SelectMoveCategory(InfoMainState *displayState, enum PokedexMoveCategory category);
void InfoMain_CycleMoveCategory(InfoMainState *displayState);
enum PokedexMoveView InfoMain_NextMoveView(const InfoMainState *displayState);
void InfoMain_CycleMoveView(InfoMainState *displayState);
void InfoMain_CycleDataPage(InfoMainState *displayState, int delta);
void InfoMain_ScrollMoves(InfoMainState *displayState, int delta);
int InfoMain_NumSelectableForms(const InfoMainState *displayState);
int InfoMain_SelectedFormIndex(const InfoMainState *displayState);
void InfoMain_SetSelectedFormIndex(InfoMainState *displayState, int formIndex);
BOOL InfoMain_CycleForm(InfoMainState *displayState);
BOOL InfoMain_SetDisplayPosition(InfoMainState *displayState, int unused);
BOOL InfoMain_SetEntryOffset(InfoMainState *displayState, int entryOffset);
void InfoMain_RenderHeightWeightEntry(Window *window, int species, enum HeapID heapID, int entryOffset, u32 textColor);
int PokedexGraphics_GetAnimIDfromType(int monType);
Window *InfoMain_CreateCategoryWindow(PokedexTextManager *textMan, enum Species species, enum HeapID heapID);

#endif // POKEPLATINUM_POKEDEX_INFOMAIN_H
