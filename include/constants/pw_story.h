#ifndef GUARD_CONSTANTS_PW_STORY_H
#define GUARD_CONSTANTS_PW_STORY_H

// Pokémon World: the Paldea story (tools/pokemon_world/paldea_script) and the side stories
// (tools/pokemon_world/side_script). Scripts: data/scripts/pw_story_*.inc; C: src/pw_story.c; people and
// triggers placed by tools/pokemon_world/story_world.py.

// ---------------------------------------------------------------- stored flags (the extra save, storyFlags)
#define FLAG_STORY_START                0x3E00
#define FLAG_STORY_COUNT                0x100
#define FLAG_STORY_TRAINERS_START       (FLAG_STORY_START + 0x80)   // the stories' trainers' defeat flags

#define FLAG_PW_PALDEA_WILD             (FLAG_STORY_START + 0x00)   // Paldean Pokémon in Unova's wild (the docks)
#define FLAG_PW_PALDEA_STARTER          (FLAG_STORY_START + 0x01)   // Nemona's starter and the Tera Orb given
#define FLAG_PW_PALDEA_PARADOX          (FLAG_STORY_START + 0x02)   // past Paradox Pokémon out in Giant Chasm
#define FLAG_PW_PALDEA_FUTURE           (FLAG_STORY_START + 0x03)   // future Paradox Pokémon out (the Violet Book)
#define FLAG_PW_PALDEA_DONE             (FLAG_STORY_START + 0x04)   // the Paldea story finished (Koraidon caught)
#define FLAG_PW_PALDEA_KORAIDON         (FLAG_STORY_START + 0x05)   // Koraidon caught
#define FLAG_PW_PALDEA_MIRAIDON         (FLAG_STORY_START + 0x06)   // Miraidon caught
#define FLAG_PW_PALDEA_LEAGUE_DONE      (FLAG_STORY_START + 0x07)   // Geeta beaten (Part 4)
#define FLAG_PW_PALDEA_STOP_VIRBANK     (FLAG_STORY_START + 0x08)   // Part 2's stops, each seen
#define FLAG_PW_PALDEA_STOP_NIMBASA     (FLAG_STORY_START + 0x09)
#define FLAG_PW_PALDEA_STOP_DRIFTVEIL   (FLAG_STORY_START + 0x0A)
#define FLAG_PW_PALDEA_STOP_MISTRALTON  (FLAG_STORY_START + 0x0B)
#define FLAG_PW_PALDEA_STOP_OPELUCID    (FLAG_STORY_START + 0x0C)
#define FLAG_PW_PALDEA_STOP_HUMILAU     (FLAG_STORY_START + 0x0D)
#define FLAG_PW_PALDEA_STOP_LACUNOSA    (FLAG_STORY_START + 0x0E)
#define FLAG_PW_PALDEA_SADA_BEATEN      (FLAG_STORY_START + 0x0F)   // Part 3: AI Sada calmed
#define FLAG_PW_PALDEA_BADGE_KATY       (FLAG_STORY_START + 0x10)   // Part 4's eight Paldean badges
#define FLAG_PW_PALDEA_BADGE_BRASSIUS   (FLAG_STORY_START + 0x11)
#define FLAG_PW_PALDEA_BADGE_LARRY      (FLAG_STORY_START + 0x12)
#define FLAG_PW_PALDEA_BADGE_IONO       (FLAG_STORY_START + 0x13)
#define FLAG_PW_PALDEA_BADGE_KOFU       (FLAG_STORY_START + 0x14)
#define FLAG_PW_PALDEA_BADGE_RYME       (FLAG_STORY_START + 0x15)
#define FLAG_PW_PALDEA_BADGE_GRUSHA     (FLAG_STORY_START + 0x16)
#define FLAG_PW_PALDEA_BADGE_TULIP      (FLAG_STORY_START + 0x17)
#define FLAG_PW_PARADOX_STATIC_START    (FLAG_STORY_START + 0x18)   // + 0-5: Walking Wake, Gouging Fire, Raging Bolt, Iron Leaves, Iron Boulder, Iron Crown caught
#define FLAG_PW_HISUI_WILD              (FLAG_STORY_START + 0x20)   // Hisuian Pokémon in Sinnoh's wild
#define FLAG_PW_HISUI_DONE              (FLAG_STORY_START + 0x21)   // Irida and Adaman went home
#define FLAG_PW_HISUI_ARCEUS            (FLAG_STORY_START + 0x22)   // Arceus caught
#define FLAG_PW_HISUI_PAST_DAILY        (FLAG_STORY_START + 0x23)   // today's battle in the past done (cleared daily)
#define FLAG_PW_INGO_HOME               (FLAG_STORY_START + 0x24)   // Ingo's memory back; the Battle Subway open
#define FLAG_PW_URSALUNA_DONE           (FLAG_STORY_START + 0x25)   // Perrin's photo taken
#define FLAG_PW_URSALUNA_CAUGHT         (FLAG_STORY_START + 0x26)
#define FLAG_PW_OGERPON_DONE            (FLAG_STORY_START + 0x27)   // Ogerpon joined
#define FLAG_PW_CARMINE_DAILY           (FLAG_STORY_START + 0x28)   // today's theater rematch done (cleared daily)
#define FLAG_PW_TERAPAGOS_DONE          (FLAG_STORY_START + 0x29)   // Terapagos joined
#define FLAG_PW_KIERAN_DAILY            (FLAG_STORY_START + 0x2A)   // today's rematch with Kieran done (cleared daily)
#define FLAG_PW_PALDEA_KORAIDON_ROAR    (FLAG_STORY_START + 0x2C)   // the roar in Giant Chasm's cave heard
#define FLAG_PW_PALDEA_MIRAIDON_ROAR    (FLAG_STORY_START + 0x2D)   // the electric roar heard
#define FLAG_PW_PALDEA_CHASM_WAITED     (FLAG_STORY_START + 0x2E)   // the camp's first talk while the chasm sleeps
#define FLAG_PW_PALDEA_NEMONA_DAILY     (FLAG_STORY_START + 0x2F)   // today's camp battle with Nemona done (cleared daily)
#define FLAG_PW_PALDEA_KORAIDON_CAMP    (FLAG_STORY_START + 0x30)   // the camp saw Koraidon
#define FLAG_PW_PALDEA_MIRAIDON_CAMP    (FLAG_STORY_START + 0x31)   // the camp saw Miraidon
#define FLAG_PW_PALDEA_E4_RUN_START     (FLAG_STORY_START + 0x32)   // + 0-3: Poppy, Larry, Rika, Hassel beaten in this run
#define FLAG_PW_PALDEA_IRIS_GATE        (FLAG_STORY_START + 0x36)   // Iris met at the League's gate
#define FLAG_PW_PALDEA_IRIS_AFTER       (FLAG_STORY_START + 0x37)   // Iris asked how it went
#define FLAG_PW_ENAMORUS_OUT            (FLAG_STORY_START + 0x38)   // Enamorus out of the portal, roaming Sinnoh until caught
#define FLAG_PW_SIDE_STATIC_START       (FLAG_STORY_START + 0x39)   // + 0-7 dealt with: Okidogi, Munkidori, Fezandipiti (caught or
                                                                    // knocked out), Pecharunt (the same), Wo-Chien, Chien-Pao, Ting-Lu,
                                                                    // Chi-Yu (caught); PW_SIDE_STATIC_* order
