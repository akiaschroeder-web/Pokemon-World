# Pokémon World: the Alola story - Part 4, the Cosmog Egg (see part1.py for the format).
from .beats import N, T, B, Scene

PART = "Part 4 — The Cosmog Egg"
INTRO = "This starts about 50 steps after One Island returns to normal."

SCENES = [
Scene("Kukui's call", "Anywhere", [
    T("AlolaEgg_Call",
      (None, "Beep beep beep... The {DEVICE} is ringing!"),
      ("KUKUI", "{PLAYER}! Kukui here! I heard you saved the whole island chain. Woo! Proud of you, cousin!"),
      ("KUKUI", "Listen, I found something on the islands after the darkness lifted. Something I've never seen "
                "before."),
      ("KUKUI", "I want a couple of real experts to take a look at it. And I want you there when they do."),
      ("KUKUI", "Meet me at a fella named Mr. Pokémon's house. It's on Route 30, in the Johto region."),
      ("KUKUI", "The boats from One Island can get you to Johto. See you there!"),
      (None, "Click...")),
    N("If the player carries no device, a Sailor at One Island's harbor passes on Kukui's message instead."),
    T("AlolaEgg_Sailor",
      ("SAILOR", "Ahoy! You're {PLAYER}, right? The Professor with the lab coat left a message for you."),
      ("SAILOR", "He says to meet him at Mr. Pokémon's house, on Route 30 in Johto. Something about a big "
                 "discovery!")),
]),

Scene("Mr. Pokémon's house", "Johto, Route 30", [
    N("Kukui stands at (6,6), Mr. Pokémon at (5,4) and Professor Oak at (8,5). The scene starts as the player walks "
      "in, and its opening depends on who the player has already met."),
    N("Met both (delivered Mr. Pokémon's egg in Johto):"),
    T("AlolaEgg_MetBoth",
      ("MR. POKéMON", "Well, well! {PLAYER}! Welcome back, welcome back!"),
      ("MR. POKéMON", "It seems you're always the one bringing eggs into this house, one way or another!"),
      ("OAK", "Ah, {PLAYER}! Good to see you again. Kukui has been telling us all about the Sevii Islands.")),
    N("Met Oak in Kanto, but not Mr. Pokémon:"),
    T("AlolaEgg_MetOak",
      ("OAK", "{PLAYER}! What a pleasant surprise."),
      ("OAK", "Allow me to introduce my old friend, Mr. Pokémon. He loves anything rare or unusual."),
      ("MR. POKéMON", "Pleased to meet you! Any friend of the Professor's is welcome here.")),
    N("Met neither:"),
    T("AlolaEgg_MetNeither",
      ("OAK", "You must be {PLAYER}. I'm Professor Oak. I study Pokémon over in Kanto."),
      ("MR. POKéMON", "And I'm Mr. Pokémon! I collect the rare and unusual."),
      ("MR. POKéMON", "Kukui says you've brought quite a story with you.")),
    N("The rest of the scene (all three openings):"),
    T("AlolaEgg_Reveal",
      ("KUKUI", "Alola, {PLAYER}! Thanks for coming all this way. Here's what I found."),
      (None, "Kukui holds up an Egg. It glows faintly, like a night sky full of stars."),
      ("KUKUI", "It was sitting right where the giant wormhole closed. Warm, too. Like something inside was "
                "waiting for the sun to come back.")),
    T("AlolaEgg_Experts",
      ("MR. POKéMON", "In all my years, I've never seen an Egg quite like it. It almost seems to have stars "
                      "inside!"),
      ("OAK", "Remarkable. Utterly remarkable."),
      ("OAK", "My cousin Samson lives in Alola, you know. He'd be beside himself if he saw this."),
      ("OAK", "But I don't think this Egg belongs on a shelf, or in a lab."),
      ("OAK", "It belongs with the Trainer who fought for those islands. Don't you agree, Professor?"),
      ("KUKUI", "Couldn't have said it better myself!")),
    T("AlolaEgg_Give",
      ("KUKUI", "{PLAYER}, it's yours. Take good care of it.")),
    T("AlolaEgg_GotEgg",
      (None, "{PLAYER} received the Egg!")),
    T("AlolaEgg_Crystal",
      ("KUKUI", "Oh, and this was lying right next to it. It shines just like {OTHER}. I think it's meant to go "
                "with whatever hatches.")),
    T("AlolaEgg_Bye",
      ("KUKUI", "Let me know what hatches, yeah? Woo!")),
]),

Scene("Hatching", "Anywhere", [
    N("The Egg hatches after about 2,500 steps."),
    T("AlolaEgg_Hatch",
      (None, "Oh? The Egg is glowing like a starry sky..."),
      (None, "Cosmog hatched from the Egg!")),
    N("Cosmog evolves into Cosmoem at level 43. At level 53, Cosmoem evolves into the legendary the player did not "
      "claim, whatever the time of day."),
]),
]
