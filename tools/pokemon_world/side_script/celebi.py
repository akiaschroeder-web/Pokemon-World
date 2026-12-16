# Pokémon World: the side stories - 2, Celebi (see paldea_ending.py for the beat types).

from .beats import N, T, B, Scene

PART = "2. Celebi"
INTRO = ("The owner asked for a Celebi event based on Crystal's, if it wasn't already in. It is: the HeartGold "
         "and SoulSilver port already has Crystal's GS Ball event (Kurt's house in Azalea Town, then the shrine "
         "in Ilex Forest, IlexForest_Hns_EventScript_Celebi_Event; FLAG_ITEM_GS_BALL, FLAG_CAUGHT_CELEBI). "
         "Nothing new is written for it. Catching Celebi (FLAG_CAUGHT_CELEBI) is one of the three things the "
         "Hisui story needs.")

SCENES = [
Scene("Ilex Forest — the shrine", "Ilex Forest, the shrine", [
    N("Unchanged. The Hisui story checks FLAG_CAUGHT_CELEBI, and at the Ruins of Alph it checks that Celebi "
      "is in the player's party."),
]),
]