#define FLAG_PW_HISUI_ELDER_FLUTE       (FLAG_STORY_START + 0x2B)   // the Azure Flute given back to the elder
#define FLAG_PW_PICHU_SPIKY_CAUGHT      (FLAG_STORY_START + 0x41)   // Ilex Forest's shrine: the Spiky-eared Pichu caught (after the white one)
#define FLAG_PW_PICHU_WHITE_CAUGHT      (FLAG_STORY_START + 0x42)   // Ilex Forest's shrine: the white Pichu caught
#define FLAG_PW_ZARUDE_CAUGHT           (FLAG_STORY_START + 0x43)   // the Isle of Armor: Zarude caught (data/scripts/pw_zarude.inc)
#define FLAG_PW_DADA_SAVED              (FLAG_STORY_START + 0x44)   // the Survival Area: the boy saved, with Dada Zarude
#define FLAG_PW_DADA_CAUGHT             (FLAG_STORY_START + 0x45)   // Dada Zarude caught
#define FLAG_PW_MARSHADOW_WON           (FLAG_STORY_START + 0x46)   // Celestial Tower: Marshal and Shauntal beaten (data/scripts/pw_marshadow.inc)
#define FLAG_PW_MARSHADOW_JOINED        (FLAG_STORY_START + 0x47)   // Marshadow joined
#define FLAG_PW_MANAPHY_EGG             (FLAG_STORY_START + 0x48)   // the Abyssal Ruins' Manaphy Egg taken, in either Unova (data/scripts/pw_manaphy.inc)
#define FLAG_PW_MAGEARNA_CAUGHT         (FLAG_STORY_START + 0x49)   // later Unova, N's Castle: Original Color Magearna caught (data/scripts/pw_magearna.inc)

