// Pokémon World: Galar's story in order for a visitor (src/pw_visitor.c), as Sinnoh's (pw_visitor_sinnoh.h).
enum
{
    GALAR_HOUSE, // 0: Prof. Magnolia's house
    GALAR_ENDORSE, // 1: Leon endorses them, on Route 2
    GALAR_REGISTER, // 2: signing up at Motostoke Stadium
    GALAR_HOTEL, // 3: Sonia at the Budew Drop Inn
    GALAR_CEREMONY, // 4: the Opening Ceremony
    GALAR_MILO, // 5: Milo on Route 4
    GALAR_GEOGLYPH, // 6: Turffield's geoglyph
    GALAR_ROSE, // 7: Rose in Hulbury
    GALAR_DINNER, // 8: Rose's dinner (with Nessa's Badge)
    GALAR_MINE, // 9: Kabu in Galar Mine No. 2
    GALAR_HAMMERLOCKE, // 10: Hammerlocke, up to the vault's tapestries
    GALAR_YELL, // 11: Team Yell on Route 6
    GALAR_STOW, // 12: Hop in Stow-on-Side
    GALAR_MURAL, // 13: Bede and the mural (with Stow-on-Side's Badge)
    GALAR_ROUTE7, // 14: Hop on Route 7
    GALAR_CIRCHESTER, // 15: dinner and the Hero's Bath (with Circhester's Badge)
    GALAR_ROUTE9, // 16: Team Yell on Route 9
    GALAR_SPIKEMUTH, // 17: Marnie outside Spikemuth
    GALAR_NOISE, // 18: the noise (with Piers's Badge)
    GALAR_LIGHT, // 19: the red light at Hammerlocke
    GALAR_COAT, // 20: Sonia's lab coat (with Raihan's Badge)
    GALAR_CUP, // 21: the Champion Cup, to the Darkest Day
    GALAR_CHAPTERS,
    GALAR_NEVER = 0xFF, // not for a visitor
};

// done: the var is set, or the flag; badge: the scenes also wait for it
static const struct { u16 done; u16 badge; } sGalarChapters[GALAR_CHAPTERS] =
{
    [GALAR_HOUSE] = {FLAG_PW_VISITOR_STARTER_GALAR, 0},
    [GALAR_ENDORSE] = {VAR_SWSH_40A5, 0},
    [GALAR_REGISTER] = {VAR_SWSH_40AD, 0},
    [GALAR_HOTEL] = {VAR_SWSH_40A6, 0},
    [GALAR_CEREMONY] = {VAR_SWSH_40D3, 0},
    [GALAR_MILO] = {VAR_SWSH_40A8, 0},
    [GALAR_GEOGLYPH] = {VAR_SWSH_40A9, 0},
    [GALAR_ROSE] = {VAR_SWSH_40AA, 0},
    [GALAR_DINNER] = {VAR_SWSH_40AB, FLAG_SWSH_0821},
    [GALAR_MINE] = {VAR_SWSH_40AC, 0},
    [GALAR_HAMMERLOCKE] = {VAR_SWSH_40D7, 0},
    [GALAR_YELL] = {FLAG_SWSH_0A00, 0},
    [GALAR_STOW] = {VAR_SWSH_40B9, 0},
    [GALAR_MURAL] = {VAR_SWSH_40BF, FLAG_SWSH_0823},
    [GALAR_ROUTE7] = {VAR_SWSH_40C0, 0},
    [GALAR_CIRCHESTER] = {FLAG_SWSH_TRAINER_254, FLAG_SWSH_0825},
    [GALAR_ROUTE9] = {VAR_SWSH_40B1, 0},
    [GALAR_SPIKEMUTH] = {VAR_SWSH_40AF, 0},
    [GALAR_NOISE] = {VAR_SWSH_40C1, FLAG_SWSH_0826},
    [GALAR_LIGHT] = {VAR_SWSH_40B4, 0},
    [GALAR_COAT] = {VAR_SWSH_40B5, FLAG_SWSH_0827},
    [GALAR_CUP] = {FLAG_SWSH_0319, 0},
};

