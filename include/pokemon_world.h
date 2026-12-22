#ifndef GUARD_POKEMON_WORLD_H
#define GUARD_POKEMON_WORLD_H

// Pokémon World: the starting region and the player/rival character designs
// chosen before a new game begins.

#include "constants/regions.h"
#include "constants/trainers.h"

enum PwDesign
{
    PW_DESIGN_NONE,     // nothing chosen (old saves): fall back to the player's gender
    PW_DESIGN_BRENDAN,
    PW_DESIGN_MAY,
    PW_DESIGN_LUCAS,
    PW_DESIGN_DAWN,
    PW_DESIGN_BARRY,    // rival only, until Barry has a full set of player sprites
    PW_DESIGN_ETHAN,    // Heart & Soul's player characters (after Barry: saves keep their numbers)
    PW_DESIGN_KRIS,
    PW_DESIGN_HILBERT,  // the owner's Gen 3 style sprites (tools/pokemon_world/new_designs.py)
    PW_DESIGN_HILDA,
    PW_DESIGN_LYRA,
    PW_DESIGN_NATE,
    PW_DESIGN_ROSA,
    PW_DESIGN_RED,      // FireRed / LeafGreen's players (their own sheets, the rest in tools/pokemon_world/frlg_designs.py)
    PW_DESIGN_LEAF,
    PW_DESIGN_VICTOR,   // Galar's players (Sword and Shield Ultimate Plus: the owner's overworld sheets)
    PW_DESIGN_GLORIA,
    PW_DESIGN_CALEM,    // the owner's later heroes (Kalos, Lumiose, Alola, Orre, Paldea): sheets on Red's and Leaf's
    PW_DESIGN_SERENA,
    PW_DESIGN_PAXTON,
    PW_DESIGN_HARMONY,
    PW_DESIGN_ELIO,
    PW_DESIGN_SELENE,
    PW_DESIGN_WES,
    PW_DESIGN_MICHAEL,
    PW_DESIGN_FLORIAN,
    PW_DESIGN_JULIANA,
    PW_DESIGN_COUNT
};

struct PwDesignInfo
{
    const u8 *name;
    u8 gender;
    bool8 playable;
    enum TrainerPicID trainerPic; // front pic, and back pic in battle when playable
};

extern const struct PwDesignInfo gPwDesigns[PW_DESIGN_COUNT];

// New game setup: remembered until NewGameInitData() clears the save, then stored.
void PW_SetPendingChoices(enum Region region, enum PwDesign player, enum PwDesign rival);
void PW_ApplyPendingChoices(void);
void PW_SetPendingBirthday(u8 month, u8 day);   // month 1-12, day 1-31 (asked after the character)
extern bool8 gPwSubwayBattle;   // a Battle Subway battle (bw_cmds_b.inc): no EXP, prize money or bag
bool32 PW_GetBirthday(u8 *month, u8 *day);       // FALSE: none given (a game started before it was asked)

enum Region PW_GetStartRegion(void);
bool32 PW_IsRegionClear(enum Region region);   // that region's Hall of Fame
bool32 PW_PcOwnerMet(void);                     // this region's storage keeper (Bill, Lanette...) has been met
const u8 *PW_PcOwnerName(void);                 // "BILL'S", "LANETTE'S"... or "SOMEONE'S" (src/pw_met.c)
bool32 PW_HasAnyDevice(void);                   // the START menu's DEVICES (src/pw_devices.c)
bool32 PW_HasMet(u32 character);                // CHAR_x (constants/pw_met.h): met anywhere (src/pw_met.c)
void PW_SetMet(u32 character);
bool8 PW_CheckMet(void);
const u8 *PW_BwTextOverride(u16 file, u16 msg);
const u8 *PW_BwTextVisitorTown(u16 file, const u8 *text);   // the TV: no "Nuvema Town's" for a visitor
const u8 *PW_B2TextOverride(u16 file, u16 msg);   // later Unova's (Black 2's) rewrites
const u8 *PW_FieldTextOverride(const u8 *text);  // Galar: a visitor's version of a script line (or the line)  // Unova: a visitor's line for Black's text, or NULL                        // specialvar (checkmet): VAR_0x8004 = CHAR_x
u16 PW_GetGameClearFlag(void);   // the game-clear flag of the region the player is in (each region has its own)
bool8 PW_IsAnyGameClear(void);   // specialvar too: any region's Hall of Fame (the PC's Hall of Fame option)

