// Pokémon World: Sinnoh's story in order for a visitor (src/pw_visitor.c), as Hoenn's (pw_visitor_hoenn.h).
// The scenes that wait on Badges ask PW_VisitorSinnohWaits in their maps' SNVis blocks (sn_visitor_waits), by number.
enum
{
    SINNOH_LAB, // 0: Rowan's lab, and running into Barry
    SINNOH_PARCEL, // 1: Barry's mom and his parcel
    SINNOH_SCHOOL, // 2: Looker in Jubilife, and Barry at the Trainers' School
    SINNOH_BARRY, // 3: Barry on Route 203
    SINNOH_JUBILIFE, // 4: Team Galactic and Rowan in Jubilife
    SINNOH_WINDWORKS, // 5: the Valley Windworks
    SINNOH_FOREST, // 6: Cheryl in Eterna Forest
    SINNOH_STATUE, // 7: Eterna's statue
    SINNOH_ETERNA, // 8: Eterna's Galactic building
    SINNOH_VEILSTONE, // 9: Veilstone's warehouse (with Maylene's Badge)
    SINNOH_PASTORIA, // 10: the bomb in Pastoria (with Wake's Badge), up to Cynthia at Lake Valor
    SINNOH_CELESTIC, // 11: Cyrus in Celestic Town's ruins
    SINNOH_LIBRARY, // 12: Canalave's library (with Byron's Badge)
    SINNOH_LAKES, // 13: the three lakes
    SINNOH_HQ, // 14: Team Galactic's headquarters
    SINNOH_SPEAR, // 15: Spear Pillar
    SINNOH_CHAPTERS,
    SINNOH_NEVER = 0xFF, // not for a visitor
};

enum { SINNOH_VAR, SINNOH_FLAG, SINNOH_TRAINER };

static const struct { u16 id; u8 kind; u8 done; } sSinnohChapters[SINNOH_CHAPTERS] =
{
    [SINNOH_LAB] = {VAR_SINNOH_STORY, SINNOH_VAR, 10},
    [SINNOH_PARCEL] = {VAR_SINNOH_STORY, SINNOH_VAR, 12},
    [SINNOH_SCHOOL] = {VAR_SINNOH_STORY, SINNOH_VAR, 14},
    [SINNOH_BARRY] = {VAR_SINNOH_STORY, SINNOH_VAR, 17},
    [SINNOH_JUBILIFE] = {VAR_SINNOH_STORY, SINNOH_VAR, 20},
    [SINNOH_WINDWORKS] = {VAR_SINNOH_STORY, SINNOH_VAR, 22},
    [SINNOH_FOREST] = {VAR_SINNOH_STORY, SINNOH_VAR, 24},
    [SINNOH_STATUE] = {VAR_SINNOH_STORY, SINNOH_VAR, 26},
    [SINNOH_ETERNA] = {VAR_SINNOH_STORY, SINNOH_VAR, 28},
    [SINNOH_VEILSTONE] = {FLAG_SN_VEIL_WAREHOUSE_DONE, SINNOH_FLAG, 0},
    [SINNOH_PASTORIA] = {FLAG_SN_RECEIVED_SECRET_POTION, SINNOH_FLAG, 0},
    [SINNOH_CELESTIC] = {TRAINER_SN_CYRUS_1, SINNOH_TRAINER, 0},
    [SINNOH_LIBRARY] = {VAR_SINNOH_STORY, SINNOH_VAR, 31},
    [SINNOH_LAKES] = {FLAG_SN_RECEIVED_GALACTIC_KEY, SINNOH_FLAG, 0},
    [SINNOH_HQ] = {VAR_SINNOH_STORY, SINNOH_VAR, 32},
    [SINNOH_SPEAR] = {VAR_SINNOH_STORY, SINNOH_VAR, 33},
};