extern const u8 Swsh_EventScript_88299A0[];
extern const u8 Swsh_EventScript_882ADEC[];
extern const u8 Swsh_EventScript_88F0574[];
extern const u8 Swsh_EventScript_882D0BC[];
extern const u8 Swsh_EventScript_882DB78[];
extern const u8 Swsh_EventScript_8833044[];
extern const u8 Swsh_EventScript_8833314[];
extern const u8 Swsh_EventScript_88335E4[];
extern const u8 Swsh_EventScript_8885774[];
extern const u8 Swsh_EventScript_8885DCC[];
extern const u8 Swsh_EventScript_88422C4[];
extern const u8 Swsh_EventScript_88428B8[];
extern const u8 Swsh_EventScript_884349D[];
extern const u8 Swsh_EventScript_8919A26[];
extern const u8 Swsh_EventScript_8886DC0[];
extern const u8 Swsh_EventScript_88E25A3[];
extern const u8 Swsh_EventScript_88E25F3[];
extern const u8 Swsh_EventScript_88E2620[];
extern const u8 Swsh_EventScript_8801131[];
extern const u8 Swsh_EventScript_8801151[];
extern const u8 Swsh_EventScript_88BC048[];
extern const u8 Swsh_EventScript_8924495[];
extern const u8 Swsh_EventScript_884EE40[];
extern const u8 Swsh_EventScript_884F270[];
extern const u8 Swsh_EventScript_884F698[];
extern const u8 Swsh_EventScript_884FAC0[];
extern const u8 Swsh_EventScript_884E230[];
extern const u8 Swsh_EventScript_884E4A0[];
extern const u8 Swsh_EventScript_884E710[];
extern const u8 Swsh_EventScript_884E980[];
extern const u8 Swsh_EventScript_88F5DA4[];
extern const u8 Swsh_EventScript_828C380[];
extern const u8 Swsh_EventScript_88FB698[];
extern const u8 Swsh_EventScript_88FB84C[];
extern const u8 Swsh_EventScript_82E2600[];
extern const u8 Swsh_EventScript_82E2700[];
extern const u8 Swsh_EventScript_88D24B4[];
extern const u8 Swsh_EventScript_88D4746[];
extern const u8 Swsh_EventScript_82E3240[];
extern const u8 Swsh_EventScript_8A673A0[];
extern const u8 Swsh_EventScript_886CF40[];
extern const u8 Swsh_EventScript_8AB913C[];
extern const u8 Swsh_EventScript_88186C8[];
extern const u8 Swsh_EventScript_89F2850[];
extern const u8 Swsh_EventScript_89EEB39[];
extern const u8 Swsh_EventScript_89EED42[];
extern const u8 Swsh_EventScript_88F8F2C[];
extern const u8 Swsh_EventScript_88F90C4[];
extern const u8 Swsh_EventScript_88F9190[];
extern const u8 Swsh_EventScript_898EC7B[];
extern const u8 Swsh_EventScript_8A221CD[];
extern const u8 Swsh_EventScript_8A221E3[];
extern const u8 Swsh_EventScript_8A22201[];
extern const u8 Swsh_EventScript_88F6FE8[];
extern const u8 Swsh_EventScript_88F7860[];
extern const u8 Swsh_EventScript_88F7C50[];
extern const u8 Swsh_EventScript_8977929[];
extern const u8 Swsh_EventScript_8977936[];
extern const u8 Swsh_EventScript_8977943[];
extern const u8 Swsh_EventScript_8850030[];
extern const u8 Swsh_EventScript_8850740[];
extern const u8 Swsh_EventScript_8850E40[];
extern const u8 Swsh_EventScript_88C1A0C[];
extern const u8 Swsh_EventScript_8AE64D3[];
extern const u8 Swsh_EventScript_8291D40[];
extern const u8 Swsh_EventScript_89086D0[];
extern const u8 Swsh_EventScript_8916D49[];
extern const u8 Swsh_EventScript_88F91A0[];
extern const u8 Swsh_EventScript_88F92A0[];
extern const u8 PW_EventScript_GalarCall2[];
extern const u8 PW_EventScript_GalarCall3[];
extern const u8 PW_EventScript_GalarCall4[];
extern const u8 PW_EventScript_GalarCall5[];
extern const u8 PW_EventScript_GalarCall6[];
extern const u8 PW_EventScript_GalarCall7[];
extern const u8 PW_EventScript_GalarCall8[];
extern const u8 PW_EventScript_GalarCall9[];
extern const u8 PW_EventScript_GalarCall10[];
extern const u8 PW_EventScript_GalarCall11[];
extern const u8 PW_EventScript_GalarCall12[];
extern const u8 PW_EventScript_GalarCall13[];
extern const u8 PW_EventScript_GalarCall14[];
extern const u8 PW_EventScript_GalarCall15[];
extern const u8 PW_EventScript_GalarCall16[];
extern const u8 PW_EventScript_GalarCall17[];
extern const u8 PW_EventScript_GalarCall18[];
extern const u8 PW_EventScript_GalarCall19[];
extern const u8 PW_EventScript_GalarCall20[];
extern const u8 PW_EventScript_GalarCall21[];