// ---------------------------------------------------------------- computed flags (src/pw_story.c, PW_StoryVisFlag)
// "hidden" for a person, "fires" for a trigger (a trigger's var_value is 0: it runs while the flag reads FALSE)
#define FLAG_STORY_VIS_START            0x3F00
#define FLAG_STORY_VIS_COUNT            0x100
#define FLAG_STORY_VIS_PALDEA_DOCKS     (FLAG_STORY_VIS_START + 0x00)  // Paldea Part 1: the trio on Castelia's pier
#define FLAG_STORY_VIS_PALDEA_VIRBANK   (FLAG_STORY_VIS_START + 0x01)  // Part 2's stops (in FLAG_PW_PALDEA_STOP_* order)
#define FLAG_STORY_VIS_PALDEA_NIMBASA   (FLAG_STORY_VIS_START + 0x02)
#define FLAG_STORY_VIS_PALDEA_DRIFTVEIL (FLAG_STORY_VIS_START + 0x03)
#define FLAG_STORY_VIS_PALDEA_MISTRALTON (FLAG_STORY_VIS_START + 0x04)
#define FLAG_STORY_VIS_PALDEA_OPELUCID  (FLAG_STORY_VIS_START + 0x05)
#define FLAG_STORY_VIS_PALDEA_HUMILAU   (FLAG_STORY_VIS_START + 0x06)
#define FLAG_STORY_VIS_PALDEA_LACUNOSA  (FLAG_STORY_VIS_START + 0x07)
#define FLAG_STORY_VIS_CHASM_WAIT       (FLAG_STORY_VIS_START + 0x08)  // Part 3: the camp while the chasm sleeps (Frigate's crater)
#define FLAG_STORY_VIS_CHASM_CAMP       (FLAG_STORY_VIS_START + 0x09)  // the trio's camp in the crater's centre
#define FLAG_STORY_VIS_CHASM_SADA       (FLAG_STORY_VIS_START + 0x0A)  // AI Sada at the camp (after her battle)
#define FLAG_STORY_VIS_KORAIDON         (FLAG_STORY_VIS_START + 0x0B)  // Koraidon in the cave's side chamber
#define FLAG_STORY_VIS_MIRAIDON         (FLAG_STORY_VIS_START + 0x0C)
#define FLAG_STORY_VIS_KORAIDON_ROAR    (FLAG_STORY_VIS_START + 0x0D)  // triggers: FALSE while they should fire
#define FLAG_STORY_VIS_MIRAIDON_ROAR    (FLAG_STORY_VIS_START + 0x0E)
#define FLAG_STORY_VIS_RIFT             (FLAG_STORY_VIS_START + 0x0F)
#define FLAG_STORY_VIS_PARADOX_START    (FLAG_STORY_VIS_START + 0x10)  // + 0-5: the legendary Paradox Pokémon (FLAG_PW_PARADOX_STATIC_START order)
#define FLAG_STORY_VIS_PALDEA_LEADER_KATY     (FLAG_STORY_VIS_START + 0x18)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_BRASSIUS (FLAG_STORY_VIS_START + 0x19)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_LARRY    (FLAG_STORY_VIS_START + 0x1A)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_IONO     (FLAG_STORY_VIS_START + 0x1B)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_KOFU     (FLAG_STORY_VIS_START + 0x1C)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_RYME     (FLAG_STORY_VIS_START + 0x1D)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_GRUSHA   (FLAG_STORY_VIS_START + 0x1E)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_PALDEA_LEADER_TULIP    (FLAG_STORY_VIS_START + 0x1F)  // Part 4: in FLAG_PW_PALDEA_BADGE_* order
#define FLAG_STORY_VIS_LAB_GEETA        (FLAG_STORY_VIS_START + 0x20)  // Geeta in Juniper's lab
#define FLAG_STORY_VIS_PALDEA_E4        (FLAG_STORY_VIS_START + 0x21)  // + 0-3: Paldea's Elite Four in the centre chamber
#define FLAG_STORY_VIS_EXAM_RIKA        (FLAG_STORY_VIS_START + 0x25)  // Rika at the interview desk
#define FLAG_STORY_VIS_CHAMP_GEETA      (FLAG_STORY_VIS_START + 0x26)  // Geeta, after the four
#define FLAG_STORY_VIS_GATE_IRIS        (FLAG_STORY_VIS_START + 0x27)  // Iris outside (before and after)
#define FLAG_STORY_VIS_LEAGUE_ATTENDANT (FLAG_STORY_VIS_START + 0x28)  // the attendant who asks which League
#define FLAG_STORY_VIS_CHASM_ARVEN      (FLAG_STORY_VIS_START + 0x29)  // Arven and Mabosstiff at the camp (gone after the Unova Shadow chapter: he followed Vesper)
#define FLAG_STORY_VIS_HISUI_PORTAL     (FLAG_STORY_VIS_START + 0x2A)  // Hisui: the daily portal in the Ho-Oh chamber
#define FLAG_STORY_VIS_HISUI_HOUSE_VOLO (FLAG_STORY_VIS_START + 0x2B)  // Volo in the Celestic elder's house
#define FLAG_STORY_VIS_HISUI_SPEAR_VOLO (FLAG_STORY_VIS_START + 0x2C)  // Volo at Spear Pillar
#define FLAG_STORY_VIS_HISUI_SPEAR      (FLAG_STORY_VIS_START + 0x2D)  // trigger: Spear Pillar's scene
#define FLAG_STORY_VIS_HISUI_EMMET      (FLAG_STORY_VIS_START + 0x2E)  // Emmet waiting in Nimbasa
#define FLAG_STORY_VIS_HISUI_WARDEN     (FLAG_STORY_VIS_START + 0x2F)  // Warden Ingo in Nimbasa (the ending)
#define FLAG_STORY_VIS_HISUI_INGO_HOME  (FLAG_STORY_VIS_START + 0x30)  // Ingo home, in his warden look
#define FLAG_STORY_VIS_NIMBASA_INGO     (FLAG_STORY_VIS_START + 0x31)  // Nimbasa's own Ingo and Emmet (their own flag, and
#define FLAG_STORY_VIS_NIMBASA_EMMET    (FLAG_STORY_VIS_START + 0x32)  // away while the story has them elsewhere)
#define FLAG_STORY_VIS_URSALUNA_PERRIN  (FLAG_STORY_VIS_START + 0x33)  // Ursaluna: Perrin inside Ilex Forest
#define FLAG_STORY_VIS_URSALUNA         (FLAG_STORY_VIS_START + 0x34)  // Blood Moon Ursaluna in the clearing
#define FLAG_STORY_VIS_URSALUNA_CLEARING (FLAG_STORY_VIS_START + 0x35) // trigger: the clearing's scene
#define FLAG_STORY_VIS_OGERPON_DOOR     (FLAG_STORY_VIS_START + 0x36)  // Ogerpon: Carmine and Kieran at the Burned Tower
#define FLAG_STORY_VIS_OGERPON_THEATER  (FLAG_STORY_VIS_START + 0x37)  // Carmine's daily rematch in the theater
#define FLAG_STORY_VIS_TERAPAGOS_GYM    (FLAG_STORY_VIS_START + 0x38)  // Terapagos: Kieran in front of Drayden
#define FLAG_STORY_VIS_TERAPAGOS_CAMP   (FLAG_STORY_VIS_START + 0x39)  // Kieran and the trio at the Giant Chasm camp
#define FLAG_STORY_VIS_TERAPAGOS_ARVEN  (FLAG_STORY_VIS_START + 0x3A)  // Arven there (before the Unova Shadow story's end)
#define FLAG_STORY_VIS_TERAPAGOS_CHAMBER (FLAG_STORY_VIS_START + 0x3B) // trigger: the crystal chamber's scene
#define FLAG_STORY_VIS_TERAPAGOS_THEATER (FLAG_STORY_VIS_START + 0x3C) // Kieran's daily rematch in the theater
#define FLAG_STORY_VIS_SIDE_STATIC_START (FLAG_STORY_VIS_START + 0x3D) // + 0-7: the side statics (FLAG_PW_SIDE_STATIC_START order)
#define FLAG_STORY_VIS_SPROUT_BLOCKER   (FLAG_STORY_VIS_START + 0x45)  // + 0-3: Pecharunt's possessed in Sprout Tower, until beaten
#define FLAG_STORY_VIS_SILPH_GUARD      (FLAG_STORY_VIS_START + 0x49)  // later Kanto's Silph Co. lobby: the officer on the stairs
#define FLAG_STORY_VIS_SILPH_GUARD_ASIDE (FLAG_STORY_VIS_START + 0x4A) // ... and by the elevator, once the Radio Tower's free
#define FLAG_STORY_VIS_ZARUDE           (FLAG_STORY_VIS_START + 0x4B)  // Zarude on the Isle of Armor
#define FLAG_STORY_VIS_DADA_ATTACK      (FLAG_STORY_VIS_START + 0x4C)  // the Survival Area: the Rhydon (and the trigger), until the boy is saved
#define FLAG_STORY_VIS_DADA_BOY         (FLAG_STORY_VIS_START + 0x4D)  // the boy, until Dada Zarude is caught
#define FLAG_STORY_VIS_DADA_ZARUDE      (FLAG_STORY_VIS_START + 0x4E)  // Dada Zarude, between the two
#define FLAG_STORY_VIS_MARSHADOW_DUO    (FLAG_STORY_VIS_START + 0x4F)  // Celestial Tower: Marshal and Shauntal (and the trigger), until beaten
#define FLAG_STORY_VIS_MARSHADOW        (FLAG_STORY_VIS_START + 0x50)  // Marshadow, until it joins
#define FLAG_STORY_VIS_MANAPHY_EGG      (FLAG_STORY_VIS_START + 0x51)  // the Abyssal Ruins' Manaphy Egg, until it's taken
#define FLAG_STORY_VIS_MAGEARNA         (FLAG_STORY_VIS_START + 0x52)  // Original Color Magearna, until it's caught
#define FLAG_PW_MIROR_B_HIDDEN          (FLAG_STORY_VIS_START + 0xFE)  // Miror B., where he isn't today (src/pw_miror_b.c)
#define FLAG_PW_WORLDS_LOBBY            (FLAG_STORY_VIS_START + 0xFC)  // the World Championships' scene in the PWT (src/pw_worlds.c)
#define FLAG_PW_WORLDS_FOE              (FLAG_STORY_VIS_START + 0xFD)  // its opponent in the stadium
#define FLAG_STORY_VIS_SCENE            (FLAG_STORY_VIS_START + 0xFF)  // always hidden: added by a scene

