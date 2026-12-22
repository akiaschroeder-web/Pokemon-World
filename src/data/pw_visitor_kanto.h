// Pokémon World: Kanto's story in order for a visitor (src/pw_visitor.c). FireRed's Kanto only: after the
// time skip the later Kanto has its own. The S.S. Anne has sailed (WorldTravel_SkipsSSAnne).
enum
{
    KANTO_LAB, // 0: Oak's lab
    KANTO_BLUE, // 1: Blue on Route 22
    KANTO_CERULEAN, // 2: Blue in Cerulean
    KANTO_BRIDGE, // 3: Nugget Bridge
    KANTO_BILL, // 4: Bill
    KANTO_GRUNT, // 5: the grunt behind the robbed house
    KANTO_HIDEOUT, // 6: the Rocket Hideout
    KANTO_TOWER, // 7: Blue in Pokémon Tower
    KANTO_FUJI, // 8: Mr. Fuji
    KANTO_SILPH, // 9: Blue in Silph Co.
    KANTO_BOSS, // 10: Giovanni in Silph Co.
    KANTO_GYM, // 11: Viridian Gym
    KANTO_LEAGUE, // 12: Blue before the League
    KANTO_CHAPTERS,
};

// done: the flag is set, or the var is at least min
static const struct { u16 done; u8 min; } sKantoChapters[KANTO_CHAPTERS] =
{
    [KANTO_LAB] = {FLAG_PW_VISITOR_STARTER_KANTO, 0},
    [KANTO_BLUE] = {VAR_MAP_SCENE_ROUTE22, 2},
    [KANTO_CERULEAN] = {VAR_MAP_SCENE_CERULEAN_CITY_RIVAL, 1},
    [KANTO_BRIDGE] = {VAR_MAP_SCENE_ROUTE24, 1},
    [KANTO_BILL] = {FLAG_GOT_SS_TICKET, 0},
    [KANTO_GRUNT] = {VAR_MAP_SCENE_CERULEAN_CITY_ROCKET, 1},
    [KANTO_HIDEOUT] = {FLAG_HIDE_CELADON_ROCKETS, 0},
    [KANTO_TOWER] = {VAR_MAP_SCENE_POKEMON_TOWER_2F, 1},
    [KANTO_FUJI] = {FLAG_RESCUED_MR_FUJI, 0},
    [KANTO_SILPH] = {VAR_MAP_SCENE_SILPH_CO_7F, 1},
    [KANTO_BOSS] = {VAR_MAP_SCENE_SILPH_CO_11F, 1},
    [KANTO_GYM] = {FLAG_KANTO_BADGE08_GET, 0},
    [KANTO_LEAGUE] = {VAR_MAP_SCENE_ROUTE22, 4},
};

extern const u8 Route22_EventScript_EarlyRivalTriggerTop[];
extern const u8 Route22_EventScript_EarlyRivalTriggerMid[];
extern const u8 Route22_EventScript_EarlyRivalTriggerBottom[];
extern const u8 Route22_EventScript_LateRivalTriggerTop[];
extern const u8 Route22_EventScript_LateRivalTriggerMid[];
extern const u8 Route22_EventScript_LateRivalTriggerBottom[];
extern const u8 CeruleanCity_EventScript_RivalTriggerLeft[];
extern const u8 CeruleanCity_EventScript_RivalTriggerMid[];
extern const u8 CeruleanCity_EventScript_RivalTriggerRight[];
extern const u8 CeruleanCity_EventScript_GruntTriggerTop[];
extern const u8 CeruleanCity_EventScript_GruntTriggerBottom[];
extern const u8 Route24_EventScript_RocketTriggerLeft[];
extern const u8 Route24_EventScript_RocketTriggerRight[];
extern const u8 PokemonTower_2F_EventScript_RivalTriggerRight[];
extern const u8 PokemonTower_2F_EventScript_RivalTriggerDown[];
extern const u8 SilphCo_7F_EventScript_RivalTriggerTop[];
extern const u8 SilphCo_7F_EventScript_RivalTriggerBottom[];
extern const u8 SilphCo_11F_EventScript_GiovanniTriggerLeft[];
extern const u8 SilphCo_11F_EventScript_GiovanniTriggerRight[];
extern const u8 SaffronCity_EventScript_RocketGrunt3[];
extern const u8 PW_EventScript_KantoCall2[];
extern const u8 PW_EventScript_KantoCall3[];
extern const u8 PW_EventScript_KantoCall4[];
extern const u8 PW_EventScript_KantoCall5[];
extern const u8 PW_EventScript_KantoCall6[];
extern const u8 PW_EventScript_KantoCall7[];
extern const u8 PW_EventScript_KantoCall8[];
extern const u8 PW_EventScript_KantoCall9[];
extern const u8 PW_EventScript_KantoCall10[];
extern const u8 PW_EventScript_KantoCall11[];
extern const u8 PW_EventScript_KantoCall12[];

static const struct { const u8 *script; u8 chapter; } sKantoScripts[] =
{
    {Route22_EventScript_EarlyRivalTriggerTop, KANTO_BLUE},
    {Route22_EventScript_EarlyRivalTriggerMid, KANTO_BLUE},
    {Route22_EventScript_EarlyRivalTriggerBottom, KANTO_BLUE},
    {Route22_EventScript_LateRivalTriggerTop, KANTO_LEAGUE},
    {Route22_EventScript_LateRivalTriggerMid, KANTO_LEAGUE},
    {Route22_EventScript_LateRivalTriggerBottom, KANTO_LEAGUE},
    {CeruleanCity_EventScript_RivalTriggerLeft, KANTO_CERULEAN},
    {CeruleanCity_EventScript_RivalTriggerMid, KANTO_CERULEAN},
    {CeruleanCity_EventScript_RivalTriggerRight, KANTO_CERULEAN},
    {CeruleanCity_EventScript_GruntTriggerTop, KANTO_GRUNT},
    {CeruleanCity_EventScript_GruntTriggerBottom, KANTO_GRUNT},
    {Route24_EventScript_RocketTriggerLeft, KANTO_BRIDGE},
    {Route24_EventScript_RocketTriggerRight, KANTO_BRIDGE},
    {PokemonTower_2F_EventScript_RivalTriggerRight, KANTO_TOWER},
    {PokemonTower_2F_EventScript_RivalTriggerDown, KANTO_TOWER},
    {SilphCo_7F_EventScript_RivalTriggerTop, KANTO_SILPH},
    {SilphCo_7F_EventScript_RivalTriggerBottom, KANTO_SILPH},
    {SilphCo_11F_EventScript_GiovanniTriggerLeft, KANTO_BOSS},
    {SilphCo_11F_EventScript_GiovanniTriggerRight, KANTO_BOSS},
};

static const struct { u16 flag; u8 chapter; } sKantoFlags[] =
{
    {FLAG_HIDE_NUGGET_BRIDGE_ROCKET, KANTO_BRIDGE},
    {FLAG_HIDE_CERULEAN_ROCKET, KANTO_GRUNT},
    {FLAG_HIDE_TOWER_RIVAL, KANTO_TOWER},
    {FLAG_HIDE_SILPH_RIVAL, KANTO_SILPH},
};