// Walk-on triggers, with the chapter they belong to
static const struct { const u8 *script; u8 chapter; } sGalarScripts[] =
{
    {Swsh_EventScript_88299A0, GALAR_ENDORSE},
    {Swsh_EventScript_882ADEC, GALAR_ENDORSE},
    {Swsh_EventScript_88F0574, GALAR_REGISTER},
    {Swsh_EventScript_882D0BC, GALAR_HOTEL},
    {Swsh_EventScript_882DB78, GALAR_CEREMONY},
    {Swsh_EventScript_8833044, GALAR_MILO},
    {Swsh_EventScript_8833314, GALAR_MILO},
    {Swsh_EventScript_88335E4, GALAR_MILO},
    {Swsh_EventScript_8885774, GALAR_GEOGLYPH},
    {Swsh_EventScript_8885DCC, GALAR_GEOGLYPH},
    {Swsh_EventScript_88422C4, GALAR_ROSE},
    {Swsh_EventScript_88428B8, GALAR_ROSE},
    {Swsh_EventScript_884349D, GALAR_ROSE},
    {Swsh_EventScript_8919A26, GALAR_DINNER},
    {Swsh_EventScript_8886DC0, GALAR_MINE},
    {Swsh_EventScript_88E25A3, GALAR_MINE},
    {Swsh_EventScript_88E25F3, GALAR_MINE},
    {Swsh_EventScript_88E2620, GALAR_MINE},
    {Swsh_EventScript_8801131, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_8801151, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_88BC048, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_8924495, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884EE40, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884F270, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884F698, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884FAC0, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884E230, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884E4A0, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884E710, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_884E980, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_88F5DA4, GALAR_HAMMERLOCKE},
    {Swsh_EventScript_828C380, GALAR_YELL},
    {Swsh_EventScript_88FB698, GALAR_YELL},
    {Swsh_EventScript_88FB84C, GALAR_YELL},
    {Swsh_EventScript_82E2600, GALAR_STOW},
    {Swsh_EventScript_82E2700, GALAR_STOW},
    {Swsh_EventScript_88D24B4, GALAR_MURAL},
    {Swsh_EventScript_88D4746, GALAR_MURAL},
    {Swsh_EventScript_82E3240, GALAR_ROUTE7},
    {Swsh_EventScript_8A673A0, GALAR_ROUTE7},
    {Swsh_EventScript_886CF40, GALAR_CIRCHESTER},
    {Swsh_EventScript_8AB913C, GALAR_CIRCHESTER},
    {Swsh_EventScript_88186C8, GALAR_CIRCHESTER},
    {Swsh_EventScript_89F2850, GALAR_CIRCHESTER},
    {Swsh_EventScript_89EEB39, GALAR_CIRCHESTER},
    {Swsh_EventScript_89EED42, GALAR_CIRCHESTER},
    {Swsh_EventScript_88F8F2C, GALAR_ROUTE9},
    {Swsh_EventScript_88F90C4, GALAR_ROUTE9},
    {Swsh_EventScript_88F9190, GALAR_ROUTE9},
    {Swsh_EventScript_898EC7B, GALAR_SPIKEMUTH},
    {Swsh_EventScript_8A221CD, GALAR_NOISE},
    {Swsh_EventScript_8A221E3, GALAR_NOISE},
    {Swsh_EventScript_8A22201, GALAR_NOISE},
    {Swsh_EventScript_88F6FE8, GALAR_NOISE},
    {Swsh_EventScript_88F7860, GALAR_NOISE},
    {Swsh_EventScript_88F7C50, GALAR_NOISE},
    {Swsh_EventScript_8977929, GALAR_LIGHT},
    {Swsh_EventScript_8977936, GALAR_LIGHT},
    {Swsh_EventScript_8977943, GALAR_LIGHT},
    {Swsh_EventScript_8850030, GALAR_COAT},
    {Swsh_EventScript_8850740, GALAR_COAT},
    {Swsh_EventScript_8850E40, GALAR_COAT},
    {Swsh_EventScript_88C1A0C, GALAR_CUP},
    {Swsh_EventScript_8AE64D3, GALAR_CUP},
    {Swsh_EventScript_8291D40, GALAR_NEVER},
    {Swsh_EventScript_89086D0, GALAR_NEVER},
    {Swsh_EventScript_8916D49, GALAR_NEVER},
    {Swsh_EventScript_88F91A0, GALAR_NEVER},
    {Swsh_EventScript_88F92A0, GALAR_NEVER},
};

