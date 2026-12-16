# Pokémon World: the side stories - 4, Blood Moon Ursaluna (see paldea_ending.py for the beat types).

from .beats import N, T, B, Scene

PART = "4. Blood Moon Ursaluna"
INTRO = ("Johto, after the Hisui story (FLAG_PW_HISUI_DONE). Perrin, a photographer from Kitakami, has come "
         "to Johto chasing rumours of a huge Ursaring with a red mark on its face. She tags along with the "
         "player into the forest, where the Pokémon behind the rumours, Blood Moon Ursaluna, is hiding. "
         "Perrin's Gen 3 overworld: OBJ_EVENT_GFX_PW_SIDE_PERRIN.")

SCENES = [
Scene("Ilex Forest — a photographer", "Ilex Forest, the Azalea Town entrance (forest proposed)", [
    N("Levels (proposed): Blood Moon Ursaluna Lv 70. Trigger: enter Ilex Forest from Azalea Town with "
      "FLAG_PW_HISUI_DONE set. Perrin stands just inside, facing the trees, a camera icon above her for a "
      "moment. She [face player] [emote !]."),
    T("Ursaluna_Perrin",
      ("PERRIN", "Oh, hi! Sorry, you made me jump. I'm Perrin. I'm a photographer, from Kitakami."),
      ("PERRIN", "People around here keep talking about a giant Ursaring in this forest. Bigger than any Ursaring "
                 "should be, with a red mark on its face like a moon."),
      N("Perrin [face away] toward the trees, then [face player]."),
      ("PERRIN", "That's the kind of picture I came all this way for. But I'm not much of a Trainer. Would you "
                 "come with me? Just until I get my shot."),
      (None, "Perrin will travel with you!")),
    N("Perrin joins as a follower. VAR_PW_URSALUNA becomes 1. Talking to her on the way: Ursaluna_OnTheWay."),
    T("Ursaluna_OnTheWay",
      ("PERRIN", "Keep your eyes open. Big footprints, scratched bark, anything. It's somewhere in here.")),
]),

Scene("Ilex Forest — the hidden clearing", "Ilex Forest, a hidden clearing (spot proposed: behind the trees "
      "north of the shrine, reached by Cut)", [
    N("Trigger: step into the hidden clearing with Perrin following. The forest darkens [darkness] and a red "
      "tint creeps over the map [palette tint, deep red]. A low growl [cry: Ursaluna] [ShakeCamera]. Player and "
      "Perrin: [emote !!]. Blood Moon Ursaluna's overworld stands at the far end of the clearing; it walks two "
      "steps toward the player [walk, slow]."),
    T("Ursaluna_Found",
      ("PERRIN", "That's it... That's no Ursaring. Look at its face. It's like a moon in the dark."),
      ("PERRIN", "It's coming this way! {PLAYER}, I'll get the picture, you keep it busy!")),
    N("Battle: wild Blood Moon Ursaluna, Lv 70, a static encounter. During the battle, once, Perrin's camera "
      "goes off [FLDEFF_PHOTO_FLASH]. If it's knocked out or the player runs, it walks back into the trees; it "
      "returns to the clearing the next day until caught. The red tint and darkness fade after the battle "
      "[palette tint, back to normal]."),
    T("Ursaluna_After",
      ("PERRIN", "Got it! I got it! Look at this shot. That's going on the front of every magazine in Kitakami!"),
      N("Perrin [jump in place]. Then she [face player]."),
      ("PERRIN", "I couldn't have done it without you. Here, I want you to have this. I found it wandering "
                 "around Sinnoh on my way here, all alone. It needs a strong Trainer."),
      (None, "{PLAYER} received a Hisuian Growlithe!"),
      ("PERRIN", "Take care of it. And if you ever come to Kitakami, I'll show you the rest of my pictures!"),
      N("Perrin walks out of the forest [walk] and disappears.")),
    N("FLAG_PW_URSALUNA_DONE is set (whether or not Ursaluna was caught; it stays catchable in the clearing). "
      "The gift: Hisuian Growlithe, Lv 50 (proposed), from Perrin."),
]),
]
