# Pokémon World: the side stories - 1, the Paldea story's new ending (Koraidon, Miraidon, the legendary Paradox
# Pokémon). Written from the owner's design (2026-12-15). Source of truth for the dialogue:
# tools/pokemon_world/side_script/build.py turns it into data/scripts/pw_side_text.inc and the script doc.
#
# Beats:  N("stage direction")                                  doc only; effects are named in [brackets]
#         T("Label", ("SPEAKER", "text"), ...)                    one message (each tuple = a new speaker box)
#         B("Name", "TRAINER_CONST", who, intro, defeat, after)   a battle's three lines
# Placeholders: {PLAYER}.
# Effects use the Kalos script's names (kalos_script/part1.py's header): [fade to black/white], [ShakeCamera],
# [ShakeScreen], [camera pan], [emote !/!!/?/.../heart], [FLDEFF_SPARKLE], [FLDEFF_PHOTO_FLASH], [palette tint],
# [darkness], [weather: ...], [cry: Species], [music: ...]; movement [walk], [walk, fast/slow], [face ...],
# [step back], [jump in place], [walk in place] (a gesture). NEW marks an effect the engine doesn't have yet.
# Only what an overworld sprite can show: walking, turning, hopping, emotes, appearing and disappearing. No
# flapping capes, facial expressions or hand gestures in the stage directions.

from .beats import N, T, B, Scene

PART = "1. The Paldea story's new ending"
INTRO = ("Changes the end of the Paldea story (paldea_script/part3.py). After the past Paradox Pokémon pour out of "
         "the vortex in Giant Chasm's crater, Koraidon waits in Giant Chasm's cave, and catching it is what "
         "finishes the Paldea story: FLAG_PW_PALDEA_DONE is set when Koraidon is caught, not at the end of "
         "'Giant Chasm, systems normal'. After the Violet Book opens the future rift, Miraidon waits in the same "
         "cave. Neither of them appears during the Terapagos story. The legendary Paradox Pokémon get static "
         "spots across Unova once their set is released.")

SCENES = [
Scene("Giant Chasm — a roar in the cave", "Giant Chasm, the cave", [
    N("Levels: Koraidon and Miraidon Lv 72; Walking Wake, Gouging Fire, Raging Bolt, Iron Leaves, Iron Boulder "
      "and Iron Crown Lv 75 (proposed)."),
    N("Trigger: the first time the player walks through Giant Chasm's cave after 'Giant Chasm, systems normal' "
      "(FLAG_PW_PALDEA_PARADOX set, FLAG_PW_PALDEA_KORAIDON not set). Partway through the cave, a deep roar "
      "echoes [cry: Koraidon] [ShakeCamera]. Player: [emote !]."),
    T("SideKoraidon_Roar",
      (None, "A roar echoes through the cave. It sounds close... and a lot like the Paradox Pokémon in the "
             "crater.")),
    N("Koraidon's overworld (a Pokémon object, Gen 3 style) stands in a side chamber of the cave, facing the "
      "wall. When the player steps next to it, it turns to face them [face player] [cry: Koraidon] and hops "
      "[jump in place]."),
    T("SideKoraidon_Face",
      (None, "The Pokémon stares at {PLAYER}. It's waiting to see what you'll do!")),
    N("Battle: wild Koraidon, Lv 72, a static encounter (setwildbattle + dowildbattle). If the player knocks it "
      "out or runs, it's back in the chamber the next time the player enters the cave."),
    N("Caught: FLAG_PW_PALDEA_KORAIDON and FLAG_PW_PALDEA_DONE are set. The next time the player goes to the "
      "camp in the crater, the trio and AI Sada react."),
]),

Scene("Giant Chasm — the camp", "Giant Chasm, the crater's centre", [
    N("Trigger: talk to Nemona at the camp with FLAG_PW_PALDEA_KORAIDON set. Arven and AI Sada [face player]."),
    T("SideKoraidon_Camp",
      ("NEMONA", "{PLAYER}! Is that a Koraidon?! In a Poké Ball?! You caught it?!"),
      N("Nemona [jump in place] twice."),
      ("AI SADA", "Koraidon. The strongest of the Paradox Pokémon from the past. It must have followed the "
                  "others through the vortex."),
      ("ARVEN", "My mom had one, back in Paldea. It was... a lot. Take care of it, okay? It's going to eat "
                "more than you think."),
      ("PENNY", "So that's the last one from the past side. I think that makes this officially finished."),
      ("NEMONA", "Finished? Nope! Now we have to battle it!")),
]),

Scene("Giant Chasm — the future roar", "Giant Chasm, the cave", [
    N("Trigger: the first time the player walks through the cave after the future rift opens "
      "(FLAG_PW_PALDEA_FUTURE set). The same side chamber; this time the roar is electronic [cry: Miraidon] "
      "[ShakeCamera]. Player: [emote !]."),
    T("SideMiraidon_Roar",
      (None, "A strange, electric roar echoes through the cave!")),
    N("Miraidon's overworld stands in the chamber; it turns to face the player [face player] [cry: Miraidon]. "
      "Battle: wild Miraidon, Lv 72, static, back on re-entry until caught (FLAG_PW_PALDEA_MIRAIDON)."),
    T("SideMiraidon_Camp",
      ("PENNY", "A Miraidon... The Violet Book's records said one of those came out of the crater, too."),
      ("NEMONA", "One past, one future, and you've got both. That is so unfair. I love it!")),
]),

Scene("Unova — legendary Paradox Pokémon", "Across Unova", [
    N("Once the past set is out (FLAG_PW_PALDEA_PARADOX): Walking Wake in Undella Bay, Gouging Fire on "
      "Reversal Mountain, Raging Bolt at the top of Dragonspiral Tower. Once the future set is out "
      "(FLAG_PW_PALDEA_FUTURE): Iron Leaves in Pinwheel Forest, Iron Boulder in Twist Mountain, Iron Crown "
      "at the top of Celestial Tower. Spots proposed; the owner can move them."),
    N("Each stands as its Pokémon overworld in a dead end. Stepping in front of it: [cry: Species] [emote !] on "
      "the player, then a static battle. Each has its own flag; it comes back on re-entry until caught."),
    T("SideParadox_Static",
      (None, "A Pokémon that doesn't belong in this time is watching you!")),
    N("Once Unova's later years have begun (FLAG_PW_UNOVA_TIME_SKIP), the Treasures of Ruin stand in later Unova: "
      "Wo-Chien in Lostlorn Forest, Chien-Pao on the Moor of Icirrus, Ting-Lu deep in Clay Tunnel, Chi-Yu in the "
      "Desert Resort. Lv 70, a static battle each; back on re-entry until caught. Spots proposed."),
    T("SideRuin_Static",
      (None, "An ominous aura surrounds {STR_VAR_1}! It's attacking!")),
]),
]