// Visitors (src/pw_visitor.c): arrived in a region's story somewhere other than its first town
u16 PW_GetVisitorFlag(enum Region region);   // FLAG_PW_VISITOR_*, 0 for regions without a story
bool32 PW_IsVisitor(enum Region region);
bool8 PW_IsVisitorHere(void);                // specialvar: a visitor to the region the player is in
struct ObjectEventTemplate;
bool32 PW_VisitorHidesObject(const struct ObjectEventTemplate *template);   // a visitor's Unova scenes not reached yet
bool32 PW_VisitorScriptDormant(const u8 *script);
u32 PW_VisitorUnovaChapter(void);
bool8 PW_TryVisitorWelcome(void);           // a visitor's first steps: the professor comes to meet them
struct Pokemon;
struct Trainer;
void PW_DeltaUpdateObjects(void);
// src/pw_alola.c: the Alola story on the Sevii Islands
bool8 PW_AlolaVisFlag(u16 id);
bool8 PW_KalosVisFlag(u16 id);       // src/pw_kalos.c
bool8 PW_ShadowVisFlag(u16 id);      // src/pw_shadow.c
bool8 PW_ShadowGenVisFlag(u16 id);   // src/pw_shadow.c
struct DynamicListMenuEventArgs;
void PW_ShadowBoard_OnInit(struct DynamicListMenuEventArgs *eventArgs);
void PW_ShadowBoard_OnSelectionChanged(struct DynamicListMenuEventArgs *eventArgs);
void PW_ShadowBoard_OnDestroy(struct DynamicListMenuEventArgs *eventArgs);
bool32 PW_ShadowBattleFirstTurn(void);
bool32 PW_ShadowBattleEndTurn(void);
bool32 PW_ShadowBattleAfterSnag(void);
bool32 PW_ShadowBattleTalkNext(void);
bool32 PW_StarBattleActive(void);          // Pokéstar Studios' shoots (src/bw_cmds_i.inc)
bool32 PW_StarBattlePreTurn(void);
bool32 PW_StarBattleCheckEnd(void);
bool32 PW_StarBattleOver(void);
void PW_StarBattleFaint(u32 battler);
void PW_StarBattleForceMove(u32 battler);
void PW_StarBattleTalkStep(const u8 *next);
bool32 PW_ShadowBattleSwitchIn(u32 battler);   // a line when Vesper sends out Naganadel, then her Boss bird
bool8 PW_ShadowHoldsMapScenes(void);           // Mission 10 is under way in Oak's Lab: its own scenes wait
const u8 *PW_ShadowFrameScript(void);          // a Shadow story scene waiting on this map (TryRunOnFrameMapScript)
void PW_ShadowWildMon(void);                   // CreateWildMon: Mission 3's wild Shadow Pokémon
bool32 PW_ShadowKeepFireRedMap(u32 group, u32 num);   // the time skip leaves Mission 5's hideout alone
u16 PW_KalosGfxId(u16 graphicsId);
struct ObjectEventTemplate;
bool32 PW_KalosHyperActive(void);
bool32 PW_KalosHyperAt(u8 mapGroup, u8 mapNum);
bool32 PW_KalosHyperHides(const struct ObjectEventTemplate *template);
bool32 PW_KalosHyperSkipsTrigger(u16 var);
const u8 *PW_KalosFrameScript(bool8 *skip);
bool32 PW_KalosIsOwnMap(void);
void PW_KalosOnEnterMap(void);
void PW_KalosTintMapPalettes(void);
u16 PW_KalosHyperWild(u16 species, u8 *level);
bool32 PW_KalosBump(s16 x, s16 y);
bool32 PW_KalosOnStep(void);
void PW_KalosRedirectWarp(s8 *mapGroup, s8 *mapNum, s8 *warpId, s8 *x, s8 *y);   // OBJ_EVENT_GFX_PW_KALOS_FRIEND / _HERO / _CHAMP -> the right person
u16 PW_AlolaBattleMusic(void);
// src/pw_kalos.c: the Kalos update in Johto
u16 PW_KalosBattleMusic(void);
u16 PW_StoryBattleMusic(void);
void PW_StoryBattleMusicUpdate(void);
bool32 PW_AlolaOnStep(void);
bool32 PW_AlolaCosmoemBecomes(u16 species);
void PW_AlolaTintMapPalettes(void);
void PW_AlolaWaveVBlank(void);
bool32 PW_AlolaIsDarkLocation(u8 mapGroup, u8 mapNum);   // src/pw_delta.c: Hoenn's Delta Episode
u16 PW_GetVisitorGymTeam(u16 trainerId);   // src/pw_ace_gimmicks.c: a Gym Leader's rematch team for a player from another region
enum Region PW_GetScaledVillainRegion(u16 trainerId, const struct Trainer *trainer);
void PW_ApplyTrainerGimmicks(u16 trainerId, struct Pokemon *party, u32 count, const struct Trainer *trainer);
void PW_ApplyFrontierBrainGimmicks(struct Pokemon *party, u32 count, u32 facility, u32 symbol);
void PW_SwapBlueStarter(u16 trainerId, const struct Trainer *trainer, struct Pokemon *party, u32 count);   // src/pw_partner_starters.c
u32 PW_BluePartnerTrainer(void);
void PW_ScaleRivalParty(u16 trainerId, struct Pokemon *party, u32 count, const struct Trainer *trainer, const u32 *monIndices);   // src/pw_rival_scaling.c
void PW_UpdateVisitor(void);                 // on every map load: sets the flag on the first visit
void PW_StoreStarterChoice(u16 choice);      // the starter bag's choice, into the region's own starter var
bool8 PW_VisitorStarterSceneReady(void);     // specialvar: the professor's visitor scene is due here
void PW_AfterVisitorStarter(void);           // special: after the visitor scene's ChooseStarter
bool8 PW_TryVisitorCall(void);               // on a step: Elm calls a visitor as Johto's next chapter opens
u16 PW_VisitorJohtoChapter(void);
u16 PW_VisitorHoennChapter(void);
u16 PW_VisitorSinnohChapter(void);
bool8 PW_VisitorBufferTitle(void);           // {STR_VAR_2} home region, {STR_VAR_3} CHAMPION or TRAINER
u16 PW_VisitorJohtoKind(void);               // 1 Indigo Champion, 2 has been to Kanto, 3 never
enum PwDesign PW_GetPlayerDesign(void);
enum PwDesign PW_GetRivalDesign(void);