extern const u8 SandgemLab_EventScript_SceneLeft[];
extern const u8 SandgemLab_EventScript_SceneRight[];
extern const u8 SandgemTown_EventScript_BlockNorth[];
extern const u8 TwinleafTown_MainHouse_1F_EventScript_MomJournal[];
extern const u8 Route202_EventScript_DawnScene[];
extern const u8 JubilifeCity_EventScript_BlockEast[];
extern const u8 JubilifeCity_EventScript_BlockNorth[];
extern const u8 OreburghCity_EventScript_GymClosed[];
extern const u8 OreburghCity_EventScript_SNYoungster[];
extern const u8 Route205_South_EventScript_BridgeBlock[];
extern const u8 EternaCity_GalacticBuilding_1F_EventScript_SNLookerScene[];
extern const u8 PW_EventScript_SinnohCall4[];
extern const u8 PW_EventScript_SinnohCall5[];
extern const u8 PW_EventScript_SinnohCall6[];
extern const u8 PW_EventScript_SinnohCall7[];
extern const u8 PW_EventScript_SinnohCall8[];
extern const u8 PW_EventScript_SinnohCall9[];
extern const u8 PW_EventScript_SinnohCall10[];
extern const u8 PW_EventScript_SinnohCall11[];
extern const u8 PW_EventScript_SinnohCall12[];
extern const u8 PW_EventScript_SinnohCall13[];
extern const u8 PW_EventScript_SinnohCall14[];
extern const u8 PW_EventScript_SinnohCall15[];
extern const u8 PW_EventScript_SinnohCall16[];

// Walk-on triggers and on-frame scenes, with the first chapter they belong to
static const struct { const u8 *script; u8 chapter; } sSinnohScripts[] =
{
    {SandgemLab_EventScript_SceneLeft, SINNOH_NEVER},
    {SandgemLab_EventScript_SceneRight, SINNOH_NEVER},
    {SandgemTown_EventScript_BlockNorth, SINNOH_NEVER},
    {TwinleafTown_MainHouse_1F_EventScript_MomJournal, SINNOH_NEVER},
    {Route202_EventScript_DawnScene, SINNOH_NEVER},
    {JubilifeCity_EventScript_BlockEast, SINNOH_NEVER},
    {JubilifeCity_EventScript_BlockNorth, SINNOH_NEVER},
    {OreburghCity_EventScript_GymClosed, SINNOH_NEVER},
    {OreburghCity_EventScript_SNYoungster, SINNOH_NEVER},
    {Route205_South_EventScript_BridgeBlock, SINNOH_NEVER},
    {EternaCity_GalacticBuilding_1F_EventScript_SNLookerScene, SINNOH_ETERNA},
};

// People by their hide flag
static const struct { u16 flag; u8 chapter; } sSinnohFlags[] =
{
    {FLAG_HIDE_ROUTE203_BARRY, SINNOH_BARRY},
    {FLAG_HIDE_JUBILIFE_GRUNTS, SINNOH_JUBILIFE},
    {FLAG_HIDE_FLOAROMA_GRUNTS, SINNOH_WINDWORKS},
    {FLAG_HIDE_ROUTE205_GRUNTS, SINNOH_WINDWORKS},
    {FLAG_HIDE_MEADOW_GRUNTS, SINNOH_WINDWORKS},
    {FLAG_HIDE_WINDWORKS_DOOR_GRUNT, SINNOH_WINDWORKS},
    {FLAG_HIDE_WINDWORKS_TEAM, SINNOH_WINDWORKS},
    {FLAG_SN_HIDE_WW_DOOR_GRUNT, SINNOH_WINDWORKS},
    {FLAG_HIDE_FOREST_CHERYL, SINNOH_FOREST},
    {FLAG_HIDE_ETERNA_BARRY, SINNOH_STATUE},
    {FLAG_HIDE_ETERNA_STATUE, SINNOH_STATUE},
    {FLAG_HIDE_ETERNA_GALACTIC, SINNOH_ETERNA},
    {FLAG_SN_HIDE_ETERNA_GRUNT_LOOKER, SINNOH_ETERNA},
    {FLAG_HIDE_GALACTIC_BUILDING_HOSTAGES, SINNOH_ETERNA},
};
