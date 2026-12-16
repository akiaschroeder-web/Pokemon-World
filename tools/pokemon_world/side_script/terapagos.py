# Pokémon World: the side stories - 6, Terapagos (see paldea_ending.py for the beat types).

from .beats import N, T, B, Scene

PART = "6. Terapagos"
INTRO = ("Unova, once Ogerpon (FLAG_PW_OGERPON_DONE), later Unova's League (FLAG_PW_UNOVA2_CLEAR) and the "
         "Paldea story (FLAG_PW_PALDEA_DONE) are all done. Kieran has come to Unova on his own, back from "
         "Blueberry Academy, hunting a legendary Pokémon that nobody else can claim. Arven is part of the Giant "
         "Chasm scene only if the Unova Shadow story isn't finished (afterwards he's away, following Vesper). "
         "Sprites: Unova characters keep their Gen V overworlds here; Kieran's and Carmine's in Unova still "
         "to make.")

SCENES = [
Scene("Opelucid City — Kieran at the Gym", "Opelucid City, the Gym", [
    N("Levels (proposed): Kieran Lv 80-84 with his Blueberry Academy team; Terapagos Lv 85. Trigger: enter "
      "Opelucid Gym with all three unlocks. Kieran stands in front of Drayden at the back of the Gym. Drayden "
      "[face player]; Kieran turns around [face player] [emote ...]."),
    T("Terapagos_Gym",
      ("KIERAN", "Unova's legendary Pokémon. The dragons. Where are they? Where can I find one?"),
      ("DRAYDEN", "I'm afraid the dragons of Unova have already chosen their Trainers, young man."),
      N("Drayden looks at the player [face player]."),
      ("DRAYDEN", "One of them is standing right behind you."),
      ("KIERAN", "...Of course. Of course it's you again. The Ogre, and now this?"),
      ("KIERAN", "I'm not the same kid from Ecruteak. I've been training at Blueberry Academy. Let's settle "
                 "this.")),
    B("Terapagos_Kieran", "TRAINER_PW_KIERAN_2", "Kieran, his Blueberry Academy team",
      "KIERAN: Watch closely. This is what I've become!",
      "KIERAN: Again... Again!",
      "KIERAN: Whatever. I'll find something you can't take."),
    N("Kieran walks out of the Gym [walk, fast] and disappears. Drayden [face player]."),
    T("Terapagos_Drayden",
      ("DRAYDEN", "That boy reminds me of someone I knew long ago. Too hungry to see straight."),
      ("DRAYDEN", "There's something else. There have been strange tremors in the Giant Chasm lately. If "
                  "that boy has heard the same rumours, that's where he's headed.")),
    N("VAR_PW_TERAPAGOS becomes 1. Carmine stops giving rematches in Ecruteak's theater."),
]),

Scene("Giant Chasm — Kieran and the trio", "Giant Chasm, the crater's centre", [
    N("Trigger: reach the camp with VAR_PW_TERAPAGOS 1. Kieran faces Nemona, Penny and Arven (Nemona and Penny "
      "only, after the Unova Shadow story; then Arven's line below is left out). Kieran walks one step toward Nemona [walk]; Penny steps back [step "
      "back]."),
    T("Terapagos_Pressing",
      ("KIERAN", "You found Paradox Pokémon down here. A time machine. A crystal that changes Pokémon. What "
                 "else is hidden in this crater? Tell me!"),
      ("NEMONA", "Whoa, easy! We're not hiding anything. Well, not on purpose."),
      ("PENNY", "Um... the Tera crystal's readings have been weird lately. Like something under it is waking up."),
      ("ARVEN", "Back off, man. You're scaring her."),
      N("Player: walks up [walk]. Kieran [face player] [emote !].")),
    N("Carmine runs in from the forest path [walk, fast] and stops between Kieran and the trio."),
    T("Terapagos_Carmine",
      ("CARMINE", "KIERAN! There you are! Do you know how long I've been looking for you?!"),
      ("KIERAN", "Go home, Carmine. This doesn't concern you."),
      ("CARMINE", "You're my little brother. Everything concerns me. Just calm down, okay? Breathe."),
      N("A deep rumble [ShakeScreen] [ShakeCamera]. Everyone [emote !!]. The Tera crystal flashes "
        "[FLDEFF_PHOTO_FLASH]."),
      ("PENNY", "The readings just spiked! It's coming from the cave!")),
    N("[fade to black] The Giant Chasm's cave is crystallized from now on: its walls and floor tinted with "
      "shining colours [palette tint, crystal, NEW tileset or tint], sparkles in its corners [FLDEFF_SPARKLE]. "
      "A new back chamber is open. Kieran runs ahead [walk, fast] and disappears. [fade back in]"),
]),

Scene("Giant Chasm — the crystal chamber", "Giant Chasm, the cave's back chamber (crystallized)", [
    N("Trigger: enter the back chamber. Terapagos (Normal Form overworld) sits in the middle; Kieran stands in "
      "front of it, facing it. He throws a Master Ball: the Poké Ball throw effect [FLDEFF_POKEBALL_TRAIL], "
      "Terapagos disappears into it. Kieran [face player]. Carmine and the trio come in behind the player "
      "[walk]."),
    T("Terapagos_Caught",
      ("KIERAN", "Got it. A Master Ball. No one can take this one. Not even you."),
      ("CARMINE", "Kieran, wait! You don't even know what that Pokémon is!"),
      ("KIERAN", "I know it's strong. Strong enough to finally beat you. Let's go, {PLAYER}!")),
    B("Terapagos_KieranTera", "TRAINER_PW_KIERAN_3", "Kieran, Terapagos only (Lv 85)",
      "KIERAN: Terapagos! Terastallize! Show them what you are!",
      "KIERAN: Terapagos... I'm sorry. I'm so sorry.",
      "KIERAN: ...It wasn't fighting for me. It was fighting against me."),
    N("In battle, NEW: Kieran Terastallizes Terapagos on its first turn (Terastal Form, then Stellar). Right "
      "after, its aura goes out of control: the screen flashes [FLDEFF_PHOTO_FLASH-style battle flash] and shakes "
      "[ShakeScreen], a message box says 'Terapagos's power is out of control!', and all its stats go up by 3 "
      "stages (the stat-up animation)."),
    N("After the battle: Kieran's Master Ball opens by itself [FLDEFF_POKEBALL_TRAIL]; Terapagos's overworld "
      "appears between Kieran and the player [cry: Terapagos]."),
    T("Terapagos_Choose",
      ("KIERAN", "I just wanted something that was mine. Something nobody could say I didn't deserve."),
      N("Kieran [face player]."),
      ("KIERAN", "I'm sorry. To you. To Terapagos. To everyone here. ...Terapagos, you choose. Go wherever you "
                 "want."),
      N("Terapagos [face Kieran], then [face player], and walks over to the player [walk]. [cry: Terapagos]."),
      (None, "Terapagos joined {PLAYER}!"),
      ("CARMINE", "Kieran... that was really brave. Let's go home, okay? Back to Johto."),
      ("KIERAN", "Yeah. Okay."),
      N("Kieran [face player]."),
      ("KIERAN", "...We'll be in Ecruteak. At the theater. If you ever want a battle. A fair one, this time."),
      N("Carmine and Kieran walk out of the chamber together [walk] and disappear.")),
    N("FLAG_PW_TERAPAGOS_DONE is set. Terapagos (Lv 85) joins the player. From now on Carmine and Kieran are "
      "both in Ecruteak's theater, each giving a daily rematch (Kieran with his Blueberry Academy team)."),
]),

Scene("Ecruteak City — the theater, together", "Ecruteak City, the theater", [
    T("Terapagos_Theater",
      ("KIERAN", "You came. I'm still going to beat you someday. But... thanks for coming."),
      ("CARMINE", "See? He's way nicer now. Mostly.")),
    B("Terapagos_KieranDaily", "TRAINER_PW_KIERAN_4", "Kieran (daily rematch)",
      "KIERAN: A fair battle. Let's go.",
      "KIERAN: Hah... Still not there yet.",
      "KIERAN: Tomorrow. I'll be ready."),
]),
]