// People by their hide flag (and map, where two maps' people share one; 0: any)
static const struct { u16 flag; u16 map; u8 chapter; } sGalarFlags[] =
{
    {FLAG_SWSH_0207, MAP_MOTOSTOKE_11_SWSH, GALAR_HOTEL},
    {FLAG_SWSH_0207, MAP_MOTOSTOKE_10_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0218, MAP_GALAR_MINE_3_SWSH, GALAR_MINE},
    {FLAG_SWSH_0218, MAP_MOTOSTOKE_10_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0205, MAP_GALAR_MINE_3_SWSH, GALAR_MINE},
    {FLAG_SWSH_0209, MAP_GALAR_MINE_3_SWSH, GALAR_MINE},
    {FLAG_SWSH_0AF8, MAP_HAMMERLOCKE_7_SWSH, GALAR_LIGHT},
    {FLAG_SWSH_0AF8, MAP_HAMMERLOCKE_8_SWSH, GALAR_NEVER},
    {FLAG_SWSH_05FF, MAP_MOTOSTOKE_25_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0210, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_1100, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_020E, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_023C, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0240, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_TRAINER_250, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0600, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0AFB, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_0207, MAP_STOW_ON_SIDE_1_SWSH, GALAR_NEVER},
    {FLAG_SWSH_04FF, 0, GALAR_ENDORSE},
    {FLAG_SWSH_1099, 0, GALAR_REGISTER},
    {FLAG_SWSH_0038, 0, GALAR_CEREMONY},
    {FLAG_SWSH_0210, 0, GALAR_MILO},
    {FLAG_SWSH_0063, 0, GALAR_GEOGLYPH},
    {FLAG_SWSH_1100, 0, GALAR_ROSE},
    {FLAG_SWSH_1101, 0, GALAR_DINNER},
    {FLAG_SWSH_020E, 0, GALAR_HAMMERLOCKE},
    {FLAG_SWSH_0230, 0, GALAR_HAMMERLOCKE},
    {FLAG_SWSH_022A, 0, GALAR_HAMMERLOCKE},
    {FLAG_SWSH_022B, 0, GALAR_HAMMERLOCKE},
    {FLAG_SWSH_023B, 0, GALAR_HAMMERLOCKE},
    {FLAG_SWSH_0A00, 0, GALAR_YELL},
    {FLAG_SWSH_023C, 0, GALAR_STOW},
    {FLAG_SWSH_0240, 0, GALAR_MURAL},
    {FLAG_SWSH_023F, 0, GALAR_MURAL},
    {FLAG_SWSH_04EF, 0, GALAR_ROUTE7},
    {FLAG_SWSH_05FD, 0, GALAR_CIRCHESTER},
    {FLAG_SWSH_TRAINER_251, 0, GALAR_CIRCHESTER},
    {FLAG_SWSH_TRAINER_254, 0, GALAR_CIRCHESTER},
    {FLAG_SWSH_TRAINER_257, 0, GALAR_ROUTE9},
    {FLAG_SWSH_0600, 0, GALAR_SPIKEMUTH},
    {FLAG_SWSH_F9C2, 0, GALAR_NOISE},
    {FLAG_SWSH_0AFA, 0, GALAR_COAT},
    {FLAG_SWSH_0AFF, 0, GALAR_CUP},
    {FLAG_SWSH_0BA4, 0, GALAR_CUP},
    {FLAG_SWSH_0BA5, 0, GALAR_CUP},
    {FLAG_SWSH_0BA6, 0, GALAR_CUP},
    {FLAG_SWSH_0BA8, 0, GALAR_CUP},
    {FLAG_SWSH_0BA9, 0, GALAR_CUP},
    {FLAG_SWSH_020F, 0, GALAR_NEVER},
    {FLAG_SWSH_0414, 0, GALAR_NEVER},
    {FLAG_SWSH_1207, 0, GALAR_NEVER},
};