// Character swaps, applied where the game looks up sprites and trainer pictures.
struct ObjectEventGraphicsInfo;
const struct ObjectEventGraphicsInfo *PW_SubstituteGraphicsInfo(u16 graphicsId, const struct ObjectEventGraphicsInfo *info);
enum TrainerPicID PW_GetPlayerTrainerPic(enum TrainerPicID fallback);

// Outfits: other looks for a character (VAR_PW_PLAYER_OUTFIT, 0 = the usual one), worn with the Outfit Case.
void PW_CountOutfits(void);         // special: VAR_RESULT = how many the player's character has, usual one included
void PW_PushOutfitChoices(void);    // special: the choices for dynmultistack; VAR_0x8004 = the one worn
void PW_SetOutfit(void);            // special: wears outfit VAR_RESULT and redraws the player

// The rival chosen at the start (for a world-travelling rival later). Each region's story keeps
// its own rival: Kanto's, Johto's Silver, Hoenn's May/Brendan, Sinnoh's Barry, Unova's Cheren/Bianca.
const struct ObjectEventGraphicsInfo *PW_GetWorldRivalGraphicsInfo(void);
enum TrainerPicID PW_GetWorldRivalTrainerPic(enum TrainerPicID fallback);
const u8 *PW_GetWorldRivalName(void); // NULL if none was chosen

// The Pokédex's pages (src/pw_pokedex.c): DEX_MODE_x (constants/pokedex.h)
bool32 PW_IsRegionalDexMode(u32 mode);
u32 PW_GetDexModeForRegion(enum Region region);
bool32 PW_IsDexModeUnlocked(u32 mode);
u32 PW_ValidDexMode(u32 mode);
u32 PW_DexCount(u32 mode);
u32 PW_DexToNational(u32 mode, u32 index);
u32 PW_NationalToDexNumber(u32 mode, u32 nationalNum);   // 0xFFFF: not on that page
u32 PW_DexPageCount(u32 mode, u32 caseId);               // FLAG_GET_SEEN / FLAG_GET_CAUGHT

// Badges: each region keeps its own 8.
#define PW_BADGES_PER_REGION 8
bool32 PW_HasBadge(enum Region region, u32 badgeIndex);
u32 PW_CountBadges(enum Region region);
void PW_RaiseMonToLevel(struct Pokemon *mon, u32 level);
u32 PW_BadgesInRegion(enum Region region);
void PW_MegaAideOnHeal(bool8 fromBw);       // src/pw_mega_gifts.c
bool8 PW_MegaAideOnFieldInput(void);
u32 PW_GetObedienceBadgeCount(void);
bool32 PW_HasFieldMoveBadge(u32 fieldMove);

bool32 PW_ShadowForcesMega(u32 trainerId);   // src/pw_shadow.c: Vesper's forced Mega (the Shadow story, Hoenn)
u32 PW_ShadowForcedDynamax(u32 battler);       // src/pw_shadow.c: Cipher's Wishing Stars (the Shadow story, Galar): its turns, or 0
bool32 PW_ShadowKeepsStone(void);              // src/pw_shadow.c
struct WarpData;
bool32 PW_ShadowSpikemuthWarp(struct WarpData *warp);   // src/pw_shadow.c

#endif // GUARD_POKEMON_WORLD_H