// the side statics (src/pw_story.c, sSideStatics): the Loyal Three in Johto after Ogerpon joins (holding its masks),
// Pecharunt atop Sprout Tower once all three are dealt with, the Treasures of Ruin in later Unova
#define PW_SIDE_STATIC_OKIDOGI          0
#define PW_SIDE_STATIC_MUNKIDORI        1
#define PW_SIDE_STATIC_FEZANDIPITI      2
#define PW_SIDE_STATIC_PECHARUNT        3
#define PW_SIDE_STATIC_WO_CHIEN         4
#define PW_SIDE_STATIC_COUNT            8

// ---------------------------------------------------------------- variables (the extra save, storyVars)
#define VAR_PW_STORY_START              0x49F0
#define PW_STORY_VARS_COUNT             16
#define VAR_PW_PALDEA_STATE             (VAR_PW_STORY_START + 0x0)  // 0 docks, 1 the Tera trail (Part 2), 2 Giant Chasm (Part 3), 3 systems normal
#define VAR_PW_PALDEA_STARTER           (VAR_PW_STORY_START + 0x1)  // 1 Sprigatito, 2 Fuecoco, 3 Quaxly
#define VAR_PW_PALDEA_LEAGUE            (VAR_PW_STORY_START + 0x2)  // Part 4: 1 Juniper called, 2 the Gym Leaders out, 3 Geeta's call, 4 the League open
#define VAR_PW_PALDEA_LAST_GYM          (VAR_PW_STORY_START + 0x3)  // the last Paldean badge's leader
#define VAR_PW_LEAGUE_MODE              (VAR_PW_STORY_START + 0x4)  // which League's rooms: 0 Unova's, 1 Paldea's
#define VAR_PW_HISUI                    (VAR_PW_STORY_START + 0x5)  // 1 the news, 2 the portal opened, 3 Celestic, 4 Spear Pillar done, 5 gone home
#define VAR_PW_URSALUNA                 (VAR_PW_STORY_START + 0x6)  // 1 Perrin following
#define VAR_PW_OGERPON                  (VAR_PW_STORY_START + 0x7)  // 1 into the tower
#define VAR_PW_TERAPAGOS                (VAR_PW_STORY_START + 0x8)  // 1 Drayden's tip, 2 the cave crystallized
#define VAR_PW_STORY_DAY                (VAR_PW_STORY_START + 0x9)  // the day the daily story flags were last cleared

// ---------------------------------------------------------------- trainers (constants/opponents.h, STORY_TRAINERS_START + n)
#endif // GUARD_CONSTANTS_PW_STORY_H
